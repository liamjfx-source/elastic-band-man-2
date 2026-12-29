"""Only the dedicated host may call start and tag. Never expose as RPCs."""
from dataclasses import dataclass
from uuid import UUID

from Server.AccountCore.state import count, key, level, require
from Server.AccountCore.store import Admission
from Server.SafeCoop.access import presence
from .gates import clear_expired, get_bout, scorecard


@dataclass(frozen=True)
class Tag:
    source: Admission
    target: UUID
    bout: UUID
    heat: UUID
    court: str
    distance_cm: int
    clear: bool
    inside: bool   # Both actors in the real bounds of this court.


def _round(db, bout, stage, red, blue):
    db.execute("""
        INSERT INTO ebm.heat(bout,stage,red,blue,opens)
        VALUES (%s,%s,%s::smallint[],%s::smallint[],clock_timestamp()+interval '3 seconds')
    """, (bout, stage, red, blue))


def _finish(u, match, players, winners):
    db, mode, bout = u.db, match["mode"], match["id"]
    accepted = db.execute("""
        UPDATE ebm.bout SET state='finished' WHERE id=%s AND state='live'
        AND expires>clock_timestamp() RETURNING id
    """, (bout,)).fetchone()
    require(accepted, "time_up")
    for p in players:
        pid = p["player"]
        won = p["seat"] in winners
        delta = 0
        prize = 0
        trophy = mode != "duel" and won
        if mode == "ranked":
            db.execute("INSERT INTO ebm.rating(player) VALUES(%s) ON CONFLICT DO NOTHING", (pid,))
            points = db.execute("""
                SELECT points FROM ebm.rating WHERE player=%s FOR UPDATE
            """, (pid,)).fetchone()["points"]
            delta = 12 if won else -min(8, points)
            db.execute("UPDATE ebm.rating SET points=points+%s WHERE player=%s", (delta, pid))
        if trophy and match["style"] == "equal":
            # No currency for private invitations or open equipment.
            # Daily enrolment and prize controls still require operator review.
            paid = db.execute("""
                SELECT count(*) AS n FROM ebm.tag_result
                WHERE player=%s AND prize>0 AND at_time>clock_timestamp()-interval '24 hours'
            """, (pid,)).fetchone()["n"]
            if paid < 3:
                prize = {"ranked": 12, "pairs": 8, "cup": 30}[mode]
        db.execute("""
            INSERT INTO ebm.tag_result(player,bout,won,rating_delta,trophy,prize)
            VALUES (%s,%s,%s,%s,%s,%s)
        """, (pid, bout, won, delta, trophy, prize))


