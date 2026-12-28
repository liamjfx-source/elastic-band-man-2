"""Full-scale enterable premises for the independent FS01 location study.

A front faces local south (+depth). Local offsets and clearances are in metres.
No shop wall spans its entrance. Walkable floors stay in the base map.
"""

from __future__ import annotations
from math import sin, cos, radians, pi
import csv

from layout import ue, sx, sy
from draw import box, disk, face, tube, string, road, offset
from surfaces import ROOT, scene

with (ROOT / "Directory.csv").open(encoding="utf-8-sig", newline="") as file:
    DIRECTORY = {i + 1: d for i, d in enumerate(csv.DictReader(file))}
HUES = ["ink", "emerald", "brick", "purple", "lapis", "moss", "rust", "ink"]
WEAR = ["red", "gold", "azure", "moss", "purple", "cream"]
ITEMS = {
    1: ("Cap", 6),
    2: ("Trainers", 18),
    3: ("Picnic", 2),
    4: ("Satchel", 10),
    5: ("Torch", 5),
    7: ("High tops", 22),
    8: ("Brim patch", 3),
    9: ("Rain coat", 12),
    13: ("Scooter", 90),
    14: ("Workbench", 0),
    15: ("Timber sale", 0),
    17: ("Saw", 8),
    18: ("Sandwich", 3),
    25: ("Groceries", 4),
    29: ("Flat cap", 8),
    50: ("Club cap", 7),
    57: ("Rain cap", 6),
}


class Place:
    def __init__(self, x, y, yaw=0):
        self.x, self.y, self.a = x, y, yaw
        self.c, self.s = cos(radians(yaw)), sin(radians(yaw))

    def p(self, e=0, d=0, z=0):
        return (*offset(self.x, self.y, e * self.c - d * self.s, e * self.s + d * self.c), z)

    def from_here(self, e, d, turn=0):
        return Place(*self.p(e, d)[:2], self.a + turn)

    def block(self, e, d, z, w, l, h, co):
        box(*self.p(e, d, z), w, l, h, co, self.a)

    def post(self, e, d, z, r, h, co, r2=None, n=10):
        disk(*self.p(e, d, z), r, h, co, r2, n=n)

    def rod(self, a, b, w, co, n=6):
        tube(self.p(*a), self.p(*b), w, co, n)

    def sign(self, caption, e, d, z, h=0.42, rot=0, zone="Bellford", ink="ivory", far=85):
        scene.signal(caption, *self.p(e, d, z), self.a + 180 + rot, h, zone, ink, far)

    def entry(self, z, w, depth, height, co, gap=3.6):
        # Two side walls and the back of an open-fronted unit.
        for side in (-1, 1):
            self.block(side * (w / 2 - 0.13), 0, z, 0.26, depth, height, co)
            self.block(side * (w + gap) / 4, depth / 2, z, (w - gap) / 2, 0.26, 0.85, co)
            self.block(side * (w + gap) / 4, depth / 2, z + 3.0, (w - gap) / 2, 0.26, height - 3, co)
            self.block(side * gap / 2, depth / 2, z, 0.19, 0.3, 3.04, "ink")
            with scene.draw(material="Pane"):
                self.block(side * (w + gap) / 4, depth / 2, z + 0.85, (w - gap) / 2, 0.10, 2.15, "glass")
        self.block(0, depth / 2, z + 3.0, gap, 0.26, height - 3, co)
        self.block(0, -depth / 2, z, w, 0.26, height, co)

    def bench(self, e, d, z, co="tan"):
        with scene.draw(solid=True, kind="timber"):
            self.block(e, d, z + 0.4, 2.5, 0.52, 0.11, co)
            self.block(e, d - 0.24, z + 0.49, 2.5, 0.12, 0.45, co)
            for side in (-1, 1):
                self.block(e + side * 0.9, d, z, 0.11, 0.45, 0.42, "night")

    def planter(self, e, d, z, r=0.52):
        self.post(e, d, z, r * 0.85, 0.63, "cream", r)
        with scene.draw(solid=False, kind="leaf"):
            self.post(e, d, z + 0.63, r * 0.9, 0.55, "leaf", r * 0.74)
            self.post(e, d, z + 1.1, r * 0.76, 0.34, "moss", r * 0.28)


