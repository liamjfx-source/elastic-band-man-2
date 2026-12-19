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


def reachable_without(graph, source, blocked):
    seen = {source, blocked}
    frontier = [source] if source != blocked else []
    while frontier:
        for nxt, _ in graph[frontier.pop()]:
            if nxt not in seen:
                seen.add(nxt)
                frontier.append(nxt)
    return seen - {blocked}


def clear_access(a, b, footprints, water, bounds, limits):
    clearance = limits["minimum_marker_clearance_cm"]
    return (contains(bounds, a, clearance) and contains(bounds, b, clearance)
            and not hits_rectangle(a, b, water, clearance)
            and not any(hits_rectangle(a, b, box, clearance) for box in footprints)
            and abs(a[2] - b[2]) <= math.dist(a[:2], b[:2]) * limits["maximum_grade"])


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
    need(type(d["schema_version"]) is int and d["schema_version"] == 2 and d["coordinate_system"]["units"] == "cm", "unsupported schema/units")
    bounds, river, nodes, limits = (d[k] for k in ("bounds_xy_cm", "river", "nodes", "limits"))
    water = river["bounds_xy_cm"]
    need(rect(bounds) and rect(water) and contains(bounds, water[:2]) and
         contains(bounds, water[2:]), "river outside bounds or invalid rectangle")
    need(water[1::2] == bounds[1::2], "river must span the slice north/south")
    need(all(finite(limits[k]) and limits[k] > 0 for k in (
        "minimum_trail_width_cm", "maximum_grade", "maximum_resource_offset_cm",
        "minimum_station_offset_cm", "maximum_station_offset_cm", "maximum_tutorial_walk_cm",
        "minimum_marker_clearance_cm", "minimum_resource_spacing_cm", "minimum_encounter_separation_radius_cm")),
        "invalid layout limits")
    need(all(point(p) and contains(bounds, p) for p in nodes.values()), "invalid or out-of-bounds node")
    need(nodes.get("tent_start") == [0, 0, 0], "tent trailhead must be the local origin")
    need(all(finite(river[k]) for k in ("water_z_cm", "bed_z_cm", "end_bearing_cm",
                                       "minimum_clearance_cm"))
         and river["bed_z_cm"] < river["water_z_cm"] < 0
         and river["end_bearing_cm"] > 0 and river["minimum_clearance_cm"] > 0,
         "invalid river heights or bridge requirements")
    need(limits["minimum_marker_clearance_cm"] >= 60
         and limits["minimum_resource_spacing_cm"] >= 150
         and limits["minimum_encounter_separation_radius_cm"] >= 1000,
         "clearance or encounter safety minimum weakened")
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
        need(e["kind"] in ("trail", "ramp", "deck", "pavement") and e["risk"] in ("safe", "optional_combat"),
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
    node_bindings = {"tent": "tent_start", "sawmill": "mill_yard", "workbench": "craft_yard",
                     "clinic": "clinic_front", "shop": "shop_front"}
    need(set(d["stations"]) == set(node_bindings), "missing or unknown station")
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
        yaw = s["front_yaw_deg"]
        need(finite(yaw), f"invalid station yaw {name}")
        dx = use[0] - (box[0] + box[2]) / 2
        dy = use[1] - (box[1] + box[3]) / 2
        facing = math.cos(math.radians(yaw)) * dx + math.sin(math.radians(yaw)) * dy
        need(facing >= .5 * math.hypot(dx, dy), f"station front faces away from approach {name}")
        footprints.append(box)
    need(not any(overlaps(a, b) for a, b in combinations(footprints, 2)), "overlapping stations")
    access_spurs = []
    for name, s in d["stations"].items():
        a, b = nodes[s["node"]], s["use_cm"]
        need(clear_access(a, b, footprints, water, bounds, limits), f"blocked station approach {name}")
        access_spurs.append((a, b))
    town = d["town_street"]
    town_bounds = town["bounds_xy_cm"]
    street_nodes = ["town_exit", "shop_front", "clinic_front", "town_end"]
    need(town["name"] == "Old Terrace Road" and town["gateway_node"] == street_nodes[0]
         and town["first_street_nodes"] == street_nodes and rect(town_bounds)
         and contains(bounds, town_bounds[:2]) and contains(bounds, town_bounds[2:])
         and town_bounds[0] == nodes["town_exit"][0] and town_bounds[0] > water[2]
         and all(contains(town_bounds, nodes[n]) for n in street_nodes), "invalid first town street")
    pavement = {frozenset((e["from"], e["to"])) for e in d["edges"] if e["kind"] == "pavement" and e["risk"] == "safe"}
    need(pavement == {frozenset((a, b)) for a, b in zip(street_nodes, street_nodes[1:])},
         "first town street needs a continuous safe pavement")
    need(not (set(street_nodes[1:]) & reachable_without(graph, "tent_start", "town_exit")),
         "town buildings can be reached before the town gateway")
    clinic_spec, shop_spec = (d["stations"][x] for x in ("clinic", "shop"))
    need(clinic_spec.get("purpose") == "hospital_recovery" and clinic_spec.get("atlas_building_id") == "F111"
         and shop_spec.get("purpose") == "safe_shop_and_loot_securing", "wrong hospital or safe shop purpose")
    for spec in (clinic_spec, shop_spec):
        box = spec["footprint_xy_cm"]
        need(contains(town_bounds, box[:2]) and contains(town_bounds, box[2:])
             and contains(town_bounds, spec["use_cm"]), "town footprint outside first town street")
    spawn_marker = clinic_spec["recovery_spawn_cm"]
    clinic_node = nodes[clinic_spec["node"]]
    need(point(spawn_marker) and contains(town_bounds, spawn_marker)
         and clear_access(clinic_node, spawn_marker, footprints, water, bounds, limits)
         and 100 <= math.dist(spawn_marker, clinic_spec["use_cm"]) <= 350,
         "invalid hospital recovery approach")
    access_spurs.append((clinic_node, spawn_marker))
    markers = set()
    resource_positions = []
    counts = {"logs": 0, "stone": 0, "scrap": 0}
    for r in d["resources"]:
        n, p = r["node"], r["ground_cm"]
        need(r["kind"] in counts and type(r["quantity"]) is int and r["quantity"] == 1
             and isinstance(r["id"], str) and bool(r["id"]), "invalid resource kind or single-pickup quantity")
        need(r["id"] not in markers and n in safe_reach and point(p) and contains(bounds, p) and
             not contains(water, p) and not any(contains(box, p) for box in footprints) and
             not any(segment_distance(p, x, y) <= half for x, y, half, _ in edges) and
             math.dist(p, nodes[n]) <= limits["maximum_resource_offset_cm"], f"invalid resource {r['id']}")
        need(all(math.dist(p[:2], q[:2]) >= limits["minimum_resource_spacing_cm"] for q in resource_positions),
             "resource markers too close")
        need(clear_access(nodes[n], p, footprints, water, bounds, limits), "blocked resource approach")
        resource_positions.append(p)
        access_spurs.append((nodes[n], p))
        markers.add(r["id"])
        if n == {"logs": "wood_glade", "stone": "stone_turn", "scrap": "scrap_pullout"}[r["kind"]]:
            counts[r["kind"]] += r["quantity"]
    craft = d["first_craft"]
    need(all(type(v) is int for v in (list(craft["requires"].values()) +
                                      list(craft["axe_requires"].values()) +
                                      [craft["mill_output_per_log"]])), "non-integer starter craft quantities")
    need(craft == {"requires": {"logs": 1, "scrap": 3}, "mill_output_per_log": 2,
                   "axe_requires": {"timber": 2, "scrap": 3}, "wood_node": "wood_glade",
                   "scrap_node": "scrap_pullout", "mill_station": "sawmill", "bench_station": "workbench"},
         "starter craft contract mismatch")
    need(counts["logs"] >= 2 and counts["stone"] >= 1 and counts["scrap"] >= craft["requires"]["scrap"],
         "starter gathering incomplete: provide three safe scrap pickups before the mill")
    encounter = d["encounter"]
    end, gate, retreat, clinic = (encounter[k] for k in ("node", "warning_node", "fallback_retreat_node", "recovery_node"))
    spawn, radius = encounter["spawn_cm"], encounter["separation_radius_cm"]
    need(finite(radius) and radius >= limits["minimum_encounter_separation_radius_cm"] and point(spawn) and contains(bounds, spawn, radius)
         and end in all_reach and end not in safe_reach and nodes[end] == spawn and gate not in safe_reach
         and retreat in safe_reach and clinic == node_bindings["clinic"] and clinic in safe_reach, "invalid optional encounter")
    risky = [e for e in d["edges"] if e["risk"] == "optional_combat"]
    need(len(risky) == 2 and {frozenset((e["from"], e["to"])) for e in risky} ==
         {frozenset((retreat, gate)), frozenset((gate, end))}, "encounter missing signed single-branch approach/retreat")
    need(all(segment_distance(spawn, x, y) > radius + half for x, y, half, risk in edges if risk == "safe"),
         "encounter envelope overlaps a safe route")
    need(all(segment_distance(spawn, a, b) > radius + limits["minimum_marker_clearance_cm"]
             for a, b in access_spurs), "encounter envelope overlaps a safe access spur")
    need(math.dist(spawn[:2], nodes[gate][:2]) > radius, "warning marker inside encounter envelope")
    need("town_exit" in safe_reach, "town exit must be on a safe route")
    expected = [("wake","tent_start"),("gather_logs","wood_glade"),("cross_bridge","bridge_east"),
                ("collect_first_axe_scrap","scrap_pullout"),("process_timber","mill_yard"),("craft_first_tool","craft_yard")]
    order = [(s["step"], s["node"]) for s in d["tutorial_route"]]
    need(order == expected, "tutorial route should be tent → logs → crossing → scrap → mill → bench")
    # This is a conservative walking budget: all first-craft pickups are out-and-back
    # from their trail node; no overlapping lines or unsafe shortcuts are assumed.
    need("mill_yard" not in reachable_without(safe, "tent_start", "scrap_pullout"),
         "starter scrap pullout bypasses the safe mill route")
    walk = sum(distances(safe, a).get(b, math.inf) for (_, a), (_, b) in zip(order, order[1:]))
    log_spurs = [math.dist(nodes[r["node"]], r["ground_cm"]) for r in d["resources"]
                 if r["kind"] == "logs" and r["node"] == "wood_glade"]
    scrap_spurs = [math.dist(nodes[r["node"]], r["ground_cm"]) for r in d["resources"]
                   if r["kind"] == "scrap" and r["node"] == "scrap_pullout"]
    walk += 2 * (min(log_spurs) + sum(sorted(scrap_spurs)[:3])
                 + math.dist(nodes["mill_yard"], d["stations"]["sawmill"]["use_cm"]))
    walk += math.dist(nodes["craft_yard"], d["stations"]["workbench"]["use_cm"])
    need(walk <= limits["maximum_tutorial_walk_cm"], "tutorial walk excessive or disconnected")
    return {"nodes":len(nodes), "edges":len(edges), "resources":len(markers), "stations":len(footprints),
            "tutorial_walk_m":round(walk / 100, 1), "safe_starter_scrap":counts["scrap"],
            "hospital_atlas_id":clinic_spec["atlas_building_id"],
            "clinic_to_tent_walk_m":round((safe_reach[clinic] + math.dist(clinic_node, spawn_marker)) / 100, 1)}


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
