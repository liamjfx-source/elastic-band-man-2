"""Server-held enemy HP, direct damage XP and one drop per contributor."""
from dataclasses import dataclass
import secrets
from uuid import UUID

from Server.AccountCore.state import MAX_COUNT, count, key, level, require
from Server.AccountCore.store import Admission
from Server.AccountCore.world import damage_xp
from Server.SafeCoop.access import presence

# Stable keys from FieldBook. The numeric rank belongs to this boss, not
# to any nearby player. Names are display data and never identify a target.
ROSTER = {
    "prototype": (10, "Prototype prism"),
    "radio": (8, "Radio pin"),
    "clock": (13, "Silver minute hand"),
    "coil": (16, "Marshal spring"),
    "ash": (20, "Ash compass"),
    "zero": (25, "Number zero"),
    "store": (5, "Stores token"),
    "sluice": (7, "Blue valve key"),
    "rail": (9, "Last train ticket"),
    "archive": (12, "Copper bookmark"),
    "judge": (14, "Balance charm"),
    "glass": (16, "Glass fern"),
    "brass": (18, "Brass skylark"),
    "kiln": (23, "Kiln star"),
}


@dataclass(frozen=True)
class Contact:
    """Only the authoritative target trace may construct this observation."""
    source: Admission
    room: UUID
    life: UUID
    distance_cm: int
    clear: bool
    free: bool
    special: bool


def _readiness(u, player, elasticity):
    interval = 1.0 - .45 * (elasticity - 1) / 999
    row = u.db.execute("""
        INSERT INTO ebm.shot_clock(player,ready)
        VALUES (%s,clock_timestamp()+make_interval(secs=>%s))
        ON CONFLICT(player) DO UPDATE SET ready=EXCLUDED.ready
        WHERE ebm.shot_clock.ready<=clock_timestamp() RETURNING player
    """, (player, interval)).fetchone()
    require(row, "cooldown")


