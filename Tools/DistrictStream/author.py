"""Produce per-target, private Meridian LOD recipes and a residency catalog.

Reads only the three attested procedural packs. Nothing is written to Unreal.
"""
from __future__ import annotations

import argparse
import collections
import gzip
import itertools
import json
import math
from pathlib import Path
import re

from streamkit import (HERE, MIB, cm, digest, encode, private, read, recipe,
                       require, source_mesh, verify_file, write)


def area(a, b, c):
    x, y, z = (b[i] - a[i] for i in range(3))
    u, v, w = (c[i] - a[i] for i in range(3))
    return .5 * math.hypot(y*w - z*v, z*u - x*w, x*v - y*u)


def reduce_faces(raw, colours, quota):
    """Keep whole authored polygon fans. Never decimate a walkable surface.

    Prefer sign faces, roof trim and broad details in distinct parts of a batch
    before filling in the next layer of smaller features. Retain original UVs,
    local positions, palette and winding. The opaque tower behind remains solid.
    """
    vertices, triangles = raw["vertices"], raw["triangles"]
    if len(triangles) <= quota:
        return dict(vertices=vertices, triangles=triangles, colours=colours)
    priority, bins = [], {}
    # forms.Mesh.face emits a fan with a unique first index for each face.
    for start, fan in itertools.groupby(triangles, key=lambda f: f[0]):
        faces = list(fan)
        anchor = vertices[start]
        square = sum(area(vertices[i], vertices[j], vertices[k]) for i,j,k in faces)
        if square <= 1.e-8:
            continue
        glow = min(1., colours[anchor[3]][3])
        score = square * (1. + glow * 3.) / math.sqrt(len(faces))
        key = tuple(math.floor(axis / 23.) for axis in anchor[:3])
        priority.append((score, start, faces, key))
        if key not in bins or score > bins[key][0]:
            bins[key] = score, start
    priority.sort(key=lambda t: (bins[t[3]][1] != t[1], -t[0], t[1]))
    chosen, ids, reduced = [], {}, []
    for _, _, fan, _ in priority:
        if len(chosen) + len(fan) > quota:
            continue
        for f in fan:
            for k in f:
                if k not in ids:
                    ids[k] = len(reduced)
                    reduced.append(vertices[k])
            chosen.append([ids[k] for k in f])
        if len(chosen) >= quota:
            break
    if not chosen and priority:
        # Single authored circular face. Retain the complete fan.
        return reduce_faces(raw, colours, min(len(triangles), max(quota+1, len(priority[0][2]))))
    require(chosen, "Source has no non-degenerate faces")
    return dict(vertices=reduced, triangles=chosen, colours=colours)


def persist(stage, uid, kind, payload):
    name = uid + "_" + kind + ".json.gz"
    path = stage / "geometry" / name
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("xb") as target, gzip.GzipFile(filename="", mode="wb", fileobj=target,
                                                  mtime=0, compresslevel=3) as gz:
        gz.write(encode(payload))
    return {"file": name, "sha256": digest(path), "faces": len(payload["triangles"])}


def paint(meta, raw):
    def linear(c):
        v = c / 255.
        return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4
    colours = []
    for name in raw["palette"]:
        rgb = bytes.fromhex(meta["palette"][name])
        require(len(rgb) == 3, "Expected RGB " + name)
        colours.append([*(linear(v) for v in rgb), max(0., min(1., meta["glow"].get(name, 0.)))])
    return colours


def bounds(raw, origin):
    lo = [min(p[i] for p in raw["vertices"]) + origin[i] for i in range(3)]
    hi = [max(p[i] for p in raw["vertices"]) + origin[i] for i in range(3)]
    a, b = cm(lo), cm(hi)
    return [min(a[0], b[0]), min(a[1], b[1]), max(a[0], b[0]), max(a[1], b[1])]


