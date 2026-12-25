"""Closed trust boundary. No key discovery, callback URL or user-authored alias."""
from base64 import b32encode
from dataclasses import dataclass, field
from datetime import datetime
import hashlib
import hmac
import json
import re
import secrets

import jwt
from psycopg.types.json import Jsonb

from .state import Hero, Refused, count, require

CAPS = frozenset({"cloud", "coop", "public_world", "friends", "phrases", "board",
                  "exchange", "duel", "arena"})


def digest(value):
    return hashlib.sha256(value.encode("ascii")).digest()


def token_key(token):
    require(type(token) is str and re.fullmatch(r"[A-Za-z0-9_-]{43}", token), "no_session")
    return digest(token)


def subject_key(secret, issuer, sub):
    require(type(secret) is bytes and len(secret) >= 32, "identity_config")
    require(type(sub) is str and 0 < len(sub) <= 255 and sub == sub.strip(), "bad_identity")
    return hmac.digest(secret, json.dumps([issuer, sub], separators=(",", ":")).encode(), "sha256")


@dataclass(frozen=True)
class Trust:
    # Provision offline from the approved issuer's key registry. Never fetch
    # jku, x5u, discovery or a URL offered by a client or token header.
    issuer: str
    audience: str
    public_pems: dict[str, bytes] = field(repr=False)

    def verify(self, encoded, kind):
        require(type(encoded) is str and 0 < len(encoded) <= 8192, "bad_assertion")
        try:
            header = jwt.get_unverified_header(encoded)
            require(set(header) == {"alg", "typ", "kid"} and header["alg"] == "RS256"
                    and header["typ"] == kind and type(header["kid"]) is str, "bad_assertion")
            pem = self.public_pems.get(header["kid"])
            require(pem and self.issuer and self.audience, "bad_assertion")
            claims = jwt.decode(encoded, pem, algorithms=["RS256"], issuer=self.issuer,
                                audience=self.audience, options={"strict_aud": True, "require":
                                    ["iss", "aud", "sub", "exp", "iat", "nbf", "jti"]})
            require(all(type(claims[t]) is int for t in ("exp", "iat", "nbf"))
                    and claims["iat"] <= claims["nbf"] < claims["exp"]
                    and claims["exp"] - claims["iat"] <= 900
                    and type(claims["jti"]) is str and 0 < len(claims["jti"]) <= 255,
                    "bad_assertion")
            return claims
        except (jwt.PyJWTError, ValueError, TypeError, OverflowError, RecursionError):
            raise Refused("bad_assertion") from None


@dataclass(frozen=True)
class Session:
    token: str = field(repr=False)
    expires: datetime
    character: dict = field(repr=False)


