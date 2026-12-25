"""Typed operations run here, inside one SERIALIZABLE transaction."""
from dataclasses import dataclass
import hashlib
import json
import re
from uuid import UUID

from psycopg import errors
from psycopg.rows import dict_row
from psycopg.types.json import Jsonb

from .identity import token_key
from .state import Hero, STARTER, Refused, count, require


@dataclass(frozen=True)
class Admission:
    """For trusted simulation code only. Not a client credential or URL field."""
    player: UUID
    sid: UUID


class Unit:
    def __init__(self, db, items, slots):
        self.db = db
        self.items = items
        self.slots = slots
        self.people = {}
        self.before = {}
        self.caps = {}
        self.dirty = set()
        self.sessions = {}

    def load(self, player, *required):
        require(isinstance(player, UUID), "unknown_player")
        if player not in self.people:
            row = self.db.execute("""
                SELECT h.*,a.caps FROM ebm.hero h JOIN ebm.account a USING(player)
                WHERE h.player=%s AND a.until_at>clock_timestamp() AND 'cloud'=ANY(a.caps)
                FOR UPDATE OF h,a
            """, (player,)).fetchone()
            require(row, "player_unavailable")
            self.people[player] = Hero.restore(row, self.items, self.slots)
            self.before[player] = self.people[player].pounds
            self.caps[player] = frozenset(row["caps"])
        require(self.caps[player].issuperset(required), "permission_required")
        return self.people[player]

    def session(self, actor, *required):
        if isinstance(actor, Admission):
            row = self.db.execute("""
                SELECT player,sid FROM ebm.session WHERE player=%s AND sid=%s
                AND expires>clock_timestamp() FOR UPDATE
            """, (actor.player, actor.sid)).fetchone()
        else:
            row = self.db.execute("""
                SELECT player,sid FROM ebm.session WHERE token_key=%s
                AND expires>clock_timestamp() FOR UPDATE
            """, (token_key(actor),)).fetchone()
        require(row, "no_session")
        pid = row["player"]
        self.sessions[pid] = row["sid"]
        return self.load(pid, *required)

    def touch(self, hero):
        require(self.people.get(hero.player) is hero, "unbound_player")
        self.dirty.add(hero.player)

    def flush(self, event, name):
        for pid in sorted(self.dirty):
            h = self.people[pid]
            h.validate(self.items, self.slots)
            record = self.db.execute("""
                UPDATE ebm.hero SET body=%s,revision=revision+1,changed_at=clock_timestamp()
                WHERE player=%s AND revision=%s RETURNING revision
            """, (Jsonb(h.body()), pid, h.revision)).fetchone()
            require(record, "refresh")
            h.revision = record["revision"]
            self.db.execute("""
                INSERT INTO ebm.history(player,revision,event,operation,pounds_before,pounds_after)
                VALUES (%s,%s,%s,%s,%s,%s)
            """, (pid, h.revision, event, name, self.before[pid], h.pounds))

    def live(self):
        # Re-check expiries after any lock waits. The corresponding rows
        # have been locked, preventing a concurrent policy or device swap.
        for pid in self.people:
            require(self.db.execute("""
                SELECT 1 FROM ebm.account WHERE player=%s AND until_at>clock_timestamp()
            """, (pid,)).fetchone(), "permission_required")
        for pid, sid in self.sessions.items():
            require(self.db.execute("""
                SELECT 1 FROM ebm.session WHERE player=%s AND sid=%s AND expires>clock_timestamp()
            """, (pid, sid)).fetchone(), "no_session")


class Store:
    """Call only from named, validated server operations. No raw update route."""

    def __init__(self, connect, extra_items=(), extra_slots=None):
        self.connect = connect
        self.items = STARTER.union(extra_items)
        self.slots = {"tool": frozenset({"Basic axe"})}
        for slot, choices in (extra_slots or {}).items():
            require(set(choices) <= self.items, "bad_catalogue")
            self.slots[slot] = self.slots.get(slot, frozenset()) | frozenset(choices)

    def transaction(self, operation):
        # Factory returns a fresh psycopg connection or an isolated pool
        # checkout. No network calls or irreversible side effects in operation.
        for _ in range(4):
            try:
                with self.connect() as db:
                    db.row_factory = dict_row
                    with db.transaction():
                        db.execute("SET TRANSACTION ISOLATION LEVEL SERIALIZABLE")
                        db.execute("SET LOCAL search_path TO pg_catalog")
                        db.execute("SET LOCAL statement_timeout TO '4s'")
                        db.execute("SET LOCAL lock_timeout TO '2s'")
                        return operation(db)
            except (errors.SerializationFailure, errors.DeadlockDetected):
                continue
            except errors.LockNotAvailable:
                raise Refused("busy_retry_same_request") from None
        raise Refused("busy_retry_same_request")

    def view(self, token, read, *caps):
        def run(db):
            u = Unit(db, self.items, self.slots)
            hero = u.session(token, *caps)
            result = read(u, hero)
            require(not u.dirty, "write_in_view")
            u.live()
            return result
        return self.transaction(run)

    def change(self, actor, event, version, name, data, apply, *caps):
        # The request body and operation are service-constructed, excluding
        # assertions and bearer tokens. The same retry after device handoff
        # must see the original receipt before comparison with current state.
        require(type(event) is UUID and event.int != 0, "bad_event")
        count(version, 0, 2**63 - 1)
        require(re.fullmatch(r"[a-z][a-z0-9._]{0,59}", name), "bad_operation")
        world = isinstance(actor, Admission)
        origin = "world" if world else "client"
        scope = str(actor.sid) if world else ""
        canonical = json.dumps([name, version, scope, data], sort_keys=True, allow_nan=False,
                               separators=(",", ":")).encode("utf8")
        require(len(canonical) <= 8192, "bad_request")
        fingerprint = hashlib.sha256(canonical).digest()

        def run(db):
            u = Unit(db, self.items, self.slots)
            h = u.session(actor, *caps)
            receipt = db.execute("""
                SELECT request_key,outcome FROM ebm.receipt
                WHERE owner=%s AND origin=%s AND event=%s
            """, (h.player, origin, event)).fetchone()
            if receipt:
                require(receipt["request_key"] == fingerprint, "event_already_used")
                u.live()
                return receipt["outcome"]
            require(h.revision == version, "refresh")
            result = apply(u, h)
            require(type(result) is dict, "bad_receipt")
            u.touch(h)
            u.flush(event, name)
            response = {"revision": h.revision, "value": result}
            db.execute("""
                INSERT INTO ebm.receipt(owner,origin,event,operation,request_key,outcome)
                VALUES (%s,%s,%s,%s,%s,%s)
            """, (h.player, origin, event, name, fingerprint, Jsonb(response)))
            u.live()
            return response
        return self.transaction(run)

