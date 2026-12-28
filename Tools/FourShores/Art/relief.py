"""Sculpted basalt, lava channels, headlands, cliff stacks and the estuary viaduct.

This is geometry at the source positions. It does not use the reference as a
texture. Small rocks and vapour own no collision, and use separate random streams
so revisions here leave shop placements, roads and tree seeds stable.
"""

from math import atan2, cos, degrees, hypot, pi, sin
from random import Random
from buildings import Place
from draw import box, disk, face, tube, string, offset, blocks_street, scene, inpoly, distseg, reserved
from layout import coasts, sx, sy, routes

rng = Random(91023)


def basalt(x, y, r, h, aspect, hero=False):
    rings = []
    n = 72 if hero else 22
    cuts = [rng.uniform(0.81, 1.15) for j in range(n)]
    origin = rng.random() * pi
    for band, (k, height) in enumerate(
        ((1.0, -0.025), (0.81, 0.159), (0.62, 0.39), (0.41, 0.69), (0.26, 0.89), (0.16, 1.0))
    ):
        row = []
        for j in range(n):
            a = 2 * pi * j / n + origin + 0.012 * band
            q = 1.0 + (0.067 * cos(5 * a) + 0.061 * sin(8 * a)) * (1.0 - band * 0.075)
            radius = r * k * q * cuts[j]
            z = 6 + h * (height + rng.uniform(-0.025, 0.025))
            row.append((*offset(x, y, radius * cos(a), aspect * radius * sin(a)), z))
        rings.append(row)
        if not band:
            continue
        for j in range(n):
            a, b = rings[-2][j - 1], rings[-2][j]
            d, c = row[j - 1], row[j]
            colour = rng.choice(["ash", "charcoal", "shale", "roof", "slate", "ash", "ash"])
            face([a, b, c], colour, up=1)
            face([a, c, d], colour if cuts[j] < 1 else "ash", up=1)
    for j in range(n):
        face([rings[-1][j - 1], rings[-1][j], (x, y, 6 + h * 0.935)], "lava" if hero else "ash", up=1)
    if not hero:
        return
    with scene.draw(solid=False, kind="light"):
        for j, steps in [(4, 4), (13, 3), (26, 5), (42, 3), (54, 4), (62, 5)]:
            path = [(x, y, 6 + h * 0.98)]
            for band in range(5, 5 - steps - 1, -1):
                a, b, c = rings[band][j % n]
                path.append((a, b, c + 1.65))
                j += rng.choice([-1, 0, 0, 1])
            string(path, 2.85, "lava", 6)
            string([(a, b, c + 2.4) for a, b, c in path], 0.83, "goldlit", 5)
        for i in range(16):
            a = i * pi / 8
            disk(
                *offset(x, y, 17 * cos(a), 10 * sin(a)),
                6 + h * 0.982,
                2.3,
                rng.uniform(2, 8),
                "orange",
                0.13,
                5,
            )


def cloud(x, y, z, size, number, tint):
    with scene.draw(label="Calderwick - rising vapour", solid=False, material="Vapour"):
        for k in range(number):
            t = k / max(1, number - 1)
            r = size * (0.52 + 1.26 * t)
            cx, cy = offset(
                x, y, size * (t * 6.1 + sin(t * 4.7) * 0.34), size * (t * 0.97 + 0.26 * sin(t * 7.1))
            )
            bottom = z + size * (3.05 * t + 0.36 * sin(t * pi))
            disk(cx, cy, bottom, 0.17, r * 0.71, tint, r * 0.9, 9, 0.86)
            disk(cx, cy, bottom + r * 0.71, r * 0.9, r * 0.87, tint, 0.15, 9, 0.86)


def crown():
    for x, y, r, h in [
        (231, 80, 97, 66),
        (281, 85, 125, 94),
        (491, 59, 131, 98),
        (549, 76, 104, 71),
        (327, 78, 147, 132),
    ]:
        basalt(x, y, r, h, 0.51)
    basalt(381, 63, 205, 167, 0.49, True)
    cloud(377, 63, 176, 19, 7, "stone")
    cloud(401, 57, 171, 13, 6, "ash")
    cloud(357, 59, 166, 14, 7, "shade")