def roll(elasticity, defence, remaining, special):
    # Match C++ division toward zero even for a low-level challenger.
    accuracy = min(95, max(10, 80 + int((elasticity - defence) / 4)))
    if secrets.randbelow(100) >= accuracy:
        return 0, False
    critical = secrets.randbelow(100) < min(15, 5 + (elasticity - 1) // 100)
    raw = 1 + secrets.randbelow(5 + elasticity)
    return min(remaining, raw * (3 if special else 1) * (2 if critical else 1)), critical


def _record(u, player, life, boss):
    prior = u.db.execute("""
        SELECT dry FROM ebm.boss_record WHERE player=%s AND boss=%s FOR UPDATE
    """, (player, boss)).fetchone()
    dry = prior["dry"] if prior else 0
    rare = dry >= 7 or secrets.randbelow(6) == 0
    u.db.execute("""
        INSERT INTO ebm.boss_record(player,boss,wins,finds,dry)
        VALUES (%s,%s,1,%s,%s) ON CONFLICT(player,boss) DO UPDATE
        SET wins=ebm.boss_record.wins+1,finds=ebm.boss_record.finds+EXCLUDED.finds,
            dry=EXCLUDED.dry
    """, (player, boss, int(rare), 0 if rare else dry + 1))
    u.db.execute("""
        INSERT INTO ebm.boss_drop(player,life,boss,pounds,rare)
        VALUES (%s,%s,%s,%s,%s)
    """, (player, life, boss, 20 + 5 * ROSTER[boss][0], rare))


def _deposit(u, h, limit=32):
    rows = u.db.execute("""
        SELECT * FROM ebm.boss_drop WHERE player=%s AND delivered IS NULL
        ORDER BY created,life LIMIT %s FOR UPDATE
    """, (h.player, limit)).fetchall()
    received = []
    for row in rows:
        code = row["boss"]
        # A full numeric stack cannot roll over or invalidate another
        # contributor's victory. Retain an undelivered record in that case.
        total = h.finds.get(code, 0) + h.at_risk.get(code, 0)
        if h.loose > MAX_COUNT - row["pounds"] or h.bundles >= MAX_COUNT or (
                row["rare"] and total >= MAX_COUNT):
            continue
        h.loose += row["pounds"]
        h.bundles += 1
        if row["rare"]:
            h.at_risk[code] = h.at_risk.get(code, 0) + 1
        u.db.execute("""
            UPDATE ebm.boss_drop SET delivered=clock_timestamp()
            WHERE player=%s AND life=%s AND delivered IS NULL
        """, (h.player, row["life"]))
        received.append({"life": str(row["life"]), "unsecured": row["pounds"], "bundles": 1,
                         "find": ROSTER[code][1] if row["rare"] else None})
    if received:
        u.touch(h)
    return received


class SharedBoss:
    def __init__(self, store, sites=None, special_cost_milli=45_000):
        # (commissioned server pool, real spawn key) -> FieldBook boss ID
        self._store = store
        self._sites = {(key(pool), key(site)): boss for (pool, site), boss in (sites or {}).items()}
        require(all(b in ROSTER for b in self._sites.values()), "unknown_boss")
        self._cost = count(special_cost_milli, 1, 100_000)

    def spawn(self, room, slot, life):
        """Trusted lifecycle only. Reusing a life cannot reset its HP."""
        require(type(room) is UUID and type(life) is UUID and life.int, "bad_life")
        key(slot)

        def open_life(db):
            world = db.execute("""
                SELECT pool FROM ebm.room WHERE id=%s AND expires>clock_timestamp() FOR UPDATE
            """, (room,)).fetchone()
            require(world, "room_expired")
            boss = self._sites.get((world["pool"], slot))
            require(boss, "unknown_spawn")
            db.execute("""
                INSERT INTO ebm.encounter(life,room,spawn,boss,hp)
                VALUES(%s,%s,%s,%s,%s) ON CONFLICT DO NOTHING
            """, (life, room, slot, boss, 50 + 12 * ROSTER[boss][0]))
            row = db.execute("""
                SELECT hp FROM ebm.encounter WHERE room=%s AND spawn=%s AND life=%s
                AND boss=%s AND retired IS NULL
            """, (room, slot, life, boss)).fetchone()
            require(row, "spawn_in_use")
            return row["hp"]
        return self._store.transaction(open_life)

    def retire(self, room, life):
        def close(db):
            db.execute("""
                UPDATE ebm.encounter SET retired=clock_timestamp()
                WHERE room=%s AND life=%s AND hp>0 AND retired IS NULL
            """, (room, life))
        self._store.transaction(close)

    def strike(self, contact: Contact, event, revision):
        require(isinstance(contact, Contact) and isinstance(contact.source, Admission) and
                type(contact.room) is UUID and type(contact.life) is UUID and
                contact.free is True and contact.clear is True and type(contact.special) is bool,
                "world_only")
        count(contact.distance_cm, 0, 13000)

        def apply(u, h):
            seat = presence(u, h.player, "coop")
            require(seat["room"] == contact.room, "room_changed")
            row = u.db.execute("""
                SELECT hp,boss,spawn FROM ebm.encounter WHERE room=%s AND life=%s
                AND hp>0 AND retired IS NULL FOR UPDATE
            """, (contact.room, contact.life)).fetchone()
            require(row and self._sites.get((seat["pool"], row["spawn"])) == row["boss"], "not_active")
            stat = level(h.xp[0])
            require(contact.distance_cm <= 1000 + 12 * stat, "too_far")
            _readiness(u, h.player, stat)
            if contact.special:
                require(h.energy_milli >= self._cost, "not_enough_energy")
                h.energy_milli -= self._cost
            damage, critical = roll(stat, ROSTER[row["boss"]][0], row["hp"], contact.special)
            remaining = row["hp"] - damage
            result = {"life": str(contact.life), "hp": remaining, "damage": damage,
                      "critical": critical, "energy_milli": h.energy_milli, "personal": []}
            if not damage:
                return result
            damage_xp(h, damage)
            u.db.execute("""
                UPDATE ebm.encounter SET hp=%s,
                    defeated=CASE WHEN %s=0 THEN clock_timestamp() ELSE NULL END WHERE life=%s
            """, (remaining, remaining, contact.life))
            u.db.execute("""
                INSERT INTO ebm.contribution(life,player,applied) VALUES(%s,%s,%s)
                ON CONFLICT(life,player) DO UPDATE SET applied=ebm.contribution.applied+EXCLUDED.applied
            """, (contact.life, h.player, damage))
            if remaining:
                return result
            players = u.db.execute("""
                SELECT c.player, a.player IS NOT NULL AS available FROM ebm.contribution c
                LEFT JOIN ebm.account a ON a.player=c.player AND 'cloud'=ANY(a.caps)
                    AND a.until_at>clock_timestamp()
                WHERE c.life=%s ORDER BY c.player
            """, (contact.life,)).fetchall()
            for p in players:
                _record(u, p["player"], contact.life, row["boss"])
                # Leaving before the last blow is never a way to bank
                # unprotected loot. Deliver to an approved profile even
                # after disconnect. Hold a revoked account's entitlement.
                if p["available"]:
                    drops = _deposit(u, u.load(p["player"]))
                    if p["player"] == h.player:
                        result["personal"] = drops
            return result
        fields = [str(contact.room), str(contact.life), contact.distance_cm, contact.special]
        return self._store.change(contact.source, event, revision, "boss.attack", fields, apply, "coop")

    def on_arrival(self, admission, event, revision):
        require(isinstance(admission, Admission), "world_only")

        def apply(u, h):
            delivered = _deposit(u, h)
            pending = u.db.execute("""
                SELECT count(*) AS n FROM ebm.boss_drop WHERE player=%s AND delivered IS NULL
            """, (h.player,)).fetchone()["n"]
            return {"personal": delivered, "pending": pending}
        return self._store.change(admission, event, revision, "boss.arrival", [], apply)

    def book(self, token):
        def read(u, h):
            rows = u.db.execute("""
                SELECT boss,wins,finds FROM ebm.boss_record WHERE player=%s ORDER BY boss
            """, (h.player,)).fetchall()
            return [{"key": r["boss"], "wins": r["wins"], "discoveries": r["finds"],
                     "secured": h.finds.get(r["boss"], 0),
                     "unsecured": h.at_risk.get(r["boss"], 0)} for r in rows]
        return self._store.view(token, read)

