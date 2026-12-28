"""Original FS01 modelling primitives. XY follows the aerial drawing. Sizes and Z are metres."""

from math import sqrt, cos, sin, pi, hypot, radians
import random
from layout import sx, sy, coasts, landmarks, routes
from surfaces import scene

rng = random.Random(2402526)
pal = {
    "blue": "087095",
    "tide": "28B5C0",
    "mist": "BCFBF3",
    "ripple": "259FB4",
    "sand": "EED497",
    "stone": "9E8D79",
    "rock": "727B79",
    "slate": "435164",
    "lawn": "87BA60",
    "embankment": "678B54",
    "shade": "437659",
    "lime": "AAE06D",
    "tree": "30684F",
    "pine": "215C51",
    "leaf": "579851",
    "black": "233844",
    "road": "52616B",
    "white": "FFFDF2",
    "ivory": "F0E8CA",
    "pave": "CDC8AD",
    "roof": "455470",
    "glass": "519CBC",
    "tile": "BE533A",
    "red": "E73C38",
    "rust": "AB5239",
    "copper": "D37A4D",
    "gold": "FFCB49",
    "orange": "FC9244",
    "honey": "F1B761",
    "tan": "D9986B",
    "cream": "FFE2A9",
    "seaGlass": "22C4D9",
    "chrome": "DBF5F7",
    "azure": "117ABE",
    "lapis": "1A5C9D",
    "ink": "14365F",
    "emerald": "1E966B",
    "acid": "C1ED41",
    "jade": "40D8AF",
    "magenta": "F44583",
    "purple": "8050CC",
    "pink": "FFC1CA",
    "aqua": "7EF7FF",
    "window": "9BDADE",
    "charcoal": "2B393F",
    "lava": "FB5919",
    "brick": "864338",
    "ash": "625E63",
}
pal.update(
    goldlit="FFCD7B",
    neon="60F9FC",
    night="102538",
    milk="F6FCF0",
    blush="FE817E",
    moss="178451",
    salt="56BCD9",
    sun="FFF2AC",
    shale="697887",
    clay="AE523B",
    trim="93ABB2",
)
scene.palette = {k: tuple(bytes.fromhex(col)) for k, col in pal.items()}


def v(p):
    x, y, z = p
    return ((x - 768) * sx, z, (y - 512) * sy)


def aplus(a, b):
    return tuple(x + y for x, y in zip(a, b))


def minus(a, b):
    return tuple(x - y for x, y in zip(a, b))


def mul(a, s):
    return tuple(t * s for t in a)


def unit(a):
    r = sqrt(sum(t * t for t in a))
    return mul(a, 1 / r) if r > 1e-8 else (0, 0, 0)


def cross(a, b):
    return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def face(pts, colour, outside=None, up=None):
    pp = [v(p) for p in pts]
    ab = minus(pp[1], pp[0])
    ac = minus(pp[2], pp[0])
    n = unit(cross(ab, ac))
    if n == (0, 0, 0):
        return
    if (up != None and n[1] * up < 0) or (
        outside and sum(a * b for a, b in zip(n, minus(pp[0], v(outside)))) < 0
    ):
        pp.reverse()
        n = mul(n, -1)
    scene.face(pp, n, colour)


def box(x, y, z, w, d, h, co, a=0):
    # Local x goes east, local depth goes south, yaw about the table.
    cs = cos(radians(a))
    ss = sin(radians(a))
    bot = [
        (x + (cs * p - ss * q) / sx, y + (ss * p + cs * q) / sy, z)
        for p, q in [(-w / 2, -d / 2), (w / 2, -d / 2), (w / 2, d / 2), (-w / 2, d / 2)]
    ]
    top = [(p, q, z + h) for p, q, _ in bot]
    face(bot, co, up=-1)
    face(top, co, up=1)
    for i in range(4):
        face([bot[i - 1], bot[i], top[i], top[i - 1]], co, (x, y, z + h / 2))


def disk(x, y, z, r, h, co, r2=None, n=14, ell=1, ell2=None, a=0):
    if r2 is None:
        r2 = r
    if ell2 is None:
        ell2 = ell

    def ring(r, ell, z):
        return [
            (x + r * cos(2 * pi * j / n + a) / sx, y + ell * r * sin(2 * pi * j / n + a) / sy, z)
            for j in range(n)
        ]

    p = ring(r, ell, z)
    q = ring(r2, ell2, z + h)
    face(p, co, up=-1)
    if r2 > 0:
        face(q, co, up=1)
    for j in range(n):
        face(
            [p[j - 1], p[j], q[j], q[j - 1]] if r2 > 0 else [p[j - 1], p[j], q[j]], co, (x, y, z + h / 2)
        )


