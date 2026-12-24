"""Isolate one surveyed roof and the exact course lines from the locked R48 source.

Read local public inputs only. Source credits and frame definitions travel with
each subset. No Unreal world is opened. Run once to author the review pack.
"""
import argparse
import hashlib
import json
from pathlib import Path

SOURCE_COMMIT = "a4e01795248303a942369d6e4e3620b5f3dc9097"
SOLID = 111194
ORIGIN = [2624080, 1094420, 2800]
DIGESTS = {
    "route_guides.json": "39803b0fc9f484cd4c60fa7e54ab001e3e8198d40cd9c3d651b79dc914a64137",
    "valley_paths.json": "64f1e3d5acc7eb884a05ad8d5484ef2b964f02e1b5c0e3112858d0b24fd4b71b",
    "swiss_stations.json": "d7edf15342181fbedfe44221fead0460dc17313ce4b7177298c09337ace52260",
}
# The second part of 36 and the three short return features form a distinct
# selection from the higher start at Gornergrat. Never join by name alone.
CHAIR = ["w22338265"]
RETURN = ["w22941635", "w332911416", "w332911417"]
EXTRA = ["w30833429", "w28542022", "w905070723", "w22941836", "w263293821",
         "w905024744", "w22337636", "w1051296841", "w1051296842", "w1051296843"]


def read(folder, name):
    data = (folder / name).read_bytes().replace(b"\r\n", b"\n")
    if hashlib.sha256(data).hexdigest() != DIGESTS[name]:
        raise ValueError(f"Use {name} from the pinned R48 source")
    return json.loads(data)


def building(source, valley):
    import numpy as np

    # Same raw group tables as swiss_station.py. Read a numeric archive only.
    locks = {
        "groups": "e1657cb1aad1e4c250e8ea42b2f65fe6a026ee3574c73aa08a4d251adfcc2f23",
        "survey": "930514b112b3f96c38624283f6e4a4dbcb6d053cb8178372324d6fcc42c206fc",
        "millimetres": "c5ffb61c4a48b1697b684d0d5032d6b8dedf337f0882cc05d4258edb5720296b",
    }
    with np.load(valley, allow_pickle=False) as archive:
        if archive["centre"].tolist() != ORIGIN:
            raise ValueError("The building and rail frames must agree")
        arrays = {key: archive[key] for key in locks}
    for key, digest in locks.items():
        if hashlib.sha256(arrays[key].tobytes()).hexdigest() != digest:
            raise ValueError(f"Use the Swiss station conversion from #44 for {key}")
    survey = dict(arrays["survey"].tolist())
    groups = {}
    for number, layer, first, count in arrays["groups"]:
        if number == SOLID:
            # The original solid faces look inward. Reverse once to ENU.
            groups[int(layer)] = arrays["millimetres"][first:first + count, ::-1].tolist()

    manifest = read(source, "swiss_stations.json")
    return {
        "schema": 1,
        "source": manifest["source"], "dataset": manifest["dataset"],
        "licence": manifest["terms"], "source_commit": SOURCE_COMMIT,
        "edition": manifest["edition"], "survey_year": survey[SOLID],
        "tile": manifest["tiles"][0], "group": SOLID,
        "origin_m": ORIGIN, "frame": "EPSG:2056 / LN02. Offsets in mm east, north, up.",
        "scope": "Geometry only. No tenant, room use, actual entrance or access rights inferred.",
        "solid_mm": groups[0], "roof_mm": groups[1]
    }


def mapped_lines(source):
    routes = read(source, "route_guides.json")
    valley = read(source, "valley_paths.json")
    features = {item["id"]: item for item in routes["features"]}
    if routes["centre_m"] != ORIGIN[:2] or valley["origin"] != ORIGIN[:2]:
        raise ValueError("Two distinct plan origins")
    # All four shared vertices must be literally identical in the source.
    # No proximity snapping, reversing, artificial bridging or smoothing.
    lap = CHAIR + RETURN
    for left, right in zip(lap, lap[1:] + lap[:1]):
        if features[left]["xy_cm"][-1] != features[right]["xy_cm"][0]:
            raise ValueError(f"Unresolved junction {left} to {right}")
    path = next(item for item in valley["ways"] if item[0] == 109302960)
    return {
        "schema": 1, "source_commit": SOURCE_COMMIT, "source": routes["source"],
        "licence": "https://opendatacommons.org/licenses/odbl/1-0/",
        "timestamp": routes["timestamp"], "origin_m": ORIGIN[:2],
        "frame": "EPSG:2056. Offsets in cm east and SOUTH. Height is unresolved.",
        "scope": "Game authoring only. No piste edges, clearance, terrain, service or safe access implied.",
        "chair": CHAIR, "descent": RETURN, "independent_ways": EXTRA,
        "stops": [stop for stop in routes["rack_stops"] if stop["station"] in
                  {"Zermatt GGB", "Riffelberg", "Rotenboden", "Gornergrat"}],
        "street": {"id": f"w{path[0]}", "kind": path[1],
                   "xy_cm": [[x, -north] for x, north in path[4]]},
        "ways": [features[key] for key in lap + EXTRA],
    }


def write(folder, name, data):
    with (folder / name).open("x", encoding="utf-8", newline="\n") as out:
        # Short rows for source control. The integer geometry stays lossless.
        print("{", file=out)
        for index, (key, value) in enumerate(data.items()):
            suffix = "," if index + 1 < len(data) else ""
            if key in {"ways", "solid_mm", "roof_mm", "stops"}:
                rows = ",\n".join("    " + json.dumps(row, ensure_ascii=False) for row in value)
                print(f'  "{key}": [\n{rows}\n  ]{suffix}', file=out)
            else:
                print(f'  "{key}": {json.dumps(value, ensure_ascii=False)}{suffix}', file=out)
        print("}", file=out)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("alpine_data", type=Path, help="Art/Alpine/Data at the pinned #44 commit")
    parser.add_argument("valley", type=Path, help="Numeric valley.npz from swiss_station.py")
    parser.add_argument("output", type=Path, help="New empty source directory")
    args = parser.parse_args()
    solid = building(args.alpine_data, args.valley)
    course = mapped_lines(args.alpine_data)
    args.output.mkdir(parents=True, exist_ok=False)
    write(args.output, "Building111194.json", solid)
    write(args.output, "Riffelberg.json", course)
