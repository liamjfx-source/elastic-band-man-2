"""The coastal airfield, clock, football ground, estates and industrial skyline."""

from math import sin, cos, pi, atan2, degrees, radians
from layout import sx, sy, coasts, routes, landmarks, length, coords, ue
from surfaces import scene
from draw import (
    rng,
    trace,
    box,
    disk,
    face,
    ringline,
    road,
    minus,
    mul,
    aplus,
    string,
    tube,
    clear,
    inpoly,
    tree,
    spire,
    terrace,
    cottage,
    upright,
    smooth,
    blocks_street,
    offset,
)


def build():
    scene.set("05 - Bellford - regional airport", solid=True)
    run = routes["A01"]["xy"]
    yaw = degrees(atan2((run[1][1] - run[0][1]) * sy, (run[1][0] - run[0][0]) * sx))
    for i in range(2):
        (x, y), (a, b) = run[:: 1 if i == 0 else -1]
        for j in (-9, -5, 0, 5, 9):
            box(
                x + (a - x) * 0.022 - j * sin(radians(yaw)) / sx,
                y + (b - y) * 0.022 + j * cos(radians(yaw)) / sy,
                6.304,
                17,
                2.5,
                0.023,
                "white",
                yaw,
            )
    box(355, 942, 6.08, 209, 54, 0.13, "pave", 6)
    disk(324, 933, 6, 6, 24, "ivory", 4, 10)
    disk(324, 933, 30, 10, 6, "ink", 11, 10)
    disk(324, 933, 36, 11, 1.5, "white")
    for h in (12, 21, 29):
        disk(324, 933, h, 6.1, 1.6, "red")

    def plane(x, y, z):
        tube((x - 15, y, z), (x + 14, y, z), 3.2, "white", 10)
        tube((x - 17, y, z), (x - 10, y, z), 2.25, "ink", 10)
        box(x + 1, y, z, 5.3, 40, 1.4, "chrome")
        box(x + 12, y, z + 0.9, 3.6, 16, 1.25, "aqua")
        box(x + 13, y, z + 2.2, 6, 1.8, 6.6, "azure")
        for s in (-1, 1):
            box(x - 1, y + s * 4, z - 0.4, 9, 3.4, 3.4, "azure")
            box(x, y + s * 2, 6.4, 1.4, 1.4, z - 6.1, "black")

    plane(372, 943, 10.8)
    scene.set("06 - Bellford - clock", solid=True)
    box(300, 606, 13, 240, 49, 21, "honey")
    box(300, 606, 34, 245, 47, 5, "roof")
    for i in range(15):
        box(237 + 9 * i, 618.5, 15, 5, 1, 12, "window")
    for x in [235, 274, 343, 365]:
        box(x, 609, 6, 13, 20, 38, "cream")
        disk(x, 609, 44, 10, 12, "roof", 0, 4, 1, a=pi / 4)
    box(311, 625, 6, 29, 29, 72, "honey")
    for z in [11, 33, 49, 74, 78]:
        box(311, 625, z, 33, 33, 2, "cream")
    disk(311, 625, 80, 20, 23, "roof", 1, 4, 1, a=pi / 4)
    for dirx, diry in [(0, 1), (1, 0), (0, -1), (-1, 0)]:
        cx = 311 + dirx * 14.6 / sx
        cy = 625 + diry * 14.6 / sy
        tube((cx, cy, 63), (cx + dirx * 0.55, cy + diry * 0.55, 63), 8.3, "ivory", 20)
        tube(
            (cx + dirx * 0.85, cy + diry * 0.85, 63), (cx + dirx * 0.85, cy + diry * 0.85, 69), 0.86, "black"
        )
        tube(
            (cx + dirx * 0.85, cy + diry * 0.85, 63),
            (cx + dirx * 0.85 + diry * 2.6, cy + diry * 0.85 + dirx * 2.6, 61),
            0.83,
            "black",
        )
    scene.set("06 - Bellford - terraces and parks", solid=True)
    for i in range(16):
        y = 466 + i * 28
        for j in range(43):
            x = 13 + 16 * j + (i % 2) * 5
            if ((x - 308) / 403) ** 2 + ((y - 615) / 195) ** 2 > 1 and not (
                280 < x < 470
                and 680 < y < 899
                or 15 < x < 138
                and 770 < y < 892
                or 140 < x < 395
                and 855 < y < 899
            ):
                continue
            if (
                min(
                    ((x - 100) / 93) ** 2 + ((y - 539) / 47) ** 2,
                    ((x - 212) / 121) ** 2 + ((y - 800) / 66) ** 2,
                )
                < 1
            ):
                continue
            if (
                207 < x < 384
                and 579 < y < 638
                or 380 < x < 532
                and 604 < y < 675
                or 525 < x < 669
                and 684 < y < 772
                or 450 < x < 526
                and 502 < y < 539
            ):
                continue
            if clear(x, y, 8.5, "West"):
                cottage(
                    x,
                    y,
                    24,
                    23,
                    rng.choice([9, 11, 14, 17]),
                    rng.choice(["tile", "tan", "rust", "copper", "cream"]),
                    9 * sin(x / 120) + 8,
                )
    box(101, 538, 6, 117, 81, 0.52, "emerald")
    for sign in (-1, 1):
        box(101 + sign * 37, 538, 6, 18, 93, 12, "ivory")
        box(101, 538 + sign * 23, 6, 149, 16, 14, "ivory")
        box(101, 538 + sign * 23, 20, 151, 18, 1, "slate")
        box(101 + sign * 30.5, 538, 6.56, 0.8, 72, 0.12, "white")
        box(101, 538 + sign * 17.7, 6.56, 105, 0.8, 0.12, "white")
    box(101, 538, 6.56, 0.8, 72, 0.12, "white")
    ringline(101, 538, 6.6, 10, 1, 0.15, "white", n=20)
    disk(227, 800, 6, 151, 0.16, "embankment", ell=0.62, n=36)
    disk(245, 836, 6.2, 59, 0.5, "ripple", ell=0.58, n=22)
    disk(264, 815, 6.24, 14, 7, "ivory", n=8)
    disk(264, 815, 13.24, 19, 10, "roof", 1, n=8)
    scene.set("08 - Calderwick - Crater and Crown Fell", solid=True)
    for x, y, r, h in [
        (231, 80, 97, 66),
        (281, 85, 125, 94),
        (491, 59, 131, 98),
        (549, 76, 104, 71),
        (327, 78, 147, 132),
        (381, 63, 216, 175),
    ]:
        disk(x, y, 6, r, h, "ash", r * 0.18, n=11, ell=0.51)
    disk(381, 63, 181, 39, 4, "lava", 24, 11, 0.51)
    for i in (0, 0.83, 2.89):
        pts = [
            (
                381 + (19 + 9 * j) * cos(i + j * 0.065),
                63 + (9 + 4.36 * j) * sin(i + j * 0.095),
                186 - 15.9 * j,
            )
            for j in range(11)
        ]
        string(pts, 3.8, "lava")
    for x, y, r, h in [(404, 123, 11, 23), (436, 121, 19, 32), (476, 117, 17, 35), (508, 122, 10, 20)]:
        box(x, y, 6, r * 3, r * 2.2, h, "ivory")
        box(x, y, 6 + h * 0.65, r * 3 + 0.4, r * 2.2 + 0.4, 3, "lapis")
        disk(x, y, 6 + h, r, 3, "pave", n=14)
        disk(x, y, 9 + h, r * 0.94, 6, "chrome", r * 0.69, 14)
        disk(x, y, 15 + h, r * 0.69, 4, "chrome", r * 0.14, 14)
    box(453, 120, 6, 198, 21, 14, "cream")
    scene.set("08 - Calderwick - Works, labs and mills", solid=True)
    for i in range(8):
        for j in range(15):
            x = 54 + 34 * j + (i % 2) * 8
            y = 135 + 28 * i
            if (
                (y < 150 and x < 198)
                or 241 < x < 364
                and 157 < y < 223
                or y < 155
                and x > 319
                or x > 380
                and y > 300
                or not clear(x, y, 14, "West")
            ):
                continue
            cottage(x, y, 48, 38, rng.randint(15, 33), rng.choice(["brick", "rust", "tile", "copper"]), -6)
            if rng.random() < 0.34:
                h = rng.randint(35, 67)
                disk(x + 9, y - 8, 6, 5, h, "rust", 3.5, 7)
                disk(x + 9, y - 8, 5 + h, 4.2, 3, "black", n=7)
    for p in ["C01", "C02", "C03", "C04", "C05", "C06", "C07", "C11"]:
        l = landmarks[p]
        x, y = l["foot_xy"]
        h = l["height_guide_m"]
        if p == "C01":
            continue
        cottage(x, y, 49, 35, h, "brick" if p != "C06" else "ivory", -11)
        for j in (-1, 1):
            box(x + j * 11, y + 8, 6, 6, 9, h + 5, "copper", -11)
    for x, y, r in [(275, 181, 13), (303, 182, 25), (329, 192, 14)]:
        disk(x, y, 6, r, 63, "charcoal", n=16)
        disk(x, y, 22, r + 0.6, 39, "emerald", n=16)
        disk(x, y, 63, r + 2.5, 6, "slate", n=16)
        disk(x, y, 69, r, 7, "stone", r * 0.19, 16)
        for k in range(9):
            a = 2 * pi * k / 9
            box(x + (r + 0.5) * cos(a) / sx, y + (r + 0.5) * sin(a) / sy, 8, 2.3, 2.3, 58, "charcoal")
        disk(x, y, 37, r + 1, 3, "acid", n=16)
    for x, y in [(531, 190), (566, 184), (603, 193)]:
        disk(x, y, 6, 24, 27, "stone", 15, 16)
        disk(x, y, 33, 15, 19, "pave", 16, 16)
        disk(x, y, 52, 16, 12, "ivory", 20, 16)
        disk(x, y, 64, 17, 0.2, "black", n=16)
    for x, y in [(533, 268), (576, 263), (603, 248)]:
        disk(x, y, 6, 34, 0.36, "acid", n=24, ell=0.59)
        ringline(x, y, 6, 34, 3.3, 3.1, "slate", 0.59, 24)
    for x, y in [
        (108, 198),
        (147, 193),
        (185, 189),
        (266, 259),
        (396, 226),
        (418, 224),
        (417, 262),
        (143, 251),
    ]:
        h = rng.randint(48, 79)
        disk(x, y, 6, 8, h, "rust", 5.5, 9)
        disk(x, y, h + 2, 6, 5, "black", n=9)
    for x, y in [(162, 276), (207, 315), (70, 249)]:
        disk(x, y, 4, 5, 41, "gold", n=8)
        tube((x, y, 43), (x - 22, y + 9, 66), 2.7, "gold")
        tube((x - 22, y + 9, 66), (x - 22, y + 9, 20), 0.68, "black")
        box(x, y, 36, 17, 9, 9, "honey")
    for x, y in [(68, 295), (153, 333), (40, 275)]:
        disk(x, y, 0.5, 37, 6, "ink", 46, n=9, ell=0.28)
        box(x - 8, y, 6, 24, 16, 8, "white")
        box(x + 6, y, 6, 13, 14, 7, "red")
    # The high-tech city is composed from illuminated bands around smooth, tapered buildings.