def road(pts, width, co, depth=0.4, rounded=True):
    # Sloped deck with horizontal width. p[2] is the deck top.
    for a, b in zip(pts, pts[1:]):
        dx = (b[0] - a[0]) * sx
        dy = (b[1] - a[1]) * sy
        r = hypot(dx, dy)
        if not r:
            continue
        offset = (-dy / r * width * 0.5 / sx, dx / r * width * 0.5 / sy, 0)
        p = [aplus(a, offset), aplus(b, offset), minus(b, offset), minus(a, offset)]
        q = [minus(vv, (0, 0, depth)) for vv in p]
        center = minus(mul(aplus(a, b), 0.5), (0, 0, depth / 2))
        face(p, co, up=1)
        if depth > 0.1:
            face(q, co, up=-1)
            for i in range(4):
                face([p[i - 1], p[i], q[i], q[i - 1]], co, center)
    if rounded:
        for x, y, z in pts[1:-1]:
            disk(x, y, z - depth - 0.015, width / 2, depth, co, n=8)


def ringline(x, y, z, r, w, h, co, ratio=1, n=52):
    vv = [
        (x + (r + o) * cos(i * 2 * pi / n) / sx, y + (r + o) * sin(i * 2 * pi / n) * ratio / sy, k)
        for i in range(n)
        for o, k in [(-w / 2, z), (w / 2, z), (w / 2, z + h), (-w / 2, z + h)]
    ]
    for i in range(n):
        for j in range(4):
            il = i * 4 + (j + 1) % 4
            face(
                [vv[i * 4 + j - 4], vv[i * 4 + j], vv[il], vv[il - 4]],
                co,
                up=(-1 if j == 0 else 1) if j % 2 == 0 else None,
            )


def tube(a, b, r, co, n=6):
    A, B = v(a), v(b)
    along = unit(minus(B, A))
    if along == (0, 0, 0):
        return
    side = unit(cross(along, (0, 1, 0) if abs(along[1]) < 0.93 else (1, 0, 0)))
    up = unit(cross(along, side))

    def loop(a):
        ps = []
        for i in range(n):
            d = aplus(mul(side, r * cos(i * 2 * pi / n)), mul(up, r * sin(i * 2 * pi / n)))
            ps.append((a[0] + d[0] / sx, a[1] + d[2] / sy, a[2] + d[1]))
        return ps

    p = loop(a)
    q = loop(b)
    for j in range(n):
        face([p[j - 1], p[j], q[j], q[j - 1]], co, mul(aplus(a, b), 0.5))
    face(p, co, b)
    face(q, co, a)


def string(ps, r, co, n=6):
    for p, q in zip(ps, ps[1:]):
        tube(p, q, r, co, n)


def ellipsepath(x, y, z, rx, ry, n=48):
    return [
        (x + rx * cos(2 * pi * i / n) / sx, y + ry * sin(2 * pi * i / n) / sy, z) for i in range(n + 1)
    ]


def area2(p, q, r):
    return (q[0] - p[0]) * (r[1] - p[1]) - (q[1] - p[1]) * (r[0] - p[0])


def triangulated(P):
    A = list(P)
    if sum(a[0] * b[1] - b[0] * a[1] for a, b in zip(A, A[1:] + A[:1])) < 0:
        A.reverse()
    while len(A) > 3:
        for j, b in enumerate(A):
            a = A[j - 1]
            d = A[(j + 1) % len(A)]
            if area2(a, b, d) < 1e-8:
                continue
            if any(
                area2(a, b, t) >= -1e-8 and area2(b, d, t) >= -1e-8 and area2(d, a, t) >= -1e-8
                for t in A
                if t not in (a, b, d)
            ):
                continue
            yield [a, b, d]
            A.pop(j)
            break
        else:
            raise ValueError("Contour needs adjustment", A[:5])
    yield A


