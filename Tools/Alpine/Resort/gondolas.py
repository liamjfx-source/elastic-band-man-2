"""Author the nine gondola ways and the separate mixed line in the R48 snapshot.

The raw tag strings and source way orientation are retained. The passenger
itinerary is a separate layer, with no implicit walk, lift or ticket between
adjacent stations. Do not treat line vertices as surveyed tower locations.
"""
import argparse
from collections import defaultdict
from decimal import Decimal
import hashlib
import json
from pathlib import Path

from extract import ORIGIN, SOURCE_COMMIT, read, write

RAW = "019add094dc13024b990734e0a4ae2e1103b90eeb95baf28cd712c424a9fad6b"

# Key, family, source way, oriented endpoints, reverse from map direction.
SECTIONS = (
    ("Q", "Riffelberg Express", 22337636, "Furi", "Riffelberg", False),
    ("ME1", "Matterhorn Express", 903540909, "Zermatt", "Furi", False),
    ("ME2", "Matterhorn Express", 46715051, "Furi", "Schwarzsee", False),
    ("ME3", "Matterhorn Express", 333301451, "Schwarzsee", "Furgg", True),
    ("ME4", "Matterhorn Express", 333301450, "Furgg", "Trockener Steg", False),
    ("K1", "Kumme", 660153038, "Tuftern", "Tufternkumme", False),
    ("K2", "Kumme", 903540908, "Tufternkumme", "Rothorn", False),
    ("GR1", "Glacier Ride I", 519981791, "Trockener Steg", "Klein Matterhorn", True),
    ("GR2", "Glacier Ride II", 618950310, "Italian terminal", "Klein Matterhorn", False),
)


def collect(folder):
    payload = (folder / "routes_osm.json").read_bytes().replace(b"\r\n", b"\n")
    if hashlib.sha256(payload).hexdigest() != RAW:
        raise ValueError("Expected the frozen routes_osm.json from #44")
    osm = json.loads(payload)
    guide = read(folder, "route_guides.json")
    lines = {i: tags for i, tags, _ in osm["lines"]}
    mapped = {int(r["id"][1:]): r for r in guide["features"] if r["kind"] == "gondola"}
    if set(mapped) != {s[2] for s in SECTIONS}:
        raise ValueError("New or removed gondola sections require an explicit review")
    hybrid = {int(r["id"][1:]): r for r in guide["features"] if r["kind"] == "mixed_lift"}
    if set(hybrid) != {171854366}:
        raise ValueError("Review the mixed lift separately from the dedicated lines")
    stations = defaultdict(list)
    for i, tags, (e, n) in osm["points"]:
        if tags.get("aerialway") != "station":
            continue
        xy = round((e-ORIGIN[0])*100), round((ORIGIN[1]-n)*100)
        stations[xy].append({"node": i, "label": tags.get("name"), "ele": tags.get("ele")})
    def markers(xy):
        return [dict(station, vertex_index=i) for i, pt in enumerate(xy)
                for station in stations.get(tuple(pt), [])]

    items = []
    for key, family, way, start, finish, reverse in SECTIONS:
        source = mapped[way]
        tags = lines[way]
        xy = source["xy_cm"]
        marks = markers(xy)
        duration = tags["aerialway:duration"]
        items.append({
            "key": key, "family": family, "from": start, "to": finish,
            "reverse_for_trip": reverse, "id": source["id"], "source_name": source["name"],
            "ref": source["ref"], "plan_m": source["plan_length_m"],
            "places": int(tags["aerialway:occupancy"]), "nominal_people_hour": int(tags["aerialway:capacity"]),
            "source_duration": duration, "reference_seconds": int(Decimal(duration)*60),
            "stations_in_source_order": marks, "xy_cm": xy
        })
    source = hybrid[171854366]
    tags = lines[171854366]
    mixed = {
        "key": "A2", "source_name": source["name"], "id": source["id"], "ref": source["ref"],
        "kind": source["kind"], "from": "Sunnegga", "to": "Blauherd", "reverse_for_trip": False,
        "plan_m": source["plan_length_m"], "source_occupancy": tags["aerialway:occupancy"],
        "nominal_people_hour": int(tags["aerialway:capacity"]), "source_duration": tags["aerialway:duration"],
        "stations_in_source_order": markers(source["xy_cm"]), "xy_cm": source["xy_cm"]
    }
    return {
        "schema": 2, "source": guide["source"], "licence": "https://opendatacommons.org/licenses/odbl/1-0/",
        "source_commit": SOURCE_COMMIT, "timestamp": guide["timestamp"], "origin_m": ORIGIN[:2],
        "frame": "EPSG:2056. Original vertex order, centimetres east and south, no cable elevations.",
        "use": "Authoring reference only. Service, stations, dwell times, loading and tower profiles need review.",
        "itineraries": [["Q"], ["ME1", "ME2", "ME3", "ME4"], ["K1", "K2"], ["GR1"], ["GR2"]],
        "ways": items, "mixed_ways": [mixed],
    }


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("alpine_data", type=Path)
    parser.add_argument("output", type=Path, help="Source directory. Never replaces a file.")
    args = parser.parse_args()
    payload = collect(args.alpine_data)
    args.output.mkdir(parents=True, exist_ok=True)
    write(args.output, "Gondolas.json", payload)
