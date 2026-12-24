"""Shallow, reversible joinery on measured wall, till and sill faces."""
import math

from fit import Placement, along, envelopes, project, shop_tag, simple, turn
from high_street import free, foot
from wall_display import supports_picture


def line_walls(room, nearby, stock, surfaces, previous, mobile=False):
    """Only solid verified room boundaries can carry a run of skirting."""
    name = {"Riverside": "RiverLining", "Larch": "LarchLining",
            "OldTerrace": "TerraceLining"}.get(room.name)
    if not name or mobile:
        return []
    width, depth, height = stock[name].size
    floor = room.floor
    additions = []
    occupied = [envelopes(p.preset, stock, p.pos, p.yaw) for p in previous]
    for wall in sorted(nearby, key=lambda b: b.key):
        if not (wall.mesh and wall.axial and wall.kind == "solid"
                and wall.top >= floor.top+height+.5 and wall.bottom <= floor.top+.55):
            continue
        if room.name == "OldTerrace":
            # The tag's left/right follows world X. The customer's right is -X.
            angles = [angle for tag, angle in (("rear", 0), ("left", 90), ("right", -90))
                      if shop_tag(wall, tag)]
            if len(angles) != 1 or not wall.cube:
                continue
            yaw = turn(room.yaw+angles[0])
        else:
            label = simple(" ".join((wall.label, *wall.tags)))
            if (not any(s in label for s in ("wall", "rear", "backpanel")) or
                    any(s in label for s in ("glass", "window", "door", "display", "shutter", "screen"))):
                continue
            yaw = room.yaw
            _, b = project(wall.center, foot(next(iter(room.fixtures.values()))), yaw)
            if not 50 < b < 420:
                continue
        span, thick = wall.size(yaw)
        if not 1 < thick < 65:
            continue
        # The rear of the timber meets the actual inner wall face. Never put
        # a strip on a cabinet, step, partition or the opposite side of a wall.
        long, deep = floor.size(yaw)
        along_floor, back = project(wall.center, floor.center, yaw)
        if abs(back-deep/2) > thick/2+12. or abs(along_floor) > 80 or span < long*.3:
            continue
        count = min(7, int((span-4)/width))
        origin = (*wall.center[:2], floor.top)
        for i in range(count):
            x = (i-(count-1)*.5)*width
            pos = along(origin, yaw, x, -(thick+depth)/2)
            area = envelopes(name, stock, pos, yaw)
            if not floor.contains_xy(area, .5) or any(area.overlaps(b, .25) for b in occupied):
                continue
            if any(ob.key not in (wall.key, floor.key) and ob.kind not in ("light", "ignore")
                   and area.overlaps(ob, 108. if ob.kind == "protected" else .25,
                                     -75. if ob.kind == "protected" else .05) for ob in nearby):
                continue
            if (not surfaces.supports(floor, area) or not supports_picture(
                    surfaces, wall, origin, yaw, x, -thick/2, height/2, stock[name].size)):
                continue
            if any(area.overlaps(envelopes(p.preset, stock, p.pos, p.yaw), -.02) for p in additions):
                continue
            additions.append(Placement(room.name, "Lining%02d" % len(additions), name,
                                       wall.key, pos, yaw))
    return additions


def ends(room, nearby, stock, surfaces, previous):
    """End cladding only on the 013D till, flush with both short faces."""
    tills = [t for t in room.fixtures if shop_tag(t, "counter") and t.cube]
    if len(tills) != 1:
        return []
    till = tills[0]
    if (math.dist((*till.size(room.yaw), 2*till.extent[2]), (206., 405., 98.)) > .02
            or abs(till.bottom-room.floor.top) > .02):
        return []
    result = []
    for delta, name in ((0, "TerraceDeliveryEnd"), (180, "TerraceDrawerEnd")):
        yaw = turn(room.yaw+delta)
        w, d, h = stock[name].size
        if w > 204. or h > 96.:
            continue
        pt = along(foot(till), yaw, back=-(till.size(yaw)[1]+d)/2)
        area = envelopes(name, stock, pt, yaw)
        if (not room.floor.contains_xy(area, 4.) or area.overlaps(room.lane()) or
                not free(area, nearby, (room.floor.key, till.key)) or
                any(area.overlaps(envelopes(r.preset, stock, r.pos, r.yaw), .1) for r in previous)
                or not surfaces.supports(room.floor, area)):
            continue
        result.append(Placement(room.name, "End"+str(delta), name, till.key, pt, yaw))
    return result


def surrounds(room, nearby, stock, surfaces, planned, windows):
    """Each open-bottom frame sits on a measured sill clear of the old mullion."""
    if room.name != "OldTerrace" or len(windows) != 2:
        return []
    by_key = {b.key: b for b in nearby}
    results = []
    for window in windows:
        pane, wall = by_key[window.pane], by_key[window.wall]
        side = "left" if shop_tag(pane, "pane_left") else "right"
        sill, = [b for b in nearby if shop_tag(b, "sill_"+side)]
        bar, = [b for b in nearby if shop_tag(b, "mullion_"+side)]
        facing = []
        for r in planned:
            if r.preset not in ("RaisedBread", "RaisedHarvest"):
                continue
            x, y = project(r.pos, pane.center, room.yaw)
            if abs(x) < 40. and 50. < y < 160.:
                facing.append(r.preset)
        if len(facing) != 1:
            continue
        name = "BreadSash" if facing[0] == "RaisedBread" else "HarvestSash"
        # In 013D the exterior of the glass is 16.5 cm from the slab centre.
        # The frame spans 17.5–28.5 cm and has an open centre to 135.5 cm.
        pt = along((*wall.center[:2], sill.top), room.yaw, back=-23.)
        area = envelopes(name, stock, pt, room.yaw)
        if (not sill.contains_xy(area, 1.) or area.overlaps(pane) or
                bar.top-sill.top >= 135.5 or
                not free(area, nearby, (wall.key, pane.key, sill.key, bar.key))
                or not surfaces.supports(sill, area)):
            continue
        results.append(Placement(room.name, "Bay"+side.title(), name, sill.key, pt, room.yaw))
    return results
