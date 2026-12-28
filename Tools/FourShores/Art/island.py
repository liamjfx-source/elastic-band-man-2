"""Mill Island, its opening walk, shore landings and hand tools."""

from math import sin, cos, pi
from buildings import Place, cap
from layout import ue, routes, sx, sy
from surfaces import scene
from draw import box, face, road, tube, disk, offset, tree, upright


def camp():
    scene.set("Mill Island - campsite", solid=True)
    t = Place(765, 484)
    # The short triangular tent opens east onto the gathering trail.
    floor = 6.24
    t.block(0, 0, 6.03, 9.4, 6.75, 0.21, "tan")
    for side in (-1, 1):
        face(
            [
                t.p(-4.3, side * 3.2, floor),
                t.p(4.3, side * 3.2, floor),
                t.p(4.3, 0, 10.8),
                t.p(-4.3, 0, 10.8),
            ],
            "orange" if side < 0 else "gold",
            up=1,
        )
        t.rod((4.3, 0, 10.8), (4.3, side * 3.2, floor), 0.07, "cream")
        for e in (-4.3, 4.3):
            t.rod((e, side * 1.6, 8.48), (e, side * 4.3, 6.27), 0.024, "ivory")
            t.post(e, side * 4.3, 6, 0.065, 0.49, "tan")
    face([t.p(-4.3, -3.2, floor), t.p(-4.3, 3.2, floor), t.p(-4.3, 0, 10.8)], "gold", t.p(0, 0, 7))
    t.block(0.25, -0.65, floor, 2.25, 0.9, 0.14, "red")
    t.block(-0.62, -0.65, floor + 0.14, 0.41, 0.83, 0.11, "cream")
    t.post(6, 4.6, 6, 0.93, 0.34, "rock")
    for i in range(10):
        e = 6 + 1.06 * cos(i * 0.2 * pi)
        d = 4.6 + 1.06 * sin(i * 0.2 * pi)
        t.post(e, d, 6, 0.25, 0.4, "stone", 0.17, 6)
    t.post(6, 4.6, 6.34, 0.61, 0.67, "lava", 0.03, 7)
    scene.lamp(*t.p(6, 4.6, 7.25), 2500, 1050, 4.8, 36)
    t.bench(6, 7.1, 6.14)
    t.block(8, -4.9, 6.1, 1.62, 1.1, 1, "tan")
    t.block(8, -4.9, 7.1, 1.67, 1.18, 0.12, "honey")
    t.sign("CAMP", 8, -4.26, 6.69, 0.27, zone="Mill Island")
    for k in range(4):
        pos = t.p(26 + 2 * k, 3.7 + k * 0.85, 6.33)
        tube(pos, t.p(29 + 2 * k, 4 + k * 0.85, 6.42), 0.26, "copper", 8)
    scene.action("wood", "Gather a fallen log", t.p(28, 4.75, 6.22), 5.1, "wood")
    t.sign("FALLEN LOGS", 26, 4.17, 7.38, 0.35, zone="Mill Island", ink="goldlit", far=45)
    scene.action("camp", "Return to camp", t.p(8, -4, 6.3), 3.2, "camp")
    for i in range(22):
        a = 2 * pi * i / 22
        if cos(a) > 0.54:
            continue
        e = (23 + 4 * sin(3 * a)) * cos(a)
        d = (17 + 2 * cos(3 * a)) * sin(a)
        tree_managed(t, e, d, 7 + 3 * (i % 4) / 3)
    road([t.p(4.45, 0, 6.21), t.p(12, 0, 6.18), t.p(27, 6.5, 6.2), (785, 491, 6.27)], 3.4, "sand", 0.19)
    scene.vistas.append(dict(name="I01 - Camp", at=ue(*t.p(17, 9, 9)), rotation=[-7, -62, 0]))
    # Start on the path, outside the tent, facing the first resource.
    scene.spawn = dict(at=ue(*t.p(12.9, 0, 7.55)), rotation=[0, 105, 0])
    # Save a second unoccupied piece of the plaza for a dry recovery.
    scene.refuge = ue(*t.p(16, 1, 6.28))


def tree_managed(t, e, d, h):
    with scene.draw(solid=False):
        t.post(e, d, 6, 0.23, h * 0.62, "tan", 0.13, 7)
        for i in range(3):
            t.post(
                e,
                d,
                6 + h * (0.24 + 0.18 * i),
                h * (0.29 - 0.055 * i),
                h * 0.43,
                ["tree", "leaf", "shade"][i],
                0.01,
                8,
            )