@dataclass(frozen=True)
class Identity:
    publisher: Trust
    guardian: Trust
    lookup_secret: bytes = field(repr=False)

    def __post_init__(self):
        require(self.publisher.issuer != self.guardian.issuer and
                self.publisher.audience != self.guardian.audience and
                set(self.publisher.public_pems.values()).isdisjoint(self.guardian.public_pems.values()),
                "separate_trust_required")

    def apply_policy(self, db, signed_decision):
        """Guardian-service ingress only. Newer decisions revoke any live session."""
        grant = self.guardian.verify(signed_decision, "ebm-policy+jwt")
        require(grant.get("purpose") == "ebm.permissions" and
                grant.get("account_issuer") == self.publisher.issuer, "bad_policy")
        seq = count(grant.get("decision"), 1, 2**63 - 1)
        until = count(grant.get("valid_until"), grant["iat"], grant["iat"] + 31 * 86400)
        caps = grant.get("caps")
        require(type(caps) is list and all(type(c) is str and c in CAPS for c in caps)
                and len(set(caps)) == len(caps), "bad_policy")
        key = subject_key(self.lookup_secret, self.publisher.issuer, grant["sub"])
        row = db.execute("""
            INSERT INTO ebm.account(subject_key,decision,until_at,caps)
            SELECT %s,%s,to_timestamp(%s),%s::text[] WHERE clock_timestamp()<to_timestamp(%s)
            ON CONFLICT(subject_key) DO UPDATE SET decision=EXCLUDED.decision,
                until_at=EXCLUDED.until_at, caps=EXCLUDED.caps, updated_at=clock_timestamp()
            WHERE ebm.account.decision < EXCLUDED.decision RETURNING player
        """, (key, seq, until, sorted(caps), grant["exp"])).fetchone()
        if row:
            db.execute("DELETE FROM ebm.session WHERE player=%s", (row["player"],))
        return bool(row)

    def enter(self, db, assertion, first_palette, items, slots):
        grant = self.publisher.verify(assertion, "at+jwt")
        require(grant.get("purpose") == "ebm.profile", "bad_assertion")
        identity = subject_key(self.lookup_secret, self.publisher.issuer, grant["sub"])
        jti = subject_key(self.lookup_secret, "assertion:" + self.publisher.issuer, grant["jti"])
        perm = db.execute("""
            SELECT player,until_at FROM ebm.account WHERE subject_key=%s
            AND 'cloud'=ANY(caps) AND until_at>clock_timestamp() FOR UPDATE
        """, (identity,)).fetchone()
        require(perm, "cloud_unavailable")
        consumed = db.execute("""
            INSERT INTO ebm.used_grant(grant_key,expires)
            SELECT %s,to_timestamp(%s) WHERE clock_timestamp()<to_timestamp(%s)
            ON CONFLICT DO NOTHING RETURNING expires
        """, (jti, grant["exp"], grant["exp"])).fetchone()
        require(consumed, "fresh_sign_in_required")
        pid = perm["player"]
        record = db.execute("SELECT * FROM ebm.hero WHERE player=%s FOR UPDATE", (pid,)).fetchone()
        if not record:
            # Only the first sign in can choose the initial palette. A
            # second device cannot reset appearance or starting inventory.
            count(first_palette, 0, 5)
            for _ in range(4):
                alias = "Scout " + b32encode(secrets.token_bytes(8)).decode("ascii").rstrip("=")
                fresh = Hero(pid, alias, 0, first_palette)
                record = db.execute("""
                    INSERT INTO ebm.hero(player,label,body) VALUES (%s,%s,%s)
                    ON CONFLICT(label) DO NOTHING RETURNING *
                """, (pid, alias, Jsonb(fresh.body()))).fetchone()
                if record:
                    break
            require(record, "retry_later")
        hero = Hero.restore(record, items, slots)
        token = secrets.token_urlsafe(32)
        # One active device. Revoke on handover, including the old world sid.
        db.execute("DELETE FROM ebm.session WHERE player=%s", (pid,))
        session = db.execute("""
            INSERT INTO ebm.session(token_key,player,expires)
            SELECT %s,%s,LEAST(%s::timestamptz,%s::timestamptz)
            WHERE clock_timestamp()<LEAST(%s::timestamptz,%s::timestamptz)
            RETURNING expires
        """, (digest(token), pid, consumed["expires"], perm["until_at"],
              consumed["expires"], perm["until_at"])).fetchone()
        require(session, "fresh_sign_in_required")
        return Session(token, session["expires"], hero.snapshot())

    @staticmethod
    def exit(db, token):
        db.execute("DELETE FROM ebm.session WHERE token_key=%s", (token_key(token),))

    @staticmethod
    def expire(db):
        db.execute("""
            DELETE FROM ebm.session WHERE token_key IN (
                SELECT token_key FROM ebm.session WHERE expires<=clock_timestamp()
                ORDER BY expires LIMIT 500 FOR UPDATE SKIP LOCKED)
        """)
        db.execute("""
            DELETE FROM ebm.used_grant WHERE grant_key IN (
                SELECT grant_key FROM ebm.used_grant WHERE expires<=clock_timestamp()
                ORDER BY expires LIMIT 500 FOR UPDATE SKIP LOCKED)
        """)

def renew(self, db, token, assertion):
        """Rotate a live device token without invalidating the simulation's sid."""
        grant = self.publisher.verify(assertion, "at+jwt")
        require(grant.get("purpose") == "ebm.profile", "bad_assertion")
        identity = subject_key(self.lookup_secret, self.publisher.issuer, grant["sub"])
        jti = subject_key(self.lookup_secret, "assertion:" + self.publisher.issuer, grant["jti"])
        fresh = db.execute("""
            INSERT INTO ebm.used_grant(grant_key,expires)
            SELECT %s,to_timestamp(%s) WHERE clock_timestamp()<to_timestamp(%s)
            ON CONFLICT DO NOTHING RETURNING expires
        """, (jti, grant["exp"], grant["exp"])).fetchone()
        require(fresh, "fresh_sign_in_required")
        fresh_token = secrets.token_urlsafe(32)
        row = db.execute("""
            UPDATE ebm.session AS s SET token_key=%s,expires=LEAST(a.until_at,%s::timestamptz)
            FROM ebm.account AS a WHERE a.player=s.player AND a.subject_key=%s
                AND s.token_key=%s AND s.expires>clock_timestamp() AND 'cloud'=ANY(a.caps)
                AND LEAST(a.until_at,%s::timestamptz)>s.expires
            RETURNING s.expires
        """, (digest(fresh_token), fresh["expires"], identity, token_key(token),
              fresh["expires"])).fetchone()
        require(row, "fresh_sign_in_required")
        return Session(fresh_token, row["expires"], {})

