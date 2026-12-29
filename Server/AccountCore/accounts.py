"""Narrow profile operations. The public game must never receive a Store."""
from .identity import Identity
from .state import count
from .store import Store


class Accounts:
    def __init__(self, store: Store, identity: Identity, sign_in_store: Store):
        self._store = store
        self._identity = identity
        self._sign_in_store = sign_in_store

    def sign_in(self, assertion, first_palette=None):
        return self._sign_in_store.transaction(lambda db: self._identity.enter(
            db, assertion, first_palette, self._store.items, self._store.slots))

    def renew(self, token, assertion):
        return self._sign_in_store.transaction(lambda db: self._identity.renew(db, token, assertion))

    def sign_out(self, token):
        self._sign_in_store.transaction(lambda db: self._identity.exit(db, token))

    def character(self, token):
        return self._store.view(token, lambda u, h: {
            "character": h.snapshot(), "enabled": sorted(u.caps[h.player])})

    def colour(self, token, event, expected, palette):
        count(palette, 0, 5)

        def apply(u, h):
            h.palette = palette
            return {"palette": h.palette}
        return self._store.change(token, event, expected, "profile.palette", [palette], apply)

