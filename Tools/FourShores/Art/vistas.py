"""District colour, paths, animated landmark parts and the approved view."""

from __future__ import annotations
from math import sin, cos, pi, atan2, degrees, hypot, asin
from buildings import Place, glass_vault
from layout import sx, sy, ue, routes
from surfaces import scene
from draw import disk, box, tube, road, smooth, ringline, face, offset, inpoly, coasts, blocks_street


def streetlamp(t, e, d, high, glow):
    t.post(e, d, 6.23, 0.165, high * 0.24, "night")
    t.post(e, d, 6.23 + high * 0.24, 0.082, high * 0.76, "night")
    t.post(e, d, 6.15 + high, 0.38, 0.14, "ink")
    t.post(e, d, 6.28 + high, 0.33, 0.74, glow, 0.42, 6)
    t.post(e, d, 7.02 + high, 0.53, 0.35, "ink", 0.06, 6)


def turnout(t, name):
    with scene.draw(solid=False):
        t.block(0, 0, 6.27, 5.2, 0.17, 2.1, "glass")
        t.block(0, 0.67, 8.51, 5.65, 1.95, 0.19, "red")
        for k in (-2.45, 2.45):
            t.post(k, 0.62, 6.24, 0.084, 2.35, "night")
        t.block(0, 0.4, 6.66, 3, 0.53, 0.14, "honey")
        t.block(0, 1.63, 8.17, 4.7, 0.22, 0.52, "night")
        t.sign(name, 0, 1.77, 8.45, 0.28, zone="Bus stop", far=48)


def streets():
    scene.set("Public realm - streets")
    for rid, r in routes.items():
        if r["mode"] not in ("road", "road_bridge", "foot_bridge", "pier"):
            continue
        sky = rid in ("R06", "R13")
        guard = rid in ("F02", "F04", "F05", "R04")
        w = r["width_m"] / 2
        for i, (a, b) in enumerate(zip(r["xy"], r["xy"][1:])):
            ax, ay = a
            bx, by = b
            ex = (bx - ax) * sx
            ey = (by - ay) * sy
            ln = hypot(ex, ey)
            yaw = degrees(atan2(ey, ex))
            t = Place(ax, ay, yaw)
            z1, z2 = [z + 0.27 for z in r["zs"][i : i + 2]]
            for side in (-1, 1):
                if guard:
                    with scene.draw(solid=True):
                        t.rod(
                            (0, (w - 0.24) * side, z1 + 1.08),
                            (ln, (w - 0.24) * side, z2 + 1.08),
                            0.095,
                            "ivory" if rid != "F05" else "red",
                        )
                        t.rod(
                            (0, (w - 0.24) * side, z1 + 0.47),
                            (ln, (w - 0.24) * side, z2 + 0.47),
                            0.085,
                            "ink",
                        )
                    for j in range(max(1, round(ln / 5))):
                        u = j / max(1, round(ln / 5))
                        t.post(ln * u, side * (w - 0.24), z1 + u * (z2 - z1), 0.077, 1.12, "cream", n=5)
                if r["mode"] in ("road", "road_bridge"):
                    with scene.draw(kind="light" if sky else "marking"):
                        road(
                            [
                                t.p(0, side * (w - 0.39), z1 + 0.024),
                                t.p(ln, side * (w - 0.39), z2 + 0.024),
                            ],
                            0.17,
                            "neon" if sky else "cream",
                            0.018,
                            False,
                        )
                    if not guard:
                        step = max(1, round(ln / (26 if sky else 43)))
                        for j in range(step):
                            if j % 2 != (0 if side < 0 else 1) and ln < 85:
                                continue
                            e = ln * (j + 0.5) / step
                            d = side * (w + 1.66)
                            with scene.draw(stream=True):
                                streetlamp(t, e, d, 5.35 if sky else 4.2, "neon" if sky else "goldlit")
                                if not ((j + i) % 3):
                                    t.block(e + 1.38, d, 6.23, 0.7, 0.7, 0.93, "moss")
                                    t.block(e + 1.38, d, 7.16, 0.81, 0.8, 0.17, "gold")
                                if (i + j) % 6 == 2:
                                    t.block(e - 2, d, 6.64, 2.7, 0.53, 0.12, "tan")
                                    for leg in (-0.96, 0.96):
                                        t.block(e - 2 + leg, d, 6.24, 0.14, 0.52, 0.41, "night")
                            if (
                                rid in ("R01", "R02", "R03", "R06", "R07", "R08", "R13")
                                and (i + j) % 3 == 1
                            ):
                                scene.lamp(*t.p(e, d, 10.45), 5700 if sky else 3200, 4850, 11, 62)
        if rid in ("R01", "R02", "R03", "R07", "R08", "R13"):
            for i in range(1, len(r["xy"]) - 1, 4):
                a, b = r["xy"][i : i + 2]
                yaw = degrees(atan2((b[1] - a[1]) * sy, (b[0] - a[0]) * sx))
                t = Place(*a, yaw)
                if hypot((b[1] - a[1]) * sy, (b[0] - a[0]) * sx) < 22:
                    continue
                for s in range(-3, 4):
                    t.block(13, s * 1.43, 6.305, 3.8, 0.66, 0.014, "ivory")
    for x, y, heading, name in [
        (523, 691, -18, "CROWN ARCADE"),
        (586, 682, 162, "THE QUAYS"),
        (318, 652, 14, "CLOCK SQUARE"),
        (461, 901, -16, "AIRPORT"),
        (1068, 795, -24, "RIVERCREST"),
        (1221, 397, 0, "MOONBUS"),
    ]:
        turnout(Place(x, y, heading), name)


