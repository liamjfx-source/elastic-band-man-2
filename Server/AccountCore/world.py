"""Private simulation ingress. Never expose this module as client RPCs.

The authoritative world emits these after successful native contact,
proximity, cooldown, enemy, shop and inventory checks. Client prediction
must not mint an event. A miss or partial kill is never a loot event.
"""
from dataclasses import dataclass
from types import MappingProxyType
from uuid import UUID

from .state import count, key, level, require
from .store import Admission


def damage_xp(h, actual):
    if count(actual, 0, 6030):
        h.train(0, actual * 4)
        h.train(1, actual)


def loot(h, enemy_level):
    reward = 20 + 5 * count(enemy_level, 1, 1000)
    h.loose = count(h.loose + reward)
    h.bundles = count(h.bundles + 1)
    return reward


def recover(h):
    fee = min(h.pounds, 25 + 2 * level(h.xp[1]))
    h.pounds -= fee
    h.loose = 0
    h.bundles = 0
    h.at_risk.clear()
    h.health = h.capacity
    return fee


def secure(h):
    if h.loose:
        h.earn(h.loose)
    if h.bundles:
        h.give("Healing bundle", h.bundles)
    for name, n in h.at_risk.items():
        h.finds[name] = count(h.finds.get(name, 0) + n)
    h.at_risk.clear()
    h.loose = h.bundles = 0


def heal(h):
    require(h.health < h.capacity, "full_health")
    if h.bundles:
        h.bundles -= 1
    else:
        h.take("Healing bundle", 1)
    h.health = min(h.capacity, h.health + 25)


@dataclass(frozen=True)
class Site:
    kind: str
    cost: int

    def __post_init__(self):
        require(self.kind in {"home", "vehicle"}, "invalid_site")
        count(self.cost, 1)


class World:
    def __init__(self, store, commissioned_sites=None):
        self._store = store
        # Never populate from the planned city catalogue alone. Only sites
        # the host has actually commissioned have a valid doorway/vehicle.
        self._sites = MappingProxyType({key(k): v for k, v in (commissioned_sites or {}).items()})
        require(all(isinstance(v, Site) for v in self._sites.values()), "invalid_site")

    def admit(self, token):
        return self._store.view(token, lambda u, h: Admission(h.player, u.sessions[h.player]))

    def at_station(self, admission, event, expected, action):
        require(isinstance(admission, Admission), "world_only")
        require(action in {"tree", "rock", "scrap", "mill", "axe", "equip", "stow",
                           "healing_bundle", "green_loop", "secure", "jump"}, "unknown_action")

        def apply(u, h):
            if action in {"tree", "rock", "scrap"}:
                item = {"tree": "Logs", "rock": "Stone", "scrap": "Scrap metal"}[action]
                h.give(item, 1)
                h.train(3 if action == "scrap" else 2, 12)
            elif action == "mill":
                n = h.bag.get("Logs", 0)
                require(n, "bring_logs")
                h.take("Logs", n)
                h.give("Timber", n * 2)
                h.train(4, min(3_600_000, 10 * n))
            elif action == "axe":
                h.take("Timber", 2)
                h.take("Scrap metal", 3)
                h.give("Basic axe", 1)
                h.train(4, 50)
            elif action == "equip":
                require(h.bag.get("Basic axe"), "need_axe")
                h.equipped["tool"] = "Basic axe"
            elif action == "stow":
                h.equipped.pop("tool", None)
            elif action == "healing_bundle":
                heal(h)
            elif action == "green_loop":
                require(h.health < h.capacity, "full_health")
                h.health = min(h.capacity, h.health + 8)
            elif action == "secure":
                secure(h)
            elif action == "jump":
                h.train(0, 2)
            return {"action": action}
        return self._store.change(admission, event, expected, "world.station", [action], apply)

    def hit(self, admission, event, expected, applied_damage, special_cost_milli=0):
        """Exact applied damage after enemy HP clamping. Never train on a miss."""
        require(isinstance(admission, Admission), "world_only")
        count(applied_damage, 0, 6030)
        count(special_cost_milli, 0, 100_000)

        def apply(u, h):
            require(h.energy_milli >= special_cost_milli, "insufficient_energy")
            h.energy_milli -= special_cost_milli
            damage_xp(h, applied_damage)
            return {"applied": applied_damage}
        return self._store.change(admission, event, expected, "world.strike",
                                  [applied_damage, special_cost_milli], apply)

    def recharge(self, admission, event, expected, active_ms):
        require(isinstance(admission, Admission), "world_only")
        count(active_ms, 1, 60_000)

        def apply(u, h):
            h.energy_milli = min(100_000, h.energy_milli + 2 * active_ms)
            return {"energy_milli": h.energy_milli}
        return self._store.change(admission, event, expected, "world.recharge", [active_ms], apply)

    def hurt(self, admission, event, expected, damage):
        require(isinstance(admission, Admission), "world_only")
        count(damage, 1, 100_000)

        def apply(u, h):
            if damage >= h.health:
                fee = recover(h)
                return {"hospital": True, "paid": fee, "health": h.health}
            h.health -= damage
            return {"hospital": False, "health": h.health}
        return self._store.change(admission, event, expected, "world.damage", [damage], apply)

    def solo_enemy(self, admission, defeat_id, expected, enemy_level):
        # The event ID *is* the persistent life ID, identical on retransmit.
        # Cooperative encounters instead settle through their participant table.
        require(isinstance(admission, Admission), "world_only")
        count(enemy_level, 1, 1000)
        return self._store.change(admission, defeat_id, expected, "world.solo",
                                  [enemy_level], lambda u, h: {"unsecured": loot(h, enemy_level)})

    def buy(self, admission, event, expected, site_id):
        require(isinstance(admission, Admission), "world_only")
        listing = self._sites.get(key(site_id))
        require(listing, "not_for_sale")

        def apply(u, h):
            titles = h.estates if listing.kind == "home" else h.vehicles
            require(site_id not in titles, "already_owned")
            h.pay(listing.cost)
            titles[site_id] = 1
            return {"owned": site_id, "paid": listing.cost}
        return self._store.change(admission, event, expected, "world.purchase",
                                  [site_id, listing.kind, listing.cost], apply)

    def can_enter(self, admission, owner, site_id):
        # Interiors are private owner instances, never global plot transfers.
        require(isinstance(admission, Admission) and type(owner) is UUID, "world_only")
        site = self._sites.get(key(site_id))
        if not site or owner != admission.player:
            return False
        return self._store.view(admission, lambda u, h:
                                site_id in (h.estates if site.kind == "home" else h.vehicles))

