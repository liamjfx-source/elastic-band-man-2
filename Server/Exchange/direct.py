"""Two-stage consent. No transfer before both players confirm exact terms."""
from psycopg.types.json import Jsonb
from Server.AccountCore.state import count, require
from Server.SafeCoop.access import friend, limit, peer_id, presence, same_world
from .common import Catalogue, available, identifier

CAPS = ("coop", "friends", "exchange")


def _pair(u, a, b):
    room = same_world(u, a, b, *CAPS)
    require(friend(u, a, b), "friend_only")
    return room, presence(u, a)["sid"], presence(u, b)["sid"]


def _active(u, hero, deal, stage="open"):
    row = u.db.execute("""
        SELECT * FROM ebm.deal WHERE id=%s AND %s IN (a,b)
        AND link_a IS NOT NULL AND expires>clock_timestamp() AND status=%s FOR UPDATE
    """, (identifier(deal), hero.player, stage)).fetchone()
    require(row, "trade_closed")
    require(_pair(u, row["a"], row["b"]) == (row["room"], row["sid_a"], row["sid_b"]),
            "request_again")
    return row


def _send(h, offer):
    if offer["pounds"]:
        h.pay(offer["pounds"])
    for item, n in offer["goods"].items():
        h.take(item, n)


def _receive(h, offer):
    if offer["pounds"]:
        h.earn(offer["pounds"])
    for item, n in offer["goods"].items():
        h.give(item, n)


