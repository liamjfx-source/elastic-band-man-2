"""Pure placement rules. No world coordinates, random scatter or level edits."""
from dataclasses import dataclass
import math
import re

from displays import BAY_PRESETS, dimensions, pieces
from geometry import require

CUBE = "/Engine/BasicShapes/Cube"
INSTALLED = "/Game/NeighborhoodMarketRealistic/Meshes/"
PROFILES = {
    "OldTerrace": ("oldterracestores", "oldterraceshop"),
    "CornerMarket": ("cornermarket",),
    "SouthLink": ("southlinkservices", "forecourtshop", "southlinkshop", "servicesshop"),
    "LarchBakery": ("larchbakery",),
}


def cardinal(angle):
    r = math.radians(angle)
    return round(math.cos(r)), round(math.sin(r))


def right_back(yaw):
    c, s = cardinal(yaw)
    return (-c, -s), (-s, c)


def turn(yaw):
    return (yaw+180) % 360 - 180


def along(center, yaw, right=0, back=0, up=0):
    u, v = right_back(yaw)
    return (center[0]+right*u[0]+back*v[0], center[1]+right*u[1]+back*v[1], center[2]+up)


def project(pos, center, yaw):
    dx, dy = pos[0]-center[0], pos[1]-center[1]
    return tuple(dx*x+dy*y for x, y in right_back(yaw))


def simple(text):
    return re.sub("[^a-z0-9]", "", text.lower())


@dataclass(frozen=True)
class Body:
    key: str
    label: str
    center: tuple
    extent: tuple
    tags: tuple = ()
    mesh: str = ""
    yaw: float = 0.
    upright: bool = True
    kind: str = "solid"

    def __post_init__(self):
        require(len(self.center) == len(self.extent) == 3 and min(self.extent) >= 0
                and all(math.isfinite(x) for x in (*self.center, *self.extent, self.yaw)),
                "Invalid bounds " + self.key)

    @property
    def top(self):
        return self.center[2]+self.extent[2]

    @property
    def bottom(self):
        return self.center[2]-self.extent[2]

    @property
    def axial(self):
        return self.upright and abs(self.yaw-round(self.yaw/90)*90) < .001

    @property
    def cube(self):
        return self.mesh.split(".")[0] == CUBE and self.axial

    def size(self, yaw):
        a, b, _ = self.extent
        return (2*a, 2*b) if cardinal(yaw)[0] else (2*b, 2*a)

    def overlaps(self, other, pad=0., vertical=.05):
        dx, dy, dz = [a+b-abs(u-v) for a, b, u, v in
                      zip(self.extent, other.extent, self.center, other.center)]
        return dx > -pad and dy > -pad and dz > vertical

    def contains_xy(self, other, border):
        return all(abs(self.center[k]-other.center[k])+other.extent[k]+border <= self.extent[k]
                   for k in [0, 1])


@dataclass(frozen=True)
class Room:
    name: str
    floor: Body
    entry: Body
    yaw: int
    fixtures: tuple

    @property
    def doorway(self):
        return (*self.entry.center[:2], self.floor.top)

    def lane(self):
        # Reserve the opening and a 2.8 m corridor through the trading floor.
        depth = self.floor.size(self.yaw)[1]
        c = along(self.doorway, self.yaw, 0, depth*.5, 125.)
        return box("entry", c, self.yaw, max(280., self.entry.size(self.yaw)[0]+60), depth+260, 250)


@dataclass(frozen=True)
class Placement:
    room: str
    slot: str
    preset: str
    support: str
    pos: tuple
    yaw: int

    def actors(self):
        for i, p in enumerate(pieces(self.preset)):
            yield (f"EBM_Shop_{self.room}_{self.slot}_{i:02d}_{p.asset}", p.asset,
                   along(self.pos, self.yaw, p.right, p.back, p.up), turn(self.yaw-p.angle))


def box(key, center, yaw, w, d, h):
    extent = (w*.5, d*.5, h*.5) if cardinal(yaw)[0] else (d*.5, w*.5, h*.5)
    return Body(key, key, tuple(center), extent, yaw=yaw)