def specialty():
    # The large arches and terraces are split at ground level to create actual passages.
    scene.set("Rivercrest - Grand Arcade", solid=True)
    t = Place(1126, 751)
    t.block(0, 0, 5.97, 176, 36, 0.38, "pave")
    for k in [-3, -2, -1, 1, 2, 3]:
        e = k * 24
        bay = t.from_here(e, 0)
        bay.entry(6.35, 23.9, 30, 7.8, "copper", 7)
        bay.block(0, 0, 14, 23.9, 30, 7, "cream")
        for sign in (-1, 1):
            bay.post(10 * sign, 15, 6.35, 1.12, 17, "honey")
            bay.post(10 * sign, 15, 23, 1.63, 4.3, "azure", 0.01, 8)
        for j in range(5):
            bay.block(-8 + 4 * j, 15.12, 15, 2.6, 0.28, 4.5, "window")
        for j in (-7, 7):
            bay.block(j, -4, 6.35, 1.4, 1.5, 2.52, "red" if k % 2 else "lapis")
            bay.block(j, -3.20, 7.31, 1.22, 0.12, 0.93, "neon")
    # A clear central entry under a scalloped seafront marquee.
    t.block(0, 0, 20.95, 172, 31, 1.1, "honey")
    for n in range(24):
        a = pi * n / 24
        b = pi * (n + 1) / 24
        t.rod((15 * cos(a), 16, 20 + 15 * sin(a)), (15 * cos(b), 16, 20 + 15 * sin(b)), 1.46, "red")
        t.post(15 * cos(a), 17.42, 20 + 15 * sin(a), 0.46, 0.82, "goldlit", n=6)
    t.block(0, 16.74, 17, 53, 0.72, 4.22, "ink")
    t.sign("RIVERCREST", 0, 17.23, 19.1, 3.06, zone="Park", ink="goldlit", far=390)
    scene.action("arcade", "Rivercrest Grand Arcade", t.p(0, 6, 6.4), 6, "stamp", "P")
    # Striped tents along the beach.
    for j in range(15):
        q = Place(1102 + j * 7.5, 835 - 3.05 * j, -21)
        if not inpoly(q.x, q.y, coasts["East"]):
            continue
        q.block(0, 0, 6.05, 4.4, 4.1, 2.8, "white")
        c = ["red", "aqua", "gold", "azure"][j % 4]
        for k in range(5):
            q.block((k - 2) * 0.82, 2.08, 6.23, 0.42, 0.1, 2.68, c)
        q.block(0, 0, 8.91, 4.8, 4.56, 0.35, c)
    # Friendly witness in an otherwise hostile port.
    scene.set("Calderwick - Ferry Gate Market", solid=True)
    t = Place(243, 382)
    t.block(0, 0, 5.97, 32, 16, 0.36, "pave")
    t.entry(6.33, 30, 15, 6, "brick", 6)
    t.block(0, 0, 12.33, 31, 16, 0.49, "roof")
    t.block(0, -3.7, 6.33, 16, 2, 1.1, "tan")
    t.sign("FERRY GATE MARKET", 0, 7.75, 11.1, 0.91, zone="Market")
    for i in range(9):
        t.post((i - 4) * 1.3, -3.7, 7.43, 0.47, 0.3, "leaf" if i % 2 else "red", n=7)
    scene.action("mags", "Mags at Ferry Gate", t.p(0, 0, 6.33), 4, "stamp", "C")
    # A ground-level public market below curved planted terraces.
    scene.set("Meridian - Canal Market", solid=True)
    t = Place(1165, 345)
    t.post(0, 0, 5.8, 47, 0.54, "chrome", n=44)
    for i in range(8):
        a = i * pi / 4
        e = 34 * cos(a)
        d = 34 * sin(a)
        t.post(e, d, 6.34, 1.28, 10, "white")
        t.post(e, d, 6.33, 1.39, 1.86, "aqua")
    for j in range(6):
        h = 16.3 + j * 9.8
        r = 49 - j * 3.9
        t.post(0, 0, h, r, 1.43, "white", n=40)
        t.post(0, 0, h + 1.43, r - 1.4, 0.97, "leaf", n=40)
        t.post(0, 0, h + 2.4, r - 6, 7.4, "lapis", n=32)
        ringline(t.x, t.y, h + 0.75, r, 0.34, 0.35, "neon")
        with scene.draw(solid=False, stream=True):
            for i in range(25):
                a = i * 2 * pi / 25
                t.post((r - 3) * cos(a), (r - 3) * sin(a), h + 2.4, 0.9, 2, "tree", 0.48, 6)
    for k in (-1, 0, 1):
        t.block(k * 10, -4, 6.36, 7, 1.8, 1.1, "ink")
        t.block(k * 10, -4, 7.44, 7.13, 1.96, 0.12, "neon")
        t.block(k * 10, -5, 9.5, 7.3, 2.4, 0.29, "white")
    t.block(0, -5.51, 10.2, 32, 0.64, 3.54, "ink")
    t.sign("CANAL MARKET", 0, -5.1, 12.02, 1.61, zone="Meridian", ink="neon", far=190)
    scene.action("canal", "Canal Market stamp", t.p(0, 0, 6.38), 5.4, "stamp", "M")
    for s in (-1, 1):
        scene.lamp(*t.p(12 * s, -1, 12), 5600, 6600, 13, 75)
    scene.action("square", "Bellford town stamp", (311, 640, 6.33), 7, "stamp", "B")
    # Route signs at the decisions which cannot be read from the skyline.
    for x, y, txt, rot in [
        (785, 486, "MILL    /    FREE FERRY", 80),
        (835, 494, "BELLFORD  >  FERRY", 32),
        (894, 495, "EAST BRIDGE", -92),
        (1109, 424, "<   MERIDIAN     PARK   >", -91),
        (637, 574, "ARCADE    /    CLOCK", 90),
        (617, 668, "ARCADE     /     QUAYS", 0),
        (851, 705, "WHEEL    /    PIER", -92),
        (447, 879, "AIRPORT", 0),
        (290, 425, "CALDERWICK", 180),
        (1073, 315, "CANAL MARKET", 90),
    ]:
        q = Place(x, y, rot - 180)
        for e in (-2, 2):
            q.post(e, 0, 6, 0.1, 3.7, "night")
        q.block(0, 0, 8.3, 5.3, 0.15, 1.04, "ink")
        for yaw in (0, 180):
            q.sign(
                txt,
                0,
                0.108 if yaw == 0 else -0.108,
                8.82,
                min(0.35, 5.5 / len(txt)),
                yaw,
                "Ways",
                "milk",
                120,
            )
    # Proposed camera positions are not game teleports.
    # A 3:2 orthographic composition reproduces the drawing frame at ground
    # level without moving a vertex. Tall silhouettes keep their physical height.
    pitch = asin((2640 / 1.5) / 2080)
    scene.vistas.extend(
        [
            dict(
                name="Aerial - airport edition",
                at=[round(-360000 * cos(pitch)), 0, round(600 + 360000 * sin(pitch))],
                rotation=[-degrees(pitch), 0, 0],
                ortho_cm=264000,
            ),
            dict(name="Southern approach", at=[-389000, 0, 421000], rotation=[-46.65, 0, 0], fov=31.5),
            dict(name="Meridian - waterfront", at=ue(1060, 388, 22), rotation=[10, 33, 0]),
            dict(name="Calderwick - Brass Docks", at=ue(90, 326, 32), rotation=[5, 33, 0]),
            dict(name="Rivercrest - beach", at=ue(1150, 810, 14), rotation=[7, -23, 0]),
        ]
    )