class Referee:
    def __init__(self, lobby, gear=None):
        self._store = lobby.store
        self._courts = lobby.courts
        # Optional approved inventory -> bonus resolver in the private host.
        self._gear = gear

    def start(self, source, event, version, bout, arrivals):
        """arrivals maps every current player UUID to a measured court ID."""
        require(isinstance(source, Admission) and type(bout) is UUID and
                type(arrivals) is dict and len(arrivals) in (2, 4) and
                all(type(pid) is UUID for pid in arrivals), "world_only")
        positions = sorted((str(pid), key(court)) for pid, court in arrivals.items())

        def apply(u, h):
            room = presence(u, h.player)
            clear_expired(u, room["room"])
            row, people = get_bout(u, h.player, bout, "invited")
            require(self._courts.get(room["pool"]) == row["court"] and
                    set(arrivals) == {p["player"] for p in people} and
                    all(p["accepted"] and arrivals[p["player"]] == row["court"]
                        for p in people), "waiting_for_players")
            u.db.execute("SELECT id FROM ebm.room WHERE id=%s FOR UPDATE", (row["room"],))
            occupied = u.db.execute("""
                SELECT 1 FROM ebm.bout WHERE room=%s AND court=%s AND state='live'
            """, (row["room"], row["court"])).fetchone()
            require(not occupied, "court_busy")
            started = u.db.execute("""
                UPDATE ebm.bout SET state='live',expires=clock_timestamp()+interval '10 minutes'
                WHERE id=%s AND expires>clock_timestamp() AND state='invited' RETURNING id
            """, (bout,)).fetchone()
            require(started, "bout_closed")
            if row["mode"] == "pairs":
                _round(u.db, bout, 1, [0, 1], [2, 3])
            else:
                _round(u.db, bout, 1, [0], [1])
                if row["mode"] == "cup":
                    _round(u.db, bout, 2, [2], [3])
            return {"bout": str(bout), "rounds": scorecard(u, bout)}
        return self._store.change(source, event, version, "tag.start", [str(bout), positions],
                                  apply, "coop")

    def _stats(self, hero, style):
        # Equal competitions bypass progression and all equipment.
        if style == "equal":
            return 1550, .86
        elasticity = level(hero.xp[0])
        bonus = count(self._gear(hero) if self._gear else 0, 0, 250)
        allowed = min(bonus, 10 + elasticity // 3)
        return min(3500, 1000 + 12 * elasticity + allowed), 1.0 - .45 * (elasticity - 1) / 999

    def tag(self, contact, event, version):
        require(isinstance(contact, Tag) and isinstance(contact.source, Admission) and
                type(contact.target) is UUID and type(contact.bout) is UUID and
                type(contact.heat) is UUID and contact.clear is True and
                contact.inside is True, "world_only")
        key(contact.court)
        count(contact.distance_cm, 0, 3500)

        def apply(u, h):
            row, people = get_bout(u, h.player, contact.bout, "live")
            site = self._courts.get(presence(u, h.player)["pool"])
            require(site == contact.court == row["court"] and all(p["accepted"] for p in people),
                    "not_on_court")
            seats = {p["player"]: p["seat"] for p in people}
            require(contact.target in seats and contact.target != h.player, "not_opponents")
            heat = u.db.execute("""
                SELECT * FROM ebm.heat WHERE id=%s AND bout=%s AND winner IS NULL
                AND opens<=clock_timestamp() FOR UPDATE
            """, (contact.heat, contact.bout)).fetchone()
            require(heat, "round_closed")
            attacker, victim = seats[h.player], seats[contact.target]
            red = attacker in heat["red"] and victim in heat["blue"]
            blue = attacker in heat["blue"] and victim in heat["red"]
            require(red or blue, "not_opponents")
            reach, delay = self._stats(h, row["style"])
            require(contact.distance_cm <= reach, "too_far")
            ready = u.db.execute("""
                UPDATE ebm.contestant SET ready=clock_timestamp()+make_interval(secs=>%s)
                WHERE bout=%s AND player=%s AND (ready IS NULL OR ready<=clock_timestamp())
                RETURNING player
            """, (delay, contact.bout, h.player)).fetchone()
            require(ready, "please_wait")
            left = heat["red_score"] + int(red)
            right = heat["blue_score"] + int(blue)
            winners = None
            if max(left, right) >= 5:
                winners = heat["red"] if red else heat["blue"]
            u.db.execute("""
                UPDATE ebm.heat SET red_score=%s,blue_score=%s,winner=%s::smallint[] WHERE id=%s
            """, (left, right, winners, contact.heat))
            done = False
            if winners:
                if row["mode"] == "cup" and heat["stage"] != 3:
                    semis = u.db.execute("""
                        SELECT winner FROM ebm.heat WHERE bout=%s AND stage IN (1,2)
                        AND winner IS NOT NULL ORDER BY stage
                    """, (contact.bout,)).fetchall()
                    if len(semis) == 2:
                        _round(u.db, contact.bout, 3, semis[0]["winner"], semis[1]["winner"])
                else:
                    _finish(u, row, people, winners)
                    done = True
            return {"tagged": victim, "finished": done, "rounds": scorecard(u, contact.bout)}
        data = [str(contact.target), str(contact.bout), str(contact.heat),
                contact.court, contact.distance_cm]
        return self._store.change(contact.source, event, version, "tag.point", data, apply, "coop")

    def cabinet(self, token, page=0):
        count(page, 0, 9999)

        def read(u, h):
            total = u.db.execute("""
                SELECT count(*) AS n FROM ebm.tag_result WHERE player=%s AND trophy
            """, (h.player,)).fetchone()["n"]
            rating = u.db.execute("SELECT points FROM ebm.rating WHERE player=%s",
                                  (h.player,)).fetchone()
            rows = u.db.execute("""
                SELECT r.bout,b.mode,b.style,r.trophy,r.won,r.rating_delta,r.prize,r.paid IS NOT NULL AS paid
                FROM ebm.tag_result r JOIN ebm.bout b ON r.bout=b.id
                WHERE r.player=%s ORDER BY r.at_time DESC,r.bout LIMIT 25 OFFSET %s
            """, (h.player, page * 25)).fetchall()
            return {"rating": rating["points"] if rating else None, "trophies": total,
                    "recent": [{**r, "bout": str(r["bout"])} for r in rows]}
        return self._store.view(token, read)

    def collect(self, token, event, version, bout):
        require(type(bout) is UUID)

        def apply(u, h):
            row = u.db.execute("""
                UPDATE ebm.tag_result SET paid=clock_timestamp() WHERE player=%s AND bout=%s
                AND won AND prize>0 AND paid IS NULL RETURNING prize
            """, (h.player, bout)).fetchone()
            require(row, "no_prize_waiting")
            h.earn(row["prize"])
            return {"in_game_pounds": row["prize"]}
        return self._store.change(token, event, version, "tag.collect", [str(bout)], apply)

