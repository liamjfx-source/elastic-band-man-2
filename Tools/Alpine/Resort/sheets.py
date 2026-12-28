"""Draw a dimensioned design sheet directly from the published map and cabin data.

A north-up vector document. No Unreal build, occupancy check or navigation.
"""
import argparse
from html import escape
import json
from pathlib import Path

from extract import read

ART = Path(__file__).resolve().parents[3] / "Art/Alpine/Resort"
INK, MID, PALE = "#102d42", "#50697c", "#d0dde2"
PAPER, WHITE = "#eff4f4", "#ffffff"
Q, EXPRESS, KUMME = "#cb393b", "#067c78", "#9b5819"
ICE, GLACIER, BLUE, RAIL = "#3353a2", "#82468d", "#1d80bd", "#53687b"
MIXED = "#835138"
COLOUR = {"Q": Q, "ME1": EXPRESS, "ME2": EXPRESS, "ME3": EXPRESS,
          "ME4": EXPRESS, "K1": KUMME, "K2": KUMME, "GR1": ICE, "GR2": GLACIER}


class Sheet:
    def __init__(self, title, desc):
        self.parts = [
            '<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 1600 1320" width="1600" height="1320" role="img">',
            f'<title>{escape(title)}</title><desc>{escape(desc)}</desc>',
            '<style>text{font-family:Arial,Helvetica,sans-serif}path,polyline{stroke-linecap:round;stroke-linejoin:round}</style>'
        ]
        self.box(0, 0, 1600, 1320, PAPER)

    def box(self, x, y, w, h, fill, r=0, edge="none", weight=1):
        self.parts.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="{r}" '
                          f'fill="{fill}" stroke="{edge}" stroke-width="{weight}"/>')

    def words(self, x, y, value, size=22, colour=INK, weight=500, anchor="start", spacing=0):
        self.parts.append(f'<text x="{x}" y="{y}" font-size="{size}" font-weight="{weight}" '
                          f'fill="{colour}" text-anchor="{anchor}" letter-spacing="{spacing}">{escape(value)}</text>')

    def line(self, pts, colour=INK, width=2, dash=None):
        coords = " ".join(f"{x:.2f},{y:.2f}" for x, y in pts)
        d = f' stroke-dasharray="{dash}"' if dash else ""
        self.parts.append(f'<polyline points="{coords}" stroke="{colour}" stroke-width="{width}" fill="none"{d}/>')

    def dot(self, x, y, colour, r=6, fill=WHITE, weight=3):
        self.parts.append(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{fill}" '
                          f'stroke="{colour}" stroke-width="{weight}"/>')

    def heading(self, number, title, subtitle):
        self.words(51, 48, "ELASTIC BAND MAN    /    ZERMATT     •     " + number, 19, Q, 700, spacing=2)
        self.words(49, 113, title, 55, INK, 750)
        self.words(1549, 48, "DESIGN STUDY     /     24 DEC 2026", 18, MID, 600, "end", 1)
        self.words(1549, 109, subtitle, 22, MID, 500, "end")

    def save(self, path, credits, note):
        self.words(50, 1250, credits, 18, MID)
        self.words(50, 1286, note, 19, INK, 600)
        self.words(1550, 1286, "EBM V2     /     023B", 17, MID, 700, "end", 2)
        with path.open("x", encoding="utf-8", newline="\n") as file:
            file.write("\n".join([*self.parts, "</svg>"])+"\n")