def glass_vault(t, w, d, z, rise):
    """Glazed arch with individual steel hoops and open ends."""
    with scene.draw(solid=False):
        for i in range(14):

            def point(e, k):
                angle = pi * k / 14
                return t.p(e, d / 2 * cos(angle), z + rise * sin(angle))

            with scene.draw(material="Pane"):
                face(
                    [point(-w / 2, i), point(w / 2, i), point(w / 2, i + 1), point(-w / 2, i + 1)],
                    "glass",
                    up=1,
                )
            tube(point(-w / 2, i), point(w / 2, i), 0.12, "chrome", 5)
        count = max(4, round(w / 7))
        for j in range(count + 1):
            e = w * (j / count - 0.5)
            string([point(e, i) for i in range(15)], 0.22 if j in (0, count) else 0.12, "cream", 6)
        for side in (-1, 1):
            for i in range(14):
                a = side * w / 2
                with scene.draw(material="Pane"):
                    face([point(a, i), point(a, i + 1), t.p(a, 0, z)], "glass", t.p(0, 0, z))
                tube(point(a, i), t.p(a, 0, z), 0.078, "chrome", 5)


def cap(t, e, d, z, co):
    t.post(e, d, z, 0.132, 0.08, co, 0.105)
    t.post(e, d, z + 0.08, 0.106, 0.058, co, 0.056)
    t.block(e, d + 0.12, z + 0.005, 0.205, 0.14, 0.012, co)
    t.block(e, d + 0.127, z + 0.027, 0.046, 0.017, 0.037, "ivory")


def trainer(t, e, d, z, co):
    t.block(e, d, z, 0.142, 0.345, 0.039, "white")
    t.block(e, d, z + 0.039, 0.133, 0.309, 0.064, co)
    t.block(e, d - 0.087, z + 0.096, 0.13, 0.126, 0.063, co)
    for y in [-0.025, 0.015, 0.05]:
        t.block(e, d + y, z + 0.102, 0.12, 0.016, 0.012, "cream")


def scooter(t, e, d, z, co):
    for side in (-1, 1):
        t.rod(
            (e + side * 0.49, d - 0.045, z + 0.14), (e + side * 0.49, d + 0.045, z + 0.14), 0.14, "night"
        )
        t.rod((e + side * 0.49, d - 0.048, z + 0.14), (e + side * 0.49, d + 0.048, z + 0.14), 0.067, co)
    t.block(e, d, z + 0.134, 0.84, 0.19, 0.052, co)
    t.rod((e + 0.49, d, z + 0.14), (e + 0.35, d, z + 1.16), 0.045, co)
    t.rod((e + 0.35, d - 0.24, z + 1.16), (e + 0.35, d + 0.24, z + 1.16), 0.047, "night")
    t.block(e + 0.363, d, z + 1.1, 0.069, 0.11, 0.067, "neon")


def dress(t, num, z, w, d):
    """Stock stays on counters and shelves. The central aisle stays open."""
    with scene.draw(solid=False):
        for side in (-1, 1):
            e = side * (w / 2 - 1.1)
            for j in range(3):
                h = z + 0.38 + j * 0.63
                t.block(e, -0.8, h, 0.82, min(6, d - 3), 0.085, "honey")
                for i in range(5):
                    s = -0.8 + (i - 2) * min(0.87, (d - 3) / 5.5)
                    c = WEAR[(i + j + num) % 6]
                    if num in (1, 8, 29, 50, 57):
                        cap(t, e, s, h + 0.09, c)
                    elif num in (2, 7, 28):
                        trainer(t, e, s, h + 0.09, c)
                    elif num in (13, 16):
                        t.block(e, s, h + 0.09, 0.48, 0.38, 0.16, c)
                    else:
                        t.block(e, s, h + 0.09, 0.4, 0.49, 0.22 + (i % 2) * 0.17, c)
        if num == 13:
            for i in range(3):
                scooter(t, -2.1, 0.6 + i * 0.82, z, WEAR[i])
        if num == 14:
            for i in range(7):
                t.block(
                    -w * 0.17 + i * 0.45,
                    -d * 0.27,
                    z + 1.05,
                    0.32,
                    0.57,
                    0.17,
                    "tan" if i % 2 else "brick",
                )
        for i in range(3):
            t.block((i - 1) * 2.35, 0, z + 4.02, 1.45, 0.32, 0.07, "goldlit")