def along(path, fraction):
    lens = [hypot((q[0] - p[0]) * sx, (q[1] - p[1]) * sy, q[2] - p[2]) for p, q in zip(path, path[1:])]
    d = sum(lens) * fraction
    for p, q, ln in zip(path, path[1:], lens):
        if d < ln:
            return tuple(x + (y - x) * d / ln for x, y in zip(p, q))
        d -= ln
    return path[-1]


def vehicles():
    scene.set("Traffic - sightlines")

    def lane(rid, raise_m=0):
        r = routes[rid]
        return [(x, y, z + raise_m) for (x, y), z in zip(r["xy"], r["zs"])]

    def on_path(name, path, phase, period, loop=True):
        x, y, z = along(path, phase)
        ctx = scene.moving(
            name, (x, y, z), "route", line=[ue(*p) for p in path], phase=phase, period=period, loop=loop
        )
        return ctx, Place(x, y), z

    # Dedicated visual lanes clear of the occupied terminal approaches. They do not
    # grant a flight ticket or permit a landing.
    rings = []
    for j in range(2):
        rings.append(
            [
                (
                    1214 + (208 + 16 * j) * cos(i * pi / 64),
                    190 + (153 + 12 * j) * sin(i * pi / 64),
                    148 + j * 37 + 15 * cos(i * pi / 32),
                )
                for i in range(129)
            ]
        )
    rings.append(
        [
            (1228 + 146 * cos(i * pi / 64), 181 + 112 * sin(i * pi / 64), 258 + 5 * sin(i * pi / 16))
            for i in range(129)
        ]
    )
    for k, r in enumerate(rings):
        for i in range(6):
            ctx, t, z = on_path(f"Air{k}_{i}", r, (i + 0.09 * k) / 6, 62 + 8 * k)
            with ctx:
                c = "gold" if i % 2 == 0 else "white"
                t.block(0, 0, z, 6.6, 2.94, 0.84, c)
                t.block(-0.4, 0, z + 0.79, 4.22, 2.63, 0.93, "ink")
                t.block(-0.4, 0, z + 1.7, 3.45, 2.54, 0.18, c)
                t.block(0.85, 0, z - 0.2, 3.94, 2.77, 0.31, "aqua")
                for s in (-1, 1):
                    t.block(-0.48, s * 1.54, z + 0.43, 5.8, 0.16, 0.19, "neon")
                    t.block(3.31, s * 0.85, z + 0.61, 0.13, 0.59, 0.24, "goldlit")
                    for e in (-2.11, 2.11):
                        t.post(e, s * 1.75, z - 0.18, 0.82, 0.34, "ink", n=10)
                        t.post(e, s * 1.75, z - 0.22, 0.69, 0.086, "neon", n=10)
                if i % 2 == 0:
                    t.block(0, 0, z + 1.88, 0.96, 0.56, 0.33, "goldlit")
    # Display road traffic. Parked buses stay in pull-ins and the moving models
    # are visual only, so an unreviewed transit service never takes over a pawn.
    for idx, (x, y, a) in enumerate(
        [(520, 692, -20), (411, 771, -61), (607, 676, 162), (342, 661, 23), (317, 918, -5)]
    ):
        t = Place(x, y, a)
        for wheel in (-3.67, 3.67):
            for side in (-1, 1):
                t.rod((wheel, side * 1.1, 6.84), (wheel, side * 1.33, 6.84), 0.55, "black")
                t.rod((wheel, side * 1.33, 6.84), (wheel, side * 1.37, 6.84), 0.28, "cream")
        t.block(0, 0, 7, 10.33, 2.55, 3.86, "red")
        for h in [7.83, 9.57]:
            t.block(0, 0, h, 10.37, 2.61, 1.09, "ink")
            for i in range(9):
                t.block(i * 1.24 - 5, 0, h, 0.086, 2.67, 1.1, "red")
        t.block(0, 0, 10.88, 10.15, 2.43, 0.20, "cream")
        t.block(5.22, 0, 9, 0.17, 2.55, 0.47, "black")
        t.sign("7  AIRPORT" if idx % 2 else "2  CENTRE", 5.33, 0, 9.24, 0.24, -90, "Bus", "goldlit", 64)
    rail = lane("T01", 0.67)
    # Each carriage gets its own pivot, but all follow the same timed line.
    for i in range(5):
        ctx, t, z = on_path("Viaduct" + str(i), rail, 0.58 + i * 0.012, 89, False)
        with ctx:
            t.block(0, 0, z, 18, 3.38, 3.05, "white")
            t.block(0, 0, z + 0.67, 18.04, 3.49, 1.77, "ink")
            t.block(0, 0, z + 2.44, 18.09, 3.5, 0.96, "red")
            for k in range(10):
                t.block(k * 1.89 - 8.5, 0, z + 0.72, 0.1, 3.54, 1.8, "white")
    railcars = [(x, y, z + 1.72) for x, y, z in scene.routes["coaster"]]
    for j in range(6):
        ctx, t, z = on_path("Summit" + str(j), railcars, 0.31 + 0.002 * j, 83)
        with ctx:
            t.block(0, 0, z, 2.41, 3.7, 1.5, "gold")
            t.block(0, 0, z + 1.5, 2.09, 3.49, 0.91, "red")
    # Type-specific regional props remain visible from the opposite banks.
    for i, (x, y) in enumerate([(666, 470), (958, 505), (654, 808), (787, 740), (1310, 898), (157, 310)]):
        disk(x, y, 0.45, 8.8, 2.3, "white", 11, 8, 0.42)
        tube((x, y, 2.7), (x, y, 19), 0.21, "ink")
        face([(x, y, 18), (x, y, 3.3), (x - 4.65, y, 3.3)], "ivory")
        face([(x + 0.35, y, 15), (x + 0.35, y, 3.3), (x + 3.73, y, 3.3)], "orange" if i % 2 else "azure")


def build():
    streets()
    specialty()
    vehicles()