def network(d, routes, gondolas, profile):
    # Scale is identical on both axes. Nothing is snapped to a station label.
    xy = lambda p: (474+.000775*p[0], 509+.000775*p[1])
    d.box(49, 153, 852, 1052, WHITE, 26)
    for i in range(-5, 6):
        u = 474+77.5*i
        d.line([(u, 179), (u, 1100)], "#eef3f4", 1.4)
    for i in range(-4, 8):
        v = 509+77.5*i
        d.line([(70, v), (880, v)], "#eef3f4", 1.4)
    d.words(83, 206, "08   /   GONDOLA SECTIONS", 20, INK, 700, spacing=1.5)
    d.words(83, 239, "Five systems on nine mapped lines", 20, MID)
    d.line([(849, 242), (849, 195)], INK, 3)
    d.line([(840, 211), (849, 194), (858, 211)], INK, 3)
    d.words(849, 187, "N", 16, INK, 700, "middle")
    for i in range(2):
        d.box(82+i*77.5, 289, 77.5, 8, INK if i == 0 else PALE)
    for i, t in enumerate(("0", "1", "2 km")):
        d.words(82+i*77.5, 321, t, 16, MID, 600, "middle")

    def path(item, colour, width, dash=None):
        pts = [xy(p) for p in item["xy_cm"]]
        d.line(pts, WHITE, width+4)
        d.line(pts, colour, width, dash)

    line = next(f for f in routes["features"] if f["kind"] == "rack")
    path(line, RAIL, 3.8, "7 6")
    for stop in routes["rack_stops"]:
        d.dot(*xy(stop["xy_cm"]), RAIL, 4, WHITE, 2.5)
    for f in profile["ways"]:
        if f["id"] in profile["chair"]:
            path(f, INK, 3.5, "2 6")
        elif f["id"] in profile["descent"]:
            path(f, BLUE, 4.5)
    for s in gondolas["ways"]:
        path(s, COLOUR[s["key"]], 7)
    for s in gondolas["ways"]:
        c = COLOUR[s["key"]]
        for end in (s["xy_cm"][0], s["xy_cm"][-1]):
            d.dot(*xy(end), c, 6.4, WHITE, 3.8)
    mixed = next(s for s in gondolas["mixed_ways"] if s["key"] == "A2")
    path(mixed, MIXED, 5.5, "14 6 3 6")
    for point in (mixed["xy_cm"][0], mixed["xy_cm"][-1]):
        d.dot(*xy(point), MIXED, 6, WHITE, 3.5)
    q = next(s for s in gondolas["ways"] if s["key"] == "Q")
    intermediate = next(s for s in q["stations_in_source_order"] if s["label"] == "Schweigmatten")
    sx, sy = xy(q["xy_cm"][intermediate["vertex_index"]])
    d.dot(sx, sy, Q, 4.5, WHITE, 3)
    d.line([(sx-3, sy+6), (368, 554), (352, 570)], MID, 1.3)
    d.words(341, 589, "Schweigmatten", 17, INK, 600)
    for x, y, label, colour, anchor in (
        (417, 303, "Zermatt GGB", INK, "end"), (414, 395, "Zermatt", EXPRESS, "end"),
        (490, 437, "Findelbach", MID, "start"), (348, 488, "Furi", EXPRESS, "end"),
        (542, 474, "Riffelalp", MID, "start"), (557, 558, "Riffelberg", INK, "start"),
        (585, 683, "Rotenboden", MID, "middle"), (689, 668, "Gornergrat", INK, "start"),
        (647, 623, "Gifthittli", BLUE, "start"), (210, 584, "Schwarzsee", EXPRESS, "end"),
        (219, 633, "Furgg", EXPRESS, "end"), (330, 761, "Trockener Steg", INK, "start"),
        (382, 1052, "Klein Matterhorn", INK, "start"), (206, 1086, "Testa Grigia", GLACIER, "end"),
        (592, 217, "Tuftern", KUMME, "end"), (687, 184, "Tufternkumme", KUMME, "middle"),
        (768, 365, "Rothorn", KUMME, "middle"),
        (601, 399, "Sunnegga", MIXED, "end"), (682, 399, "Blauherd", MIXED, "start")):
        d.words(x, y, label, 20, colour, 700, anchor)
    d.words(624, 293, "Kumme", 22, KUMME, 700)
    d.words(624, 319, "10 places", 18, MID)
    d.words(628, 433, "8-seat cabins", 18, MIXED, 600)
    d.words(628, 455, "6-seat chairs", 18, MIXED, 600)
    d.words(92, 438, "Matterhorn Express", 22, EXPRESS, 700)
    d.words(92, 465, "8 places", 18, MID)
    d.words(443, 900, "Glacier Ride I and II", 22, ICE, 700)
    d.words(443, 926, "28 places", 18, MID)
    # Leaders are annotations. They are not transport routes.
    d.line([(429, 298), (459, 298), (467, 310)], MID, 1.6)
    d.line([(548, 550), (530, 550), (514, 567)], MID, 1.6)
    d.line([(577, 655), (577, 663)], MID, 1.5)
    for key, c, x, y in (("Q", Q, 415, 557), ("A2", MIXED, 642, 395),
                          ("ME1", EXPRESS, 371, 435),
                          ("ME2", EXPRESS, 277, 504), ("ME3a", EXPRESS, 282, 603),
                          ("ME3b", EXPRESS, 238, 711), ("K1", KUMME, 668, 230),
                          ("K2", KUMME, 778, 258), ("GR1", ICE, 371, 900), ("GR2", GLACIER, 296, 1032)):
        width = 32 if len(key) == 1 else 48 if len(key) == 2 else 57 if len(key) == 3 else 66
        d.box(x-width/2, y-14, width, 28, c, 7)
        d.words(x, y+6, key, 16, WHITE, 700, "middle")
    d.line([(78, 1120), (870, 1120)], PALE, 1.7)
    for x, y, title, c, dash in ((84, 1150, "Gondola", Q, None), (246, 1150, "Mixed A2", MIXED, "14 6 3 6"),
                                 (412, 1150, "Railway", RAIL, "7 6"), (562, 1150, "Chair M", INK, "2 6"),
                                 (713, 1150, "Lower 36", BLUE, None)):
        d.line([(x, y), (x+43, y)], c, 4, dash)
        d.words(x+54, y+6, title, 18, INK, 600)
    d.words(84, 1186, "ME3a and ME3b share one official section. A2 is a separate line with cabins and chairs.", 16, MID, 500)
    return line


