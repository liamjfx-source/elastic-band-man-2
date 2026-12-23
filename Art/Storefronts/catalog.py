"""Writer for the single-primitive glTF subset shared with the UE importer.

Inputs in centimetres, Z up, viewer at -Y. glTF nodes space the pieces out
for inspection only. Mesh origins sit at floor level for runtime placement.
"""
import hashlib
import json
from pathlib import Path
import re
import numpy as np

ROOT = Path(__file__).resolve().parent
READY = ROOT / "Ready"


def write_json(path, value):
    path.write_bytes((json.dumps(value, indent=2, allow_nan=False) + "\n").encode("utf-8"))


def read_source(directory, name):
    root = directory / name
    raw = json.loads((root / (name + "_1k.gltf")).read_bytes())
    data = (root / (name + ".bin")).read_bytes()

    def array(index):
        a = raw["accessors"][index]
        v = raw["bufferViews"][a["bufferView"]]
        width = {"SCALAR": 1, "VEC3": 3, "VEC2": 2}[a["type"]]
        dt = {5123: "<u2", 5126: "<f4", 5125: "<u4"}[a["componentType"]]
        if v.get("byteStride") or v["buffer"] != 0 or "sparse" in a:
            raise ValueError("Review new publisher layout")
        return np.frombuffer(data, dtype=dt, count=a["count"]*width,
                             offset=v.get("byteOffset", 0) + a.get("byteOffset", 0)
                             ).reshape((a["count"], width))

    for node in raw["nodes"]:
        if set(node) != {"mesh", "name"}:
            raise ValueError("Review model transforms")
        for p in raw["meshes"][node["mesh"]]["primitives"]:
            attrs = p["attributes"]
            # glTF Y-up to Z-up, both right handed.
            pos, normal = [array(attrs[k])[:, [0, 2, 1]] * [1., -1., 1.]
                           for k in ("POSITION", "NORMAL")]
            faces = array(p["indices"]).reshape(-1, 3).astype(np.int32)
            uv = array(attrs["TEXCOORD_0"])
            yield pos * 100., normal, uv, faces, raw["materials"][p["material"]]["name"]


def combine(parts):
    vertices, triangles, offset = [], [], 0
    for pos, normal, uv, faces in parts:
        vertices.append(np.column_stack([pos, normal, uv]))
        triangles.append(faces + offset)
        offset += len(pos)
    data, faces = np.vstack(vertices), np.vstack(triangles)
    return data[:, :3], data[:, 3:6], data[:, 6:], faces


