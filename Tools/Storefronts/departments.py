"""Fitting additional shelves with space for a customer and approach checks."""
from displays import dimensions
from fit import Placement, along, box, envelopes, shop_tag, turn
from high_street import floor_space, free


def departments(room, nearby, stock, surfaces, previous, clear, mobile):
    # Only the original tagged Old Terrace shop has a known spare trading bay.
    # Real shelves, delivery trolleys, service points and existing display
    # fixtures take priority. Keep the original full centre route at all times.
    if (room.name != "OldTerrace" or not shop_tag(room.floor, "floor") or
            not shop_tag(room.entry, "lintel") or mobile):
        return [], [], []
    width, depth = room.floor.size(room.yaw)
    if width < 1280 or depth < 1150:
        return [], [], [(room.name, "Interior", "No spare retail bays")]
    origin = (*room.floor.center[:2], room.floor.top)
    occupied = [envelopes(p.preset, stock, p.pos, p.yaw) for p in previous]
    routes = [room.lane()]
    rows, probes, notes = [], [], []
    rear = depth/2
    # Position the cases on the back wall, keep heavy stock low in the
    # window sight lines, and turn the flowers towards the central aisle.
    options = [
        ("Drinks", "ColdDrinks", [(-152, rear-85, 0), (-534, rear-85, 0),
                                  (-width/2+83, -70, -90)]),
        ("Tea", "Pantry", [(-525, rear-65, 0), (-414, rear-65, 0),
                           (-width/2+62, -288, -90)]),
        ("Produce", "Harvest", [(508, -51, 90), (478, 94, 90),
                                (width/2-95, -188, 90)]),
        ("Flowers", "FreshFlowers", [(-224, -213, -90), (-204, -302, -90),
                                     (width/2-70, 134, 90)]),
    ]
    for slot, layout, positions in options:
        w, d, _ = dimensions(layout, stock)
        for x, y, heading in positions:
            yaw = turn(room.yaw+heading)
            pos = along(origin, room.yaw, x, y)
            area = envelopes(layout, stock, pos, yaw)
            if not floor_space(room.floor, area, nearby, surfaces, occupied, routes, 14.):
                continue
            # A standing customer must be able to get up to the stock. Keep a
            # clear apron and reserve both sides of it for the reload checks.
            at = along(pos, yaw, back=-(d/2+65.))
            front = box("Customer", (*at[:2], at[2]+105.), yaw, w+10., 120., 210.)
            ends = [along(at, yaw, right=side*max(12., w/2-36)) for side in (-1, 1)]
            if (not room.floor.contains_xy(front, 10.) or
                    not free(front, nearby, (room.floor.key,)) or
                    any(b.overlaps(front, 5.) for b in occupied) or
                    not surfaces.supports(room.floor, front) or not all(clear(pt) for pt in ends)):
                continue
            rows.append(Placement(room.name, slot, layout, room.floor.key, pos, yaw))
            occupied.append(area)
            routes.append(front)
            probes.extend(ends)
            break
        else:
            notes.append((room.name, slot, "No clear service space and approach"))
    return rows, probes, notes
