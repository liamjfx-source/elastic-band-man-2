"""Make the single-building review model and a separate local collision proposal."""
import argparse
import hashlib
import json
import math
from pathlib import Path

from geometry import Scene, cross, delta, unit
from fittings import furnish, shop_sign

SOURCE = Path(__file__).resolve().parents[3] / "Art/Alpine/Resort/Source/Building111194.json"
# Top of each wall at the four eaves, in the raw building's local mm frame.
A, B, C, D = (25143, 2485943), (35621, 2478707), (42335, 2488437), (31857, 2495669)
U = unit(delta(B, A))
V = (-U[1], U[0])
W = math.dist(A, B) / 1000
DEPTH = math.dist(A, D) / 1000
FLOOR_MM = -1195860  # Proposed 1604.14 m game floor. Survey ground varies.
HEIGHT = 2.96
THICK = .34
DOOR = W * .375
CLEAR = 1.80
HEAD = 2.40


def local(vertex):
    x, y = delta(vertex[:2], A)
    return ((x*U[0] + y*U[1])*.001, (x*V[0] + y*V[1])*.001, (vertex[2]-FLOOR_MM)*.001)


def plan(x, y, z=0):
    """Convert local geometry into the railway study's east/south/up centimetres."""
    return [round(A[0]*.1 + (x*U[0] + y*V[0])*100, 2),
            round(-A[1]*.1 - (x*U[1] + y*V[1])*100, 2),
            round(FLOOR_MM*.1 + z*100, 2)]


def trim_above(points, z):
    out = []
    for i, b in enumerate(points):
        a = points[i-1]
        if (a[2] < z) != (b[2] < z):
            t = (z-a[2]) / (b[2]-a[2])
            out.append((a[0] + (b[0]-a[0])*t, a[1] + (b[1]-a[1])*t, z))
        if b[2] >= z:
            out.append(b)
    return out


def surveyed_upper(scene, src):
    # Retain the actual source triangles above the cut. Never run a closed
    # source wall across the new front door or place the original solid inside.
    outline = {tuple(v[:2]) for tri in src["solid_mm"] for v in tri}
    if src["group"] != 111194 or not {A, B, C, D}.issubset(outline):
        raise ValueError("The ground floor is specific to Swiss group 111194")
    walls = scene.part("Upper_Survey")
    roof = scene.part("Roof_Survey")
    for tri in src["solid_mm"]:
        clipped = trim_above([local(p) for p in tri], HEIGHT)
        if len(clipped) >= 3:
            walls.face("fir", *clipped)
    for tri in src["roof_mm"]:
        a, b, c = map(local, tri)
        n = unit(cross(delta(b, a), delta(c, a)))
        roof.face("snow" if n[2] > .4 else "walnut", a, b, c)


def display_window(p, left, right, bottom, top):
    # A single translucent pane stops short of the sill and head. Both
    # sides are visible. The flat dark upper-floor windows are separate.
    p.box("ash", left, .025, bottom, right, .235, bottom+.085)
    p.box("ash", left, .025, top-.085, right, .235, top)
    for x in (left, right-.085):
        p.box("walnut", x, .025, bottom+.085, x+.085, .235, top-.085)
    p.face("glass", (left+.085, .144, bottom+.085), (right-.085, .144, bottom+.085),
           (right-.085, .144, top-.085), (left+.085, .144, top-.085))
    p.box("bronze", left+.085, .072, top-.42, right-.085, .115, top-.38)
    p.box("iron", (left+right)/2-.021, .075, bottom+.085, (left+right)/2+.021, .135, top-.085)
    p.box("gneiss", left-.065, -.13, bottom-.10, right+.065, .025, bottom)
    p.box("ash", left-.055, THICK-.105, bottom-.08, right+.055, THICK+.11, bottom)