def mill():
    scene.set("Mill Island - sawmill", solid=True)
    t = Place(864, 485)
    t.block(0, 0, 5.93, 37, 24, 0.42, "tan")
    t.entry(6.35, 36, 23, 7.6, "copper", 6)
    t.block(-8, 0, 6.35, 8.5, 2.6, 1.1, "tan")
    t.block(-8, 0, 7.45, 8.7, 2.74, 0.14, "honey")
    for j in (-1, 0, 1):
        t.rod((-11, j * 0.58, 7.9), (-6, j * 0.58, 7.9), 0.26, "copper")
    t.block(8, 0, 6.35, 7, 3, 1.08, "night")
    t.block(8, 0, 7.43, 7.05, 3.05, 0.19, "chrome")
    for i in range(4):
        t.rod((5.1 + i * 1.9, -1, 7.69), (5.1 + i * 1.9, 1, 7.69), 0.12, "stone")
    t.sign("WATERWHEEL MILL", 0, 11.9, 11.8, 0.89, zone="Mill Island", far=175)
    t.sign("CUT TIMBER", 0, -11.3, 9.11, 0.68, zone="Mill Island")
    for side in (-1, 1):
        face(
            [
                t.p(-20, 12.75 * side, 13.95),
                t.p(20, 12.75 * side, 13.95),
                t.p(20, 0, 20.65),
                t.p(-20, 0, 20.65),
            ],
            "roof",
            up=1,
        )
        face(
            [t.p(side * 18, -11.5, 13.95), t.p(side * 18, 11.5, 13.95), t.p(side * 18, 0, 20.62)],
            "brick",
            t.p(0, 0, 12),
        )
        t.post(17.3 * side, 11.84, 6.35, 0.24, 7.6, "tan")
    t.block(-10, -4, 14, 2.4, 2.4, 11, "brick")
    t.block(-10, -4, 24.5, 2.75, 2.75, 0.74, "cream")
    for i in range(9):
        t.block(12, -7, 6.35 + i * 0.29, 7.5, 2.55, 0.25, "tan" if i % 2 == 0 else "honey")
    with scene.draw(material="Sea", solid=False):
        t.block(20.8, 9, 6.045, 8.1, 31, 0.08, "ripple")
    # Spin around Unreal X. Only fixed foundations own contact.
    wheel = t.p(19, 14, 13.8)
    t.rod((19, 8, 13.8), (19, 18, 13.8), 0.51, "black")
    with scene.moving("MillWheel", wheel, "wheel", period=21.0):
        for d in (13, 15):
            upright(*t.p(19, d, 13.8), 7.3, 0.42, "copper", 28)
        for j in range(14):
            a = j * pi / 7
            e = 19 + 7.3 * cos(a)
            z = 13.8 + 7.3 * sin(a)
            t.rod((19, 14, 13.8), (e, 14, z), 0.18, "honey")
            t.rod((e, 12.7, z), (e, 15.3, z), 0.56, "tan")
    scene.lamp(*t.p(0, 0, 11.9), 3200, 5500, 12, 54)
    scene.action("sawmill", "Cut a log into timber", t.p(0, 3, 6.35), 6, "saw")
    road([t.p(0, 11.8, 6.33), (864, 501, 6.27)], 5.5, "tan", 0.33)


def docks():
    scene.set("Free ferry - wharves", solid=True)
    # Both queues and the target of each crossing are on persistent dry surfaces.
    a = Place(836, 517)
    b = Place(643, 576, -90)
    for name, t, target, id in [("BELLFORD", a, b, "ToBellford"), ("MILL ISLAND", b, a, "ToIsland")]:
        t.block(0, 5, 5.79, 9, 23, 0.59, "tan")
        t.block(0, 19, 5.79, 18, 8, 0.59, "tan")
        for s in (-1, 1):
            t.block(4.29 * s, 6, 7.34, 0.14, 17, 0.14, "cream")
            for j in (-2, 2, 6, 10, 14, 22):
                t.post(4.29 * s, j, -0.55, 0.18, 8.1, "brick")
        t.block(0, 18.5, 8.91, 7.9, 0.39, 1.56, "ink")
        for e in (-3.5, 3.5):
            t.post(e, 18.5, 6.38, 0.16, 3.8, "copper")
        t.sign(name, 0, 18.24, 9.87, 0.52, 180, "Ferry", "goldlit")
        t.sign("FREE FERRY", 0, 18.24, 9.28, 0.34, 180, "Ferry")
        scene.action(
            id,
            "Free ferry to " + name.title(),
            t.p(0, 15, 6.4),
            5.6,
            "ferry",
            dict(
                landing=ue(*target.p(0, 1, 6.38)),
                yaw=target.a,
                via=[
                    ue(x, y, 7.08)
                    for x, y in (routes["F06"]["xy"] if id == "ToBellford" else routes["F06"]["xy"][::-1])
                ],
            ),
        )
        scene.lamp(*t.p(0, 15.75, 9.5), 3250, 2120, 7.6, 45)
    for p in [a, b]:
        with scene.draw(solid=False):
            p.block(-3, 27, 1.15, 12, 5.3, 2, "ink")
            p.block(-3, 27, 3.14, 12.2, 5.4, 0.28, "white")
            p.block(-5, 27, 3.4, 5.2, 4.2, 2.3, "cream")
            p.block(-5, 27, 4.25, 5.3, 4.3, 1.16, "glass")
            p.block(-5, 27, 5.7, 5.8, 4.7, 0.21, "red")


def build():
    camp()
    mill()
    docks()
