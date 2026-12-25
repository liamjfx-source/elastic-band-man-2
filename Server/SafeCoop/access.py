"""Shared rules for future cooperative simulation, Exchange and arena hosts."""
from uuid import UUID
from Server.AccountCore.state import require

PHRASES = ("Hello!", "Want to explore?", "Meet at camp", "Ready when you are",
           "I need help", "Thank you!", "Good game!", "I'm heading back")
REASONS = frozenset({"unkind", "unsafe", "spam", "cheating"})


def peer_id(me, other):
    require(type(other) is UUID and other.int and me != other, "unavailable")
    return other


def blocked(u, a, b):
    return bool(u.db.execute("""
        SELECT 1 FROM ebm.shield WHERE (actor=%s AND peer=%s) OR (actor=%s AND peer=%s)
    """, (a, b, b, a)).fetchone())


def friend(u, a, b):
    return not blocked(u, a, b) and bool(u.db.execute("""
        SELECT 1 FROM ebm.friendship WHERE a=%s AND b=%s
    """, (min(a, b), max(a, b))).fetchone())


def limit(u, pid, name, seconds):
    allowed = u.db.execute("""
        INSERT INTO ebm.cooldown(player,feature,next_time)
        VALUES (%s,%s,clock_timestamp()+make_interval(secs=>%s))
        ON CONFLICT(player,feature) DO UPDATE SET next_time=EXCLUDED.next_time
        WHERE ebm.cooldown.next_time<=clock_timestamp() RETURNING player
    """, (pid, name, seconds)).fetchone()
    require(allowed, "please_wait")


def presence(u, pid, *caps):
    row = u.db.execute("SELECT * FROM ebm.present WHERE player=%s", (pid,)).fetchone()
    require(row and set(row["caps"]).issuperset(caps) and
            (pid not in u.sessions or u.sessions[pid] == row["sid"]), "join_first")
    return row


def same_world(u, a, b, *caps):
    peer_id(a, b)
    p = presence(u, a, *caps)
    q = presence(u, b, *caps)
    require(p["room"] == q["room"] and not blocked(u, a, b), "unavailable")
    return p["room"]


def depart(u, pid):
    # A private room closes with its owner. A shared room has no player host.
    u.db.execute("""
        DELETE FROM ebm.room WHERE owner_sid IN (SELECT sid FROM ebm.member WHERE player=%s)
    """, (pid,))
    u.db.execute("DELETE FROM ebm.member WHERE player=%s", (pid,))


def unlink(u, a, b):
    u.db.execute("DELETE FROM ebm.friendship WHERE a=%s AND b=%s", (min(a, b), max(a, b)))
    u.db.execute("""
        DELETE FROM ebm.friend_request WHERE (sender=%s AND recipient=%s)
        OR (sender=%s AND recipient=%s)
    """, (a, b, b, a))
    u.db.execute("""
        DELETE FROM ebm.invitation i USING ebm.room r,ebm.session s
        WHERE i.room=r.id AND r.owner_sid=s.sid AND
        ((s.player=%s AND i.guest=%s) OR (s.player=%s AND i.guest=%s))
    """, (a, b, b, a))
    # Removing a friend immediately retires that friend's visitor pass.
    u.db.execute("""
        DELETE FROM ebm.member m USING ebm.room r,ebm.session s
        WHERE m.room=r.id AND r.owner_sid=s.sid AND
        ((s.player=%s AND m.player=%s) OR (s.player=%s AND m.player=%s))
    """, (a, b, b, a))

