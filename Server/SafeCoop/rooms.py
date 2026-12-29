"""No public room list, join URL, user-composed names or raw chat."""
from uuid import UUID

from Server.AccountCore.state import count, key, require
from Server.AccountCore.store import Admission
from .access import PHRASES, blocked, depart, friend, limit, peer_id, presence


class Rooms:
    def __init__(self, store, commissioned_pools=()):
        self._store = store
        self._pools = frozenset(key(name) for name in commissioned_pools)

    def _seat(self, u, h, room):
        row = u.db.execute("""
            SELECT * FROM ebm.room WHERE id=%s AND expires>clock_timestamp() FOR UPDATE
        """, (room,)).fetchone()
        require(row and row["pool"] in self._pools, "room_unavailable")
        peers = u.db.execute("SELECT player FROM ebm.present WHERE room=%s", (room,)).fetchall()
        require(len(peers) < (4 if row["owner_sid"] else 8) and
                all(not blocked(u, h.player, p["player"]) for p in peers), "room_unavailable")
        u.db.execute("INSERT INTO ebm.member(player,sid,room) VALUES (%s,%s,%s)",
                     (h.player, u.sessions[h.player], room))
        seat = presence(u, h.player)
        return {"room": str(room), "pool": seat["pool"], "private": bool(row["owner_sid"])}

    @staticmethod
    def _ready(u, pid):
        require(not u.db.execute("SELECT 1 FROM ebm.present WHERE player=%s", (pid,)).fetchone(),
                "leave_first")
        depart(u, pid)
        limit(u, pid, "join", 3)

    def create_private(self, token, event, version, pool):
        require(key(pool) in self._pools, "pool_unavailable")

        def apply(u, h):
            self._ready(u, h.player)
            row = u.db.execute("""
                INSERT INTO ebm.room(pool,owner_sid,expires)
                VALUES (%s,%s,clock_timestamp()+interval '2 hours') RETURNING id
            """, (pool, u.sessions[h.player])).fetchone()
            return self._seat(u, h, row["id"])
        return self._store.change(token, event, version, "room.create", [pool], apply, "coop", "friends")

    def invite(self, token, event, version, guest):
        require(type(guest) is UUID, "unavailable")

        def apply(u, h):
            peer_id(h.player, guest)
            owner = presence(u, h.player)
            require(owner["owner_sid"] == u.sessions[h.player] and friend(u, h.player, guest))
            u.load(guest, "coop", "friends")
            limit(u, h.player, "invite", 5)
            u.db.execute("""
                INSERT INTO ebm.invitation(room,guest,expires)
                VALUES (%s,%s,clock_timestamp()+interval '5 minutes')
                ON CONFLICT(room,guest) DO UPDATE SET expires=EXCLUDED.expires
            """, (owner["room"], guest))
            return {"invited": True}
        return self._store.change(token, event, version, "room.invite", [str(guest)], apply,
                                  "coop", "friends")

    def invitations(self, token):
        def read(u, h):
            rows = u.db.execute("""
                SELECT p.room,p.label,p.player,p.pool FROM ebm.invitation i JOIN ebm.present p
                ON p.room=i.room AND p.sid=p.owner_sid
                WHERE i.guest=%s AND i.expires>clock_timestamp() ORDER BY i.expires LIMIT 32
            """, (h.player,)).fetchall()
            return [{"room": str(p["room"]), "host": p["label"], "pool": p["pool"]}
                    for p in rows if p["pool"] in self._pools and friend(u, h.player, p["player"])]
        return self._store.view(token, read, "coop", "friends")

    def answer(self, token, event, version, room, accept):
        require(type(room) is UUID and type(accept) is bool, "bad_request")

        def apply(u, h):
            invitation = u.db.execute("""
                DELETE FROM ebm.invitation WHERE room=%s AND guest=%s
                AND expires>clock_timestamp() RETURNING guest
            """, (room, h.player)).fetchone()
            require(invitation, "invitation_expired")
            if not accept:
                return {"declined": True}
            self._ready(u, h.player)
            owner = u.db.execute("""
                SELECT player FROM ebm.present WHERE room=%s AND sid=owner_sid
            """, (room,)).fetchone()
            require(owner and friend(u, h.player, owner["player"]), "room_unavailable")
            return self._seat(u, h, room)
        return self._store.change(token, event, version, "room.answer", [str(room), accept],
                                  apply, "coop", "friends")

    def join_public(self, token, event, version, pool):
        require(key(pool) in self._pools, "pool_unavailable")

        def apply(u, h):
            self._ready(u, h.player)
            row = u.db.execute("""
                SELECT r.id FROM ebm.room r
                WHERE r.pool=%s AND r.owner_sid IS NULL
                AND r.expires>clock_timestamp()+interval '5 minutes'
                AND (SELECT count(*) FROM ebm.present p WHERE p.room=r.id)<8
                AND NOT EXISTS (SELECT 1 FROM ebm.present p JOIN ebm.shield s
                    ON (s.actor=p.player AND s.peer=%s) OR (s.actor=%s AND s.peer=p.player)
                    WHERE p.room=r.id)
                ORDER BY r.expires,r.id LIMIT 1 FOR UPDATE OF r SKIP LOCKED
            """, (pool, h.player, h.player)).fetchone()
            if not row:
                row = u.db.execute("""
                    INSERT INTO ebm.room(pool,expires)
                    VALUES (%s,clock_timestamp()+interval '2 hours') RETURNING id
                """, (pool,)).fetchone()
            return self._seat(u, h, row["id"])
        return self._store.change(token, event, version, "room.public", [pool],
                                  apply, "coop", "public_world")

    def leave(self, token, event, version):
        def apply(u, h):
            depart(u, h.player)
            return {"left": True}
        return self._store.change(token, event, version, "room.leave", [], apply)

    def signal(self, token, event, version, phrase):
        count(phrase, 1, len(PHRASES))

        def apply(u, h):
            seat = presence(u, h.player, "phrases")
            limit(u, h.player, "phrase", 4)
            u.db.execute("INSERT INTO ebm.signal(room,sender,phrase) VALUES(%s,%s,%s)",
                         (seat["room"], h.player, phrase))
            return {"phrase": phrase}
        return self._store.change(token, event, version, "room.signal", [phrase], apply, "coop", "phrases")

    def current(self, token):
        def read(u, h):
            seat = presence(u, h.player)
            require(seat["pool"] in self._pools, "room_unavailable")
            peers = u.db.execute("""
                SELECT player,label,palette,sid=owner_sid AS host FROM ebm.present
                WHERE room=%s ORDER BY joined
            """, (seat["room"],)).fetchall()
            visible = {p["player"] for p in peers if not blocked(u, h.player, p["player"])}
            output = {"room": str(seat["room"]), "pool": seat["pool"], "signals": [],
                      "people": [{"peer": str(p["player"]), "name": p["label"],
                                  "palette": p["palette"], "host": bool(p["host"])}
                                 for p in peers if p["player"] in visible]}
            if "phrases" in u.caps[h.player]:
                recent = u.db.execute("""
                    SELECT s.id,s.sender,s.phrase FROM ebm.signal s JOIN ebm.present author
                    ON author.player=s.sender AND author.room=s.room
                    WHERE s.room=%s AND 'phrases'=ANY(author.caps)
                    AND s.sent>=greatest(clock_timestamp()-interval '30 seconds',
                        %s::timestamptz,author.joined) ORDER BY s.sent DESC LIMIT 16
                """, (seat["room"], seat["joined"])).fetchall()
                output["signals"] = [{"id": str(s["id"]), "from": str(s["sender"]),
                                      "text": PHRASES[s["phrase"]-1]} for s in reversed(recent)
                                     if s["sender"] in visible]
            return output
        return self._store.view(token, read, "coop")

    def allowed(self, admission, room):
        """Simulation only. Recheck before attaching, replicating or scoring."""
        require(isinstance(admission, Admission) and type(room) is UUID, "world_only")

        def read(u, h):
            seat = presence(u, h.player)
            return seat["room"] == room and seat["pool"] in self._pools
        return self._store.view(admission, read, "coop")

