"""Eight distinct street entrances. Each lift serves two physical floors.

Story and art names follow the Calderwick source. The walk mode uses paired dry
pads and a ramp. The room directory is geometry metadata for a later private
gameplay fit. It does not install a second combat or evidence owner.
"""

from math import cos, sin, pi
from buildings import Place
from draw import box, disk, road, ringline, tube, face
from layout import ue, landmarks
from surfaces import scene

COURTS = [
    ("C01", "Cold Stores", "Counting House", "store", "tan", "goldlit"),
    ("C02", "Bonded Stores", "Etching Line", "works", "copper", "orange"),
    ("C03", "Parcel Tunnels", "Sealed Platform", "rail", "brick", "goldlit"),
    ("C04", "Filtration Works", "Overflow Cistern", "water", "jade", "aqua"),
    ("C05", "Evidence Vaults", "Detention Block", "cells", "shale", "red"),
    ("C06", "Isolation Suites", "Theatre Nine", "ward", "ivory", "aqua"),
    ("C07", "Botanical Labs", "Growth Engine", "glass", "moss", "acid"),
    ("C08", "Thermal Station", "Core Laboratory", "lava", "charcoal", "lava"),
]
LEVEL_1, LEVEL_2 = -30.5, -39.5


def site(code, kind, co, accent):
    anchor = landmarks[code]
    x, y = anchor["foot_xy"]
    h = anchor["height_guide_m"]
    # The Ferry Gate shop and the existing observatory have their own roof shells.
    if code == "C01":
        return Place(243, 382), 11, 0
    if code == "C08":
        x, y = 436, 136
        h = 10
    t = Place(x, y)
    name = anchor["name"].replace("’", "'")
    scene.set("Calderwick - " + code + " " + name, solid=True)
    t.block(0, 0, 5.97, 29, 20, 0.36, "pave")
    t.entry(6.33, 28, 19, 5.67, "cream" if kind in ["ward", "lava"] else "rust", 5.7)
    t.block(0, 0, 11.98, 29, 20, 0.39, "cream")
    # Side bays leave an unobstructed aisle between the street and lift.
    t.block(-8, 0, 6.33, 6.74, 1.14, 1.14, co)
    t.block(-8, 0, 7.43, 7.13, 1.26, 0.16, "ivory")
    for j in range(3):
        t.post(-10 + j * 2, 0, 7.59, 0.33, 0.71, accent, n=8)
    t.block(0, 0, 12.36, 28, 19, max(2, h - 6.36), co)
    t.block(0, 0, h + 6, 29.3, 20, 0.79, "roof")
    for d in (-1, 1):
        for k in range(max(1, int((h - 7.0) / 4.3))):
            for j in range(-3, 4):
                t.block(j * 3.74, d * 9.63, 13.11 + k * 4.25, 2.35, 0.31, 2.06, "window")
        t.block(d * 12.85, 9.79, 6.26, 0.97, 0.8, h + 0.9, "cream")
    t.block(0, 9.96, 10.19, 25, 0.57, 1.75, "night")
    t.sign(
        name.upper(),
        0,
        10.28,
        11.07,
        min(0.98, 22.0 / len(name)),
        zone="Calderwick",
        ink="goldlit",
        far=175,
    )
    if kind == "rail":
        for k in range(17):
            a, b = pi * k / 17, pi * (k + 1) / 17
            t.rod(
                (12 * cos(a), 9.9, 12 + 8 * sin(a)), (12 * cos(b), 9.9, 12 + 8 * sin(b)), 0.52, "copper"
            )
        t.post(10, -5, h + 6.62, 1.95, 4.82, "ink", 1.1)
    elif kind in ("glass", "water"):
        t.post(0, 0, h + 6.61, 8.9, 4.5, "glass", 6.44, n=15)
        t.post(0, 0, h + 11.09, 6.44, 3.02, "cream", 0.71, n=15)
    elif kind == "cells":
        for d in (-1, 1):
            t.post(10 * d, 6, h + 6.72, 0.22, 8, "ink")
        t.block(0, 7, h + 7, 11, 0.7, 3, "charcoal")
        t.sign("RECORDS", 0, 7.4, h + 8.5, 1.24, zone="Calderwick", ink="red")
    if kind == "ward":
        for w, v in [(4.8, 1.4), (1.4, 4.8)]:
            t.block(0, 9.92, 16 - v / 2, w, 0.28, v, "red")
    scene.lamp(*t.p(-1, 2, 11.12), 4000, 4450, 13.0, 51)
    return t, 6.0, -3.74