def cabin_plan(d, cabin, spec):
    d.box(929, 153, 620, 647, WHITE, 26)
    d.box(965, 184, 48, 44, Q, 11)
    d.words(989, 216, "Q", 27, WHITE, 750, "middle")
    d.words(1033, 217, "Riffelberg Express", 40, INK, 750)
    d.words(966, 262, "Furi   /   Schweigmatten   /   Riffelberg", 21, MID)
    d.words(966, 302, "EIGHT-SEAT CABIN    •    PROPOSED PLAN", 17, MID, 700, spacing=1.2)
    x, y, k = 1239, 484, 114
    d.box(x-1.35*k, y-1.25*k, 2.7*k, 2.50*k, "#e7f5f8", 42, INK, 5)
    d.box(x-1.25*k, y-1.15*k, 2.5*k, 2.3*k, WHITE, 35, "#9bbac5", 2)
    for seat in cabin["seat_references"]:
        sx, sy, _ = seat["cushion_m"]
        a, b = x+k*sx, y-k*sy
        d.box(a-26, b-25, 52, 50, INK, 9)
        d.box(a-22, b-21, 44, 42, "#30606a", 7)
        d.box(a+(21 if sx > 0 else -25), b-17, 4, 34, "#ff826e", 2)
        d.words(a, b+7, str(seat["id"]), 20, WHITE, 700, "middle")
    d.words(x, y-6, "CLEAR", 15, MID, 700, "middle", 1)
    d.words(x, y+15, "AISLE", 15, MID, 700, "middle", 1)
    d.line([(x, y+72), (x, y+118)], Q, 3)
    d.line([(x-8, y+81), (x, y+72), (x+8, y+81)], Q, 3)
    d.box(x-63.8, y+126, 127.6, 32, WHITE)
    for sign in (-1, 1):
        x0 = x+sign*(cabin["threshold_m"]/4+cabin["travel_per_leaf_m"])*k
        d.box(x0-31, y+152, 62, 8, Q, 3)
        for off in (-14, 14):
            d.box(x0+off-11, y+160, 22, 13, INK, 3)
    d.line([(x-63.8, y+158), (x+63.8, y+158)], Q, 2, "3 5")
    d.words(x, y+187, "1.12 m", 18, Q, 700, "middle")
    d.line([(968, 691), (1510, 691)], PALE, 1.5)
    for px, value, label in ((1040, f"{spec['length_m']:,} m", "Line length"),
                             (1239, f"{spec['rise_m']} m", "Altitude gain"),
                             (1434, f"{spec['journey_s']/60:g} min", "Journey time")):
        d.words(px, 738, value, 32, INK, 750, "middle")
        d.words(px, 772, label, 18, MID, 500, "middle")


