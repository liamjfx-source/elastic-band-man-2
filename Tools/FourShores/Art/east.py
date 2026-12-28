"""Halo, high-tech towers, waterfront, coaster ridge, wheel, flumes and woods."""

from math import sin, cos, pi, atan2, degrees, sqrt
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
    scene.set("09 - Meridian Spires - Crystal towers", solid=True)
    for x, y, r, h in [
        (1162, 157, 25, 234),
        (1209, 171, 30, 333),
        (1233, 167, 18, 279),
        (1269, 165, 26, 312),
        (1292, 179, 18, 201),
        (1107, 166, 16, 189),
        (1146, 172, 13, 154),
        (1076, 187, 18, 175),
        (1350, 172, 15, 162),
        (1388, 189, 19, 187),
        (1012, 166, 13, 91),
        (1024, 221, 15, 123),
        (1458, 216, 14, 118),
        (1255, 263, 15, 107),
        (965, 188, 12, 96),
        (929, 146, 14, 82),
        (899, 139, 17, 56),
        (1494, 120, 16, 83),
    ]:
        spire(x, y, r, h)
    scene.set("09 - Meridian Spires - Halo Line", solid=True)
    cx, cy = 1214, 190
    ringline(cx, cy, 216, 299, 32, 6, "chrome", n=96)
    for r, z, col in [
        (281, 221, "aqua"),
        (315, 218, "seaGlass"),
        (311, 222, "white"),
        (304, 222, "leaf"),
        (289, 222, "lapis"),
    ]:
        ringline(cx, cy, z, r, 4, 2, col, n=96)
    for j in range(12):
        a = 2 * pi * j / 12
        x = cx + 299 * cos(a) / sx
        y = cy + 299 * sin(a) / sy
        disk(x, y, 6, 9, 211, "chrome", 5.5, 10)
        tube((x, y, 160), (x + 21 * sin(a), y - 18 * cos(a), 216), 3.4, "white")
        tube((x, y, 160), (x - 21 * sin(a), y + 18 * cos(a), 216), 3.4, "white")
    for j in range(54):
        a = 2 * pi * j / 54
        disk(cx + 304 * cos(a) / sx, cy + 304 * sin(a) / sy, 224, 3.25, 5.2, "leaf", 1, n=5)
    scene.set("09 - Meridian Spires - gardens, quays and air taxis", solid=True)
    scene.set("Meridian garden terraces", solid=True)
    for x, y, r, n in [
        (1165, 345, 61, 5),
        (1326, 160, 39, 9),
        (1266, 284, 34, 3),
        (1080, 249, 27, 1),
        (1116, 273, 26, 2),
        (1172, 235, 35, 4),
        (1362, 242, 27, 4),
        (1399, 219, 42, 5),
        (1301, 378, 22, 3),
        (1466, 281, 31, 3),
        (1379, 376, 17, 2),
        (1452, 159, 33, 3),
        (990, 247, 31, 3),
        (973, 144, 26, 2),
        (1066, 214, 20, 3),
        (1263, 232, 19, 3),
        (1489, 192, 16, 4),
        (1108, 376, 28, 2),
    ]:
        terrace(x, y, r, n)
    disk(1396, 315, 0, 33, 8, "ivory", n=24)
    disk(1396, 315, 8, 15, 32, "azure", 14, n=16)
    disk(1396, 315, 40, 29, 2, "white", n=16)
    ringline(1396, 315, 42, 22, 3, 1, "gold")
    for x, y in [(1391, 290), (1410, 275), (1393, 348), (1346, 340), (1442, 319)]:
        disk(x, y, 0.4, 12, 4, "white", 15, 8, 0.35)
        box(x, y, 4, 12, 6, 3, "ink")
    scene.set("10 - Rivercrest - Wheel, pinnacles and seaside gardens", solid=True)
    for y in (637, 644):
        with scene.draw(solid=False):
            upright(1056, y, 68, 57, 2.1, "white", 52)
            upright(1056, y, 68, 43, 1.1, "ivory", 52)
        for i in (-1, 1):
            tube((1056 + i * 18, y, 6), (1056, y, 68), 2.1, "white")
    for j in range(22):
        ang = j * 2 * pi / 22
        x = 1056 + 57 * cos(ang) / sx
        z = 68 + 57 * sin(ang)
        with scene.moving("WheelSpokes" + str(j), (1056, 640, 68), "wheel", period=92.0):
            tube((1056, 640, 68), (x, 640, z), 0.73, "ivory", 5)
            tube((x, 637, z), (x, 644, z), 1.3, "white")
        with scene.moving("Cabin" + str(j), (x, 640, z), "gondola", period=92.0, center=ue(1056, 640, 68)):
            box(x, 640, z - 5, 6.5, 9.5, 5, "red" if j % 2 else "gold")
            box(x, 640, z - 3.8, 6.6, 9.6, 2.7, "glass")
    tube((1056, 632, 68), (1056, 650, 68), 5.6, "gold", 12)
    for x, y, h in [
        (1195, 611, 44),
        (1170, 617, 24),
        (1219, 617, 25),
        (1184, 601, 32),
        (1213, 601, 37),
        (1194, 624, 18),
    ]:
        disk(x, y, 6, 14, h, "cream", n=10)
        disk(x, y, h + 6, 16, h * 0.58, "lapis" if x % 2 else "azure", 0.4, 10)
        disk(x, y, h * 0.74 + 6, 14.3, 2, "gold", n=10)
        box(x, y, 6 + 1.58 * h, 2, 2, 5, "white")
        box(x + 2, y, 10 + 1.58 * h, 8, 1, 4, "pink")
    box(1195, 612, 6, 91, 38, 16, "pink")
    for x, y, r, level in [
        (980, 685, 47, 14),
        (960, 620, 26, 11),
        (1115, 669, 32, 13),
        (1265, 727, 33, 11),
        (1406, 872, 44, 12),
        (1453, 647, 27, 13),
        (1070, 678, 23, 10),
    ]:
        disk(x, y, 5, r, 4, "honey", n=20)
        disk(x, y, 9, r * 0.44, level, "gold", n=16)
        for j in range(20):
            aa = 2 * pi * j / 20
            bb = 2 * pi * (j + 1) / 20
            P = (x + r * cos(aa) / sx, y + r * sin(aa) / sy, level + 9)
            Q = (x + r * cos(bb) / sx, y + r * sin(bb) / sy, level + 9)
            face(
                [P, Q, (x, y, level + 9 + r * 0.57)],
                ("red" if x % 3 else "purple") if j % 2 else "white",
                up=1,
            )
            if j % 2 == 0:
                tube((P[0], P[1], 9), P, 0.97, "cream")
    scene.set("10 - Rivercrest - Red Summit and water park", solid=True)
    for x, y, r, h in [
        (1269, 488, 64, 42),
        (1316, 481, 95, 67),
        (1354, 482, 90, 98),
        (1385, 505, 77, 65),
        (1277, 529, 63, 48),
        (1210, 494, 58, 35),
    ]:
        disk(x, y, 6, r, h * 0.79, "stone", r * 0.51, 9, 0.72)
        disk(x, y, 6 + h * 0.79, r * 0.51, h * 0.21, "ivory" if h > 64 else "rock", r * 0.08, 9, 0.72)
    # Cross the cable terraces, skirt the rock outcrop, then dip back to the boarding house.
    controls = [
        (961, 586, 19),
        (968, 558, 54),
        (997, 544, 63),
        (1029, 563, 16),
        (1074, 555, 39),
        (1127, 511, 66),
        (1174, 488, 30),
        (1201, 468, 71),
        (1268, 448, 112),
        (1316, 457, 60),
        (1365, 441, 90),
        (1419, 470, 38),
        (1455, 477, 79),
        (1484, 505, 45),
        (1502, 559, 22),
        (1455, 567, 63),
        (1418, 535, 44),
        (1361, 541, 36),
        (1310, 530, 85),
        (1260, 554, 59),
        (1208, 545, 65),
        (1160, 565, 31),
        (1118, 578, 49),
        (1085, 560, 66),
        (1025, 585, 36),
        (985, 600, 16),
    ]
    ps = smooth(controls)
    scene.routes["coaster"] = ps
    for sign in [-1, 1]:
        string([(x, y + sign * 1.4, z) for x, y, z in ps], 1.44, "red")
    for j, (x, y, z) in enumerate(ps[:-1]):
        tube((x, y - 1.6, z - 0.3), (x, y + 1.6, z - 0.3), 0.72, "gold", 4)
        if j % 4 == 0:
            tube((x - 4, y, 6), (x, y, z), 1.42, "brick", 5)
            tube((x + 4, y, 6), (x, y, z), 1.42, "rust", 5)
    for x, y, r in [(1238, 658, 69), (1289, 669, 58), (1381, 696, 93), (1351, 633, 58), (1482, 612, 51)]:
        disk(x, y, 6, r, 1, "seaGlass", n=24, ell=0.57)
        ringline(x, y, 7, r, 3.5, 1, "ivory", 0.57, 24)
    for x, y, r, co in [
        (1339, 582, 37, "azure"),
        (1412, 595, 36, "magenta"),
        (1466, 576, 28, "gold"),
        (1295, 581, 28, "seaGlass"),
    ]:
        d = []
        for j in range(54):
            f = j / 53
            a = pi * f * 4
            xx = x + r * cos(a) / sx - 11 * f
            yy = y + r * sin(a) / sy + 60 * f
            z = 57 - f * 49
            d.append((xx, yy, z))
            if j % 9 == 0:
                tube((xx, yy, 6), (xx, yy, z), 1.8, "ivory")
        string(d, 4, co, n=7)
    disk(1381, 703, 7, 37, 13, "brick", 51, n=12, ell=0.39)
    disk(1381, 703, 20, 51, 2, "honey", n=12, ell=0.39)
    for i in (-1, 0, 1):
        x = 1381 + i * 14
        z = 61 - abs(i) * 15
        tube((x, 703, 20), (x, 703, z), 1.25, "copper")
        face([(x, 703, z), (x, 703, 24), (x - 10, 703, 25), (x - 13, 703, z - 8)], "cream")
    for j in range(5):
        disk(1487, 735, 6 + 8 * j, 11 - j, 8, "red" if j % 2 == 0 else "white", 10 - j, n=10)
    disk(1487, 735, 46, 10, 6, "gold", n=12)
    disk(1487, 735, 52, 11, 6, "red", 0.5, n=12)
    # The wooded ridge and a light scattering of gardens. Keep the main route spines open.
    scene.set("11 - Ridge and wooded approaches", solid=True)
    for x, y, r, h in [
        (374, 419, 60, 34),
        (443, 408, 92, 62),
        (493, 428, 68, 45),
        (615, 332, 62, 47),
        (646, 247, 59, 66),
        (672, 243, 74, 56),
        (660, 84, 67, 63),
        (696, 208, 68, 40),
        (89, 117, 56, 44),
        (748, 231, 43, 31),
        (866, 46, 27, 20),
        (110, 400, 49, 21),
    ]:
        if blocks_street(x, y, r):
            continue
        disk(x, y, 6, r, h * 0.68, "rock", r * 0.56, 9, 0.81)
        disk(x, y, 6 + h * 0.68, r * 0.56, h * 0.32, "embankment", r * 0.13, 9, 0.81)
    for idx, (x, y, r, d, n, land) in enumerate(
        [
            (645, 183, 126, 120, 135, "West"),
            (532, 345, 212, 91, 198, "West"),
            (384, 411, 246, 48, 110, "West"),
            (131, 64, 126, 67, 56, "West"),
            (67, 413, 78, 59, 61, "West"),
            (678, 68, 114, 60, 65, "West"),
            (995, 53, 148, 50, 56, "East"),
            (1310, 38, 208, 40, 77, "East"),
            (981, 360, 90, 38, 39, "East"),
            (1445, 397, 67, 43, 43, "East"),
            (495, 917, 110, 86, 52, "West"),
            (168, 778, 105, 79, 76, "West"),
            (93, 829, 90, 60, 53, "West"),
            (889, 828, 130, 84, 61, "East"),
            (1122, 716, 170, 43, 22, "East"),
            (819, 477, 172, 71, 185, "Mill Island"),
        ]
    ):
        scene.set("12 - Woods - " + land, solid=False)
        planted = 0
        for i in range(n * 8):
            if planted >= n:
                break
            aa = rng.random() * 2 * pi
            rr = sqrt(rng.random())
            px = x + cos(aa) * rr * r
            py = y + sin(aa) * rr * d
            if land == "West" and py > 904 and px < 470:
                continue
            if land == "West" and py < 150 and 295 < px < 535:
                continue
            if land == "Mill Island" and 747 < px < 891 and 471 < py < 521:
                continue
            if clear(px, py, 4, land):
                tree(px, py, rng.uniform(6.8, 17 if land == "Mill Island" else 24))
                planted += 1