def shop_tag(body, name):
    return ("ebm_visual=shop." + name) in {s.lower() for s in body.tags}


def is_fitting(body):
    key = simple(" ".join((body.label, body.mesh.split("/")[-1], *body.tags)))
    return (body.kind == "solid" and body.axial and
            any(k in key for k in ("shelf", "shelves", "shelving", "counter", "worktop", "cubby"))
            and not any(k in key for k in ("till", "cashier", "register", "displaycase",
                                          "terminal", "stocked", "filled", "vending", "sign")))


def make_room(name, floor, entry, fixtures):
    require(name in PROFILES, "Unknown shop profile")
    require(floor.key != entry.key and floor.axial and entry.axial, "Angled or ambiguous room")
    require(0 < floor.extent[2] < 80 and 1 < min(floor.extent[:2]), "Check floor thickness")
    dx = (entry.center[0]-floor.center[0])/floor.extent[0]
    dy = (entry.center[1]-floor.center[1])/floor.extent[1]
    require(.80 <= max(abs(dx), abs(dy)) <= 1.12 and min(abs(dx), abs(dy)) < .8,
            "Entry must identify one face of this floor")
    yaw = (90 if dx > 0 else -90) if abs(dx) > abs(dy) else (180 if dy > 0 else 0)
    w, d = floor.size(yaw)
    require(420 <= w <= 4000 and 390 <= d <= 4000, "Unexpected room extent")
    require(80 <= entry.size(yaw)[0] <= min(w*.6, 650)
            and entry.top > floor.top + 130 and entry.bottom <= floor.top+450,
            "Door or lintel does not belong to the trading floor")
    require(len({p.key for p in fixtures}) == len(fixtures), "Duplicate fixture")
    for obj in fixtures:
        require(is_fitting(obj) and floor.contains_xy(obj, 0) and 24 < obj.top-floor.top < 320,
                "Unexpected shop support " + obj.label)
    return Room(name, floor, entry, yaw, tuple(sorted(fixtures, key=lambda b: b.key)))


def discover(bodies, requested=None):
    """Identify paired floor and doorway actors. Never infer premises from a street sign alone."""
    lookup = {b.key: b for b in bodies}
    require(len(lookup) == len(bodies), "Duplicate actor identity")
    rooms, issues = [], {}
    if requested is not None:
        require(isinstance(requested, dict) and requested, "Expected a measured, nonempty shop selection")
        for name, item in requested.items():
            rooms.append(make_room(name, lookup[item["floor"]], lookup[item["entry"]],
                                   [lookup[k] for k in item.get("fixtures", [])]))
    else:
        for name, aliases in PROFILES.items():
            pool = [b for b in bodies if any(tag in simple(b.label) for tag in aliases)]
            floors = [b for b in pool if simple(b.label).endswith(("floor", "shopfloor", "floor01"))]
            entries = [b for b in pool if simple(b.label).endswith(("lintel", "doorheader", "maindoor"))]
            if name == "OldTerrace":
                floors = [b for b in bodies if shop_tag(b, "floor")] or floors
                entries = [b for b in bodies if shop_tag(b, "lintel")] or entries
            if len(floors) != 1 or len(entries) != 1:
                issues[name] = f"Need one floor and one entrance, found {len(floors)} and {len(entries)}"
                continue
            floor = floors[0]
            fixtures = [b for b in bodies if is_fitting(b) and floor.contains_xy(b, 0)
                        and 24 < b.top-floor.top < 320 and
                        (b in pool or b.mesh.startswith(INSTALLED)
                         or (name == "OldTerrace" and (shop_tag(b, "counter")
                             or any(shop_tag(b, "shelf."+str(i)) for i in range(3)))))]
            try:
                rooms.append(make_room(name, floor, entries[0], fixtures))
            except ValueError as error:
                issues[name] = str(error)
    # A fitted native descendant owns its own fixtures and stock. Never run
    # a second generic layout just because a floor is still discoverable.
    fresh = []
    for room in rooms:
        if any(any(str(tag).upper().startswith(("EBM_ASTRA_STOREFRONT", "EBM_SHOP_DRESSING"))
                   for tag in b.tags) and b.overlaps(room.floor, vertical=-320.)
               for b in bodies):
            issues[room.name] = "Already dressed, preserve existing displays"
        else:
            fresh.append(room)
    rooms = fresh
    for i, room in enumerate(rooms):
        require(not any(room.floor.key == prev.floor.key or room.floor.overlaps(prev.floor)
                        for prev in rooms[:i]), "Two store assignments overlap")
    return rooms, issues