def transfer(d, line, profile):
    d.box(929, 822, 620, 383, WHITE, 26)
    d.words(964, 874, "Three arrivals at Riffelberg", 32, INK, 700)
    d.words(966, 908, "Separate platforms. Walking links need a site survey.", 19, MID)
    d.parts.extend(['<defs><clipPath id="window"><rect x="960" y="929" width="243" height="243" rx="15"/></clipPath></defs>',
                    '<g clip-path="url(#window)">'])
    d.box(960, 929, 243, 243, PAPER)
    xy = lambda p: (1076+.0119*(p[0]-37822), 956+.0119*(p[1]-75292))
    d.line([xy(p) for p in line["xy_cm"]], RAIL, 4.4, "7 5")
    for way in profile["ways"]:
        if way["id"] == "w22337636":
            d.line([xy(p) for p in way["xy_cm"]], Q, 6)
        elif way["id"] in profile["chair"]:
            d.line([xy(p) for p in way["xy_cm"]], INK, 4, "2 6")
        elif way["id"] in profile["descent"]:
            d.line([xy(p) for p in way["xy_cm"]], BLUE, 4)
    d.parts.append("</g>")
    for label, xy_cm, colour, y in (("M   Gifthittli chair", (41960, 75292), INK, 972),
                                    ("Q   Gondola", (37822, 86813), Q, 1064),
                                    ("R48   Train", (44707, 89187), RAIL, 1140)):
        px, py = xy(xy_cm)
        d.line([(px, py), (1195, y-8), (1224, y-8)], colour, 1.8)
        d.dot(px, py, colour, 8, WHITE, 4)
        d.words(1236, y, label, 21, colour, 700)
    d.line([(975, 1153), (1034.5, 1153)], INK, 3)
    d.words(975, 1143, "50 m", 15, MID, 700)
    d.words(1236, 1002, "Lower 36 returns here", 17, MID)
    d.words(1236, 1094, "From Furi", 17, MID)
    d.words(1236, 1170, "From Zermatt GGB", 17, MID)


def gondola_sheet(folder, destination):
    routes = read(folder, "route_guides.json")
    gondolas = json.loads((ART/"Source/Gondolas.json").read_bytes())
    profile = json.loads((ART/"Source/Riffelberg.json").read_bytes())
    cabin = json.loads((ART/"Models/RiffelbergQ.json").read_bytes())
    d = Sheet("Zermatt gondolas", "Eight operator sections on nine lines, the mixed lift A2, a cabin plan and separate Riffelberg arrivals.")
    d.heading("01", "Zermatt gondolas", "Mapped routes and proposed cabin")
    line = network(d, routes, gondolas, profile)
    data = json.loads((ART/"Source/LiftSpecifications.json").read_bytes())
    cabin_plan(d, cabin, next(r for r in data["gondolas"] if r["key"] == "Q"))
    transfer(d, line, profile)
    d.save(destination/"Gondolas.svg",
           "© OpenStreetMap contributors   /   openstreetmap.org/copyright   /   ODbL 1.0   /   23 Dec 2026   •   Lift specifications from Zermatt Bergbahnen AG",
           "Game reference only. Recheck the 2025 chair terminal positions before placement. Unsuitable for navigation.")