class Direct:
    def __init__(self, catalogue: Catalogue):
        self.catalogue = catalogue
        self.store = catalogue.store

    def ask(self, token, event, version, other):
        identifier(other)

        def apply(u, h):
            me = h.player
            room, first, second = _pair(u, me, peer_id(me, other))
            limit(u, me, "direct", 10)
            pending = u.db.execute("""
                SELECT 1 FROM ebm.deal WHERE ((a=%s AND b=%s) OR (b=%s AND a=%s))
                AND status IN ('open','invited') AND expires>clock_timestamp()
                AND room=%s AND sid_a IS NOT NULL AND sid_b IS NOT NULL AND link_a IS NOT NULL
            """, (me, other, me, other, room)).fetchone()
            require(not pending, "already_invited")
            row = u.db.execute("""
                INSERT INTO ebm.deal(room,a,b,sid_a,sid_b,link_a,link_b,expires)
                VALUES (%s,%s,%s,%s,%s,%s,%s,clock_timestamp()+interval '1 minute') RETURNING id
            """, (room, me, other, first, second, min(me, other), max(me, other))).fetchone()
            return {"trade": str(row["id"])}
        return self.store.change(token, event, version, "direct.ask", [str(other)], apply, *CAPS)

    def inbox(self, token):
        def read(u, h):
            me = h.player
            rows = u.db.execute("""
                SELECT d.id, p.player, p.label, d.status,d.a=%s AS sent FROM ebm.deal d
                JOIN ebm.present p ON p.room=d.room AND p.player=CASE WHEN d.a=%s THEN d.b ELSE d.a END
                JOIN ebm.present own ON own.room=p.room AND own.player=%s
                WHERE d.status IN ('invited','open') AND d.expires>clock_timestamp()
                AND d.link_a IS NOT NULL AND %s IN (d.a,d.b) AND 'exchange'=ANY(p.caps) AND 'friends'=ANY(p.caps)
                AND ((d.sid_a=p.sid AND d.sid_b=own.sid) OR (d.sid_a=own.sid AND d.sid_b=p.sid))
                ORDER BY d.invited DESC LIMIT 24
            """, (me,) * 4).fetchall()
            return [{"trade": str(r["id"]), "friend": r["label"], "status": r["status"],
                     "outgoing": r["sent"]} for r in rows if friend(u, me, r["player"])]
        return self.store.view(token, read, *CAPS)

    def accept(self, token, event, version, deal):
        identifier(deal)

        def apply(u, h):
            row = _active(u, h, deal, "invited")
            require(row["b"] == h.player, "recipient_only")
            u.db.execute("""
                UPDATE ebm.deal SET status='open',expires=clock_timestamp()+interval '5 minutes'
                WHERE id=%s
            """, (deal,))
            return {"trade": str(deal), "terms": row["terms"]}
        return self.store.change(token, event, version, "direct.accept", [str(deal)], apply, *CAPS)

    def cancel(self, token, event, version, deal):
        identifier(deal)

        def apply(u, h):
            row = u.db.execute("""
                UPDATE ebm.deal SET status='cancelled' WHERE id=%s AND %s IN (a,b)
                AND status IN ('invited','open') RETURNING id
            """, (deal, h.player)).fetchone()
            require(row, "trade_closed")
            return {"cancelled": True}
        return self.store.change(token, event, version, "direct.cancel", [str(deal)], apply)

    def result(self, token, deal):
        identifier(deal)

        def read(u, h):
            row = u.db.execute("""
                SELECT a,left_offer,right_offer,status,terms,
                       expires>clock_timestamp() AND link_a IS NOT NULL AND sid_a IS NOT NULL
                       AND sid_b IS NOT NULL AND room IS NOT NULL AS active
                FROM ebm.deal WHERE id=%s AND %s IN (a,b)
            """, (deal, h.player)).fetchone()
            require(row, "trade_unavailable")
            if row["status"] != "done":
                return {"status": row["status"] if row["active"] else "closed"}
            left = row["a"] == h.player
            return {"status": "done", "terms": row["terms"],
                    "you_gave": row["left_offer" if left else "right_offer"],
                    "you_got": row["right_offer" if left else "left_offer"]}
        return self.store.view(token, read)

    def show(self, token, deal):
        def read(u, h):
            row = _active(u, h, deal)
            left = h.player == row["a"]
            me, them = ("a", "b") if left else ("b", "a")
            give, get = ("left_offer", "right_offer") if left else ("right_offer", "left_offer")
            return {"trade": str(deal), "terms": row["terms"],
                    "friend": presence(u, row[them])["label"],
                    "you_give": row[give], "you_get": row[get],
                    "you_reviewed": row["read_" + me], "they_reviewed": row["read_" + them],
                    "you_confirmed": row["final_" + me], "they_confirmed": row["final_" + them],
                    "fair": self.catalogue.fair(row[give], row[get]),
                    "seconds_left": max(0, int((row["expires"] - u.db.execute(
                        "SELECT clock_timestamp() AS t").fetchone()["t"]).total_seconds()))}
        return self.store.view(token, read, *CAPS)

    def edit(self, token, event, version, deal, terms, goods, pounds):
        identifier(deal)
        count(terms, 1, 2**63 - 1)
        offer = self.catalogue.offer(goods, pounds)

        def apply(u, h):
            row = _active(u, h, deal)
            require(row["terms"] == terms, "read_new_offer")
            available(h, offer)
            u.db.execute("""
                UPDATE ebm.deal SET
                left_offer=CASE WHEN a=%s THEN %s ELSE left_offer END,
                right_offer=CASE WHEN b=%s THEN %s ELSE right_offer END,
                read_a=false,read_b=false,final_a=false,final_b=false,terms=terms+1
                WHERE id=%s
            """, (h.player, Jsonb(offer), h.player, Jsonb(offer), deal))
            return {"terms": terms + 1, "all_approvals_reset": True}
        return self.store.change(token, event, version, "direct.edit",
                                 [str(deal), terms, offer], apply, *CAPS)

    def approve(self, token, event, version, deal, terms, give, get, stage):
        identifier(deal)
        count(terms, 1, 2**63 - 1)
        require(stage in ("review", "confirm"), "bad_stage")
        # Echo the exact visible amounts and direction at both steps.
        for proposal in (give, get):
            require(type(proposal) is dict and set(proposal) == {"goods", "pounds"}, "bad_offer")
            self.catalogue.offer(proposal["goods"], proposal["pounds"])

        def apply(u, h):
            row = _active(u, h, deal)
            left = row["a"] == h.player
            a, b = row["left_offer"], row["right_offer"]
            require(row["terms"] == terms and (give, get) == ((a, b) if left else (b, a)),
                    "read_new_offer")
            require(self.catalogue.fair(a, b), "check_both_sides")
            first, second = u.load(row["a"], *CAPS), u.load(row["b"], *CAPS)
            available(first, a)
            available(second, b)
            if stage == "review":
                require(not row["read_a" if left else "read_b"], "already_reviewed")
                u.db.execute("""
                    UPDATE ebm.deal SET read_a=read_a OR (a=%s),read_b=read_b OR (b=%s)
                    WHERE id=%s
                """, (h.player, h.player, deal))
                return {"reviewed": True, "complete": False}
            require(row["read_a"] and row["read_b"], "both_must_review")
            require(not row["final_a" if left else "final_b"], "already_confirmed")
            final = u.db.execute("""
                UPDATE ebm.deal SET final_a=final_a OR (a=%s),final_b=final_b OR (b=%s)
                WHERE id=%s RETURNING final_a,final_b
            """, (h.player, h.player, deal)).fetchone()
            if not (final["final_a"] and final["final_b"]):
                return {"confirmed": True, "complete": False}
            _send(first, a)
            _send(second, b)
            _receive(first, b)
            _receive(second, a)
            u.touch(first)
            u.touch(second)
            done = u.db.execute("""
                UPDATE ebm.deal SET status='done',settled=clock_timestamp()
                WHERE id=%s AND terms=%s AND status='open' AND expires>clock_timestamp() RETURNING id
            """, (deal, terms)).fetchone()
            require(done and _pair(u, row["a"], row["b"]) == (row["room"], row["sid_a"], row["sid_b"]),
                    "trade_closed")
            return {"confirmed": True, "complete": True, "you_gave": give, "you_got": get}
        return self.store.change(token, event, version, "direct." + stage,
                                 [str(deal), terms, give, get], apply, *CAPS)

