"""Author an original eight-place Riffelberg gondola study with independent doors.

The OSM data describes a lift, not vehicle construction drawings. All cabin
dimensions, liveries and animation curves here are proposed game geometry.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path

from geometry import Scene

HALF_DOOR = .56
TRAVEL = .588
OUT = .102
OPEN_SECONDS = 1.60
SEAT_Y = (-.735, -.245, .245, .735)


def perimeter(x, y, r):
    # Rounded cabin section. The first point is the right edge of the
    # doorway. Travel around the outside CCW, ending at the left edge.
    pts = [(HALF_DOOR, -y)]
    for cx, cy, quarter in [(x-r, -y+r, -1), (x-r, y-r, 0), (-x+r, y-r, 1), (-x+r, -y+r, 2)]:
        for i in range(7):
            angle = math.pi/2*(quarter + i/6)
            pts.append((cx + r*math.cos(angle), cy + r*math.sin(angle)))
    pts.append((-HALF_DOOR, -y))
    return pts


def band(part, mat, levels, *, complete=False, caps=False):
    rings = [[(i, j, z) for i, j in perimeter(x, y, r)] for z, x, y, r in levels]
    for a, b in zip(rings, rings[1:]):
        for i in range(0 if complete else 1, len(a)):
            # The radius changes on the skirting and roof. Triangulating
            # both halves gives each bevel face the correct normal.
            part.face(mat, a[i-1], a[i], b[i])
            part.face(mat, a[i-1], b[i], b[i-1])
    if caps and complete:
        # Fan from centre avoids zero-area wedges on the flat sill.
        for i in range(len(rings[0])):
            part.face(mat, (0, 0, levels[0][0]), rings[0][i], rings[0][i-1])
            part.face(mat, (0, 0, levels[-1][0]), rings[-1][i-1], rings[-1][i])


def shell(scene):
    pan = scene.part("Q_Floor")
    band(pan, "iron", [(-.193, 1.13, 1.06, .32), (-.146, 1.245, 1.17, .32),
                        (-.04, 1.31, 1.23, .30), (0., 1.31, 1.23, .30)], complete=True, caps=True)
    for i in range(16):
        x = -.48 + i*.062
        pan.box("rubber", x, -1.18, 0, x+.043, 1.12, .008)
    pan.box("zinc", -.548, -1.233, .002, .548, -1.19, .015)
    pan.box("saffron", -.54, -1.196, .015, .54, -1.19, .019)

    ribs = scene.part("Q_Frame")
    band(ribs, "poppy", [(0., 1.305, 1.225, .30), (.17, 1.354, 1.263, .309),
                          (.485, 1.368, 1.27, .314)])
    band(ribs, "snow", [(.485, 1.368, 1.27, .314), (.54, 1.368, 1.27, .314)])
    band(ribs, "night", [(.54, 1.368, 1.27, .314), (.665, 1.36, 1.264, .315)])
    # Low cabin lining and sill use a reversed interior winding.
    band(ribs, "rubber", [(.67, 1.309, 1.207, .302), (.595, 1.316, 1.212, .302),
                           (.15, 1.30, 1.202, .302), (.005, 1.257, 1.177, .286)])
    band(ribs, "zinc", [(.665, 1.36, 1.264, .315), (.67, 1.309, 1.207, .302)])
    band(scene.part("Q_PanoramicGlass"), "glass",
         [(.66, 1.348, 1.246, .31), (1.29, 1.367, 1.257, .322),
          (1.93, 1.325, 1.222, .32), (2.06, 1.286, 1.19, .31)])
    for sign in (-1, 1):
        # Station door recess, corner pillars and the divided rear window.
        x = sign*(HALF_DOOR+.025)
        ribs.box("iron", x-.025, -1.27, 0, x+.025, -1.171, 2.07)
        ribs.box("saffron", x-.012, -1.275, .68, x+.012, -1.27, 1.40)
        ribs.bar("zinc", (sign*.611, -1.141, .25), (sign*.611, -1.141, 1.90), .021)
        ribs.bar("zinc", (sign*.611, -1.141, 1.90), (sign*.611, -1.204, 2.), .021)
        for side in (-1, 1):
            chain = [(sign*x, side*y, z) for x, y, z in
                     [(1.27, 1.17, .64), (1.285, 1.172, 1.29), (1.238, 1.143, 1.93), (1.19, 1.1, 2.07)]]
            for a, b in zip(chain, chain[1:]):
                ribs.bar("iron", a, b, .046)
        ribs.bar("iron", (sign*1.351, 0, .65), (sign*1.366, 0, 1.29), .022)
        ribs.bar("iron", (sign*1.366, 0, 1.29), (sign*1.292, 0, 2.063), .022)
    ribs.bar("iron", (0, 1.249, .644), (0, 1.257, 1.29), .026)
    ribs.bar("iron", (0, 1.257, 1.29), (0, 1.19, 2.057), .026)
    ribs.bar("zinc", (-1.01, 1.146, .93), (1.01, 1.146, .93), .024)
    for x in (-.965, .965):
        ribs.bar("iron", (x, 1.142, .925), (x, 1.192, .638), .026)
    roof = scene.part("Q_Roof")
    band(roof, "iron", [(2.04, 1.303, 1.216, .30), (2.112, 1.36, 1.263, .30)],
         complete=True, caps=True)
    band(roof, "poppy", [(2.112, 1.36, 1.263, .30), (2.177, 1.357, 1.26, .30),
                         (2.253, 1.223, 1.11, .32), (2.278, .96, .95, .32)],
         complete=True, caps=True)
    roof.box("iron", -1.087, -1.316, 2.03, 1.087, -1.183, 2.121)
    for sign in (-1, 1):
        for i in range(12):
            x = sign*(.23+i*.047)
            roof.box("rubber", x-.013, -.42, 2.278, x+.013, .44, 2.29)


def furnishings(scene):
    seats = []
    for side in (-1, 1):
        part = scene.part("Q_Seats_L" if side < 0 else "Q_Seats_R")
        # Work in a right-hand bench frame. Rotate the other bank in plan.
        row = part.local((0, 0, 0), math.pi if side < 0 else 0)
        row.box("iron", .702, -.964, .29, 1.207, .964, .353)
        for y in (-.826, 0., .826):
            row.box("zinc", .812, y-.025, 0, .862, y+.025, .29)
            row.bar("zinc", (.80, y, .015), (1.20, y, .31), .028)
        for y in SEAT_Y:
            row.box("wool", .685, y-.235, .353, 1.165, y+.235, .461)
            row.box("night", .661, y-.232, .362, .685, y+.232, .446)
            row.box("wool", 1.153, y-.232, .462, 1.239, y+.232, .939)
            row.box("night", 1.159, y-.230, .939, 1.246, y+.230, 1.014)
            row.box("poppy", 1.148, y-.21, .852, 1.153, y+.21, .877)
            seats.append(dict(id=len(seats)+1, cushion_m=[side*.91, round(side*y, 3), .461],
                              facing=[-side, 0, 0]))
    return seats


def suspension(scene):
    p = scene.part("Q_Carrier")
    p.box("iron", -.17, -.66, 2.278, .17, .66, 2.35)
    p.box("zinc", -.33, -.236, 2.35, .33, .236, 2.457)
    for x in (-.248, .248):
        for y in (-.153, .153):
            p.bar("bronze", (x, y, 2.457), (x, y, 2.486), .027, 6)
    # The grip sits over the passenger floor centre. The frame doglegs
    # toward the back so the doors and the boarding side remain clear.
    chain = [(0, 0, 2.41), (0, .505, 2.64), (0, .71, 2.91),
             (0, .71, 3.27), (0, .53, 3.52), (0, .06, 3.62), (0, 0, 3.74)]
    for a, b in zip(chain, chain[1:]):
        p.bar("zinc", a, b, .082, 12)
    for x in (-.13, .13):
        p.bar("iron", (x, .09, 2.44), (x, .641, 2.92), .038)
        p.bar("iron", (x, .642, 3.26), (x, .135, 3.615), .038)
    for y, z in ((.69, 2.924), (.69, 3.253), (.09, 3.623)):
        p.bar("iron", (-.18, y, z), (.18, y, z), .085, 12)
        for sign in (-1, 1):
            p.bar("bronze", (sign*.18, y, z), (sign*.198, y, z), .043, 6)
    p.box("iron", -.348, -.082, 3.692, .348, .078, 3.784)
    for x in (-.247, .247):
        p.bar("zinc", (x, -.09, 3.768), (x, .136, 3.768), .085, 12)
        p.bar("rubber", (x, .136, 3.768), (x, .206, 3.768), .094, 12)
        p.bar("bronze", (x, .206, 3.768), (x, .220, 3.768), .048, 8)
    p.bar("zinc", (-.29, -.118, 3.81), (.29, -.118, 3.81), .043, 12)
    p.bar("zinc", (-.29, .118, 3.81), (.29, .118, 3.81), .043, 12)


def doors(scene):
    tracks = {"Doors_Open": {}, "Doors_Close": {}}
    for sign, label in ((-1, "Q_Door_L"), (1, "Q_Door_R")):
        part = scene.part(label)
        a, b = (-HALF_DOOR, -.002) if sign < 0 else (.002, HALF_DOOR)
        center = (a+b)/2
        part.box("iron", a, -1.311, .018, b, -1.277, .068)
        part.box("poppy", a, -1.311, .068, b, -1.277, .485)
        part.box("snow", a, -1.311, .485, b, -1.277, .54)
        part.box("night", a, -1.311, .54, b, -1.277, .665)
        part.box("iron", a, -1.311, 1.972, b, -1.277, 2.024)
        for left in (a, b-.032):
            part.box("iron", left, -1.311, .665, left+.032, -1.277, 1.972)
        part.face("glass", (a+.032, -1.29, .665), (b-.032, -1.29, .665),
                  (b-.032, -1.29, 1.972), (a+.032, -1.29, 1.972))
        part.box("rubber", sign*.014-.009, -1.324, .019, sign*.014+.009, -1.311, 2.021)
        # Empty external ski/pole baskets move with the two door leaves.
        for k in (-1, 1):
            x = center+k*.121
            part.box("iron", x-.105, -1.469, .07, x+.105, -1.311, .104)
            for edge in (-1, 1):
                dx = x + edge*.096
                part.box("zinc", dx-.009, -1.469, .104, dx+.009, -1.311, .46)
            for z in (.118, .371, .44):
                part.box("rubber", x-.106, -1.484, z, x+.106, -1.469, z+.025)
        # A short plug movement clears the seal before sliding sideways.
        # Use the same points backwards on closing, with easing on both axes.
        def ease(t):
            t = max(0., min(1., t))
            return t*t*(3-2*t)
        poses = [(sign*TRAVEL*ease((i-5)/27), -OUT*ease(i/5), 0.) for i in range(33)]
        def keys(points):
            return [(i*OPEN_SECONDS/32, pt) for i, pt in enumerate(points)]
        tracks["Doors_Open"][label] = keys(poses)
        tracks["Doors_Close"][label] = keys(reversed(poses))
    return tracks


def main(output):
    scene = Scene()
    shell(scene)
    seats = furnishings(scene)
    suspension(scene)
    clips = doors(scene)
    spec = {
        "schema": 1, "key": "Q", "label": "Riffelberg Express cabin study",
        "credit": "Elastic Band Man V2. Original study, no operator endorsement.",
        "scope": "Game design dimensions only. No manufacturer or operational claim.",
        "frame": "Metres. X along travel, negative Y toward boarding side, Z up. GLB uses x,z,-y.",
        "grip_m": [0., 0., 3.81], "door_center_m": [0., -1.238, .015],
        "threshold_m": 2*HALF_DOOR, "seat_references": seats,
        "door_duration_s": OPEN_SECONDS, "travel_per_leaf_m": TRAVEL,
        "plug_depth_m": OUT,
        "door_tracks": ["Doors_Open", "Doors_Close"],
        "default_state": "closed", "boarding_permitted_by_art": False,
    }
    output.mkdir(exist_ok=True, parents=True)
    model = output / "RiffelbergQ.glb"
    receipt = output / "RiffelbergQ.json"
    if model.exists() or receipt.exists():
        raise FileExistsError("Use an empty destination for the cabin")
    counts = scene.write(model, spec, clips, title=spec["label"], root="RiffelbergQ",
                         generator="EBM / Riffelberg Express cabin")
    with receipt.open("x", encoding="utf-8", newline="\n") as f:
        json.dump({**spec, **counts, "sha256": hashlib.sha256(model.read_bytes()).hexdigest()},
                  f, indent=2, ensure_ascii=False)
        f.write("\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    main(parser.parse_args().output)