def metaldoor(t, e, d, z, title, ink):
    t.block(e, d - 1.47, z, 5.61, 0.4, 3.89, "night")
    for side in (-1, 1):
        t.block(e + side * 0.97, d - 1.22, z, 1.88, 0.18, 2.87, "trim")
        t.block(e + side * 2.31, d - 1.18, z, 0.12, 0.18, 2.98, ink)
    t.block(e, d, z + 0.028, 4.4, 2.26, 0.05, "slate")
    t.sign(title, e, d - 1.22, z + 3.36, 0.48, zone="Lifts", ink=ink, far=43)
    for side in (-1, 1):
        t.rod((e, d + 0.84, z + 0.121), (e + 0.78 * side, d + 0.28, z + 0.121), 0.075, ink, 5)


def objects(t, kind, z, co, accent, level):
    # Keep the exit, landing, desk and opposing ramp ends clear.
    for ix in (-1, 1):
        e = ix * 9.84
        if kind == "store" or kind == "works":
            for j in range(4):
                for k in range(2):
                    t.block(
                        e + (k - 0.5) * 2.1,
                        -10 + j * 2.09,
                        z,
                        1.92,
                        1.92,
                        1.6 + ((j + k + level) % 3) * 1.12,
                        co,
                    )
                    t.block(e + (k - 0.5) * 2.1, -9.01 + j * 2.09, z + 0.58, 1.94, 0.06, 0.22, "cream")
                    if kind == "works":
                        t.post(e + 3.11, -10 + j * 2.09, z, 0.8, 2.16, "rust", n=9)
        elif kind == "rail":
            t.block(e, -5, z, 4.85, 17.2, 0.28, "ink")
            for s in (-1, 1):
                t.block(e + s * 1.35, -5, z + 0.28, 0.24, 17.2, 0.15, "chrome")
            for k in range(10):
                t.block(e, 2 - k * 1.6, z + 0.29, 4.34, 0.37, 0.09, "tan")
            t.block(e, -10, z + 0.44, 3.65, 5.33, 2.2, "brick")
            t.block(e, -10, z + 2.54, 3.9, 5.55, 0.24, "gold")
        elif kind in ("glass", "lava", "water"):
            for j in (0, 1):
                q = t.from_here(e, -9.5 + 8.8 * j)
                q.post(0, 0, z, 3.23, 0.76, "slate")
                q.post(0, 0, z + 0.76, 3.04, 4.58, co, 2.78, n=15)
                for h in (0.88, 3.65, 5.24):
                    q.post(0, 0, z + h, 3.08, 0.1, accent, n=15)
                for s in (-1, 1):
                    q.post(2.65 * s, 0.18, z, 0.28, 6.33, "copper", n=7)
                if kind == "glass":
                    q.post(0, 0, z + 5.38, 2.28, 1.24, "leaf", 0.55, n=9)
        elif kind == "cells":
            t.block(e, -4, z, 7.34, 15.11, 0.11, "slate")
            for j in range(12):
                t.post(e + ix * 3.52, j - 10, z, 0.11, 7.96, "ink", n=5)
            for d in (-11.46, 3.45):
                t.block(e, d, z, 7.34, 0.26, 5.0, co)
        else:
            for d in (-9, -4, 1):
                t.block(e, d, z, 3.0, 1.45, 0.61, "chrome")
                t.block(e, d, z + 0.61, 3.0, 1.45, 0.22, "milk")
                t.block(e + ix * 1.06, d, z + 0.83, 0.75, 1.26, 0.17, "aqua")
                t.post(e + 1.83 * ix, d, z, 0.11, 2.75, "ink")
    with scene.draw(solid=False):
        for d in [-11, 0, 6]:
            t.block(0, d, z + 6.98, 6, 0.4, 0.13, accent)
            for i in (-1, 1):
                t.block(i * 18, d, z + 6.91, 4.35, 0.47, 0.22, "goldlit")


