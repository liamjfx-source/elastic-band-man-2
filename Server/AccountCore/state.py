"""One independent online character per approved pseudonymous account."""
from dataclasses import dataclass, field
from uuid import UUID
import re

MAX_COUNT = 2_147_483_647
MAX_XP = 3_600_000
SKILLS = ("Elasticity", "Capacity", "Gathering", "Salvaging", "Crafting", "Construction")
ANCHORS = ((1, 0), (10, 1200), (25, 4500), (50, 12000), (100, 36000),
           (250, 180000), (500, 720000), (750, 1800000), (1000, MAX_XP))
# Fixed server catalogue. Keep keys identical to EBMInventory and EBMSaveRules.
STARTER = frozenset({"Logs", "Timber", "Stone", "Scrap metal", "Basic axe", "Healing bundle"})


class Refused(Exception):
    """Safe code only. Do not forward database or identity exceptions."""


def require(condition, reason="not_available"):
    if not condition:
        raise Refused(reason)


def count(n, lo=0, hi=MAX_COUNT):
    require(type(n) is int and lo <= n <= hi, "number_outside_range")
    return n


def key(value):
    require(type(value) is str and re.fullmatch(r"[a-z0-9][a-z0-9._-]{0,79}", value), "bad_key")
    return value


def threshold(level):
    count(level, 1, 1000)
    for (a, start), (b, stop) in zip(ANCHORS, ANCHORS[1:]):
        if level <= b:
            return start + (stop - start) * (level - a) // (b - a)
    raise Refused("bad_level")


def level(xp):
    count(xp, 0, MAX_XP)
    lo, hi = 1, 1000
    while lo < hi:
        mid = (lo + hi + 1) // 2
        if threshold(mid) <= xp:
            lo = mid
        else:
            hi = mid - 1
    return lo


@dataclass
class Hero:
    player: UUID
    label: str
    revision: int
    palette: int
    xp: list[int] = field(default_factory=lambda: [0] * 6)
    pounds: int = 0
    loose: int = 0
    bundles: int = 0
    health: int = 100
    energy_milli: int = 100_000
    bag: dict[str, int] = field(default_factory=dict)
    equipped: dict[str, str] = field(default_factory=dict)
    estates: dict[str, int] = field(default_factory=dict)
    vehicles: dict[str, int] = field(default_factory=dict)
    finds: dict[str, int] = field(default_factory=dict)
    at_risk: dict[str, int] = field(default_factory=dict)

    @property
    def capacity(self):
        return 100 + 10 * (level(self.xp[1]) - 1)

    def train(self, skill, amount):
        i = count(skill, 0, 5)
        old = self.capacity
        self.xp[i] = min(MAX_XP, self.xp[i] + count(amount, 1))
        if i == 1:
            self.health += self.capacity - old

    def give(self, item, quantity):
        self.bag[item] = count(self.bag.get(item, 0) + count(quantity, 1))

    def take(self, item, quantity):
        # Retain one copy per equipped slot, even during market settlement.
        left = self.bag.get(item, 0) - count(quantity, 1)
        require(left >= list(self.equipped.values()).count(item), "not_spare")
        if left:
            self.bag[item] = left
        else:
            self.bag.pop(item)

    def earn(self, pounds):
        self.pounds = count(self.pounds + count(pounds, 1))

    def pay(self, pounds):
        require(self.pounds >= count(pounds, 1), "insufficient_pounds")
        self.pounds -= pounds

    def body(self):
        data = {k: v for k, v in vars(self).items() if k not in {"player", "label", "revision"}}
        return {"format": 1, **data}

    def snapshot(self):
        return {"player": str(self.player), "alias": self.label, "revision": self.revision,
                "levels": [level(n) for n in self.xp], **self.body()}

    def validate(self, items, slots):
        count(self.palette, 0, 5)
        require(type(self.xp) is list and len(self.xp) == 6, "skill_layout")
        for amount in self.xp:
            count(amount, 0, MAX_XP)
        count(self.health, 1, self.capacity)
        count(self.energy_milli, 0, 100_000)
        for amount in (self.pounds, self.loose, self.bundles):
            count(amount)
        for group in (self.bag, self.estates, self.vehicles, self.finds, self.at_risk):
            require(type(group) is dict, "inventory_layout")
            for name, amount in group.items():
                if group is self.bag:
                    require(name in items, "unknown_item")
                else:
                    key(name)
                count(amount, 1)
        require(type(self.equipped) is dict, "bad_gear")
        for slot, name in self.equipped.items():
            require(type(name) is str and name in slots.get(slot, ()) and
                    self.bag.get(name, 0) >= list(self.equipped.values()).count(name), "bad_gear")

    @classmethod
    def restore(cls, record, items, slots):
        raw = record["body"]
        fields = set(cls.__dataclass_fields__) - {"player", "label", "revision"}
        require(type(raw) is dict and set(raw) == fields | {"format"} and
                type(raw["format"]) is int and raw["format"] == 1, "unsupported_profile")
        obj = cls(record["player"], record["label"], record["revision"], **{k: raw[k] for k in fields})
        obj.validate(items, slots)
        return obj

