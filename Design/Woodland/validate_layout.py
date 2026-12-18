#!/usr/bin/env python3
"""Validate layout data only. No Unreal import, gameplay simulation or asset writes."""
import argparse
import heapq
import json
import math
from itertools import combinations
from pathlib import Path


class LayoutError(ValueError):
    pass


def need(condition, message):
    if not condition:
        raise LayoutError(message)


def finite(value):
    return type(value) in (int, float) and math.isfinite(value)


def point(p):
    return isinstance(p, list) and len(p) == 3 and all(map(finite, p))


def rect(r):
    return (isinstance(r, list) and len(r) == 4 and all(map(finite, r))
            and r[0] < r[2] and r[1] < r[3])


def contains(r, p, margin=0):
    return all(r[i] + margin <= p[i] <= r[i + 2] - margin for i in (0, 1))


def overlaps(a, b):
    return all(max(a[i], b[i]) <= min(a[i + 2], b[i + 2]) for i in (0, 1))


def hits_rectangle(a, b, r, margin=0):
    """Slab intersection on a finite segment (closed rectangle)."""
    near, far = 0.0, 1.0
    for i in (0, 1):
        lo, hi = r[i] - margin, r[i + 2] + margin
        delta = b[i] - a[i]
        if delta == 0:
            if not lo <= a[i] <= hi:
                return False
            continue
        s, t = sorted(((lo - a[i]) / delta, (hi - a[i]) / delta))
        near, far = max(near, s), min(far, t)
        if near > far:
            return False
    return True


def segment_distance(p, a, b):
    delta = [b[i] - a[i] for i in (0, 1)]
    squared = sum(x * x for x in delta)
    w = 0 if not squared else sum((p[i] - a[i]) * delta[i] for i in (0, 1)) / squared
    w = min(1, max(0, w))
    return math.dist(p[:2], [a[i] + w * delta[i] for i in (0, 1)])


def distances(graph, source):
    found = {source: 0.0}
    frontier = [(0.0, source)]
    while frontier:
        cost, node = heapq.heappop(frontier)
        if cost != found[node]:
            continue
        for nxt, weight in graph[node]:
            new = cost + weight
            if new < found.get(nxt, math.inf):
                found[nxt] = new
                heapq.heappush(frontier, (new, nxt))
    return found


def unique_json(items):
    result = {}
    for key, value in items:
        need(key not in result, f"duplicate JSON key {key}")
        result[key] = value
    return result


def read(path):
    return json.loads(path.read_text(encoding="utf-8"), object_pairs_hook=unique_json)