def shop_sheet(destination):
    source = json.loads((ART/"Models/StationHire.json").read_bytes())
    w, h = source["width_m"], source["depth_m"]
    d = Sheet("Station ski hire", "Proposed ground floor and entrance inside surveyed building 111194.")
    d.heading("02", "Station ski hire", "Proposed interior in a surveyed building")
    d.box(49, 153, 954, 1052, WHITE, 26)
    d.words(83, 204, "GROUND FLOOR    /    STREET AT BOTTOM", 19, MID, 700, spacing=1.5)
    d.words(965, 204, "GROUP 111194", 18, Q, 700, "end", 1)
    k = 63.
    x = lambda n: 122+k*n
    y = lambda n: 1054-k*n
    def r(a, b, c, e, fill, corner=0):
        d.box(x(a), y(e), k*(c-a), k*(e-b), fill, corner)
    d.line([(x(0), y(h)-41), (x(w), y(h)-41)], MID, 1.7)
    d.box(455, y(h)-58, 135, 32, WHITE)
    d.words(523, y(h)-34, f"{w:.2f} m", 22, INK, 600, "middle")
    for u in (0, w):
        d.line([(x(u), y(h)-49), (x(u), y(h)-6)], MID, 1.7)
    d.line([(x(0)-30, y(0)), (x(0)-30, y(h))], MID, 1.7)
    for u in (0, h):
        d.line([(x(0)-36, y(u)), (x(0)-8, y(u))], MID, 1.7)
    d.parts.append('<g transform="translate(92,682) rotate(-90)">')
    d.box(-58, -16, 116, 32, WHITE)
    d.words(0, 7, f"{h:.2f} m", 21, INK, 600, "middle")
    d.parts.append("</g>")
    r(0, 0, w, h, "#f6f1e8")
    for i in range(1, 28):
        b = h*i/28
        d.line([(x(.34), y(b)), (x(w-.34), y(b))], "#eae2d6", 1)
    shades = {"wall": INK, "door_jamb": Q, "glazed_wall": "#93c7d7", "boot_shelf": "#577288",
              "counter": "#ab7042", "return": "#cc955f", "bench": "#26786e",
              "display": "#cb433c", "pole_rack": "#cb433c"}
    for obj in source["proposed_boxes"]:
        kind = obj["role"]
        # Cut the plan below the lintel. Overhead walls are clear of the doorway.
        if kind not in shades or obj["centre_m"][2] - obj["size_m"][2]/2 >= 2.4:
            continue
        cx, cy, _ = obj["centre_m"]
        a, b, _ = obj["size_m"]
        if round(obj["yaw_deg"]/90) % 2:
            a, b = b, a
        r(cx-a/2, cy-b/2, cx+a/2, cy+b/2, shades[kind],
          0 if kind in ("wall", "door_jamb", "glazed_wall") else 4)
        if kind in ("display", "boot_shelf", "bench", "pole_rack"):
            count = 4 if kind == "bench" else max(2, round(max(a, b)/(.23 if kind != "boot_shelf" else .46)))
            for i in range(1, count):
                t = i/count-.5
                if b > a:
                    start, stop = (x(cx-.4*a), y(cy+b*t)), (x(cx+.4*a), y(cy+b*t))
                else:
                    start, stop = (x(cx+a*t), y(cy-.4*b)), (x(cx+a*t), y(cy+.4*b))
                d.line([start, stop], WHITE, 1.4)
    points = source["proposed_points"]
    door = points["threshold_m"][0]
    d.line([(x(door), y(-.37)), (x(door), y(7.61))], Q, 3, "7 10")
    d.line([(x(door)-9, y(7.29)), (x(door), y(7.5)), (x(door)+9, y(7.29))], Q, 3)
    def badge(a, b, i):
        d.dot(a, b, WHITE, 18, INK, 3)
        d.words(a, b+6, str(i), 18, WHITE, 700, "middle")
    for i, (a, b) in enumerate(((door, .73), (1.712, 1.275), (2.705, 5.05), (6.0, 9.117), (8.22, 9.117)), 1):
        badge(x(a), y(b), i)
    d.words(x(door), 1112, "1.80 m clear opening", 20, Q, 700, "middle")
    for i, (label, c) in enumerate((("Window", "#93c7d7"), ("Ski rack", Q), ("Boots", "#577288"), ("Bench", "#26786e"), ("Desk", "#ab7042"))):
        d.box(123+166*i, 1146, 23, 17, c, 3)
        d.words(155+166*i, 1162, label, 18, INK, 600)
    d.box(1032, 153, 517, 1052, WHITE, 26)
    d.words(1068, 208, "A walk through the shop", 32, INK, 700)
    d.words(1068, 253, "The proposed route keeps the centre", 21, MID)
    d.words(1068, 282, "of the room open for the player.", 21, MID)
    rows = [("Street entrance", "Open timber frame, glazed bays", "and an inset mat."),
            ("Choose skis", "Browse skis in the front windows.", "Find more sizes at the side wall."),
            ("Fit boots", "Three benches and four boot", "shelves leave room to move."),
            ("Hire desk", "The central aisle leads directly", "to the two service terminals."),
            ("Return equipment", "A lower worktop gives returning", "skiers a separate handover point.")]
    for i, (name, one, two) in enumerate(rows):
        pos = 354 + 133*i
        badge(1085, pos-8, i+1)
        d.words(1123, pos, name, 25, INK, 700)
        d.words(1123, pos+34, one, 20, MID)
        d.words(1123, pos+61, two, 20, MID)
    d.line([(1070, 1013), (1506, 1013)], PALE, 1.5)
    d.words(1068, 1051, "SURVEY    /    2012", 18, Q, 700, spacing=1)
    d.words(1068, 1090, "The source gives the exterior and roof.", 21, MID)
    d.words(1068, 1121, "The shop, entrance and fixtures are", 21, MID)
    d.words(1068, 1152, "proposals for the game.", 21, MID)
    d.save(destination/"StationHire.svg",
           "Federal Office of Topography swisstopo   /   swissBUILDINGS3D 3.0 Beta   /   tile 1348-11   /   2020 edition   •   Game fit-out by Elastic Band Man V2",
           "Proposed layout from the 3D model. Access, transactions and performance still need checking in Unreal.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("alpine_data", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(exist_ok=False, parents=True)
    gondola_sheet(args.alpine_data, args.output)
    shop_sheet(args.output)