def front_door(p, left, right):
    # Sheltered, fully open threshold. No translucent sheet or invisible
    # whole-building collision volume between the two oak jambs.
    for x in (left, right-.10):
        p.box("larch", x, -.048, 0, x+.10, THICK+.035, HEAD, "door_jamb")
        p.box("bronze", x+.029, -.057, .015, x+.071, -.048, HEAD-.016)
    p.box("walnut", left, -.048, HEAD, right, THICK+.035, HEAD+.10, "lintel")
    p.box("zinc", left+.1, .008, 0, right-.1, THICK+.04, .008)
    p.box("rubber", left-.10, THICK+.04, 0, right+.10, 1.67, .016)
    for i in range(15):
        y = .415 + i*.083
        p.box("slate", left-.07, y, .016, right+.07, y+.023, .019)
    # Paired open wooden shutters sit outside the two piers, clear of the
    # entrance. The approach apron remains a separate site-design task.
    for x in (left-.72, right+.06):
        p.box("shutters", x, -.132, .08, x+.66, -.059, HEAD)
        for j in range(9):
            z = .19 + .238*j
            p.box("fir", x+.04, -.148, z, x+.62, -.132, z+.028)
        for z in (.28, 2.2):
            p.box("iron", x, -.159, z, x+.66, -.148, z+.065)


def ground_side(p, length, front=False, side=False):
    # All four sides run counter-clockwise, with the interior on their left.
    # The side walls terminate against the front and rear rather than overlap.
    lo, hi = (THICK, length-THICK) if side else (0., length)
    openings = []
    for i in range(4):
        centre = (i+.5)*length/4
        door = front and i == 1
        radius = (CLEAR+.20)/2 if door else 1.14 if front else .85
        openings.append((centre-radius, centre+radius, door))
    x = lo
    for left, right, door in openings:
        p.box("limewash", x, 0, 0, left, THICK, HEIGHT, "wall")
        if door:
            p.box("limewash", left, 0, HEAD+.1, right, THICK, HEIGHT, "wall")
            front_door(p, left, right)
        else:
            bottom, top = (.45, 2.48) if front else (1.14, 2.39)
            p.box("limewash", left, 0, 0, right, THICK, bottom)
            p.box("limewash", left, 0, top, right, THICK, HEIGHT)
            p.blocking("glazed_wall", (left, 0, 0), (right, THICK, HEIGHT))
            display_window(p, left, right, bottom, top)
        x = right
    p.box("limewash", x, 0, 0, hi, THICK, HEIGHT, "wall")
    # Plinth and knee wall return under the windows, stopping at the door.
    spans = [(lo, DOOR-1), (DOOR+1, hi)] if front else [(lo, hi)]
    for left, right in spans:
        p.box("gneiss", left, -.037, -.38, right, 0, .28)
        for j in range(2):
            n = max(1, round((right-left)/(.55 if j else .72)))
            for i in range(n):
                a = left + (right-left)*i/n
                b = left + (right-left)*(i+1)/n
                p.box(("sandstone", "gneiss", "slate")[(i*2+j)%3], a+.006, -.056, .14*j,
                      b-.006, -.037, .14*j+.128)
    p.box("walnut", 0, -.12, 2.55, length, 0, 2.95)
    p.box("bronze", 0, -.14, 2.57, length, -.12, 2.603)
    if front:
        shop_sign(p.local((DOOR, -.124, 2.756)))


def upper_side(part, length, front=False):
    # Decorative rhythm follows the four facade bays used in the earlier
    # Blender study. Only the ground floor is intended to be entered.
    for i in range(3):
        z = 4.15+3.035*i
        part.box("walnut", 0, -.093, z-1.16, length, -.012, z-1.035)
        part.box("cedar", 0, -.035, z+.91, length, -.004, z+.952)
        for j in range(4):
            x = (j+.5)*length/4.
            part.box("endgrain", x-.738, -.052, z-.824, x+.738, -.004, z+.824)
            part.box("night", x-.627, -.071, z-.721, x+.627, -.052, z+.721)
            part.box("ash", x-.031, -.099, z-.738, x+.031, -.071, z+.738)
            part.box("ash", x-.643, -.098, z+.13, x+.643, -.072, z+.186)
            part.box("larch", x-.772, -.151, z-.859, x+.772, -.052, z-.761)
            part.box("snow", x-.77, -.151, z-.761, x+.77, -.104, z-.738)
            for s in (-1, 1):
                u = x+s*.948
                part.box("shutters", u-.176, -.077, z-.795, u+.176, -.008, z+.795)
                for v in (-.54, .54):
                    part.box("iron", u-.17, -.087, z+v-.028, u+.17, -.077, z+v+.028)
        if front and i < 2:
            for j in (0, 2):
                left, right = j*length/4+.355, (j+2)*length/4-.355
                h = z-1.035
                part.box("walnut", left, -.831, h-.137, right, -.093, h)
                for x in (left+.12, (left+right)/2, right-.12):
                    part.bar("endgrain", (x, -.029, h-.43), (x, -.67, h-.132), .061)
                for k in range(19):
                    x = left+.075 + (right-left-.15)*k/18.
                    part.box(("cedar", "larch", "fir")[k%3], x-.062, -.813, h, x+.062, -.739, h+.883)
                part.box("walnut", left, -.852, h+.883, right, -.709, h+.956)
                part.box("snow", left, -.842, h+.956, right, -.722, h+.978)
                for x in (left+.04, right-.04):
                    part.bar("iron", (x, -.81, h+.909), (x, -.031, h+.909), .036)
    for x in (.135, length-.135):
        part.box("walnut", x-.075, -.104, 2.95, x+.075, -.013, 11.36)
    # A board over the seam hides the millimetre discrepancies between
    # the surveyed upper storeys and rectangular game-space interior.
    part.box("cedar", 0, -.092, 2.95, length, .025, 2.991)