def room(t, num, z=6.34, w=12, d=10, own=True, upper=False, front=True):
    row = DIRECTORY[num]
    name = row["PublicSpace"]
    identity = "D%02d" % num
    co = HUES[num % len(HUES)]
    shell = ("brick", "clay", "cream", "tan")[num % 4]
    label = "Bellford / " + row["NearestLandmark"] + " / " + identity + " " + name
    with scene.draw(label=label, solid=True, kind=""):
        t.block(0, 0, z - 0.33, w, d, 0.33, "ivory" if num % 2 else "pave")
        t.entry(z, w, d, 4.2, shell if own else "cream")
        t.block(0, 0, z + 4.2, w, d, 0.20, "pave")
        t.block(0, -d * 0.27, z, min(w * 0.55, 6.4), 1.15, 1.05, co)
        t.block(0, -d * 0.27, z + 0.99, min(w * 0.55 + 0.1, 6.5), 1.26, 0.07, "cream")
        t.block(w * 0.2, -d * 0.27, z + 1.06, 0.45, 0.44, 0.33, "night")
        if own:
            if upper:
                t.block(0, 0, z + 4.4, w - 0.1, d - 0.1, 5.7, shell)
                for k in range(2):
                    for edge in [-0.28, 0, 0.28]:
                        t.block(w * edge, d * 0.5 + 0.05, z + 4.99 + k * 2.7, 1.85, 0.15, 1.66, "window")
                        t.block(w * edge, d * 0.5 + 0.16, z + 4.83 + k * 2.7, 2.10, 0.32, 0.16, "cream")
                t.block(0, 0, z + 10.1, w + 0.42, d + 0.33, 0.56, "roof")
                t.block(-w * 0.3, -d * 0.23, z + 10.55, 0.8, 0.7, 1.5, "rust")
            else:
                t.block(0, 0, z + 4.39, w + 0.42, d + 0.33, 0.38, "roof")
        with scene.draw(solid=False):
            t.block(0, d / 2 + 0.19, z + 3.59, w - 0.34, 0.26, 0.95, co)
            t.block(0, d / 2 + 0.57, z + 2.97, w - 0.21, 1.16, 0.1, co)
            for i in range(11):
                t.block(
                    (i - 5) * (w - 0.21) / 11,
                    d / 2 + 1.1,
                    z + 2.79,
                    (w - 0.21) / 11,
                    0.13,
                    0.21,
                    co if i % 2 == 0 else "ivory",
                )
            t.sign(
                name,
                0,
                d / 2 + 0.36,
                z + 3.61,
                min(0.53, (w - 0.8) / (len(name) * 0.87)),
                zone="Shopping",
            )
            t.block(0, -d / 2 + 0.20, z + 2.54, w * 0.81, 0.1, 1.4, co)
            t.sign(
                name.upper(),
                0,
                -d / 2 + 0.28,
                z + 2.62,
                min(0.39, w * 0.73 / max(9, len(name))),
                zone="Counter",
            )
            t.sign(
                row["ProposedHours"].replace("–", " - "),
                2.22,
                d / 2 + 0.19,
                z + 1.65,
                0.16,
                zone="Hours",
                far=17,
            )
            if front:
                dress(t, num, z, w, d)
            if num in (1, 2, 13, 14, 55):
                scene.lamp(*t.p(0, 0, z + 3.88), 3600, 3350, 8, 38)
        approach = t.p(0, -d * 0.27 + 1.65, z)
        item, price = ITEMS.get(num, ("", 0))
        scene.doors.append(
            dict(
                id=identity,
                site=row["NearestLandmark"],
                name=name,
                door=ue(*t.p(0, d / 2, z)),
                counter=ue(*approach),
                width_cm=332,
                height_cm=300,
                activity=row["ProposedActivity"],
                hours=row["ProposedHours"],
                item=item,
                price=price,
            )
        )
        scene.action(identity, name, approach, 3.6, "shop", str(num))


