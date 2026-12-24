"""Extract the local public map from Geofabrik Switzerland PBF.

OSM-derived geography belongs only in the separately credited ODbL data.
Do not join source metadata, personal data or external files to game code.
"""
import argparse
import hashlib
import json
from pathlib import Path

import osmium as osm
from pyproj import Transformer

TOWN = (7.724, 45.991, 7.773, 46.041)
AREA = (7.628, 45.918, 7.858, 46.069)
MAP_KEYS = ("piste:type", "piste:name", "piste:ref", "piste:difficulty", "piste:grooming",
            "piste:oneway", "aerialway", "railway", "station", "route", "rack", "gauge",
            "building", "building:levels", "roof:shape", "roof:direction", "height", "highway",
            "waterway", "natural", "landuse", "bridge", "tunnel", "layer", "service", "area",
            "ele", "ref", "name", "aerialway:capacity", "aerialway:occupancy", "aerialway:duration")
STOPS = {"station", "halt", "tram_stop", "stop", "platform"}
LOCAL = {"piste:type", "aerialway", "railway", "building", "highway", "waterway", "natural", "landuse"}
LV = Transformer.from_crs(4326, 2056, always_xy=True)


def inside(p, bbox):
    a, b, c, d = bbox
    return a <= p.lon <= c and b <= p.lat <= d


def projected(node):
    return [round(x, 2) for x in LV.transform(node.lon, node.lat)]


def tags(item):
    return {k: t for k, t in item.tags if k in MAP_KEYS}


def routes(src):
    elements, station, local, lines = [], [], [], []
    reader = osm.FileProcessor(src).with_locations("flex_mem").with_filter(
        osm.filter.KeyFilter(*sorted(LOCAL | {"route"})))
    stamp = reader.header.get("osmosis_replication_timestamp")
    for item in reader:
        if item.is_node():
            if not inside(item.location, AREA):
                continue
            if ("aerialway" in item.tags or item.tags.get("railway") in STOPS
                    or item.tags.get("natural") == "peak"):
                station.append([item.id, tags(item), projected(item.location)])
        elif item.is_way():
            if len(item.nodes) < 2 or not item.nodes[0].location.valid():
                continue
            first = item.nodes[0].location
            if not inside(first, AREA):
                continue
            key = next((k for k in ("piste:type", "aerialway", "railway", "building", "highway",
                                    "waterway", "natural", "landuse") if k in item.tags), None)
            if key in {"building", "highway", "waterway"}:
                if not inside(first, TOWN):
                    continue
                bucket = local
            elif key in {"natural", "landuse"}:
                if item.tags.get(key) not in {"wood", "forest", "glacier", "water"}:
                    continue
                bucket = local
            elif key:
                bucket = lines
            else:
                continue
            if not all(p.location.valid() for p in item.nodes):
                continue
            data = tags(item)
            if key == "building":
                # The review uses footprints and heights only.
                data = {k: v for k, v in data.items() if k in ("building", "building:levels",
                        "height", "roof:shape", "roof:direction")}
            bucket.append([item.id, data, [projected(p.location) for p in item.nodes]])
        elif item.is_relation() and item.tags.get("route") in {"train", "railway", "piste", "ski"}:
            elements.append((item.id, tags(item), [(m.type, m.ref, m.role) for m in item.members]))
    ids = {"w": {k for k, *_ in lines}, "n": {k for k, *_ in station}}
    rel = [(k, t, [m for m in members if m[1] in ids.get(m[0], ())]) for k, t, members in elements]
    rel = [r for r in rel if r[2]]
    with src.open("rb") as stream:
        digest = hashlib.file_digest(stream, "sha256").hexdigest()
    return dict(source="© OpenStreetMap contributors, ODbL 1.0 via Geofabrik",
                timestamp=stamp, sha256=digest, crs="EPSG:2056", points=station,
                lines=lines, relations=rel, context=local)


if __name__ == "__main__":
    ap = argparse.ArgumentParser(description=__doc__)
    ap.add_argument("input", type=Path)
    ap.add_argument("output", type=Path)
    args = ap.parse_args()
    result = routes(args.input)
    print(result["timestamp"], {k: len(result[k]) for k in ("points", "lines", "relations", "context")})
    args.output.write_text(json.dumps(result, ensure_ascii=False, separators=(",", ":")), encoding="utf-8")