def entries(root, cfg):
    candidates, retired = [], []
    for pack in ("P02", "C1", "E1"):
        directory = root / pack
        verify_file(directory / "manifest.json", cfg["packs"][pack])
        meta = read(directory / "manifest.json")
        require(meta["revision"] == pack and len(meta["meshes"]) ==
                {"P02": 963, "C1": 138, "E1": 23}[pack], "Manifest drift " + pack)
        require(meta["origin_cm"] == [135600, -27800, 0] and meta["yaw"] == -90, "Unexpected frame")
        if pack == "P02":
            for m in meta["replace"]:
                require(re.fullmatch(r"Block_\d{2}_\d{2}_(Structure|Brick|Detail|Facade)", m["name"]),
                        "Retired preview ownership drift")
                retired.append({"mesh": "/Game/Generated/Meridian/EastReachesM02/" +
                                m["kind"] + "/SM_" + m["name"], "at": cm(m["origin"])})
        for m in sorted(meta["meshes"], key=lambda v: v["id"]):
            key = m["id"]
            require(re.fullmatch(r"[A-Za-z0-9_]+", key), "Bad asset name")
            if pack == "P02":
                # Do not split material, structure or collision for the tower shell,
                # transport portals, Cloud Walk, capital landmark or any water.
                if m["layer"] not in {"Detail", "LightArt", "Marking"} or key.startswith(
                        ("ClockGarden_", "CloudWalk_", "Portal_")):
                    continue
            require(m["solid"] is False and m["faces"] > 0, "Interactive surface " + key)
            candidates.append((pack, directory, meta, m))
    require(len(retired) == 112, "Retired block set changed")
    return candidates, retired


def cells(items, policy, root):
    # Group by surveyed artist batch centre. Exact geometry bounds drive requests,
    # so an off-centre frontage can never depend on the position of its pivot.
    buckets = collections.defaultdict(list)
    for item in items:
        x, y, _ = item["at"]
        buckets[(item["pack"] == "E1", round(x / 18000.), round(y / 18000.))].append(item)
    batches = []
    for key, entries in sorted(buckets.items()):
        current, cost = [], 0
        for row in sorted(entries, key=lambda j: j["uid"]):
            if current and cost + row["cost"] > policy["cell_mib"] * MIB:
                batches.append(current)
                current, cost = [], 0
            current.append(row)
            cost += row["cost"]
        if current:
            batches.append(current)
    result = []
    for index, group in enumerate(batches):
        name = policy["revision"] + "_S%04d" % index
        rect = [(min if i < 2 else max)(r["bounds"][i] for r in group) for i in range(4)]
        result.append(dict(key=name, package=root + "/Cells/" + name,
                           items=[v["uid"] for v in group], bounds=rect,
                           cost=sum(v["cost"] for v in group),
                           faces=sum(v["near_faces"] for v in group)))
    return result


def arrival_envelope(groups, radius, policy):
    """Upper bound on simultaneously mandatory levels at ANY single destination.

    Expand each rectangle by a square, covering the runtime's rounded corners.
    Every maximum is attained at a left boundary and a bottom boundary. Add
    touching intervals before removing them so an edge shared by cells counts.
    """
    rects = [(r["bounds"][0]-radius, r["bounds"][1]-radius,
              r["bounds"][2]+radius, r["bounds"][3]+radius, r) for r in groups]
    limits = dict(levels=policy["active_levels"], faces=policy["detail_faces"],
                  bytes=policy["detail_mib"] * MIB)
    peaks = {key:0 for key in limits}
    witness = {}
    for x in sorted({r[0] for r in rects}):
        events = []
        for left, bottom, right, top, cell in rects:
            if left <= x <= right:
                events.extend([(bottom, 0, cell["key"], cell), (top, 1, cell["key"], cell)])
        active = set()
        use = {key:0 for key in limits}
        for y, end, key, cell in sorted(events):
            delta = -1 if end else 1
            use["levels"] += delta
            use["bytes"] += delta*cell["cost"]
            use["faces"] += delta*cell["faces"]
            if end:
                active.remove(key)
                continue
            active.add(key)
            for measure in limits:
                if use[measure] > peaks[measure]:
                    peaks[measure] = use[measure]
                    witness[measure] = {"xy":[x,y], "keys":sorted(active)}
    for measure in limits:
        require(peaks[measure] <= limits[measure], "Arrival budget cannot be guaranteed for " +
                measure + " " + repr((peaks[measure], limits[measure], witness[measure])) +
                ". Rebatch the cited footprints. Do not relax the arrival gate.")
    return dict(radius_cm=radius, upper_bounds=peaks, limits=limits, witness=witness)


