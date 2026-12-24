"""Compile pinned EB2 alpine survey/reference into a region atlas data layer.

No native writes, fares, transfers, teleportation or terrain stretching.
Input branches are separate until integrated; see REGION_ATLAS.md.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path

BLOBS = {
    "rail_profile.json": "4d16bf48877e5b2254a203fd275730352b081013",
    "valley_paths.json": "1cf057e336345ed8168d7075513d8927518f793f",
    "Gondolas.json": "d2c1d9b530d11f6c9427bd0f38e8667f4ca887d3",
    "Riffelberg.json": "dda045ac27e5169ba43b13f990af6acb194bd3a9",
}
ORIGIN = [2624080, 1094420]
LOCAL = [-186000, -302000, 364000, 248000]
STATIONS = ("Zermatt GGB", "Findelbach", "Riffelalp", "Riffelberg", "Rotenboden", "Gornergrat")
MARGIN_CM = 30000


def read_pinned(root, name):
    raw = (root / name).read_bytes()
    sha = hashlib.sha1(f"blob {len(raw)}\0".encode() + raw).hexdigest()
    if sha != BLOBS[name]:
        raise ValueError(f"{name}: pinned Git blob mismatch: {sha}")
    return json.loads(raw)


def points(values, north=False):
    out = []
    for p in values:
        x, y = p[:2]
        if not (math.isfinite(x) and math.isfinite(y)):
            raise ValueError("nonfinite coordinate")
        out.append([x, -y if north else y])
    if not out:
        raise ValueError("empty geometry")
    return out


def coverage(xy, region=LOCAL):
    x0, y0, x1, y1 = region
    xs, ys = zip(*xy)
    if min(xs) >= x0 and max(xs) <= x1 and min(ys) >= y0 and max(ys) <= y1:
        return "within_relief_crop"
    if max(xs) < x0 or min(xs) > x1 or max(ys) < y0 or min(ys) > y1:
        return "outside_relief_crop"
    # This intentionally means the bounding box overlaps, not proven playable intersection.
    return "partly_or_potentially_within_relief_crop"


def make_feature(key, kind, label, xy, status, **extra):
    return dict(key=key, kind=kind, label=label, xy_cm=xy,
                status=status, relief_coverage=coverage(xy), **extra)


def build(root):
    rail = read_pinned(root, "rail_profile.json")
    valley = read_pinned(root, "valley_paths.json")
    lifts = read_pinned(root, "Gondolas.json")
    pistes = read_pinned(root, "Riffelberg.json")
    for datum in (rail["centre_m"][:2], valley["origin"], lifts["origin_m"], pistes["origin_m"]):
        if list(datum) != ORIGIN:
            raise ValueError("coordinate datum mismatch")
    if valley["axes"] != "cm east and north":
        raise ValueError("valley axis mismatch")
    features = []
    track = points(rail["points_cm"])
    # Rail has been verified in an independent native trial, not as a region atlas.
    features.append(make_feature("rail:R48", "railway", "Gornergrat railway", track, "rail_trial_verified"))
    if tuple(s["station"] for s in rail["stops"]) != STATIONS:
        raise ValueError("rail stops differ from canonical service")
    for s in rail["stops"]:
        i = s["index"]
        if not (0 <= i < len(track)):
            raise ValueError("bad stop index")
        features.append(make_feature("rail-stop:" + s["station"], "rail_station", s["station"],
                                     [track[i]], "rail_trial_verified", altitude_m=s["altitude_m"]))
    used = set()
    for w in lifts["ways"] + lifts["mixed_ways"]:
        if w["id"] in used:
            raise ValueError("duplicate lift way")
        used.add(w["id"])
        xy = points(w["xy_cm"])
        kind = "mixed_lift" if w["key"] == "A2" else "gondola"
        features.append(make_feature("lift:" + w["key"], kind,
            f"{w.get('family', w['source_name'])}: {w['from']}–{w['to']}", xy,
            "reference_only", source_way=w["id"]))
        # Source-order stops remain reference only. No second ticket or interaction authority.
        for s in w["stations_in_source_order"]:
            if not 0 <= s["vertex_index"] < len(xy):
                raise ValueError("bad lift station index")
            features.append(make_feature(f"lift-stop:{w['key']}:{s['node']}", "lift_station",
                s["label"], [xy[s["vertex_index"]]], "reference_only", parent="lift:" + w["key"]))
    for w in pistes["ways"]:
        if w["id"] in used:
            continue  # Q already appears in the network
        used.add(w["id"])
        features.append(make_feature("piste-way:" + w["id"], w["kind"],
            " ".join(x for x in (w["ref"], w["name"]) if x) or "Connection",
            points(w["xy_cm"]), "reference_only", difficulty=w["difficulty"]))
    for wid, kind, _a, _b, raw in valley["ways"]:
        features.append(make_feature(f"valley:{wid}", kind, "", points(raw, north=True),
                                     "reference_only"))
    if len({f["key"] for f in features}) != len(features):
        raise ValueError("duplicate atlas feature key")
    xy = [p for f in features for p in f["xy_cm"]]
    xs, ys = zip(*xy)
    overview = [min(xs)-MARGIN_CM, min(ys)-MARGIN_CM, max(xs)+MARGIN_CM, max(ys)+MARGIN_CM]
    return dict(schema=1, axes="centimetres east and south; north up; EPSG:2056",
                origin_m=ORIGIN, local_view_cm=LOCAL, overview_cm=overview,
                relief_crop_cm=LOCAL, relief_outside="unavailable; show reference geometry only",
                credits=["© OpenStreetMap contributors, ODbL 1.0",
                         "Federal Office of Topography swisstopo (rail terrain source)"],
                licence="https://opendatacommons.org/licenses/odbl/1-0/",
                source_blobs=BLOBS, geometry=features,
                native_buildings=[], native_buildings_status="awaiting native actor survey",
                click_policy="geographic pin only; no fare, transfer, boarding or developer teleport")


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("inputs", type=Path)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    data = build(args.inputs)
    with args.output.open("x", encoding="utf8") as out:
        json.dump(data, out, ensure_ascii=False, separators=(",", ":"))
        out.write("\n")
    print(f"Atlas reference features={len(data['geometry'])} overview_cm={data['overview_cm']}")


if __name__ == "__main__":
    main()
