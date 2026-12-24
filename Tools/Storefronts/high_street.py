"""Shop scenery additions for the existing Astra fixtures, with no UE dependencies.

Centimetres. Coordinates below are preservation checks from #35. New art is
placed relative to the live counter or verified deck, never those constants.
"""
from dataclasses import dataclass
import math

from displays import SEATS, dimensions, pieces
from fit import Body, Placement, along, box, envelopes, shop_tag, simple, turn
from geometry import require

NATIVE = {
    "Larch": ("Larch Bakery", "Larch Bakery timber floor", 90,
              (("BreadWindow", (837, 56676, 2265)), ("Bakery", (844, 56375, 2265)),
               ("BakeBoard", (1245, 56280, 2265)))),
    "Riverside": ("Riverside Coffee", "Riverside Coffee building footprint", 180,
                  (("CoffeeBar", (24470, 7740, 65.49)),)),
}

PROBES = {
    "Larch": [(1300, 56525, 2265), (1200, 56525, 2265), (1100, 56525, 2265),
              (1030, 56525, 2265), (1050, 56676, 2265), (1050, 56375, 2265)],
    "Riverside": [(24700, 8480, 65.49), (24700, 8260, 65.49), (24700, 8000, 65.49),
                  (24470, 7880, 65.49)],
}

TAG = "EBM_ASTRA_STOREFRONT"
COLLISION = TAG+"_COLLISION"
NEW = "EBM_SHOP_DRESSING"


@dataclass(frozen=True)
class Light:
    key: str
    position: tuple
    target: tuple
    kelvin: int
    lumens: int
    shadow: bool
    mounted: bool


@dataclass(frozen=True)
class Existing:
    name: str
    floor: Body
    yaw: int
    fixtures: dict
    previous: dict
    guards: tuple


def exactly_one(matches, message):
    require(len(matches) == 1, f"{message} (found {len(matches)})")
    return matches[0]


def guard_line(room, points):
    """Preserve the entire path between tested locations, not just the end points."""
    yield from (box(room+"Guard", (x, y, z+106.), 0, 108, 108, 212) for x, y, z in points)
    for (x, y, z), (a, b, h) in zip(points, points[1:]):
        if x == a or y == b:
            yield box(room+"Route", ((x+a)/2, (y+b)/2, max(z, h)+106.), 0,
                      abs(a-x)+108, abs(b-y)+108, 212)


def recognise(bodies, stock):
    """Only accept the complete native #35 layout, including its four collision shapes."""
    seen = {}
    for ob in bodies:
        require(NEW not in ob.tags, "Source already has the new dressing")
        seen.setdefault(ob.label, []).append(ob)
    rooms = []
    for name, (label, floor_label, yaw, fixtures) in NATIVE.items():
        floor = exactly_one(seen.get(floor_label, []), floor_label)
        require(floor.axial and floor.kind == "solid", "Review changed trading floor "+name)
        bases, previous = {}, {}
        for layout, expected in fixtures:
            for i, child in enumerate(pieces(layout)):
                title = f"{label} | Astra {layout} {i} {child.asset}"
                actor = exactly_one(seen.get(title, []), title)
                require(TAG in actor.tags and actor.upright, "Changed Astra actor "+title)
                require(actor.mesh.startswith("/Game/Generated/AstraStorefrontsB/") and
                        actor.mesh.split(".")[-1] == child.asset, "Changed mesh "+title)
                target = along(expected, yaw, child.right, child.back, child.up)
                require(math.dist((*actor.center[:2], actor.bottom), target) < 5.
                        and abs(turn(actor.yaw-yaw-child.angle)) < .1, "Moved original "+title)
                previous[actor.key] = child.asset
                if i:
                    continue
                collider = exactly_one(seen.get(title+" collision", []), title+" collision")
                require(actor.axial and COLLISION in collider.tags and collider.cube
                        and math.dist(collider.center, actor.center) < 1.75
                        and math.dist(collider.extent, actor.extent) < 1.75,
                        "Review fixture collision "+title)
                require(abs(actor.bottom-floor.top) < 2. and floor.contains_xy(actor, 0),
                        "Check floor support "+title)
                require(math.dist((*actor.size(yaw), actor.top-actor.bottom),
                                  stock[child.asset].size) < 2., "Review fixture dimensions "+title)
                bases[layout] = actor
        rooms.append(Existing(name, floor, yaw, bases, previous, tuple(guard_line(name, PROBES[name]))))
    require(len(set().union(*(set(r.previous) for r in rooms))) == 25, "Missing native stock")
    return rooms