def build(packs, stage, tier):
    cfg = read(HERE / "STAGE.json")
    policy = cfg["tiers"][tier]
    rev = policy["revision"]
    root = "/Game/DistrictStream/" + rev
    require(not stage.exists(), "Use an empty, new staging path")
    candidates, retired = entries(packs, cfg)
    total = sum(m["faces"] ** .58 for _, _, _, m in candidates)
    items, pinned = [], []
    for pack, directory, meta, m in candidates:
        key = m["id"]
        source = directory / (key + ".json.gz")
        verify_file(source, m["sha256"])
        with gzip.open(source, "rt", encoding="utf-8") as f:
            raw = json.load(f)
        require(m["faces"] == len(raw["triangles"]), "Face count drift " + key)
        rect = bounds(raw, m["origin"])
        # Do not accidentally make one district-sized artwork drive all residency.
        if max(rect[2]-rect[0], rect[3]-rect[1]) > 68000.:
            pinned.append({"mesh": source_mesh(pack, m), "reason": "span", "faces": m["faces"]})
            continue
        uid = pack + "_" + key
        colours = paint(meta, raw)
        proxy_limit = max(4, int(policy["proxy_faces"] * .93 * m["faces"] ** .58 / total))
        proxy = persist(stage, uid, "Far", reduce_faces(raw, colours, proxy_limit))
        near = None
        faces = m["faces"]
        if tier == "Phone":
            # Derive a separate lightweight, texture-free medium representation.
            # Phone cells carry no reference to the full source mesh.
            target = min(60000, max(proxy["faces"] * 4, int(faces * .34)))
            near = persist(stage, uid, "Near", reduce_faces(raw, colours, target))
            faces = near["faces"]
        # Conservative planning unit, not process RAM or an on-device observation.
        cost = 65536 + 192 * faces
        if cost > policy["cell_mib"] * MIB:
            pinned.append({"mesh": source_mesh(pack, m), "reason": "size", "faces": m["faces"]})
            continue
        rows = {"C1": "EBM_INTERIOR_STREET", "E1": "EBM_MARQUEE_E1",
                "P02": "EBM_FUTURE_" + m["layer"].upper()}
        items.append(dict(uid=uid, owner_tag=rows[pack], pack=pack, source=source_mesh(pack, m),
                          at=cm(m["origin"]), bounds=rect, source_faces=m["faces"],
                          near_faces=faces, proxy=proxy, near=near, cost=cost,
                          low=root + "/Far/SM_" + uid,
                          high=root + "/Near/SM_" + uid if near else source_mesh(pack, m)))
    groups = cells(items, policy, root)
    proxy_faces = sum(i["proxy"]["faces"] for i in items)
    proxy_cost = 16384 * len(items) + 192 * proxy_faces
    counts = collections.Counter(t["pack"] for t in items)
    require(len({i["uid"] for i in items}) == len(items) and len(groups) > policy["active_levels"],
            "Invalid or empty residency inventory")
    require(counts["P02"] > 30 and counts["C1"] > 100 and counts["E1"] >= 12,
            "Insufficient scope after size and span checks. Review pinned batches")
    require(proxy_faces <= policy["proxy_faces"] and proxy_cost <= MIB * policy["proxy_mib"],
            "Proxy budget exceeded. Reduce proxy face share in a reviewed recipe")
    write(stage / "plan.json", dict(schema=1, source=cfg["host"], source_sha256=cfg["host_sha256"],
          tier=tier, policy=policy, root=root, map=cfg["host"][:-3] + rev, packs=cfg["packs"],
          recipe=recipe(), items=items, cells=groups, retired=retired, pinned=pinned,
          arrival=arrival_envelope(groups, cfg["arrival_radius_cm"], policy),
          stats=dict(items=len(items), groups=len(groups), sources=counts, proxy_faces=proxy_faces,
                     proxy_estimate=proxy_cost, original_faces=sum(i["source_faces"] for i in items),
                     detail_faces=sum(i["near_faces"] for i in items))))
    print("EBM_DS_RECIPE", rev, len(groups), len(items), digest(stage / "plan.json"))


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("packs", type=Path, help="Private folder with P02, C1 and E1 subdirectories")
    cli.add_argument("stage", type=Path)
    cli.add_argument("--tier", choices=["Desktop", "Phone"], required=True)
    args = cli.parse_args()
    build(args.packs.resolve(), private(args.stage), args.tier)
