"""Small material-batched geometry writer for the station shop study.

Author in metres, X along the frontage, Y into the room, Z up. The GLB is
right-handed Y-up. Keep the survey origin separate to avoid float precision
loss. Geometry only. No renderer, game process or editor is involved.
"""
from collections import defaultdict
import json
import math
import struct

PALETTE = {
    # sRGB base, roughness, metallic, opacity
    "limewash": ("ebdfc7", .88, 0, 1),
    "sandstone": ("958b80", .90, 0, 1),
    "gneiss": ("605d5e", .94, 0, 1),
    "slate": ("3e4144", .93, 0, 1),
    "fir": ("754635", .75, 0, 1),
    "larch": ("ad7042", .63, 0, 1),
    "cedar": ("995c36", .73, 0, 1),
    "endgrain": ("643922", .82, 0, 1),
    "walnut": ("422b25", .70, 0, 1),
    "ash": ("d3a776", .59, 0, 1),
    "spruce": ("e3be8a", .66, 0, 1),
    "zinc": ("737d86", .34, .83, 1),
    "bronze": ("c49855", .32, .72, 1),
    "iron": ("242932", .36, .58, 1),
    "rubber": ("232a2d", .86, 0, 1),
    "wool": ("35585a", .95, 0, 1),
    "felt": ("912d34", .93, 0, 1),
    "snow": ("f0f5fa", .94, 0, 1),
    "cobalt": ("215bc1", .31, .09, 1),
    "poppy": ("ec483b", .34, .05, 1),
    "saffron": ("f6c741", .32, .05, 1),
    "aqua": ("3ba7a1", .31, .07, 1),
    "night": ("223446", .20, .19, 1),
    "shutters": ("255046", .74, 0, 1),
    "glass": ("a1d9e7", .1, 0, .20),
}


def unit(v):
    k = math.hypot(*v)
    if k < 1e-10:
        raise ValueError("Degenerate direction")
    return tuple(c / k for c in v)