def trace(pts, lo, hi, top, side):
    for tri in triangulated(pts):
        face([(a, b, hi) for a, b in tri], top, up=1)
        face([(a, b, lo) for a, b in tri], side, up=-1)
    for i, (x, y) in enumerate(pts):
        h, k = pts[i - 1]
        face([(h, k, lo), (x, y, lo), (x, y, hi), (h, k, hi)], side)


def inpoly(x, y, pp):
    inside = False
    for i, (a, b) in enumerate(pp):
        p, q = pp[i - 1]
        if (b > y) != (q > y) and x < (p - a) * (y - b) / (q - b) + a:
            inside = not inside
    return inside


def distseg(x, y, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    f = max(0, min(1, ((x - a[0]) * dx + (y - a[1]) * dy) / max(0.0001, dx * dx + dy * dy)))
    return hypot(x - a[0] - dx * f, y - a[1] - dy * f)


def clear(x, y, r, land):
    pts = coasts[land]
    return (
        inpoly(x, y, pts)
        and min(distseg(x, y, pts[i - 1], pts[i]) for i in range(len(pts))) > r
        and all(
            hypot(x - p["foot_xy"][0], y - p["foot_xy"][1]) > r + (17 if p["id"][0] != "I" else 7)
            for p in landmarks.values()
        )
        and all(
            distseg(x, y, u, w) > r + v["width_m"] * 0.33
            for v in routes.values()
            if v["mode"] not in ["air_taxi", "boat"]
            for u, w in zip(v["xy"], v["xy"][1:])
        )
    )


def upright(x, y, z, r, w, co, n=36):
    pts = [(x + r * cos(i * 2 * pi / n) / sx, y, z + r * sin(i * 2 * pi / n)) for i in range(n + 1)]
    string(pts, w, co)


def tree(x, y, s):
    if reserved(x, y, 3):
        return
    with scene.draw(solid=False, kind="leaf"):
        crown(x, y, s)


def crown(x, y, s):
    disk(x, y, 6, s * 0.13, s * 0.77, "brick", n=5)
    co = rng.choice(["tree", "pine", "leaf", "shade"])
    disk(x, y, 6 + s * 0.32, s * 0.54, s * 0.92, co, rng.choice([0, s * 0.22]), n=6)


def spire(x, y, r, h, c0="lapis"):
    if blocks_street(x, y, r) and h < 175:
        return
    disk(x, y, 6, r, 12, "chrome", r * 0.92, 12)
    disk(x, y, 18, r * 0.85, h * 0.72, c0, r * 0.68, 12)
    disk(x, y, 18 + h * 0.72, r * 0.68, h * 0.24, "azure", 0.9, 12)
    for j in range(5):
        a = 2 * pi * j / 5
        string(
            [
                (x + r * 0.86 * cos(a) / sx, y + r * 0.86 * sin(a) / sy, 17),
                (x + r * 0.69 * cos(a) / sx, y + r * 0.69 * sin(a) / sy, 18 + h * 0.72),
                (x, y, 18 + h * 0.96),
            ],
            max(1.1, r * 0.078),
            "chrome",
            5,
        )
    for z in [0.15, 0.44, 0.71]:
        disk(x, y, 17 + h * z, r * (0.87 - 0.22 * z), 1.5, "seaGlass", n=12)


def terrace(x, y, r, n, stride=10):
    if (x, y) == (1165, 345):
        return
    if blocks_street(x, y, r + 4):
        return
    for j in range(n):
        rr = r * (1 - j * 0.065)
        z = 6 + stride * j
        disk(x, y, z, rr, stride, "lapis" if j % 2 else "azure", n=20)
        disk(x, y, z + stride - 0.1, rr + 4, 2.9, "white", n=20)
        disk(x, y, z + stride + 2.8, rr + 1, 1, "leaf", n=20)
        disk(x, y, z + 1, rr + 1, 1, "aqua", n=20)
    disk(x, y, 10 + n * stride, r * 0.4, 2.5, "chrome", r * 0.36, 16)


def smooth(a):
    p = []
    for j in range(len(a)):
        for step in range(6):
            t = step / 6
            p.append(
                tuple(
                    0.5
                    * (
                        (2 * b)
                        + (-a0 + c) * t
                        + (2 * a0 - 5 * b + 4 * c - d) * t * t
                        + (-a0 + 3 * b - 3 * c + d) * t * t * t
                    )
                    for a0, b, c, d in zip(a[j - 1], a[j], a[(j + 1) % len(a)], a[(j + 2) % len(a)])
                )
            )
    return p + [p[0]]


def cottage(x, y, w, d, h, co, a=0):
    if reserved(x, y, max(w, d) * 0.35):
        return
    box(x, y, 6, w, d, h, co, a)

    def local(e, s, up):
        return (
            x + (e * cos(radians(a)) - s * sin(radians(a))) / sx,
            y + (e * sin(radians(a)) + s * cos(radians(a))) / sy,
            up + 6,
        )

    roof = rng.choice(["roof", "slate", "brick"])
    for k in (-1, 1):
        face(
            [
                local(-w * 0.54, k * d * 0.53, h),
                local(w * 0.54, k * d * 0.53, h),
                local(w * 0.54, 0, h + 4),
                local(-w * 0.54, 0, h + 4),
            ],
            roof,
            up=1,
        )
        face(
            [
                local(k * w * 0.5, d * 0.5, h),
                local(k * w * 0.5, -d * 0.5, h),
                local(k * w * 0.5, 0, h + 4),
            ],
            co,
            (x, y, 6 + h),
        )
    # The public shops are separate hollow buildings. Terraces keep their roofs.
    with scene.draw(solid=False):
        for side in (-1, 1):
            for row in range(max(1, min(6, int((h - 1) / 3.2)))):
                for col in (-0.31, -0.10, 0.1, 0.31):
                    if row == 0 and col == -0.1:
                        continue
                    u, vv, z = local(w * col, side * (d * 0.5 + 0.08), row * 3.2 + 1.14)
                    box(u, vv, z, 2.1, 0.17, 1.64, "window", a)
            u, vv, z = local(-w * 0.1, side * (d * 0.5 + 0.09), 0)
            box(u, vv, z, 1.55, 0.24, 2.55, "ink", a)
            with scene.draw(stream=True):
                for col in (-0.31, -0.1, 0.1, 0.31):
                    u, vv, z = local(w * col, side * (d * 0.5 + 0.21), 2.9)
                    box(u, vv, z, 2.8, 0.48, 0.16, "cream", a)
                u, vv, z = local(0, side * (d * 0.5 + 0.14), h - 0.36)
                box(u, vv, z, w, 0.32, 0.22, "ivory", a)

    u, vv, z = local(w * 0.3, -d * 0.14, h + 1.7)
    box(u, vv, z, 1.8, 2, 4.5, "brick", a)


# Keep open halls and path connections clear of procedural scenery. Sizes in plate units.
RESERVES = [
    (148, 247, 180, 282),
    (431, 311, 467, 341),
    (224, 229, 256, 259),
    (339, 242, 368, 270),
    (470, 224, 498, 255),
    (541, 209, 570, 235),
    (423, 119, 449, 146),
    (374, 582, 538, 685),
    (530, 690, 653, 772),
    (195, 899, 338, 955),
    (219, 574, 385, 641),
    (91, 543, 180, 579),
    (445, 480, 520, 552),
    (738, 458, 897, 532),
    (615, 555, 669, 591),
    (159, 491, 262, 529),
    (171, 640, 281, 662),
    (660, 629, 754, 687),
    (286, 838, 406, 888),
    (45, 578, 138, 622),
    (124, 745, 214, 805),
    (840, 658, 898, 717),
    (1115, 308, 1190, 342),
    (226, 367, 267, 389),
    (1000, 692, 1185, 767),
]


def reserved(x, y, slack=0):
    return any(a - slack <= x <= b + slack and c - slack <= y <= d + slack for a, c, b, d in RESERVES)


def blocks_street(x, y, r):
    if 1047 - r / sx < x < 1070 + r / sx and 244 - r / sy < y < 308 + r / sy:
        return True
    if hypot((x - 1183) * sx, (y - 228.8) * sy) < 31 + r:
        return True
    return any(
        distseg(x * sx, y * sy, (ax * sx, ay * sy), (bx * sx, by * sy)) < r + m["width_m"] * 0.5 + 1.5
        for m in routes.values()
        if m["mode"] in ("road", "foot", "road_bridge", "foot_bridge", "passenger_rail", "skywalk")
        for (ax, ay), (bx, by) in zip(m["xy"], m["xy"][1:])
    )


def offset(x, y, e=0, s=0):
    return x + e / sx, y + s / sy


def building(x, y, z, w, d, h, co, a=0):
    with scene.draw(solid=True):
        box(x, y, z, w, d, h, co, a)