def fits(bounds, surface, room, obstacles, earlier):
    if not surface.contains_xy(bounds, 1.3):
        return False
    if not room.floor.contains_xy(bounds, 12.) or bounds.overlaps(room.lane(), 10.):
        return False
    if bounds.top > room.floor.top+295.:
        return False
    if any(b.overlaps(bounds, 2.) for b in earlier):
        return False
    for b in obstacles:
        if b.kind in {"light", "ignore"} or b.key in (surface.key, room.floor.key):
            continue
        if b.overlaps(bounds, 4.) and b.top > bounds.bottom+.1:
            return False
        if b.kind == "protected" and b.overlaps(bounds, 105., vertical=-100.):
            return False
    return True


def envelopes(name, stock, pos, yaw):
    w, d, h = dimensions(name, stock)
    return box(name, (*pos[:2], pos[2]+h*.5), yaw, w, d, h)


def choose_display(room):
    if room.name == "LarchBakery":
        return ("BreadWindow", "CoffeeBar", "Bakery", "BakeBoard")
    if room.name == "SouthLink":
        return ("Pantry", "CoffeeBar", "PayDesk", "MarketBoard")
    if room.name == "CornerMarket":
        return ("Harvest", "Pantry", "Grocer", "MarketBoard")
    return ("BreadWindow", "Harvest", "Pantry", "BakeBoard")


def is_counter(fixture):
    return shop_tag(fixture, "counter") or "counter" in simple(fixture.label + fixture.mesh)


def stock_for(room, fixture):
    if is_counter(fixture):
        if room.name == "LarchBakery":
            return ("ButterCroissants", "CarrotCake", "CherryBakewells", "FlatWhites")
        if room.name == "SouthLink":
            return ("CoffeeCaddy", "EspressoMachine", "CoffeeGrinder", "CoffeeBags")
        return ("CounterTill", "CardReader", "MarketScale", "BasketStack", "OrchardHerbs")
    if room.name == "LarchBakery":
        return ("SourdoughBoard", "BaguetteBasket", "TeaCaddies", "Preserves", "CoffeeBags")
    return ("OatBoxes", "JuiceCartons", "TeaCaddies", "Preserves", "CoffeeBags", "OrchardHerbs",
            "OrchardApples", "OrchardOranges", "OrchardPears", "OrchardCarrots",
            "SourdoughBoard", "ButterCroissants")


