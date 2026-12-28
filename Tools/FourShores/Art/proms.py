"""The Palace walk, bright pier and the small architectural details at street level."""

from math import pi, cos, sin, hypot, atan2, degrees
from buildings import Place, glass_vault
from draw import box, disk, road, face, ringline, offset, tube, scene
from layout import routes, ue, sx, sy


def bellford():
    scene.set("Bellford - town hall and arcade quarter", solid=True)
    # The hall spans a walkable colonnade. Keep the six public units below it open.
    t = Place(300, 606)
    for row in (-1, 1):
        for k in range(-13, 14):
            if row == 1 and abs(k * 8.77 - 18.8) < 16.0:
                continue
            e = k * 8.77
            t.block(e, row * 22, 6.0, 1.48, 1.56, 7.1, "honey")
            t.block(e, row * 22, 6.0, 2.08, 2.06, 1.12, "cream")
            t.block(e, row * 22, 12.11, 2.68, 2.16, 0.91, "cream")
            t.block(e, row * 24.68, 13.2, 1.36, 0.66, 21.35, "cream")
            t.block(e, row * 24.68, 34.4, 1.88, 0.94, 3.2, "honey")
            if k % 3 == 1:
                t.post(e, row * 24.66, 37.6, 1.46, 6.81, "roof", 0.05, n=5)
        for k in range(-13, 13):
            e = k * 8.77 + 4.39
            t.block(e, row * 24.63, 26, 4.65, 0.24, 5.15, "window")
            t.block(e, row * 24.89, 26, 0.32, 0.42, 5.15, "cream")
    q = Place(311, 625)
    with scene.draw(solid=False):
        for j in range(4):
            side = Place(311, 625, j * 90)
            for k in range(12):
                a = k * pi / 6
                side.rod(
                    (6.33 * sin(a), 15.33, 63 + 6.33 * cos(a)),
                    (7.59 * sin(a), 15.33, 63 + 7.59 * cos(a)),
                    0.24,
                    "night",
                    5,
                )
            for e in (-12, 12):
                side.block(e, 14.8, 11, 1.64, 1.13, 66, "cream")
                side.post(e, 14.8, 79, 1.62, 8.73, "night", 0.12, n=6)
            for e in range(-7, 9, 4):
                side.block(e, 14.91, 37, 1.97, 0.84, 8.56, "window")
        q.post(0, 0, 102.5, 0.68, 7.88, "gold", 0.16, n=8)
        q.block(3.03, 0, 106.24, 6, 0.24, 3.71, "red")
    # Clock square, quiet garden and the runners' promenade.
    for x, y, a in [
        (302, 640, -8),
        (324, 640, 8),
        (355, 643, -10),
        (365, 672, 12),
        (474, 689, -25),
        (379, 650, 0),
        (566, 681, 17),
        (629, 603, -10),
        (132, 605, -8),
        (282, 904, 0),
        (420, 890, 0),
        (554, 731, 85),
    ]:
        q = Place(x, y, a)
        with scene.draw(solid=False, stream=True):
            q.block(0, 0, 6.12, 1.04, 1.1, 2.66, "red")
            q.block(0, 0, 8.78, 1.18, 1.26, 0.15, "cream")
            q.post(0, 0, 8.93, 0.73, 0.26, "red", 0.32, n=8)
            q.block(0, 0.56, 8.27, 0.87, 0.087, 0.29, "goldlit")
            for j in range(4):
                p = Place(x, y, a + 90 * j)
                p.block(0, 0.57, 6.53, 0.84, 0.075, 1.57, "ink")
                for k in (-0.14, 0.14):
                    p.block(k, 0.625, 6.52, 0.042, 0.064, 1.59, "red")
                for k in range(4):
                    p.block(0, 0.61, 6.85 + 0.33 * k, 0.89, 0.054, 0.046, "red")
            q.post(2.41, 0, 6.16, 0.36, 1.24, "red", n=9)
            q.post(2.41, 0, 7.41, 0.42, 0.17, "red", 0.25, 9)
            q.block(2.41, 0.38, 7.13, 0.42, 0.06, 0.11, "night")
            with scene.draw(stream=False):
                q.bench(6, 0.2, 6.19)
    # Tall ribs, a clock and entrance pediments at both ends of the glass halls.
    for x, y, h in [(467, 639, 11.0), (585, 730, 6.0)]:
        for a in (90.0, -90.0):
            front = Place(x, y, a)
            with scene.draw(solid=False):
                for j in range(17):
                    ang = pi * j / 16
                    front.post(22.5 * cos(ang), 48.08, 16.43, 0.31, max(0.18, h * sin(ang)), "cream", n=5)
                for i in (-1, 1):
                    front.post(11 * i, 48.01, 6.01, 1.11, 12.8, "cream", 0.88, n=7)
                    front.post(11 * i, 48.01, 18.81, 1.5, 3.34, "roof", 0.14, n=6)
                front.rod((0, 48.04, 16.61), (0, 48.46, 16.61), 2.55, "ink", 16)
                front.rod((0, 48.45, 16.61), (0, 48.55, 16.61), 2.19, "goldlit", 16)
                front.rod((0, 48.65, 16.61), (-1.11, 48.65, 17.27), 0.15, "night")
                front.rod((0, 48.65, 16.61), (0.96, 48.65, 18.04), 0.12, "night")
    scene.vistas.append(
        dict(name="Bellford - Clock Square", at=ue(330, 653, 8.4), rotation=[28, -29, 0], fov=90.0)
    )


