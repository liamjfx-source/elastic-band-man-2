"""Meridian's planted halo, a graded public ascent and its four-turn walking tower."""

from math import pi, cos, sin, atan2, hypot, degrees
from buildings import Place
from draw import face, disk, road, offset, ringline, scene, tube, string, distseg, box
from layout import sx, sy, ue, routes


def above_lane(x, y, radius):
    return any(
        distseg(x * sx, y * sy, (a * sx, b * sy), (c * sx, d * sy)) < radius + route["width_m"] / 2 + 1.8
        for route in routes.values()
        if route["mode"] in ("road", "foot", "passenger_rail")
        for (a, b), (c, d) in zip(route["xy"], route["xy"][1:])
    )


def halo():
    # The airport plate shows a long narrow ellipse. Keep the top opening clear so
    # the blue spires also read through the frame from the southern waterfront.
    scene.set("Meridian - orbital garden", solid=True)
    cx, cy = 1214, 156
    curve = 0.275
    ringline(cx, cy, 216, 320, 34, 5.85, "chrome", curve, 128)
    ringline(cx, cy, 213, 320, 24, 3, "lapis", curve, 128)
    with scene.draw(solid=False):
        for r, z, c in [
            (305, 215, "neon"),
            (335, 217, "aqua"),
            (336, 221.9, "white"),
            (324, 222, "leaf"),
            (310, 221.9, "glass"),
            (325, 214, "goldlit"),
        ]:
            ringline(cx, cy, z, r, 4.1, 2, c, curve, 128)
        for j in range(104):
            a = j * 2 * pi / 104
            x, y = offset(cx, cy, 324 * cos(a), 324 * curve * sin(a))
            disk(x, y, 223.72, 2.25, 3.88 if j % 4 else 6.72, "leaf" if j % 2 else "moss", 0.67, 6)
            if j % 2 == 0:
                disk(x, y, 222, 2.46, 1.46, "gold", n=7)
        for j in range(54):
            a = j * 2 * pi / 54
            x, y = offset(cx, cy, 337 * cos(a), 337 * curve * sin(a))
            disk(x, y, 214.86, 0.52, 5.21, "goldlit" if j % 6 == 0 else "neon", n=5)
    with scene.draw(solid=True):
        for j in (0, 1, 2, 4, 6, 8, 10, 11, 12, 14, 16, 18, 20, 22):
            a = j * 2 * pi / 24
            x, y = offset(cx, cy, 320 * cos(a), 320 * curve * sin(a))
            if above_lane(x, y, 6):
                continue
            disk(x, y, 6, 6.12, 209, "chrome", 3.28, 10)
            for side in (-1, 1):
                bx, by = offset(x, y, 3 * side, 0)
                disk(bx, by, 8, 1.67, 197, "aqua", 1.07, 6)
                ex, ey = offset(cx, cy, 320 * cos(a + 0.119 * side), 320 * curve * sin(a + 0.119 * side))
                tube((x, y, 164), (ex, ey, 216), 2.6, "white")
            ringline(x, y, 54, 6.5, 2, 1.83, "aqua", 1, 12)
    scene.vistas.append(
        dict(name="Meridian - Halo gardens", at=ue(1211, 355, 210), rotation=[2.0, 0.0, 0.0], fov=91.0)
    )


def rails(track, width, base="ink"):
    for i, (p, q) in enumerate(zip(track, track[1:])):
        dx = (q[0] - p[0]) * sx
        dy = (q[1] - p[1]) * sy
        span = hypot(dx, dy)
        t = Place(p[0], p[1], degrees(atan2(dy, dx)))
        for side in (-1, 1):
            d = side * (width / 2 - 0.27)
            # Continuous waist-high strips retain contact. The light along the
            # outside edge belongs only to the surface layer.
            a, b = t.p(0, d, p[2] + 0.05), t.p(span, d, q[2] + 0.05)
            with scene.draw(solid=True):
                face([a, b, (*b[:2], b[2] + 1.14), (*a[:2], a[2] + 1.14)], "azure")
                t.rod((0, d, p[2] + 1.21), (span, d, q[2] + 1.21), 0.108, "white")
            with scene.draw(solid=False):
                t.rod(
                    (0, d + side * 0.04, p[2] + 0.82), (span, d + side * 0.04, q[2] + 0.82), 0.089, "neon"
                )
                t.rod(
                    (0, d + side * 0.26, p[2] - 0.63), (span, d + side * 0.26, q[2] - 0.63), 0.21, "aqua"
                )
                count = max(1, round(span / 6.82))
                for j in range(count):
                    f = j / count
                    t.post(span * f, d, p[2] + (q[2] - p[2]) * f, 0.143, 1.29, base, n=6)