def lower(code, t, title, kind, co, accent, level):
    z = LEVEL_1 if level == 1 else LEVEL_2
    scene.set("Calderwick - " + code + " level " + str(level) + " - " + title, solid=True)
    t.block(0, -5, z - 0.44, 50, 32, 0.44, "pave" if level == 1 else "slate")
    if level == 1:
        t.block(-21, 16, z - 0.44, 8, 10, 0.44, "pave")
        # The ramp starts flush at the edge of the gallery and lands in the
        # opposite corner. Guards do not span either of the two entrances.
        road([t.p(-17, 16, z), t.p(17, 16, LEVEL_2)], 7.83, "trim", 0.32, False)
        for s in (-1, 1):
            for lift in (0.54, 1.07):
                t.rod((-17, 16 + s * 3.83, z + lift), (17, 16 + s * 3.83, LEVEL_2 + lift), 0.09, "night")
            for j in range(13):
                t.post(-17 + j * 34 / 12, 16 + s * 3.83, z - j * 9 / 12, 0.085, 1.11, "copper", n=6)
        for h in (0.44, 1.1):
            t.block(4, 10.82, z + h, 42, 0.11, 0.12, "jade")
        for j in range(15):
            t.post(-17 + j * 2.98, 10.82, z, 0.073, 1.18, "chrome", n=6)
        t.block(0, 0, z + 7.86, 51, 43, 0.34, "ink")
        t.sign("RAMP DOWN", -21, 20.7, z + 2.12, 0.52, 180, "Below", "aqua")
    else:
        t.block(0, 16, z - 0.44, 50, 10, 0.44, "slate")
        t.sign("EXIT  /  RAMP", 21, 20.7, z + 2.12, 0.52, 180, "Below", "acid")
    for side in (-1, 1):
        t.block(side * 25, 0, z - 0.2, 0.46, 42, 9.2, co)
        t.block(0, side * 21, z - 0.2, 50, 0.46, 9.2, co)
        t.block(0, side * 20.68, z + 1.42, 50, 0.26, 0.22, accent)
        t.block(side * 24.69, 0, z + 1.42, 0.28, 42, 0.22, accent)
    t.block(0, -20.61, z + 3.85, 24, 0.49, 1.99, "night")
    t.sign(title.upper(), 0, -20.32, z + 4.86, 0.95, zone="Below", ink="goldlit")
    t.block(0, -16, z, 5.0, 1.3, 1.12, "tan")
    t.block(0, -16, z + 1.11, 1.24, 0.55, 0.76, "night")
    t.block(0, -15.71, z + 1.18, 1.08, 0.04, 0.62, "aqua")
    for i in (-1, 1):
        t.block(i * 1.52, -16, z + 1.13, 0.78, 0.56, 0.075, "white")
    objects(t, kind, z, co, accent, level)
    scene.lamp(*t.p(-1, -5, z + 6.43), 4400, 11500, 23, 58)
    scene.lamp(*t.p(-18 if level == 1 else 18, 12, z + 5.94), 3750, 5370, 14, 54)
    return dict(
        floor=level,
        title=title,
        recorder=ue(*t.p(0, -14, z)),
        ramp=ue(*t.p(-20 if level == 1 else 20, 16, z)),
    )


def build():
    for code, title1, title2, kind, co, accent in COURTS:
        t, e, d = site(code, kind, co, accent)
        scene.set("Calderwick - " + code + " - lifts", solid=True)
        metaldoor(t, e, d, 6.33, "LIFT DOWN", "goldlit")
        metaldoor(t, -19, -14, LEVEL_1, "STREET", "acid")
        down = t.p(e, d + 1, 6.33)
        back = t.p(-19, -13, LEVEL_1)
        exit = t.p(e, d + 2.5, 6.33)
        below = t.p(-19, -10, LEVEL_1)
        scene.action(
            code + "Down",
            title1 + " / lower lift",
            down,
            2.95,
            "lift",
            dict(landing=ue(*below), yaw=148, lower=True, site=code),
        )
        scene.action(
            code + "Up",
            "Lift to " + landmarks[code]["name"],
            back,
            3.85,
            "lift",
            dict(landing=ue(*exit), yaw=180, lower=False, site=code),
        )
        steps = [lower(code, t, title1, kind, co, accent, 1), lower(code, t, title2, kind, co, accent, 2)]
        scene.complexes.append(dict(id=code, street=ue(*down), inside=ue(*back), floors=steps))