def palace():
    scene.set("Rivercrest - Storybook Keep", solid=True)
    q = Place(1195, 612)
    # Two offset wings around a 12 m public passage.
    for side in (-1, 1):
        q.block(28 * side, 0, 6, 43, 37, 14.78, "pink")
        q.block(28 * side, 0, 20.78, 44, 38, 1.2, "cream")
        for k in range(6):
            e = side * (9.8 + 7 * k)
            q.block(e, 18.51, 11.33, 2.48, 0.26, 6.42, "window")
            q.block(e, 18.65, 10.86, 3.11, 0.46, 0.52, "gold")
            q.block(e, 18.18, 21.94, 3.6, 1.87, 1.51, "pink")
            q.block(e, -18.14, 21.94, 3.6, 1.87, 1.51, "pink")
        for j in (-1, 1):
            q.post(side * 44, j * 15, 6, 7, 25.2, "cream", 6.84, 12)
            q.post(side * 44, j * 15, 31.2, 8.4, 1.28, "gold", n=12)
            q.post(side * 44, j * 15, 32.48, 8.5, 15.45, "azure", 0.11, 12)
    q.block(0, 0, 16.55, 13, 37, 6.2, "cream")
    q.block(0, 0, 5.96, 13, 38, 0.31, "pave")
    for e, d, h, r in [
        (0, 0, 40, 11.4),
        (-33, 9, 25, 7.0),
        (34, 9, 28, 7.4),
        (-20, -7, 35, 8.1),
        (22, -11, 36, 7.7),
    ]:
        z = 22.75
        q.post(e, d, z, r, h - 11, "ivory", r * 0.85, 12)
        top = z + h - 11
        q.post(e, d, top, r + 1.0, 1.65, "goldlit", n=12)
        q.post(e, d, top + 1.65, r + 1.75, h * 0.67, "lapis", 0.28, 12)
        q.post(e, d, top + h * 0.67 + 1.65, 0.37, 5.31, "gold", n=6)
        for i in range(7):
            angle = 2 * pi * i / 7
            q.post(
                e + r * 0.91 * cos(angle), d + r * 0.91 * sin(angle), top - 9.85, 0.68, 7.1, "window", n=5
            )
        a = top + h * 0.67 + 6.78
        face([q.p(e, d, a), q.p(e, d, a - 3.51), q.p(e + 6.5, d, a - 1.37)], "red")
    for s in (-1, 1):
        for j in range(13):
            a, b = pi * j / 13, pi * (j + 1) / 13
            q.rod(
                (6.66 * cos(a), s * 18.96, 12 + 5.2 * sin(a)),
                (6.66 * cos(b), s * 18.96, 12 + 5.2 * sin(b)),
                0.68,
                "goldlit",
            )
        for k in (-1, 1):
            q.post(k * 6.62, s * 18.96, 6.13, 0.7, 5.89, "goldlit")
    q.block(0, 19.17, 18.4, 20, 0.66, 2.93, "lapis")
    q.sign("STORYBOOK KEEP", 0, 19.58, 19.91, 1.26, zone="Park", ink="goldlit", far=178)
    scene.lamp(*q.p(0, 0, 12), 3300, 9100, 17, 75)
    scene.vistas.append(
        dict(name="Rivercrest - parade walk", at=ue(1195, 650, 8.66), rotation=[16, 0, 0], fov=87.0)
    )