def delta(a, b):
    return tuple(x - y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    i, j, k = b
    return y*k-z*j, z*i-x*k, x*j-y*i


def y_up(p):
    return p[0], p[2], -p[1]


def rgb(value):
    def channel(i):
        c = int(value[i:i+2], 16) / 255
        return c / 12.92 if c <= .04045 else ((c + .055) / 1.055) ** 2.4
    return [round(channel(i), 6) for i in (0, 2, 4)]


class Batch:
    def __init__(self):
        self.positions, self.normals, self.indices = [], [], []
        self.vertices = {}

    def face(self, points):
        p = [y_up(pt) for pt in points]
        normal = unit(cross(delta(p[1], p[0]), delta(p[2], p[0])))
        indexes = []
        for pt in p:
            key = (*pt, *normal)
            if key not in self.vertices:
                self.vertices[key] = len(self.positions)
                self.positions.append(pt)
                self.normals.append(normal)
            indexes.append(self.vertices[key])
        for i in range(1, len(indexes)-1):
            self.indices.extend((indexes[0], indexes[i], indexes[i+1]))


class Part:
    """Local work plane. Positive yaw is counter-clockwise from above."""
    def __init__(self, scene, label, origin=(0., 0., 0.), yaw=0.):
        self.scene, self.label, self.origin, self.yaw = scene, label, origin, yaw
        self.c, self.s = math.cos(yaw), math.sin(yaw)

    def point(self, p):
        x, y, z = p
        a, b, h = self.origin
        return a + x*self.c - y*self.s, b + x*self.s + y*self.c, h + z

    def local(self, offset, yaw=0., label=None):
        return Part(self.scene, label or self.label, self.point(offset), self.yaw + yaw)

    def face(self, mat, *points):
        self.scene.batches[self.label][mat].face([self.point(p) for p in points])

    def blocking(self, kind, a, b):
        # Analytic local boxes are separate from visual geometry. No hull
        # spans the entrance and no decoration receives a physics body.
        dims = delta(b, a)
        if min(dims) <= 0:
            raise ValueError(f"Invalid blocker in {self.label}")
        center = self.point(tuple((i+j)/2 for i, j in zip(a, b)))
        self.scene.boxes.append(dict(group=self.label, role=kind,
                                     centre_m=[round(i, 5) for i in center],
                                     size_m=[round(i, 5) for i in dims],
                                     yaw_deg=round(math.degrees(self.yaw), 5)))

    def box(self, mat, x0, y0, z0, x1, y1, z1, role=None):
        if x0 >= x1 or y0 >= y1 or z0 >= z1:
            raise ValueError(f"Invalid prism in {self.label}")
        p = [(x, y, z) for z in (z0, z1) for y in (y0, y1) for x in (x0, x1)]
        for indices in ((0, 2, 3, 1), (4, 5, 7, 6), (0, 1, 5, 4),
                        (1, 3, 7, 5), (3, 2, 6, 7), (2, 0, 4, 6)):
            self.face(mat, *(p[i] for i in indices))
        if role:
            self.blocking(role, p[0], p[-1])

    def bar(self, mat, start, end, radius, sides=8):
        direction = unit(delta(end, start))
        helper = (0, 0, 1) if abs(direction[2]) < .9 else (1, 0, 0)
        u = unit(cross(direction, helper))
        v = cross(direction, u)
        rings = []
        for point in (start, end):
            ring = []
            for i in range(sides):
                a = math.tau * i / sides
                ring.append(tuple(p + radius*(x*math.cos(a) + y*math.sin(a))
                                  for p, x, y in zip(point, u, v)))
            rings.append(ring)
        bottom, top = rings
        self.face(mat, *reversed(bottom))
        self.face(mat, *top)
        for i in range(sides):
            self.face(mat, bottom[i-1], bottom[i], top[i], top[i-1])


class Scene:
    def __init__(self):
        self.batches = defaultdict(lambda: defaultdict(Batch))
        self.boxes = []

    def part(self, label):
        return Part(self, label)

    def write(self, path, extras, motion=None, *, title="Station hire study", root="GGB111194",
              generator="EBM / GGB station quarter"):
        names = list(PALETTE)
        sheet = {"asset": {"version": "2.0", "generator": generator,
                           "copyright": extras.get("credit", "Elastic Band Man V2")},
                 "scene": 0, "scenes": [{"name": title, "nodes": [0]}],
                 "nodes": [{"name": root, "children": [], "extras": extras}],
                 "meshes": [], "materials": [], "bufferViews": [], "accessors": []}
        for name, (hex_colour, roughness, metal, opacity) in PALETTE.items():
            mat = dict(name=name, pbrMetallicRoughness=dict(
                baseColorFactor=[*rgb(hex_colour), opacity],
                metallicFactor=metal, roughnessFactor=roughness))
            if opacity < 1:
                mat.update(alphaMode="BLEND", doubleSided=True)
            sheet["materials"].append(mat)
        data = bytearray()

        def attribute(values, kind):
            indices = kind == "INDEX"
            if kind == "SECONDS":
                payload = struct.pack(f"<{len(values)}f", *values)
                stamps = struct.unpack(f"<{len(values)}f", payload)
                item = {"type": "SCALAR", "componentType": 5126,
                        "min": [min(stamps)], "max": [max(stamps)]}
            elif indices:
                fmt = "I" if max(values) > 65535 else "H"
                payload = struct.pack(f"<{len(values)}{fmt}", *values)
                item = {"type": "SCALAR", "componentType": 5125 if fmt == "I" else 5123}
            else:
                payload = b"".join(struct.pack("<3f", *pt) for pt in values)
                item = {"type": "VEC3", "componentType": 5126}
                if kind == "POSITION":
                    axes = list(zip(*struct.iter_unpack("<3f", payload)))
                    item.update(min=list(map(min, axes)), max=list(map(max, axes)))
            item.update(bufferView=len(sheet["bufferViews"]), count=len(values))
            data.extend(b"\0" * (-len(data) % 4))
            view = dict(buffer=0, byteOffset=len(data), byteLength=len(payload))
            if kind not in ("SECONDS", "TRANSLATION"):
                view["target"] = 34963 if indices else 34962
            sheet["bufferViews"].append(view)
            data.extend(payload)
            sheet["accessors"].append(item)
            return len(sheet["accessors"])-1

        for label, parts in self.batches.items():
            mesh = {"name": label, "primitives": []}
            for name, batch in parts.items():
                mesh["primitives"].append({
                    "attributes": {"POSITION": attribute(batch.positions, "POSITION"),
                                   "NORMAL": attribute(batch.normals, "NORMAL")},
                    "indices": attribute(batch.indices, "INDEX"), "material": names.index(name)})
            sheet["nodes"][0]["children"].append(len(sheet["nodes"]))
            sheet["nodes"].append(dict(name=label, mesh=len(sheet["meshes"])))
            sheet["meshes"].append(mesh)
        data.extend(b"\0" * (-len(data) % 4))
        if motion:
            ids = {node["name"]: i for i, node in enumerate(sheet["nodes"])}
            sheet["animations"] = []
            for animation, tracks in motion.items():
                samplers, channels = [], []
                for label, keys in tracks.items():
                    times, shifts = zip(*keys)
                    channels.append(dict(sampler=len(samplers), target=dict(node=ids[label], path="translation")))
                    samplers.append(dict(input=attribute(times, "SECONDS"), interpolation="LINEAR",
                                         output=attribute([y_up(v) for v in shifts], "TRANSLATION")))
                sheet["animations"].append(dict(name=animation, samplers=samplers, channels=channels))
            data.extend(b"\0" * (-len(data) % 4))
        sheet["buffers"] = [dict(byteLength=len(data))]
        text = json.dumps(sheet, ensure_ascii=False, allow_nan=False, separators=(",", ":")).encode("utf-8")
        text += b" " * (-len(text) % 4)
        with path.open("xb") as out:
            out.write(struct.pack("<4sII", b"glTF", 2, 28 + len(text) + len(data)))
            out.write(struct.pack("<I4s", len(text), b"JSON"))
            out.write(text)
            out.write(struct.pack("<I4s", len(data), b"BIN\0"))
            out.write(data)
        return {"groups": len(self.batches),
                "triangles": sum(len(part.indices)//3 for mats in self.batches.values() for part in mats.values()),
                "materials": len(names)}
