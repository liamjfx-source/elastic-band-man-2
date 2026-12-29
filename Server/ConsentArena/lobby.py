"""Players agree again after the match roster and exact rules are known."""
from itertools import combinations
from secrets import SystemRandom
from uuid import UUID
from Server.AccountCore.state import key, require
from Server.SafeCoop.access import blocked, friend, limit, peer_id, presence, same_world
from .gates import SIZE, allow, clear_expired, create, free, get_bout, scorecard


class Lobby:
    def __init__(self, store, courts=None):
        self.store = store
        # One dedicated court ID for each commissioned simulation pool.
        self.courts = {key(pool): key(court) for pool, court in (courts or {}).items()}

    def _site(self, u, h, cap):
        place = presence(u, h.player, cap)
        require(place["pool"] in self.courts, "no_court")
        clear_expired(u, place["room"])
        return place, self.courts[place["pool"]]

    def challenge(self, token, event, version, peer, style="equal"):
        require(type(peer) is UUID)
        allow("duel", style)

        def apply(u, h):
            place, court = self._site(u, h, "duel")
            same_world(u, h.player, peer_id(h.player, peer), "duel", "friends")
            require(friend(u, h.player, peer), "friends_only")
            limit(u, h.player, "duel", 30)
            return create(u, court, place["room"], "duel", style, [h.player, peer])
        return self.store.change(token, event, version, "tag.invite", [str(peer), style],
                                 apply, "duel", "friends", "coop")

    def queue(self, token, event, version, mode, style="equal"):
        require(type(mode) is str and mode != "duel")
        allow(mode, style)

        def apply(u, h):
            p, court = self._site(u, h, "arena")
            require(p["owner_sid"] is None and free(u, h.player), "public_arena_only")
            u.db.execute("""
                INSERT INTO ebm.tag_queue(player,sid,mode,style,expires)
                VALUES(%s,%s,%s,%s,clock_timestamp()+interval '3 minutes')
                ON CONFLICT(player) DO UPDATE SET sid=EXCLUDED.sid,mode=EXCLUDED.mode,
                    style=EXCLUDED.style,queued=clock_timestamp(),expires=EXCLUDED.expires
            """, (h.player, p["sid"], mode, style))
            others = [r["player"] for r in u.db.execute("""
                SELECT q.player FROM ebm.tag_queue q JOIN ebm.present p
                ON q.sid=p.sid AND q.player=p.player WHERE p.room=%s AND q.player<>%s
                AND 'arena'=ANY(p.caps) AND q.mode=%s AND q.style=%s AND q.expires>clock_timestamp()
                ORDER BY q.queued LIMIT 7 FOR UPDATE OF q
            """, (p["room"], h.player, mode, style)).fetchall() if free(u, r["player"])]
            for group in combinations(others, SIZE[mode] - 1):
                roster = [h.player, *group]
                if any(blocked(u, a, b) or (mode == "ranked" and friend(u, a, b))
                       for a, b in combinations(roster, 2)):
                    continue
                SystemRandom().shuffle(roster)
                return create(u, court, p["room"], mode, style, roster)
            return {"waiting": True}
        return self.store.change(token, event, version, "tag.queue", [mode, style],
                                 apply, "arena", "public_world", "coop")

    def current(self, token):
        def read(u, h):
            bare = u.db.execute("""
                SELECT b.id,b.state FROM ebm.bout b JOIN ebm.contestant c ON b.id=c.bout
                WHERE c.player=%s AND c.sid=%s AND b.state IN ('invited','live')
                AND b.expires>clock_timestamp() ORDER BY b.created DESC LIMIT 1
            """, (h.player, u.sessions[h.player])).fetchone()
            if not bare:
                waiting = u.db.execute("""
                    SELECT 1 FROM ebm.tag_queue WHERE sid=%s AND expires>clock_timestamp()
                """, (u.sessions[h.player],)).fetchone()
                return {"waiting": bool(waiting)}
            row, people = get_bout(u, h.player, bare["id"], bare["state"])
            return {"bout": str(row["id"]), "mode": row["mode"], "style": row["style"],
                    "court": row["court"], "state": row["state"], "rounds": scorecard(u, row["id"]),
                    "players": [{"name": u.people[p["player"]].label, "seat": p["seat"],
                                 "accepted": p["accepted"], "you": p["player"] == h.player}
                                for p in people]}
        return self.store.view(token, read, "coop")

    def consent(self, token, event, version, bout, mode, style, court):
        require(type(bout) is UUID)
        allow(mode, style)
        key(court)

        def apply(u, h):
            row, people = get_bout(u, h.player, bout, "invited")
            require((row["mode"], row["style"], row["court"]) == (mode, style, court), "read_again")
            u.db.execute("UPDATE ebm.contestant SET accepted=true WHERE player=%s AND bout=%s",
                         (h.player, bout))
            return {"accepted": True, "all_ready": all(
                p["accepted"] or p["player"] == h.player for p in people)}
        return self.store.change(token, event, version, "tag.consent",
                                 [str(bout), mode, style, court], apply, "coop")

    def leave(self, token):
        # No stale revision can force a player to remain in a match.
        from Server.AccountCore.store import Unit

        def run(db):
            u = Unit(db, self.store.items, self.store.slots)
            h = u.session(token)
            db.execute("DELETE FROM ebm.tag_queue WHERE player=%s", (h.player,))
            db.execute("""
                UPDATE ebm.bout SET state='void' WHERE state IN ('live','invited')
                AND id IN (SELECT bout FROM ebm.contestant WHERE player=%s AND sid=%s)
            """, (h.player, u.sessions[h.player]))
            u.live()
            return {"left": True}
        return self.store.transaction(run)

