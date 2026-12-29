from itertools import combinations
from uuid import UUID

from Server.AccountCore.state import require
from Server.AccountCore.store import Admission
from Server.SafeCoop.access import blocked, friend, presence

SIZE = {"duel": 2, "ranked": 2, "pairs": 4, "cup": 4}


def allow(mode, style):
    require(type(mode) is str and mode in SIZE and style in ("equal", "open"), "unknown_rules")
    require(mode != "ranked" or style == "equal", "equal_only")
    return "duel" if mode == "duel" else "arena"


def clear_expired(u, room):
    u.db.execute("""
        UPDATE ebm.bout b SET state='void' WHERE b.room=%s AND b.state IN ('invited','live')
        AND (b.expires<=clock_timestamp() OR EXISTS(
            SELECT 1 FROM ebm.contestant c LEFT JOIN ebm.present p
            ON p.player=c.player AND p.sid=c.sid AND p.room=b.room
            WHERE c.bout=b.id AND p.player IS NULL))
    """, (room,))


def free(u, pid):
    return not u.db.execute("""
        SELECT 1 FROM ebm.contestant c JOIN ebm.bout b ON b.id=c.bout
        WHERE c.player=%s AND c.sid IS NOT NULL AND b.expires>clock_timestamp()
        AND b.state IN ('invited','live')
    """, (pid,)).fetchone()


def validate(u, row, seats):
    mode = row["mode"]
    permission = allow(mode, row["style"])
    require(len(seats) == SIZE[mode] and row["room"], "roster_changed")
    for s in seats:
        pid = s["player"]
        p = presence(u, pid, permission)
        require(p["room"] == row["room"] and p["sid"] == s["sid"], "roster_changed")
        u.session(Admission(pid, s["sid"]), permission, "coop")
        if mode != "duel":
            require(p["owner_sid"] is None, "public_arena_only")
        else:
            u.load(pid, "friends")
    for a, b in combinations(seats, 2):
        require(not blocked(u, a["player"], b["player"]), "roster_changed")
        if mode == "duel":
            require(friend(u, a["player"], b["player"]), "friends_only")
        if mode == "ranked":
            require(not friend(u, a["player"], b["player"]), "friends_cannot_rank_together")


def get_bout(u, pid, bout, state):
    require(type(bout) is UUID)
    row = u.db.execute("""
        SELECT b.* FROM ebm.bout b JOIN ebm.contestant own ON own.bout=b.id
        WHERE b.id=%s AND own.player=%s AND b.expires>clock_timestamp()
        AND b.state=%s FOR UPDATE OF b
    """, (bout, pid, state)).fetchone()
    require(row, "bout_closed")
    seats = u.db.execute("""
        SELECT * FROM ebm.contestant WHERE bout=%s ORDER BY seat FOR UPDATE
    """, (bout,)).fetchall()
    validate(u, row, seats)
    return row, seats


def scorecard(u, bout):
    rows = u.db.execute("""
        SELECT id,stage,red,blue,red_score,blue_score,winner,
            greatest(0,ceil(extract(epoch FROM opens-clock_timestamp())))::int AS countdown
        FROM ebm.heat WHERE bout=%s ORDER BY stage
    """, (bout,)).fetchall()
    return [{**row, "id": str(row["id"])} for row in rows]


def create(u, court, room, mode, style, players):
    require(len(players) == SIZE[mode] and len(set(players)) == len(players))
    require(all(free(u, pid) for pid in players), "already_playing")
    row = u.db.execute("""
        INSERT INTO ebm.bout(room,court,mode,style,expires)
        VALUES(%s,%s,%s,%s,clock_timestamp()+interval '60 seconds') RETURNING *
    """, (room, court, mode, style)).fetchone()
    seats = []
    for i, pid in enumerate(players):
        p = presence(u, pid)
        seats.append(u.db.execute("""
            INSERT INTO ebm.contestant(bout,player,sid,seat)
            VALUES(%s,%s,%s,%s) RETURNING *
        """, (row["id"], pid, p["sid"], i)).fetchone())
        u.db.execute("DELETE FROM ebm.tag_queue WHERE player=%s", (pid,))
    validate(u, row, seats)
    return {"bout": str(row["id"]), "mode": mode, "style": style, "court": court}

