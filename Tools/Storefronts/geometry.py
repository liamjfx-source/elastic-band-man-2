"""Load the reviewed store catalogues in UE Python, no Blender or pip required."""
from dataclasses import dataclass
import hashlib
import json
import math
from pathlib import Path
import re
from struct import iter_unpack, calcsize

HERE = Path(__file__).resolve().parent
READY = HERE.parents[1] / "Art" / "Storefronts" / "Ready"


@dataclass
class Geometry:
    name: str
    family: str
    role: str
    size: tuple
    vertices: list
    normals: list
    uv: list
    faces: list


def require(ok, message):
    if not ok:
        raise ValueError(message)


def _file(directory, name):
    require(re.fullmatch(r"[A-Za-z][A-Za-z0-9_]*\.(?:json|gltf|bin|png|jpg)", name),
            "Expected a local shop filename")
    path = directory / name
    require(not path.is_symlink() and 0 < path.stat().st_size < 32 * 1024**2, "Bad file size or link")
    return path.read_bytes()


def catalogue(group, directory=READY):
    receipt = json.loads(_file(directory, group + ".json"))
    require(receipt["version"] == 1 and receipt["catalogue"] == group, "Wrong catalogue")
    files = {}
    for file, digest in receipt["sha256"].items():
        content = _file(directory, file)
        require(hashlib.sha256(content).hexdigest() == digest, "Changed shop file " + file)
        files[file] = content
    gltf = json.loads(files[group + ".gltf"])
    binary = files[group + ".bin"]
    require(gltf["asset"]["version"] == "2.0" and len(gltf["materials"]) == 1 and
            gltf["buffers"] == [{"byteLength": len(binary), "uri": group + ".bin"}],
            "Review changed mesh format")
    images = [im["uri"] for im in gltf["images"]]
    suffixes = ("BaseColor", "ARM", "NormalGL")
    if group == "Lamps":
        suffixes += ("Emissive",)
        m = gltf["materials"][0]
        require(m.get("emissiveTexture") == {"index": 3} and
                m.get("extensions", {}).get("KHR_materials_emissive_strength") == {"emissiveStrength": 25.},
                "Unexpected pendant emission")
    require(len(images) == len(suffixes) and len(files) == len(images)+2,
            "Unexpected set of shop material maps")
    for uri, suffix in zip(images, suffixes):
        require(uri in files and uri.split(".")[0] == group + "_" + suffix, "Unexpected texture")

    def array(index, dims, code):
        accessor = gltf["accessors"][index]
        view = gltf["bufferViews"][accessor["bufferView"]]
        offset = view["byteOffset"]
        count = accessor["count"]
        stride = calcsize("<" + code)
        length = stride * count
        require(accessor["componentType"] == (5123 if code == "H" else 5126)
                and accessor["type"] == dims and 0 < count <= 300000
                and view["buffer"] == 0 and length == view["byteLength"]
                and offset >= 0 and offset % 4 == 0 and offset + length <= len(binary)
                and not accessor.get("byteOffset") and not view.get("byteStride")
                and "sparse" not in accessor, "Invalid attribute buffer")
        return list(iter_unpack("<" + code, binary[offset:offset+length]))

    result = {}
    for m in gltf["meshes"]:
        name = m["name"]
        require(name not in result and re.fullmatch("[A-Z][A-Za-z0-9]{0,54}", name)
                and len(m["primitives"]) == 1, "Expected one unique mesh per group")
        p = m["primitives"][0]
        entry = receipt["assets"][name]
        attrs = p["attributes"]
        require(p["material"] == 0 and p.get("mode", 4) == 4, "Expected triangles and one atlas")
        # glTF Y up to UE Z up, centimetres. Reflect X for a legible -Y
        # storefront (Unreal's +Y-facing camera sees -X on its right).
        # This already reverses handedness, so retain the triangle order.
        pos = [(-100*x, -100*z, 100*y) for x, y, z in array(attrs["POSITION"], "VEC3", "fff")]
        n = [(-x, -z, y) for x, y, z in array(attrs["NORMAL"], "VEC3", "fff")]
        st = array(attrs["TEXCOORD_0"], "VEC2", "ff")
        idx = [i[0] for i in array(p["indices"], "SCALAR", "H")]
        require(len(pos) == len(n) == len(st) == entry["vertices"] and len(pos) < 65535
                and len(idx) == 3 * entry["triangles"] and max(idx) < len(pos),
                "Asset count mismatch " + name)
        require(all(math.isfinite(a) for pt in pos for a in pt)
                and all(.999 < math.hypot(*normal) < 1.001 for normal in n)
                and all(0 <= a <= 1 for uv in st for a in uv), "Invalid attributes " + name)
        lo = tuple(map(min, zip(*pos)))
        hi = tuple(map(max, zip(*pos)))
        size = tuple(b-a for a, b in zip(lo, hi))
        require(len(entry["size_cm"]) == 3 and 0 < min(size) <= max(size) < 450
                and math.dist(size, entry["size_cm"]) < .003
                and max(abs(lo[i] + hi[i]) for i in (0, 1)) < .003
                and abs(lo[2]) < .003, "Bad pivot or dimensions " + name)
        faces = list(zip(*[iter(idx)] * 3))
        require(all(a != b and b != c and c != a for a, b, c in faces), "Collapsed face " + name)
        result[name] = Geometry(name, group, entry["role"], size, pos, n, st, faces)
    require(set(result) == set(receipt["assets"]), "Missing mesh")
    return result, [directory / uri for uri in images]


def read_groups(groups):
    items, pages = {}, {}
    for group in groups:
        assets, images = catalogue(group)
        require(items.keys().isdisjoint(assets), "Duplicate stock names")
        items.update(assets)
        pages[group] = images
    return items, pages


if __name__ == "__main__":
    for path in sorted(READY.glob("*.gltf")):
        assets, textures = catalogue(path.stem)
        print(path.stem, len(assets), "meshes,", sum(len(a.faces) for a in assets.values()),
              "triangles,", len(textures), "textures")