def mall(x, y, first, title, site, clockside):
    """Two open shopping streets. A broad, real graded route joins both floors."""
    t = Place(x, y)
    w = 96
    d = 45
    z = 6.34
    rise = 4.4
    scene.set("Bellford - " + title, solid=True)
    t.block(0, 0, z - 0.38, w + 4, d + 2, 0.38, "pave")
    for floor in (0, 1):
        h = z + floor * rise
        # Six entries face the gallery. Separate left/right bays leave a continuous
        # 3.75 m clear path on each side of the two central stairways.
        for side in (-1, 1):
            for i in range(3):
                sub = first + floor * 6 + (0 if side < 0 else 3) + i
                room(
                    t.from_here((i - 1) * 32, side * 15.5, 0 if side < 0 else 180),
                    sub,
                    h,
                    31.97,
                    14,
                    own=False,
                )
        for side in (-1, 1):
            if floor:
                t.block(0, side * 5.85, h - 0.21, w, 5.32, 0.21, "cream")
            for i in range(-3, 4):
                t.post(i * 15, side * 7.73, h, 0.19, rise, "honey", n=8)
        for i in (-1, 1):
            t.block(i * 47.5, 0, h + 3.48, 1, 17, 1.04, "ink")
            t.sign(title, i * 48.05, 0, h + 4.02, 0.76, -90 * i, "Malls", "goldlit", 180)
        if floor:
            for end in (-1, 1):
                t.block(39 * end, 0, h - 0.22, 18, 6.45, 0.22, "cream")
            for side in (-1, 1):
                for h2 in (0.48, 1.04):
                    t.block(0, side * 3.16, h + h2, 59.9, 0.08, 0.095, "honey")
                for j in range(-10, 11):
                    t.block(j * 2.94, side * 3.16, h, 0.09, 0.1, 1.07, "ink")
    # Low end faces the centre. The high end meets the upper gallery without a void.
    for side in (-1, 1):
        road([t.p(6 * side, 0, z + 0.04), t.p(30 * side, 0, z + rise)], 5.55, "stone", 0.20, False)
        for s in [-1, 1]:
            for e in (8, 16, 24, 29):
                hh = (e - 6) / 24 * rise
                t.post(e * side, s * 2.66, z + hh, 0.065, 1.04, "honey", n=6)
            t.rod((side * 6, s * 2.66, z + 1.02), (side * 30, s * 2.66, z + rise + 1.02), 0.077, "honey")
        t.sign("UPPER GALLERY", side * 5.7, 0, z + 0.96, 0.215, 90 * side, "Malls", "night", 35)
    for side in (-1, 1):
        for i in range(6):
            t.planter(-40 + i * 16, side * 6.93, z)
        t.block(0, side * 22.45, z + 8.8, w, 0.58, 1.6, "honey" if clockside else "azure")
        t.block(0, side * 22.5, z + 9.9, w, 0.68, 0.55, "goldlit")
        t.block(0, side * 22.75, z + 6.1, 39, 0.42, 2.2, "ink")
        t.sign(
            title.upper(), 0, side * 23.06, z + 7.12, 1.4, 180 if side < 0 else 0, "Malls", "goldlit", 210
        )
    glass_vault(t, w, d, z + 10.12, 11 if clockside else 6)
    if not clockside:
        for ix in (-1, 1):
            for j in range(8):
                t.block(26 * ix, -10, z + 12 + j * 3.4, 28, 20, 3.3, "glass")
                t.block(26 * ix, -10, z + 11.65 + j * 3.4, 28.8, 21, 0.5, "ivory")
    scene.vistas.append(
        dict(name=site + " - " + title, at=ue(*t.p(-62, 0, z + 2.2)), rotation=[-2, 90, 0])
    )