def shoreline():
    # Keep the navigable ferry, piers and the open sandy beach free.
    for label, shape in coasts.items():
        scene.set("Tidal ledges - " + label, solid=False)
        for i, (x, y) in enumerate(shape):
            ax, ay = shape[i - 1]
            size = hypot(sx * (x - ax), sy * (y - ay))
            if size < 7 or (x == ax and x in (0, 1536)) or y == ay == 0:
                continue
            yaw = degrees(atan2(sy * (y - ay), sx * (x - ax)))
            count = max(1, round(size / 11))
            for j in range(count):
                f = (j + rng.uniform(0.22, 0.78)) / count
                px = ax + (x - ax) * f
                py = ay + (y - ay) * f
                if (
                    1043 < px < 1454
                    and 740 < py < 885
                    or 615 < px < 667
                    and 540 < py < 600
                    or 783 < px < 880
                    and 505 < py < 544
                    or 55 < px < 214
                    and 220 < py < 356
                    or blocks_street(px, py, 7)
                ):
                    continue
                if label == "Mill Island" and rng.random() < 0.5:
                    continue
                t = Place(px, py, yaw)
                s = rng.uniform(3.6, 9)
                alt = rng.uniform(3.8, 7.3)
                a, b, _ = t.p(0, rng.uniform(-2.0, 2.0))
                disk(
                    a,
                    b,
                    -0.64,
                    s,
                    alt,
                    rng.choice(["stone", "shale", "slate"]),
                    s * rng.uniform(0.19, 0.82),
                    6,
                    0.68,
                )
                if alt > 6.4:
                    disk(a, b, alt - 0.67, s * 0.36, 0.64, "embankment", s * 0.19, 6, 0.7)
                # Staggered foam streaks, not one uniformly white coastline.
                for side in (-1, 1):
                    ee = rng.uniform(7.2, 10.0)
                    a, b, _ = t.p(0, side * ee)
                    if inpoly(a, b, shape):
                        continue
                    t.block(0, ee * side, 0.328, s * 1.43, rng.uniform(0.14, 0.75), 0.038, "mist")
                    t.block(1.2, (ee + 2.76) * side, 0.335, s * 0.81, 0.23, 0.028, "tide")


def viaduct():
    scene.set("Viaduct - masonry silhouettes", solid=True)
    route = routes["T01"]
    for k, ((x, y), (u, v)) in enumerate(zip(route["xy"], route["xy"][1:])):
        a, b = route["zs"][k : k + 2]
        if min(a, b) < 10:
            continue
        distance = hypot((u - x) * sx, (v - y) * sy)
        t = Place(x, y, degrees(atan2((v - y) * sy, (u - x) * sx)))
        bays = max(1, round(distance / 30))
        pitch = distance / bays
        for j in range(bays):
            for side in (-1, 1):
                line = []
                for step in range(13):
                    f = step / 12
                    px = pitch * (j + f)
                    z = a + (b - a) * (j + f) / bays - 3.56 - 5.84 * (2 * f - 1) ** 2
                    line.append(t.p(px, side * 4.87, z))
                # Intrados is open over the estuary between stone piers.
                string(line, 1.07, "cream", 5)
                with scene.draw(solid=False):
                    for p, q in zip(line, line[1:]):
                        face([p, q, (q[0], q[1], q[2] + 1.37), (p[0], p[1], p[2] + 1.37)], "pave")
                    t.rod(
                        (pitch * j, side * 6.03, a + (b - a) * j / bays + 0.67),
                        (pitch * (j + 1), side * 6.03, a + (b - a) * (j + 1) / bays + 0.67),
                        0.33,
                        "honey",
                    )
                    t.post(
                        pitch * j, side * 6.03, a + (b - a) * j / bays + 0.31, 0.34, 1.21, "cream", n=6
                    )


def margin():
    # Detached scenery on the far side of the playable northern and lateral edges.
    # It cannot own a service or project a player's marker beyond the atlas.
    scene.set("Far hills - watershed", solid=False)
    for row in range(3):
        for i in range(26):
            x = -60 + 66 * i + rng.uniform(-16, 16)
            y = -82 - 96 * row + rng.uniform(-18, 18)
            r = rng.uniform(96, 173)
            h = rng.uniform(56, 91) * (1 + row * 0.6)
            if 806 < x < 952:
                h *= 0.51
            disk(x, y, -6, r, h * 0.62, "shade", r * 0.63, 9, 0.67)
            disk(
                x,
                y,
                h * 0.62 - 6,
                r * 0.63,
                h * 0.38,
                "embankment" if row < 2 else "rock",
                r * 0.108,
                9,
                0.67,
            )
            if row == 0:
                for n in range(7):
                    a, b = offset(x, y, r * rng.uniform(-0.48, 0.48), r * 0.39)
                    disk(a, b, h * 0.51, 6, rng.uniform(14, 25), "pine", 0, 6)
    for j in range(13):
        y = 96 + 54 * j
        for x in (-62, 1603):
            if (x < 0 and 206 < y < 381) or (x > 1536 and y < 467):
                continue
            disk(x, y, -5, 88, rng.uniform(30, 120), "shade", 14, 9, 0.89)
    shoreline()
    viaduct()
