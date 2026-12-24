"""Source-pinned, optional PBR finishes for the original Old Terrace cubes."""
import hashlib
import json
import math
from pathlib import Path

from fit import project, shop_tag
from geometry import READY, require

ROOT = READY.parent / "Finishes"
PINS = READY.parent / "finishes.json"
FLOOR, BRICK = "floor_tiles_06", "red_bricks_04"
PERIOD = {FLOOR: 300., BRICK: 250.}
ORIGINAL = {FLOOR: "M_kerb", BRICK: "M_brick"}
MAPS = {"Diffuse": "diff", "arm": "arm", "nor_gl": "nor_gl"}


def coordinates(point, normal, pitch):
    """Centimetres to seamless UVs on any of the six cardinal cube faces."""
    x, y, z = point
    nx, ny, nz = (abs(v) for v in normal)
    require(max(nx, ny, nz) > .99999 and abs(nx+ny+nz-1) < .00001,
            "Finish needs flush cardinal faces")
    return (y if nx > .5 else x)/pitch, (y if nz > .5 else -z)/pitch


def validate(pins=PINS, folder=ROOT):
    """Use the same original 2K map bytes for the studio and Unreal."""
    table = json.loads(pins.read_bytes())
    require(table.keys() == PERIOD.keys(), "Unexpected finish sets")
    result = {}
    for name, spec in table.items():
        require(spec["author"] == "Rob Tuytel" and spec["licence"] == "CC0-1.0"
                and spec["source"] == "https://polyhaven.com/a/"+name
                and spec["period_cm"] == PERIOD[name]
                and spec["files"].keys() == MAPS.keys(), "Changed finish metadata "+name)
        result[name] = {}
        for key, tag in MAPS.items():
            desc = spec["files"][key]
            filename = f"{name}_{tag}_2k.jpg"
            source = f"https://dl.polyhaven.org/file/ph-assets/Textures/jpg/2k/{name}/{filename}"
            location = folder / filename
            require(desc["name"] == filename and desc["url"] == source
                    and not location.is_symlink() and location.stat().st_size == desc["size"]
                    and 0 < desc["size"] < 1500000, "Wrong size or source "+filename)
            data = location.read_bytes()
            require(hashlib.sha256(data).hexdigest() == desc["sha256"] and
                    hashlib.md5(data, usedforsecurity=False).hexdigest() == desc["md5"],
                    "Changed finish bytes "+filename)
            result[name][key] = location
    return result


# Floor-centred coordinates from the 013D shop builder. Require the complete
# assembly for brickwork so that all sides of a reveal match each other.
SHELL = {
    "rear": ((0., 698., 183.), (1580., 24., 365.)),
    "left": ((778., 0., 183.), (24., 1372., 365.)),
    "right": ((-778., 0., 183.), (24., 1372., 365.)),
    "front_left": ((516.25, -698., 183.), (547.5, 24., 365.)),
    "front_right": ((-386.25, -698., 183.), (807.5, 24., 365.)),
    "lintel": ((130., -698., 306.), (225., 24., 120.)),
}


def selected(room, nearby, eligible):
    floor, yaw = room.floor, room.yaw
    if (room.name != "OldTerrace" or not floor.cube or not shop_tag(floor, "floor")
            or not shop_tag(room.entry, "lintel")
            or math.dist((*floor.size(yaw), 2*floor.extent[2]), (1580., 1420., 8.)) > .05):
        return {}
    fits = {}
    if eligible(floor, ORIGINAL[FLOOR]):
        fits[floor.key] = FLOOR
    walls = {}
    for tag, (centre, size) in SHELL.items():
        group = [b for b in nearby if shop_tag(b, tag)]
        if len(group) != 1:
            return fits
        b = group[0]
        xy = project(b.center, floor.center, yaw)
        if (not b.cube or b.kind != "solid" or
                math.dist((*b.size(yaw), 2*b.extent[2]), size) > .05 or
                math.dist((*xy, b.center[2]-floor.top), centre) > .05 or
                not eligible(b, ORIGINAL[BRICK])):
            return fits
        walls[b.key] = BRICK
    if len(walls) == len(SHELL):
        fits.update(walls)
    return fits