def airport():
    scene.set("Bellford - airport", solid=True)
    t = Place(264, 927)
    z = 6.34
    t.block(0, 0, z - 0.39, 113, 33, 0.39, "pave")
    for side in (-1, 1):
        # Landside entrances, solid secure airside glazing. Sight line to the aircraft.
        t.block(side * 55.75, 0, z, 0.5, 32, 8.1, "cream")
        t.block(side * 29, -16, z, 53, 0.4, 0.96, "ink")
        t.block(side * 29, -16, z + 4.1, 53, 0.4, 4.1, "cream")
        t.block(side * 28, 16, z, 56, 0.43, 1.03, "cream")
        with scene.draw(material="Pane"):
            t.block(side * 29, -16, z + 0.96, 53, 0.21, 3.14, "glass")
            t.block(side * 28, 16, z + 1.03, 56, 0.21, 7.17, "glass")
        for j in range(-8, 9):
            if not j and side == -1:
                continue
            t.block(j * 6.5, 16 * side, z, 0.25, 0.59, 8.24, "ivory")
    t.block(0, -16, z + 4.10, 5.1, 0.4, 4.1, "cream")
    t.block(0, -16.43, z + 4.85, 52, 0.37, 2.45, "ink")
    t.sign("BELLFORD   /   AIRPORT", 0, -16.66, z + 6.08, 1.54, 180, "Airport", "ivory", 220)
    glass_vault(t, 112, 32, z + 8.18, 8.7)
    for j, (i, e) in enumerate([(58, -38), (59, -14), (60, 9)]):
        room(t.from_here(e, 9.6, 180), i, z, 20, 10.6, upper=False)
    for j in (1, 2):
        e = 28 + 15 * (j - 1)
        t.block(e, 14.87, z, 8, 0.63, 3.7, "ink")
        t.sign("GATE 0" + str(j), e, 14.46, z + 2.75, 0.66, 180, "Airport", "goldlit", 65)
        t.sign("FUTURE ROUTE", e, 14.46, z + 1.89, 0.4, 180, "Airport", "ivory", 55)
        t.block(e, 12, z, 4, 0.71, 1.12, "glass")
        scene.action(f"gate{j}", f"Gate 0{j}", t.p(e, 10.8, z), 3.4, "gate")
        for k in (0, 1):
            for m in (0, 1):
                t.bench(e + k * 3.4, 2.3 + 2 * m, z, "azure")
    for e in (-49, -23, -4, 7, 23, 42, 50):
        t.planter(e, -12, z, 0.84)
    for e in (-36, 0, 35):
        t.block(e, -3.35, z + 5.7, 14, 0.18, 1.55, "night")
        t.sign(
            "ARRIVALS" if e < 0 else "TERMINAL" if not e else "DEPARTURES",
            e,
            -3.51,
            z + 6.42,
            0.63,
            180,
            "Airport",
            "aqua",
        )
        scene.lamp(*t.p(e, 0, z + 6.24), 4250, 6800, 13, 56)
    for side in (-1, 1):
        for j in range(9):
            t.block(7 * side, -18.4 - j * 0.57, 6.285, 2.05, 0.29, 0.018, "white")
    t.block(-22, -19, 6.32, 12, 2.5, 0.16, "pave")
    for j in (-1, 1):
        t.post(-22 + j * 5, -19, 6.45, 0.09, 3.31, "ink")
    t.block(-22, -19, 9.75, 11, 2.9, 0.22, "ink")
    t.sign("CITY BUS", -22, -20.4, 9.44, 0.42, 180, "Airport", "goldlit")
    # Low apron guidance. No ticket machine or active travel endpoint is installed.
    with scene.draw(solid=False, kind="light"):
        for j in range(22):
            x = 80 + 347 * j / 21
            y = 942 + 41 * j / 21
            for sign in (-1, 1):
                disk(x, y + sign * 8.48, 6.33, 0.32, 0.26, "aqua" if 0 < j < 21 else "goldlit", n=6)
    scene.vistas.append(dict(name="B08 - Bellford airport", at=ue(257, 891, 17), rotation=[-8, 166, 0]))