def build(scene, source):
    surveyed_upper(scene, source)
    slab = scene.part("Ground_Slab")
    slab.box("gneiss", 0, 0, -.50, W, DEPTH, -.018)
    slab.blocking("floor", (0, 0, -.50), (W, DEPTH, 0))
    # Plank seams are shallow. A continuous simple collision floor spans them.
    for j in range(40):
        y = DEPTH*j/40.
        slab.box(("ash", "spruce", "ash", "spruce", "ash")[j%5], .004, y+.002, -.018,
                 W-.004, DEPTH*(j+1)/40.-.002, 0)
    soffit = scene.part("Ceiling")
    soffit.box("limewash", .339, .339, 2.898, W-.339, DEPTH-.339, HEIGHT, "ceiling")
    for j in range(6):
        x = .89 + j*(W-1.78)/5.
        soffit.box("fir", x-.083, .341, 2.739, x+.083, DEPTH-.341, 2.898, "beam")
    for index, (pos, length) in enumerate((((0, 0, 0), W), ((W, 0, 0), DEPTH),
                                           ((W, DEPTH, 0), W), ((0, DEPTH, 0), DEPTH))):
        lower = scene.part("Ground_Front" if index == 0 else "Ground_Walls")
        ground_side(lower.local(pos, index*math.pi/2), length, index == 0, index%2 == 1)
        trim = scene.part("Upper_Trim").local(pos, index*math.pi/2)
        upper_side(trim, length, index == 0)
    return furnish(scene, W, DEPTH, DOOR)


def main(output):
    source = json.loads(SOURCE.read_bytes())
    scene = Scene()
    activity = build(scene, source)
    # The three markers constrain handedness, floor level, yaw and metre
    # scale. Use a separate native site survey for the final landing.
    anchors = []
    for x, y in ((0., 0.), (W, 0.), (0., DEPTH), (DOOR, 0.)):
        anchors.append({"local_m": [round(x, 5), round(y, 5), 0.],
                        "r48_cm": plan(x, y)})
    spec = {
        "schema": 1,
        "group": 111194,
        "credit": "Federal Office of Topography swisstopo. Proposed fit-out by Elastic Band Man V2.",
        "survey_year": source["survey_year"],
        "scope": "Illustrative ground floor. No real tenant, door, interior or entrance approval.",
        "frame": "Local metres X right along front, Y inward, Z up. glTF x,z,-y. R48 cm east,south,up.",
        "r48_origin_m": source["origin_m"],
        "width_m": round(W, 5), "depth_m": round(DEPTH, 5), "floor_LN02_m": 1604.14,
        "anchors": anchors, "entrance_clear_m": [CLEAR, HEAD],
        "hide_for_plan": ["Upper_Survey", "Roof_Survey", "Upper_Trim", "Ceiling"],
        "proposed_points": activity,
        "site_ready": False,
    }
    output.mkdir(exist_ok=True, parents=True)
    model = output/"StationHire.glb"
    receipt = output/"StationHire.json"
    if model.exists() or receipt.exists():
        raise FileExistsError("Use a new destination for the shop")
    counts = scene.write(model, spec)
    with receipt.open("x", encoding="utf-8", newline="\n") as f:
        json.dump({**spec, **counts, "sha256": hashlib.sha256(model.read_bytes()).hexdigest(),
                   "proposed_boxes": scene.boxes}, f, ensure_ascii=False, indent=2)
        f.write("\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    main(parser.parse_args().output)