class Catalogue:
    def __init__(self, group, output=READY):
        self.group = group
        self.root = output
        self.root.mkdir(exist_ok=True, parents=True)
        self.data = bytearray()
        self.g = {
            "asset": {"version": "2.0", "generator": "Elastic Band Man V2 / Storefronts"},
            "scene": 0, "scenes": [{"nodes": []}], "nodes": [], "meshes": [],
            "materials": [{
                "name": group, "normalTexture": {"index": 2},
                "pbrMetallicRoughness": {"baseColorTexture": {"index": 0},
                                         "metallicRoughnessTexture": {"index": 1}},
                "occlusionTexture": {"index": 1}
            }],
            "textures": [{"sampler": 0, "source": i} for i in range(3)],
            "samplers": [{"magFilter": 9729, "minFilter": 9987, "wrapS": 33071, "wrapT": 33071}],
            "images": [], "accessors": [], "bufferViews": []
        }
        self.entries = {}
        self.cursor = 0.

    def add_array(self, arr, size, kind, component, target, bounds=False):
        while len(self.data) % 4:
            self.data.append(0)
        index = len(self.g["bufferViews"])
        self.g["bufferViews"].append({
            "buffer": 0, "byteOffset": len(self.data), "byteLength": arr.nbytes, "target": target})
        a = {"bufferView": index, "componentType": component, "count": size, "type": kind}
        if bounds:
            a.update(min=arr.min(axis=0).tolist(), max=arr.max(axis=0).tolist())
        self.g["accessors"].append(a)
        self.data.extend(arr.tobytes())
        return index

    def add(self, name, arrays, role, source):
        if not re.fullmatch("[A-Z][A-Za-z0-9]+", name) or name in self.entries:
            raise ValueError("Bad or duplicate name " + name)
        v, n, uv, faces = arrays
        v = np.array(v, np.float64)
        n = np.array(n, np.float64)
        if (len(v) >= 65535 or faces.min() < 0 or faces.max() >= len(v)
                or uv.min() < -.0001 or uv.max() > 1.0001):
            raise ValueError("Out-of-range data " + name)
        if not all(np.isfinite(m).all() for m in (v, n, uv, faces)):
            raise ValueError("Non-finite data " + name)
        size = np.ptp(v, axis=0)
        v -= v.min(axis=0) + size * [.5, .5, 0.]
        n /= np.linalg.norm(n, axis=1)[:, None]
        if not np.isfinite(n).all() or min(size) <= 0:
            raise ValueError("Check scale or normals " + name)
        v = (v[:, [0, 2, 1]] * [.01, .01, -.01]).astype("<f4")
        n = (n[:, [0, 2, 1]] * [1., 1., -1.]).astype("<f4")
        uv = uv.astype("<f4")
        faces = faces.astype("<u2")
        index = len(self.entries)
        self.entries[name] = {"size_cm": size.round(4).tolist(), "triangles": len(faces),
                              "vertices": len(v), "role": role, "source": source}
        attrs = {"POSITION": self.add_array(v, len(v), "VEC3", 5126, 34962, True),
                 "NORMAL": self.add_array(n, len(n), "VEC3", 5126, 34962),
                 "TEXCOORD_0": self.add_array(uv, len(uv), "VEC2", 5126, 34962)}
        p = {"attributes": attrs, "indices": self.add_array(faces, faces.size, "SCALAR", 5123, 34963),
             "material": 0}
        self.g["meshes"].append({"name": name, "primitives": [p]})
        self.g["nodes"].append({"name": name, "mesh": index,
                                "translation": [round((self.cursor + size[0]*.5)*.01, 4), 0., 0.]})
        self.cursor += size[0] + 9
        self.g["scenes"][0]["nodes"].append(index)
        print(name, "cm", size.round(2), len(faces), "triangles")

    def save(self, pages, *, jpeg=False, emission_strength=None):
        roles = ("BaseColor", "ARM", "NormalGL")
        if emission_strength is not None:
            roles += ("Emissive",)
            self.g["textures"].append({"sampler": 0, "source": 3})
            mat = self.g["materials"][0]
            mat.update(emissiveTexture={"index": 3}, emissiveFactor=[1., 1., 1.],
                       extensions={"KHR_materials_emissive_strength": {"emissiveStrength": emission_strength}})
            self.g["extensionsUsed"] = ["KHR_materials_emissive_strength"]
        for role, page in zip(roles, pages, strict=True):
            ext = ".jpg" if jpeg else ".png"
            uri = self.group + "_" + role + ext
            if isinstance(page, Path):
                if page.suffix != ext:
                    raise ValueError("Use a matching source format")
                (self.root / uri).write_bytes(page.read_bytes())
            elif jpeg:
                page.save(self.root / uri, quality=94, subsampling=0, optimize=True)
            else:
                page.save(self.root / uri, compress_level=8)
            self.g["images"].append({"uri": uri})
        binary = self.group + ".bin"
        self.g["buffers"] = [{"byteLength": len(self.data), "uri": binary}]
        (self.root / binary).write_bytes(self.data)
        gltf = self.group + ".gltf"
        write_json(self.root / gltf, self.g)
        hashes = {f: hashlib.sha256((self.root / f).read_bytes()).hexdigest()
                  for f in [gltf, binary] + [im["uri"] for im in self.g["images"]]}
        write_json(self.root / (self.group + ".json"), {
            "version": 1, "catalogue": self.group, "assets": self.entries, "sha256": hashes
        })