def lights():
    scene.set("Rivercrest - boardwalk bulbs", solid=False, kind="light")
    pier = routes["F05"]
    for (x, y), (b, c) in zip(pier["xy"], pier["xy"][1:]):
        dx, dy = (b - x) * sx, (c - y) * sy
        q = Place(x, y, degrees(atan2(dy, dx)))
        distance = hypot(dx, dy)
        count = max(1, round(distance / 16))
        for side in (-1, 1):
            d = 6.61 * side
            for k in range(count):
                with scene.draw(kind="metal"):
                    q.post(distance * k / count, d, 6.22, 0.095, 4.66, "ink", n=5)
                for n in range(7):
                    fraction = n / 7
                    e = distance * (k + fraction) / count
                    q.post(
                        e,
                        d,
                        10.86 - 3.87 * fraction * (1 - fraction),
                        0.155,
                        0.27,
                        ["goldlit", "aqua", "pink", "ivory"][n % 4],
                        0.08,
                        n=6,
                    )
            for j in range(0, count, 4):
                scene.lamp(*q.p(distance * j / count, d, 10.29), 3400, 3350, 11.5, 52)
    # Bulbs follow the rim. The moving spokes run through the same hub.
    for j in range(88):
        a = pi * j / 44
        x = 1056 + 57 * cos(a) / sx
        z = 68 + 57 * sin(a)
        tube((x, 645, z), (x, 645.51, z), 0.87, "goldlit" if j % 4 == 0 else "mist", 6)
    scene.vistas.append(
        dict(name="Rivercrest - Estuary Wheel", at=ue(1063, 695, 8.61), rotation=[19, -7, 0], fov=85.0)
    )


def tour():
    # Moving cameras are opt-in views on visual props. No pawn gets mounted.
    for key, name, at, view, fov in [
        ("Cabin0", "Estuary Wheel - bay view", [-612.0, 0.0, -260.0], [-18.0, 171.0, 0.0], 81.0),
        ("Viaduct2", "North Viaduct - window view", [-199.0, 0.0, 232.0], [-7.0, 180.0, 0.0], 79.0),
        ("Air2_2", "Meridian - air taxi panorama", [-246.0, 0.0, 176.0], [-14.0, 180.0, 0.0], 87.0),
        ("Summit5", "Red Summit - front seat", [0.0, 151.0, 241.0], [-9.0, 90.0, 0.0], 94.0),
    ]:
        spec = scene.motion[key]
        scene.vistas.append(
            dict(
                name=name,
                at=[a + b for a, b in zip(spec["pivot"], at)],
                rotation=view,
                fov=fov,
                follow=key,
                relative=at,
            )
        )


def build():
    bellford()
    palace()
    lights()
    tour()
