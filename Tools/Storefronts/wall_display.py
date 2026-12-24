"""Fit complete framed backs to existing interior walls and place ground accents."""
from fit import Placement, along, box, envelopes, project, simple, turn
from high_street import floor_space, free
from surfaces import Tri, covered


def supports_picture(surfaces, wall, origin, yaw, right, back, mid, size):
    """Rotate the wall into deck coordinates, then check the full 76 × 100 cm back."""
    width, depth, height = size
    if wall.cube:
        return True
    vertices = surfaces.load(wall)
    if not vertices:
        return False
    # In the shop basis (-right, height, -back) preserves handedness and
    # maps the customer-facing normal to +Z, even on a rotated street.
    front = []
    for t in vertices:
        pts = []
        for p in t.pts:
            r, b = project(p, origin, yaw)
            pts.append((-r, p[2]-origin[2], -b))
        front.append(Tri.make(tuple(pts)))
    test = box("Frame", (-right, mid, -back+depth/2), 0, width, height, depth)
    return covered(front, test)


def wall_print(room, origin, nearby, occupied, stock, surfaces):
    key = {"Riverside": "RiverPrint", "Larch": "AlpinePrint",
           "OldTerrace": "TerracePrint"}.get(room.name)
    if not key:
        return None
    w, d, h = stock[key].size
    yaw = room.yaw
    options = []
    for wall in nearby:
        label = simple(" ".join((wall.label, *wall.tags)))
        if (wall.kind != "solid" or not wall.axial or not wall.mesh or
                not any(k in label for k in ("wall", "rear", "backpanel")) or
                any(k in label for k in ("window", "door", "glass", "display", "shutter", "screen"))):
            continue
        span, depth = wall.size(yaw)
        x, y = project(wall.center, origin, yaw)
        face = y-depth/2
        if not (1 < depth < 110 and span >= w+12 and 48. < face < 1700.
                and wall.top-wall.bottom > h+10):
            continue
        if room.name != "OldTerrace" and face > 420.:
            continue
        # Leave a clear approach sight line around the drinks case and pantry.
        preferred = (-366., 342., -640.) if room.name == "OldTerrace" else (168., -170., 0.)
        for rank, desired in enumerate(preferred):
            r = min(x+(span-w)/2-6, max(x-(span-w)/2+6, desired))
            for z in (202., 222., 174.):
                if not (wall.bottom+5 < origin[2]+z-h*.5 and wall.top-5 > origin[2]+z+h*.5):
                    continue
                point = along(origin, yaw, r, face-d*.5, z-h*.5)
                area = envelopes(key, stock, point, yaw)
                if not (room.floor.contains_xy(area, 1.) and free(area, nearby, [wall.key])):
                    continue
                if any(p.overlaps(area, 5.) for p in occupied):
                    continue
                if not supports_picture(surfaces, wall, origin, yaw, r, face, z, (w, d, h)):
                    continue
                score = (rank, abs(r-desired), abs(z-202), face, wall.key)
                options.append((score, Placement(room.name, "Print", key, wall.key, point, yaw)))
    return min(options, key=lambda x: x[0])[1] if options else None


def accents(room, nearby, stock, surfaces, existing, mobile):
    """Graded extras never displace the main cabinets or the traversal route."""
    if room.name not in ("Larch", "Riverside", "OldTerrace"):
        return [], []
    if room.name == "OldTerrace":
        origin, guards = (*room.floor.center[:2], room.floor.top), (room.lane(),)
        # Low angled stand faces the reader entering on the left. The navigation
        # body is separate from the narrow shelf lips and printed papers.
        extra = "MorningStand"
        w, d = room.floor.size(room.yaw)
        options = [(-w/2+70, -d*.16, -90), (w/2-70, -d*.17, 90),
                   (-w*.29, d/2-75, 0), (w*.26, d/2-75, 0)]
    else:
        origin = (*next(iter(room.fixtures.values())).center[:2], room.floor.top)
        guards = room.guards
        if room.name == "Riverside":
            extra = "CafeFicus"
            options = [(149, 95, 0), (143, 0, 0), (-255, 110, 90)]
        else:
            extra = "WindowFern"
            options = [(163, 84, 0), (-230, 87, 90), (126, 0, 0)]
    occupied = [envelopes(p.preset, stock, p.pos, p.yaw) for p in existing]
    rows, notes = [], []
    art = wall_print(room, origin, nearby, [*occupied, *guards], stock, surfaces)
    if art:
        occupied.append(envelopes(art.preset, stock, art.pos, art.yaw))
        rows.append(art)
    else:
        notes.append((room.name, "Print", "No unbroken and visible wall surface"))
    if mobile:
        return rows, notes
    for x, y, delta in options:
        yaw = turn(room.yaw+delta)
        point = along(origin, room.yaw, x, y)
        area = envelopes(extra, stock, point, yaw)
        if floor_space(room.floor, area, nearby, surfaces, occupied, guards):
            rows.append(Placement(room.name, "Accent", extra, room.floor.key, point, yaw))
            break
    else:
        notes.append((room.name, extra, "No clear secondary footprint"))
    return rows, notes