def stock_slots(room, obj, stock, surfaces, slot):
    dx, dy = [room.floor.center[i] - obj.center[i] for i in (0, 1)]
    yaw = (0 if dy <= 0 else 180) if obj.extent[0] >= obj.extent[1] else (-90 if dx <= 0 else 90)
    w, d = obj.size(yaw)
    # Move from one end of the physical fixture to the other. Try the
    # customer edge first for a deep counter, then try a central row.
    levels = [z for z in surfaces.heights(obj) if 33 <= z-room.floor.top <= 170]
    if not levels:
        return
    offset = slot % len(levels)
    # Distribute products over the available physical decks. Leave till and
    # terminal together, with the scales and baskets on opposite sides.
    for z in levels[offset:] + levels[:offset]:
        for name in stock_for(room, obj):
            wi, di, _ = dimensions(name, stock)
            if w < wi+3 or d < di+3:
                continue
            positions = max(1, int((w-1)/(wi+4)))
            if is_counter(obj):
                target = {"CardReader": 31., "MarketScale": -min(80., w*.32),
                          "BasketStack": min(87., w*.34)}.get(name, 0.)
            else:
                target = (-.12, .12, -.36, .36)[slot//len(levels) % 4] * w
            opts = [((i+.5)/positions - .5)*w for i in range(positions)]
            if 2*abs(target) + wi + 3 <= w:
                opts.append(target)
            for row in sorted({-d*.5+di*.5+2, 0.}):
                for r in sorted(set(opts), key=lambda x: (abs(x-target), x)):
                    yield name, along((*obj.center[:2], z), yaw, r, row), yaw


def positions(room, name, stock, lane, near, windows):
    """Face only a proven opening. Opaque fronts get an inward-facing display."""
    w, d = room.floor.size(room.yaw)
    wi, di, _ = dimensions(name, stock)
    pivot = (*room.floor.center[:2], room.floor.top)
    panes = []
    for obj in near:
        if obj.key not in windows or obj.size(room.yaw)[0] < wi+20:
            continue
        r, b = project(obj.center, pivot, room.yaw)
        if abs(b+d*.5) < 60 and obj.top-room.floor.top > 145:
            panes.append(r)
    if panes:
        facade = BAY_PRESETS.get(name, name) if room.name == "OldTerrace" else name
        fw, fd, _ = dimensions(facade, stock)
        for r in sorted(panes, reverse=bool(lane % 2)):
            # Put the mullion between the two fruit crates, or between
            # the bread and pastry trays. Allow either end of the bay.
            offsets = {"RaisedBread": (27., -18.), "RaisedHarvest": (0.,)}
            for dx in offsets.get(facade, (-fw*.045, fw*.045)):
                yield facade, along(pivot, room.yaw, r+dx, -d*.5+fd*.5+55.), room.yaw
    for side in ((-1, 1) if lane % 2 == 0 else (1, -1)):
        for delta in (0., 44., 95., 160.):
            x = side*(w*.5 - wi*.5 - 54. - delta)
            y = -d*.5 + di*.5 + 55.
            yield name, along(pivot, room.yaw, x, y), turn(room.yaw+180)
        # Against the perimeter, facing into the shop.
        yaw = turn(room.yaw + side*90)
        for t in (.32, .48, .66, .82):
            yield name, along(pivot, room.yaw, side*(w*.5-di*.5-42.), d*(t-.5)), yaw


def plan(rooms, obstacles, stock, surfaces, mobile=False, windows=()):
    """Require actual support proof for every accepted bounding rectangle."""
    results, occupied, notes = [], [], []
    for room in rooms:
        used, slots = set(), 0
        near = [b for b in obstacles if b.overlaps(room.floor, 120., vertical=-350.)]
        # Existing market furniture takes priority over new store equipment.
        fixtures = sorted(room.fixtures, key=lambda o: (not o.mesh.startswith(INSTALLED), o.key))
        empty = set()
        for slot in range(2 if mobile else 4):
            for obj in fixtures:
                if obj.key in empty:
                    continue
                for name, center, yaw in stock_slots(room, obj, stock, surfaces, slot):
                    if name in used:
                        continue
                    area = envelopes(name, stock, center, yaw)
                    if not fits(area, obj, room, near, occupied) or not surfaces.supports(obj, area):
                        continue
                    results.append(Placement(room.name, "Stock%02d" % slots, name, obj.key, center, yaw))
                    occupied.append(area)
                    slots += 1
                    used.add(name)
                    break
                else:
                    empty.add(obj.key)
        for obj in fixtures:
            if not any(r.support == obj.key for r in results):
                notes.append((room.name, obj.key, "No new clear, supported stock position"))
        # No more than two large window islands per shop in the initial pass.
        max_floor = 1 if mobile else 2
        installed = 0
        for i, name in enumerate(choose_display(room)):
            if installed >= max_floor:
                break
            for actual, center, yaw in positions(room, name, stock, i, near, windows):
                area = envelopes(actual, stock, center, yaw)
                if not fits(area, room.floor, room, near, occupied):
                    continue
                if not surfaces.supports(room.floor, area):
                    continue
                results.append(Placement(room.name, "Display%02d" % i, actual, room.floor.key, center, yaw))
                installed += 1
                occupied.append(area)
                break
            else:
                notes.append((room.name, name, "No proven space off the entrance route"))
    return results, notes