def validate(d):
    need(d["schema_version"] == 1 and d["coordinate_system"]["units"] == "cm", "unsupported schema/units")
    bounds, river, nodes, limits = (d[k] for k in ("bounds_xy_cm", "river", "nodes", "limits"))
    water = river["bounds_xy_cm"]
    need(rect(bounds) and rect(water) and contains(bounds, water[:2]) and
         contains(bounds, water[2:]), "river outside bounds or invalid rectangle")
    need(water[1::2] == bounds[1::2], "river must span the slice north/south")
    need(all(finite(limits[k]) and limits[k] > 0 for k in (
        "minimum_trail_width_cm", "maximum_grade", "maximum_resource_offset_cm",
        "minimum_station_offset_cm", "maximum_station_offset_cm", "maximum_tutorial_walk_cm")),
        "invalid layout limits")
    need(all(point(p) and contains(bounds, p) for p in nodes.values()), "invalid or out-of-bounds node")
    need(nodes.get("tent_start") == [0, 0, 0], "tent trailhead must be the local origin")
    need(all(finite(river[k]) for k in ("water_z_cm", "bed_z_cm", "end_bearing_cm",
                                       "minimum_clearance_cm"))
         and river["bed_z_cm"] < river["water_z_cm"] < 0
         and river["end_bearing_cm"] > 0 and river["minimum_clearance_cm"] > 0,
         "invalid river heights or bridge requirements")
    graph, safe = ({n: [] for n in nodes} for _ in range(2))
    seen = set()
    crossing = None
    edges = []
    for e in d["edges"]:
        a, b, w = (e[k] for k in ("from", "to", "width_cm"))
        pair = frozenset((a, b))
        need(a in nodes and b in nodes and a != b and pair not in seen, f"invalid or duplicate edge {a}/{b}")
        seen.add(pair)
        x, y = nodes[a], nodes[b]
        horizontal = math.dist(x[:2], y[:2])
        need(finite(w), f"invalid trail width {a}/{b}")
        half = w / 2
        need(finite(w) and w >= limits["minimum_trail_width_cm"] and
             contains(bounds, x, half) and contains(bounds, y, half), f"narrow or out-of-bounds trail {a}/{b}")
        need(horizontal > 0 and abs(x[2] - y[2]) <= horizontal * limits["maximum_grade"], f"grade too steep {a}/{b}")
        need(e["kind"] in ("trail", "ramp", "deck") and e["risk"] in ("safe", "optional_combat"),
             f"invalid edge kind or risk {a}/{b}")
        edges.append((x, y, half, e["risk"]))
        if e["kind"] == "deck":
            need(crossing is None and pair == frozenset(river["bridge_edge"]) and e["risk"] == "safe",
                 "unexpected bridge deck")
            left, right = sorted((x, y))
            need(left[0] <= water[0] - river["end_bearing_cm"]
                 and right[0] >= water[2] + river["end_bearing_cm"]
                 and left[1] == right[1] and left[2] == right[2]
                 and water[1] + half <= left[1] <= water[3] - half
                 and min(x[2], y[2]) - river["water_z_cm"] >= river["minimum_clearance_cm"],
                 "inadequate bridge crossing, width envelope, bearing or clearance")
            crossing = pair
        else:
            # Width is perpendicular to the path; on the straight ramps there is no
            # X inflation. For all others use a conservative rectangular envelope.
            pad = 0 if e["kind"] == "ramp" and x[1] == y[1] else half
            need(not hits_rectangle(x, y, water, pad), f"non-deck trail intersects river {a}/{b}")
            if e["kind"] == "ramp":
                need(e["risk"] == "safe" and len(pair & frozenset(river["bridge_edge"])) == 1,
                     f"ramp does not lead to a safe deck landing {a}/{b}")
        length = math.dist(x, y)
        for target in (graph, safe) if e["risk"] == "safe" else (graph,):
            target[a].append((b, length))
            target[b].append((a, length))
    need(crossing is not None, "missing bridge")
    for landing in crossing:
        need(sum(e["kind"] == "ramp" and landing in (e["from"], e["to"]) for e in d["edges"]) == 1,
             f"bridge missing approach ramp at {landing}")
    all_reach = distances(graph, "tent_start")
    safe_reach = distances(safe, "tent_start")
    need(set(all_reach) == set(nodes), "orphan waypoint")
    need(set(d["stations"]) == {"tent", "sawmill", "workbench", "clinic"}, "missing or unknown station")
    node_bindings = {"tent":"tent_start", "sawmill":"mill_yard", "workbench":"craft_yard", "clinic":"clinic_front"}
    footprints = []
    for name, s in d["stations"].items():
        n, use, box = s["node"], s["use_cm"], s["footprint_xy_cm"]
        need(n == node_bindings[name] and n in safe_reach and point(use) and contains(bounds, use),
             f"invalid or unreachable station {name}")
        need(rect(box) and contains(bounds, box[:2]) and contains(bounds, box[2:])
             and not overlaps(box, water) and not contains(box, use), f"invalid station footprint {name}")
        need(limits["minimum_station_offset_cm"] <= math.dist(use, nodes[n]) <= limits["maximum_station_offset_cm"],
             f"station action marker off approach {name}")
        need(not any(hits_rectangle(x, y, box, half) for x, y, half, _ in edges),
             f"station blocks trail {name}")
        footprints.append(box)
    need(not any(overlaps(a, b) for a, b in combinations(footprints, 2)), "overlapping stations")
    markers = set()
    for r in d["resources"]:
        n, p = r["node"], r["ground_cm"]
        need(r["id"] not in markers and n in safe_reach and point(p) and contains(bounds, p) and
             not contains(water, p) and not any(contains(box, p) for box in footprints) and
             not any(segment_distance(p, x, y) <= half for x, y, half, _ in edges) and
             math.dist(p, nodes[n]) <= limits["maximum_resource_offset_cm"], f"invalid resource {r['id']}")
        markers.add(r["id"])
    need(sum(r["kind"] == "logs" and r["node"] == "wood_glade" for r in d["resources"]) >= 2
         and any(r["kind"] == "stone" and r["node"] == "stone_turn" for r in d["resources"]),
         "starter gathering incomplete")
    encounter = d["encounter"]
    end, gate, retreat, clinic = (encounter[k] for k in ("node", "warning_node", "fallback_retreat_node", "recovery_node"))
    spawn, radius = encounter["spawn_cm"], encounter["separation_radius_cm"]
    need(finite(radius) and radius > 0 and point(spawn) and contains(bounds, spawn, radius)
         and end in all_reach and end not in safe_reach and nodes[end] == spawn and gate not in safe_reach
         and retreat in safe_reach and clinic == node_bindings["clinic"] and clinic in safe_reach, "invalid optional encounter")
    risky = [e for e in d["edges"] if e["risk"] == "optional_combat"]
    need(len(risky) == 2 and {frozenset((e["from"], e["to"])) for e in risky} ==
         {frozenset((retreat, gate)), frozenset((gate, end))}, "encounter missing signed single-branch approach/retreat")
    need(all(segment_distance(spawn, x, y) > radius + half for x, y, half, risk in edges if risk == "safe"),
         "encounter envelope overlaps a safe route")
    need(math.dist(spawn[:2], nodes[gate][:2]) > radius, "warning marker inside encounter envelope")
    need("town_exit" in safe_reach, "town exit must be on a safe route")
    expected = [("wake","tent_start"),("gather_logs","wood_glade"),("cross_bridge","bridge_east"),
                ("process_timber","mill_yard"),("craft_first_tool","craft_yard")]
    order = [(s["step"], s["node"]) for s in d["tutorial_route"]]
    need(order == expected, "tutorial route should be tent → logs → crossing → mill → bench")
    walk = sum(distances(safe, a).get(b, math.inf) for (_, a), (_, b) in zip(order, order[1:]))
    need(walk <= limits["maximum_tutorial_walk_cm"], "tutorial walk excessive or disconnected")
    return {"nodes":len(nodes), "edges":len(edges), "resources":len(markers), "stations":len(footprints),
            "tutorial_walk_m":round(walk / 100, 1),
            "clinic_to_tent_walk_m":round(safe_reach[clinic] / 100, 1)}


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("layout", type=Path, nargs="?", default=Path(__file__).with_name("starter_layout.json"))
    args = cli.parse_args()
    try:
        result = validate(read(args.layout))
    except (OSError, KeyError, TypeError, ValueError, IndexError) as error:
        cli.exit(1, f"Invalid Woodland layout: {error}\n")
    print(json.dumps(result, indent=2))


if __name__ == "__main__":
    main()