def foot(fixture):
    return (*fixture.center[:2], fixture.bottom)


def free(area, near, ignore=()):
    for ob in near:
        if ob.key in ignore or ob.kind in {"light", "ignore"}:
            continue
        if ob.kind == "protected" and ob.overlaps(area, 108., vertical=-75.):
            return False
        if ob.overlaps(area, 3., vertical=.04):
            return False
    return True


def floor_space(ob, area, nearby, surfaces, occupied, guards, spacing=5.):
    return (ob.contains_xy(area, 10.) and all(not g.overlaps(area, 4.) for g in guards)
            and all(not item.overlaps(area, spacing) for item in occupied)
            and free(area, nearby, (ob.key,)) and surfaces.supports(ob, area))


def furniture(room, nearby, stock, surfaces, mobile):
    """Fit matching menu backboards, the takeaway sign, a window table and flowers."""
    results, occupied, notes = [], [], []
    cafe = room.name == "Riverside"
    yaw = room.yaw
    base = room.fixtures["CoffeeBar" if cafe else "BreadWindow"]
    origin = (*base.center[:2], room.floor.top)

    def add_floor(slot, asset, x, y, angle=0):
        pos = along(origin, yaw, x, y)
        angle = turn(angle+yaw)
        area = envelopes(asset, stock, pos, angle)
        if floor_space(room.floor, area, nearby, surfaces, occupied, room.guards,
                       1. if asset == "BistroChair" else 5.):
            results.append(Placement(room.name, slot, asset, room.floor.key, pos, angle))
            occupied.append(area)
            return True
        return False

    # Fit a freestanding menu cabinet behind the existing counter. Leave room
    # for staff where possible, otherwise use the close-coupled joinery.
    for d in (160., 125., 86., 70.):
        if add_floor("Back", "RiverBack" if cafe else "LarchBack", 0., d):
            break
    else:
        notes.append((room.name, "Back", "Retain existing counter, no clear cabinet footprint"))

    if cafe:
        item = pieces("Takeaway")[-1]
        pos = along((*base.center[:2], base.top), yaw, item.right, item.back)
        w, d, h = dimensions(item.asset, stock)
        c, s = abs(math.cos(math.radians(item.angle))), abs(math.sin(math.radians(item.angle)))
        area = box("Tent", (*pos[:2], pos[2]+h/2), yaw, c*w+s*d, s*w+c*d, h)
        if (base.contains_xy(area, 1.) and free(area, nearby, (base.key,))
                and surfaces.supports(base, area)):
            results.append(Placement(room.name, "Card", item.asset, base.key, pos, turn(yaw-item.angle)))
            occupied.append(area)
        else:
            notes.append((room.name, "Card", "No clear supported counter space"))
        if not mobile:
            for x, y in [(-185, -240), (-125, -425), (-170, -100), (60, -303), (75, -485)]:
                # Treat the chairs and table as one group for walking space. A
                # failed chair must not leave behind an incomplete arrangement.
                centre = along(origin, yaw, x, y, 55)
                bay = box("TableBay", centre, yaw, 204., 114., 110.)
                if (not room.floor.contains_xy(bay, 8.) or not free(bay, nearby, (room.floor.key,))
                        or any(b.overlaps(bay, 5.) for b in (*room.guards, *occupied))):
                    continue
                n = len(results)
                if (add_floor("Table", "TeaForTwo", x, y) and
                        all(add_floor("Seat"+str(i), seat.asset, x+seat.right, y, -seat.angle)
                            for i, seat in enumerate(SEATS))):
                    break
                del results[n:]
                del occupied[n:]
            else:
                notes.append((room.name, "Table", "No clear accessible café bay"))
            for x in (-171., 171.):
                if add_floor("CoffeeShelf", "CoffeeShelf", x, 155.):
                    break
            else:
                notes.append((room.name, "CoffeeShelf", "No room for the retail shelf"))
    else:
        # Side-on at the end of the bread counter. Avoid the chalkboard and
        # keep the sight line to the doorway clear.
        for x, y, a in ((-164, 0, 0), (-137, -105, 90), (-165, -210, 90), (147, 0, 0)):
            if add_floor("Flowers", "FreshFlowers", x, y, a):
                break
        else:
            notes.append((room.name, "Flowers", "No clear flower stall footprint"))
    return results, notes