def connect():
    scene.set("Meridian - Cloud Walk approach", solid=True)
    ground = [
        (1058, 301, 6.27),
        (1057, 290, 8.72),
        (1058, 271, 14.67),
        (1066, 257, 18.27),
        (1080, 249, 20.27),
    ]
    road(ground, 8.4, "chrome", 0.83)
    rails(ground, 8.4)
    scene.streets.append(
        dict(id="T03", mode="skywalk", name="Garden Loop ramp", line=[ue(*p) for p in ground])
    )
    route = routes["T02"]
    path = [(x, y, z + 0.27) for (x, y), z in zip(route["xy"], route["zs"])]
    rails(path, 12)
    for x, y, z in ground[1:-1] + path[:-1]:
        if not above_lane(x, y, 1.75):
            disk(x, y, 6, 1.77, z - 6.85, "chrome", 1.39, 8)
    t = Place(1058, 301)
    for s in (-1, 1):
        t.post(s * 4.55, 0, 6.23, 0.27, 6.54, "chrome")
    t.block(0, 0, 11.76, 11, 0.6, 2.27, "ink")
    t.sign("CLOUD WALK", 0, 0.33, 12.94, 0.76, zone="Meridian", ink="neon")
    t.sign("RIVER   /   GARDEN LOOP", 0, -0.33, 12.94, 0.54, 180, "Meridian", "goldlit")
    # Adjacent turns are 21 m apart and the direction of the final approach
    # remains west at the tangent. All four circuits are one returnable route.
    x0, y0, z0 = path[-1]
    radius = 26.0
    y0 += radius / sy
    total = 4 * 44

    def point(i, r=radius, h=0):
        a = -pi / 2 - i * 8 * pi / total
        return (*offset(x0, y0, r * cos(a), r * sin(a)), z0 + 84 * i / total + h)

    line = [point(i) for i in range(total + 1)]
    scene.set("Meridian - Lantern spiral and overlook", solid=True)
    for i in range(total):
        e, f = point(i, 22), point(i, 30)
        a, b = point(i + 1, 22), point(i + 1, 30)
        face([e, f, b, a], "ivory", up=1)
        e1, f1 = point(i, 22, -1.3), point(i, 30, -1.3)
        a1, b1 = point(i + 1, 22, -1.3), point(i + 1, 30, -1.3)
        face([e1, f1, b1, a1], "lapis", up=-1)
        face([e, a, a1, e1], "chrome")
        face([f, b, b1, f1], "white")
        for r in (22.3, 29.68):
            if r < 25 and i >= total - 2:
                continue
            face([point(i, r), point(i + 1, r), point(i + 1, r, 1.26), point(i, r, 1.26)], "glass")
            with scene.draw(solid=False):
                tube(point(i, r, 1.25), point(i + 1, r, 1.25), 0.14, "neon", 5)
                tube(point(i, r, -0.69), point(i + 1, r, -0.69), 0.34, "aqua", 5)
        if i % 4 == 0:
            tube(point(i, 21.95, -0.82), point(i, 8, -6.71), 0.74, "chrome")
    top = z0 + 84
    disk(x0, y0, 6, 8.7, top - 7.35, "lapis", 8.45, 20)
    for i in range(10):
        x, y = offset(x0, y0, 8.48 * cos(i * pi / 5), 8.48 * sin(i * pi / 5))
        disk(x, y, 7, 0.51, top - 8, "chrome", 0.42, n=6)
    disk(x0, y0, top - 1.42, 17.7, 1.42, "white", 18, 36)
    ringline(x0, y0, top + 0.035, 11, 1.2, 0.056, "goldlit", 1, 36)
    road([line[-1], (x0, y0, top)], 7.91, "white", 0.94, False)
    for j in range(37):
        a = -pi / 2 + 0.32 + j * (2 * pi - 0.64) / 37
        b = -pi / 2 + 0.32 + (j + 1) * (2 * pi - 0.64) / 37

        def railing(s, h):
            return (*offset(x0, y0, 17.8 * cos(s), 17.8 * sin(s)), top + h)

        face([railing(a, 0), railing(b, 0), railing(b, 1.18), railing(a, 1.18)], "glass")
        tube(railing(a, 1.22), railing(b, 1.22), 0.12, "neon")
    for side in (-1, 1):
        x, y = offset(x0, y0, side * 3.87, -20)
        box(x, y, top, 0.16, 5.74, 1.18, "white")
    scene.streets.append(
        dict(
            id="T04", mode="skywalk", name="Lantern spiral", line=[ue(*p) for p in line + [(x0, y0, top)]]
        )
    )
    scene.vistas.append(
        dict(
            name="Cloud Walk - Mill Island below",
            at=ue(x0, y0, top + 2.6),
            rotation=[-16.0, 230.0, 0.0],
            fov=87.0,
        )
    )
    scene.lamp(x0, y0, top + 5.6, 5400, 8700, 15, 78)
