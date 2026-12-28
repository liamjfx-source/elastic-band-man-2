"""Estuary, island, beaches and physical transport decks."""

from math import sin, cos, pi, atan2, degrees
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
    # Stable sky backdrop. No player tracking, global flash or exposure animation.
    scene.set("00 - Daylight dome", solid=False, material="Sky")
    box(768, 512, -520, 14800, 14800, 8250, "blue")
    scene.set("00 - Water and shallows", solid=False, material="Sea")
    box(768, 512, -18, 10400, 10400, 18, "blue")
    for nm, ps in coasts.items():
        scene.set("01 - Coast - " + nm, solid=True)
        trace(ps, -2, 6, "lawn", "stone")
        scene.set("Breakers " + nm, solid=False, material="Sea")
        for i, (x, y) in enumerate(ps):
            a, b = ps[i - 1]
            if x == a and x in (0, 1536) or y == b and y == 0:
                continue
            road([(a, b, 0.1), (x, y, 0.1)], 24, "tide", 0.09, False)
            road([(a, b, 0.22), (x, y, 0.22)], 8, "mist", 0.08, False)
    scene.set("02 - Tides and beach", solid=False)
    for j in range(190):
        x = rng.uniform(14, 1522)
        y = rng.uniform(20, 1014)
        if not any(inpoly(x, y, s) for s in coasts.values()):
            box(x, y, 0.28, rng.uniform(5, 24), 1, 0.22, rng.choice(["ripple", "tide"]), -7)
    shore = coords(
        "1051,862 1089,824 1157,801 1203,781 1309,767 1404,765 1447,775 1440,793 1380,785 1324,798 1268,800 1228,811 1168,825 1126,846 1093,871 1087,892"
    )
    with scene.draw(solid=True):
        trace(shore, -0.5, 6.09, "sand", "sand")
    for rid, l in routes.items():
        m = l["mode"]
        scene.streets.append(
            dict(
                id=rid, name=l["title"], mode=m, line=[ue(x, y, z) for (x, y), z in zip(l["xy"], l["zs"])]
            )
        )
        if m in ["air_taxi", "boat"]:
            continue
        scene.set(("03 - Lanes - " if m == "road" else "04 - ") + l["title"], solid=True)
        a = [(x, y, z + 0.27) for (x, y), z in zip(l["xy"], l["zs"])]
        wid = l["width_m"]
        if m in ["road", "road_bridge", "runway", "taxiway"]:
            bridge = m == "road_bridge"
            road(
                [(x, y, z - 0.095) for x, y, z in a],
                wid + (6 if not bridge else 3),
                "pave" if m != "runway" else "white",
                3 if bridge else 0.28,
            )
            road(a, wid, "road" if m not in ("taxiway", "runway") else "slate", 0.16)
            for u, w in zip(a, a[1:]):
                count = max(1, round(length([u[:2], w[:2]]) / (27 if m == "runway" else 18)))
                for j in range(count):
                    p, q = [
                        aplus(aplus(u, mul(minus(w, u), k / count)), (0, 0, 0.025))
                        for k in (j + 0.2, j + 0.68)
                    ]
                    with scene.draw(solid=False, kind="marking"):
                        road(
                            [p, q],
                            1.4 if m == "runway" else 0.16,
                            "gold" if m == "taxiway" else "white",
                            0.018,
                            False,
                        )
        if m in ["foot", "foot_bridge", "skywalk", "pier"]:
            co = {"pier": "tan", "skywalk": "chrome"}.get(m, "cream")
            road(a, wid, co, 1.1 if m != "foot" else 0.25)
            if m not in ("foot", "skywalk"):
                for x, y, z in a:
                    disk(
                        x,
                        y,
                        -0.5,
                        1.8 if m != "skywalk" else 3.2,
                        z,
                        "copper" if m == "pier" else "ivory",
                        n=7,
                    )
        if m == "passenger_rail":
            road(a, 13, "ivory", 3.8)
            road([(x, y, z + 0.12) for x, y, z in a], 8.4, "slate", 0.22)
            for sign in [-1, 1]:
                road([(x, y + sign * 1.1, z + 0.19) for x, y, z in a], 0.56, "white", 0.13)
            for u, w in zip(a, a[1:]):
                count = max(1, round(length([u[:2], w[:2]]) / 30))
                for j in range(count):
                    x, y, z = aplus(u, mul(minus(w, u), j / count))
                    if z > 9.25:
                        disk(x, y, -0.4, 4.5, z - 1.2, "pave", 3.1, n=8)

    scene.set("04 - Crown Bridge - suspended deck", solid=True)
    for x, y in [(620, 851), (748, 839)]:
        for side in (-1, 1):
            box(x, y + side * 5.05, -1, 8, 5.6, 59, "cream")
            box(x, y + side * 5.05, 58, 9, 7, 3, "white")
        for z in (42, 54):
            box(x, y, z, 7, 24, 4, "ivory")
    for x1, y1, x2, y2, z1, z2, sag in [
        (553, 862, 620, 851, 9, 57, 7),
        (620, 851, 748, 839, 57, 57, 23),
        (748, 839, 820, 835, 57, 11, 7),
    ]:
        for side in (-1, 1):
            chain = []
            for j in range(17):
                s = j / 16
                x = x1 + s * (x2 - x1)
                y = y1 + s * (y2 - y1) + side * 5.1
                z = z1 + s * (z2 - z1) - 4 * s * (1 - s) * sag
                chain.append((x, y, z))
                if j % 2 == 1:
                    tube((x, y, 13 if 620 < x < 748 else 9), (x, y, z), 0.52, "white", 4)
            string(chain, 1.35, "white")
    # Airfield, terminal and a single regional aircraft.