def dress_terrace(room, nearby, stock, surfaces):
    """Trim only the three proven, matching deck boxes and the known long till."""
    results = []
    floor = room.floor
    decks = []
    for i in range(3):
        found = [b for b in room.fixtures if shop_tag(b, f"shelf.{i}") and b.cube]
        if len(found) != 1:
            break
        decks.append(found[0])
    if len(decks) == 3:
        origin = (*decks[0].center[:2], floor.top)
        good = all(math.dist((*d.size(room.yaw), d.extent[2]*2), (240., 78., 23.)) < .02
                   and math.dist(d.center, along(origin, room.yaw, up=45+55*i)) < .02
                   for i, d in enumerate(decks))
        area = envelopes("TerraceRackFrame", stock, origin, room.yaw)
        if (good and floor.contains_xy(area, 4.) and not area.overlaps(room.lane())
                and free(area, nearby, [floor.key]+[d.key for d in decks])
                and surfaces.supports(floor, area)):
            results.append(Placement(room.name, "Rack", area.key, floor.key, origin, room.yaw))
    till = [b for b in room.fixtures if shop_tag(b, "counter") and b.cube]
    if len(till) == 1:
        counter = till[0]
        yaw = turn(room.yaw-90)
        w, d, h = dimensions("TerraceCounterFront", stock)
        face = along((*counter.center[:2], floor.top), yaw, back=-(counter.size(yaw)[1]+d)/2)
        area = envelopes("TerraceCounterFront", stock, face, yaw)
        if (counter.size(yaw)[0] >= w+2 and counter.top-floor.top >= h
                and floor.contains_xy(area, 4.) and not area.overlaps(room.lane())
                and free(area, nearby, (counter.key, floor.key))
                and surfaces.supports(floor, area)):
            results.append(Placement(room.name, "Apron", area.key, floor.key, face, yaw))
    return results


def focus(room, base, floor, yaw, obstacles, stock, mount, mobile=False):
    """Return a scoped pool of light. A visible pendant requires proven headroom."""
    key = room+"Focus"+base.key
    target = along((*base.center[:2], floor.top), yaw, back=-5., up=111.)
    lamp_height = stock["ShopPendant"].size[2]
    top = along((*base.center[:2], floor.top), yaw, back=-18.)
    # Adapter provides a proven flat ceiling contact and the component key.
    support = mount(top)
    pendant = None
    if support and 228. <= support[0]-floor.top-lamp_height <= 365.:
        position = (*top[:2], support[0]-lamp_height)
        area = envelopes("ShopPendant", stock, position, yaw)
        if free(area, obstacles, (support[1],)):
            pendant = Placement(room, "Pendant"+simple(base.label), "ShopPendant",
                                support[1], position, yaw)
    if mobile:
        return pendant, None
    # No unsupported visible geometry. In a pitched room, use a hidden local
    # fill if an unobstructed volume exists above the counter.
    z = pendant.pos[2]-4. if pendant else floor.top+251.
    light_pos = (*top[:2], z)
    if not free(box("Focus", light_pos, yaw, 10., 10., 5.), obstacles):
        return pendant, None
    colour = {"Larch": 3100, "Riverside": 3450}.get(room, 3750)
    return pendant, Light(key, light_pos, target, colour, 32000 if pendant else 40000,
                          True, bool(pendant))
