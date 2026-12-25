"""Consent, immediate separation and private report intake."""
import secrets
from uuid import UUID

from Server.AccountCore.identity import token_key
from Server.AccountCore.state import require
from Server.AccountCore.store import Unit
from .access import REASONS, blocked, depart, friend, limit, peer_id, unlink


class Friends:
    def __init__(self, store):
        self._store = store

    def pass_for_parent(self, token):
        # No invitation secrets in receipts or logs. One short-lived pass,
        # delivered through the operator-approved parent sharing surface.
        def issue(db):
            u = Unit(db, self._store.items, self._store.slots)
            h = u.session(token, "friends")
            limit(u, h.player, "friend_pass", 15)
            value = secrets.token_urlsafe(32)
            db.execute("""
                INSERT INTO ebm.friend_pass(owner,sid,lookup,expires)
                VALUES (%s,%s,%s,clock_timestamp()+interval '10 minutes')
                ON CONFLICT(owner) DO UPDATE SET sid=EXCLUDED.sid,lookup=EXCLUDED.lookup,
                    expires=EXCLUDED.expires
            """, (h.player, u.sessions[h.player], token_key(value)))
            u.live()
            return value
        return self._store.transaction(issue)

    def request(self, token, event, version, code):
        lookup = token_key(code)

        def apply(u, h):
            limit(u, h.player, "friend_request", 8)
            row = u.db.execute("""
                DELETE FROM ebm.friend_pass p USING ebm.session s
                WHERE s.sid=p.sid AND s.player=p.owner AND p.lookup=%s
                    AND p.expires>clock_timestamp() AND s.expires>clock_timestamp()
                RETURNING p.owner
            """, (lookup,)).fetchone()
            require(row, "pass_unavailable")
            other = peer_id(h.player, row["owner"])
            u.load(other, "friends")
            require(not blocked(u, h.player, other) and not friend(u, h.player, other),
                    "pass_unavailable")
            u.db.execute("""
                INSERT INTO ebm.friend_request(sender,recipient,expires)
                VALUES (%s,%s,clock_timestamp()+interval '1 day')
                ON CONFLICT(sender,recipient) DO UPDATE SET expires=EXCLUDED.expires
            """, (h.player, other))
            return {"sent": True}
        return self._store.change(token, event, version, "friend.request", [lookup.hex()], apply, "friends")

    def respond(self, token, event, version, sender, accept):
        require(type(sender) is UUID and type(accept) is bool, "bad_request")

        def apply(u, h):
            me = h.player
            peer_id(me, sender)
            match = u.db.execute("""
                DELETE FROM ebm.friend_request WHERE sender=%s AND recipient=%s
                AND expires>clock_timestamp() RETURNING sender
            """, (sender, me)).fetchone()
            require(match, "expired")
            if accept:
                u.load(sender, "friends")
                require(not blocked(u, me, sender))
                u.db.execute("""
                    INSERT INTO ebm.friendship(a,b) VALUES (%s,%s) ON CONFLICT DO NOTHING
                """, (min(me, sender), max(me, sender)))
                u.db.execute("DELETE FROM ebm.friend_request WHERE sender=%s AND recipient=%s",
                             (me, sender))
            return {"accepted": accept}
        return self._store.change(token, event, version, "friend.respond",
                                  [str(sender), accept], apply, "friends")

    def contacts(self, token):
        def read(u, h):
            rows = u.db.execute("""
                WITH peers AS (
                    SELECT CASE WHEN a=%s THEN b ELSE a END AS id,'friend' AS kind
                    FROM ebm.friendship WHERE a=%s OR b=%s
                    UNION ALL SELECT sender,'request' FROM ebm.friend_request
                    WHERE recipient=%s AND expires>clock_timestamp())
                SELECT h.player,h.label,p.kind FROM peers p JOIN ebm.hero h ON h.player=p.id
                JOIN ebm.account a ON h.player=a.player
                WHERE a.until_at>clock_timestamp() AND a.caps @> ARRAY['cloud','friends']::text[]
                AND NOT EXISTS (SELECT 1 FROM ebm.shield s WHERE
                    (s.actor=h.player AND s.peer=%s) OR (s.peer=h.player AND s.actor=%s))
                ORDER BY p.kind DESC,h.label
            """, (h.player,) * 6).fetchall()
            return [{"peer": str(r["player"]), "name": r["label"], "kind": r["kind"]} for r in rows]
        return self._store.view(token, read, "friends")

    def remove(self, token, event, version, other):
        require(type(other) is UUID, "unavailable")

        def apply(u, h):
            unlink(u, h.player, peer_id(h.player, other))
            return {"removed": True}
        return self._store.change(token, event, version, "friend.remove", [str(other)], apply)

    def shield(self, token, other, reason=None):
        # No friendship permission needed to protect yourself. Reporting
        # never requires typing a story or giving a personal contact detail.
        require(type(other) is UUID and (reason is None or (type(reason) is str and reason in REASONS)), "bad_report")

        def apply(u, h):
            me = h.player
            peer_id(me, other)
            pair = (me, other)
            shared = u.db.execute("""
                SELECT a.room,greatest(a.joined,b.joined) AS since_at FROM ebm.present a
                JOIN ebm.present b ON a.room=b.room WHERE a.player=%s AND b.player=%s
            """, pair).fetchone()
            known = friend(u, me, other) or shared or u.db.execute("""
                SELECT 1 FROM ebm.friend_request WHERE recipient=%s AND sender=%s
                AND expires>clock_timestamp()
            """, pair).fetchone() or u.db.execute("""
                SELECT 1 FROM ebm.shield WHERE actor=%s AND peer=%s
            """, pair).fetchone()
            require(known, "unavailable")
            if reason:
                # Duplicate pending reports are collapsed. A report never
                # auto-bans a child. Keep only recent shared phrase IDs.
                evidence = []
                if shared:
                    evidence = [r["phrase"] for r in u.db.execute("""
                        SELECT phrase FROM ebm.signal WHERE sender=%s AND room=%s
                        AND sent>=greatest(%s::timestamptz,clock_timestamp()-interval '2 minutes')
                        ORDER BY sent DESC LIMIT 8
                    """, (other, shared["room"], shared["since_at"])).fetchall()]
                u.db.execute("""
                    INSERT INTO ebm.report(reporter,subject,room,reason,signals)
                    SELECT %s,%s,%s,%s,to_jsonb(%s::smallint[])
                    WHERE NOT EXISTS(SELECT 1 FROM ebm.report WHERE reporter=%s
                        AND subject=%s AND resolved IS NULL)
                """, (me, other, shared["room"] if shared else None, reason, evidence, me, other))
            u.db.execute("""
                INSERT INTO ebm.shield(actor,peer) VALUES(%s,%s) ON CONFLICT DO NOTHING
            """, pair)
            unlink(u, me, other)
            if shared:
                # The blocker leaves any public world. A guest cannot evict
                # a stranger by reporting them. A private owner can stay.
                current = u.db.execute("SELECT owner_sid FROM ebm.present WHERE player=%s",
                                       (me,)).fetchone()
                if current and current["owner_sid"] != u.sessions[me]:
                    depart(u, me)
            return {"blocked": True, "report_received": bool(reason)}
        # Independent of the character revision. An incoming hit or a
        # purchase must never prevent someone from asking for separation.
        def protect(db):
            u = Unit(db, self._store.items, self._store.slots)
            result = apply(u, u.session(token))
            u.live()
            return result
        return self._store.transaction(protect)

    def shields(self, token):
        return self._store.view(token, lambda u, h: [
            {"peer": str(r["peer"]), "name": r["label"]} for r in u.db.execute("""
                SELECT s.peer,h.label FROM ebm.shield s JOIN ebm.hero h ON h.player=s.peer
                WHERE s.actor=%s ORDER BY h.label
            """, (h.player,)).fetchall()])

    def unblock(self, token, event, version, other):
        require(type(other) is UUID, "bad_request")

        def apply(u, h):
            u.db.execute("DELETE FROM ebm.shield WHERE actor=%s AND peer=%s", (h.player, other))
            return {"unblocked": True}  # never restores friendship or invitations
        return self._store.change(token, event, version, "safety.unblock", [str(other)], apply)