def hospital():
    t = Place(491, 516)
    z = 6.34
    scene.set("Bellford - F111", solid=True)
    t.block(0, 0, z - 0.4, 66, 37, 0.4, "ivory")
    room(t.from_here(0, 7), 55, z, 22, 15, own=False)
    for side in (-1, 1):
        ward = t.from_here(21.8 * side, 7.0)
        ward.entry(z, 21.3, 15, 4.2, "ivory", 5)
        ward.sign(
            "TREATMENT" if side > 0 else "WAITING ROOM",
            0,
            7.78,
            z + 3.66,
            0.53,
            zone="Hospital",
            ink="ink",
        )
        ward.block(0, 0, z + 4.2, 21.3, 15, 0.36, "ivory")
        if side < 0:
            for i in range(4):
                ward.bench(-5 + i * 3.3, -1, z, "aqua")
        else:
            for i in (-5.5, 5.5):
                ward.block(i, 0, z, 1.3, 2.6, 0.63, "shale")
                ward.block(i, 0, z + 0.63, 1.34, 2.6, 0.13, "white")
                ward.block(i, -0.89, z + 0.76, 1, 0.46, 0.11, "aqua")
    t.block(0, -9, z, 65, 16, 4.5, "cream")
    t.block(0, 0, z + 4.41, 66, 37, 1.8, "cream")
    for i in range(5):
        t.block(0, -2, z + 6.2 + i * 4.4, 64, 32, 4.38, "ivory")
        t.block(0, -2, z + 7.23 + i * 4.4, 64.14, 32.14, 1.75, "glass")
    t.block(0, 18.68, z + 4.49, 24, 0.36, 1.75, "lapis")
    t.sign("F111   HOSPITAL", 0, 18.91, z + 5.35, 0.94, zone="Hospital", far=200)
    t.block(0, 0, z + 28.3, 6, 18, 0.26, "azure")
    t.block(0, 0, z + 28.28, 18, 6, 0.32, "azure")


def high_street():
    scene.set("Bellford - borough streets", solid=True)
    # First unit, count, facade centre, width, depth, floor above, heading.
    # Individual front doors sit beside, rather than across, the travel strips.
    for start, n, x, y, w, d, upper, turn in [
        (25, 6, 220, 504, 14, 13, True, 0),
        (31, 6, 291, 607, 14, 14, False, 0),
        (37, 6, 696, 646, 12.5, 12, True, 0),
        (43, 6, 342, 856, 15, 13, True, 0),
        (49, 3, 105, 602, 19, 13, False, 180),
        (52, 3, 176, 776, 15, 12, False, 0),
        (56, 2, 626, 566, 14, 11, False, 0),
    ]:
        row = Place(x, y, turn)
        for i in range(n):
            sub = row.from_here((w + 0.3) * (i - (n - 1) * 0.5), 0)
            room(sub, start + i, 6.34, w, d, own=True, upper=upper)
        row.block(0, d / 2 + 3.4, 6.1, (w + 0.35) * n, 6.6, 0.16, "pave")
        for sign in (-1, 1):
            row.planter(sign * (w * n / 2 - 1), d / 2 + 3, 6.26, 0.68)
    hospital()


def build():
    mall(467, 639, 1, "Crown Arcade", "B02", True)
    mall(585, 730, 13, "Quayside Exchange", "B03", False)
    high_street()
    airport()
