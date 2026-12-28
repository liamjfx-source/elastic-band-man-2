"""Emit editor-ready static mesh buffers, in centimetres, with stable local pivots.

Surfaces are drawn in metres in a right-handed east/up/south frame. The reflection
into Unreal's X-north, Y-east, Z-up frame also accounts for triangle winding.
Each face owns its corners for hard normals. Long triangles crossing a cell keep
one owner. Only non-blocking Street detail can be requested independently.
"""

from __future__ import annotations

from contextlib import contextmanager
from collections import Counter, defaultdict
from pathlib import Path
import gzip
import hashlib
import json
import math
import re
import struct

from layout import ue

STRIDE = struct.Struct("<5f4B")
TRI = struct.Struct("<III")
MAX_FACES = 8000
BASE = "/Game/FourShores"
LEVEL = BASE + "/Maps/FS01"
ROOT = Path(__file__).resolve().parent
# Alpha is an enum decoded by the palette shader, independent of visibility.
KIND = {
    "plain": 0,
    "brick": 1,
    "paving": 2,
    "grass": 3,
    "asphalt": 4,
    "metal": 5,
    "water": 6,
    "glass": 7,
    "window": 8,
    "light": 9,
    "roof": 10,
    "timber": 11,
    "sand": 12,
    "rock": 13,
    "leaf": 14,
    "marking": 15,
}
DEFAULT_KIND = {
    "lawn": "grass",
    "embankment": "grass",
    "road": "asphalt",
    "pave": "paving",
    "tile": "brick",
    "rust": "brick",
    "brick": "brick",
    "roof": "roof",
    "glass": "glass",
    "lapis": "glass",
    "azure": "glass",
    "chrome": "metal",
    "mist": "light",
    "aqua": "light",
    "acid": "light",
    "lava": "light",
    "neon": "light",
    "goldlit": "light",
    "window": "window",
    "sand": "sand",
    "rock": "rock",
    "stone": "rock",
    "ash": "rock",
    "pine": "leaf",
    "tree": "leaf",
    "shade": "leaf",
    "leaf": "leaf",
}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def write_json(path, obj):
    with path.open("x", encoding="utf8", newline="\n") as f:
        json.dump(obj, f, sort_keys=True, separators=(",", ":"), ensure_ascii=False, allow_nan=False)
        f.write("\n")


def as_cm(p):
    return [round(-p[2] * 100, 3), round(p[0] * 100, 3), round(p[1] * 100, 3)]


class Piece:
    def __init__(self, pivot):
        self.pivot = pivot
        self.vertices = bytearray()
        self.indices = bytearray()
        self.minpos = [1e9] * 3
        self.maxpos = [-1e9] * 3

    @property
    def faces(self):
        return len(self.indices) // TRI.size

    def add(self, points, n, colour, style):
        start = len(self.vertices) // STRIDE.size
        code = KIND[style] * 16
        # Dominant-plane architectural UVs in metres, continuous across chunks.
        dominant = max(range(3), key=lambda i: abs(n[i]))
        # Half UVs can lose a whole metre on the far quays. Rebase the small,
        # repeating patterns by a whole number of tiles on each planar face.
        # Preserve shared world coordinates for the large water and soil masks.
        period = {
            "brick": (0.24 * 32, 0.092 * 96),
            "paving": (0.67 * 16, 0.42 * 24),
            "roof": (0.36 * 32, 0.23 * 48),
            "timber": (0.22 * 48, 2.5 * 4),
            "glass": (2.6 * 8, 3.28 * 8),
            "window": (2.6 * 8, 3.28 * 8),
        }.get(style)
        origin = None
        for p in points:
            coords = as_cm(p)
            for i, v in enumerate(coords):
                self.minpos[i] = min(self.minpos[i], v)
                self.maxpos[i] = max(self.maxpos[i], v)
            xyz = [v - k for v, k in zip(coords, self.pivot)]
            u, v = (p[0], p[2]) if dominant == 1 else (p[2] if dominant == 0 else p[0], p[1])
            if period:
                if origin is None:
                    origin = (round(u / period[0]) * period[0], round(v / period[1]) * period[1])
                u, v = u - origin[0], v - origin[1]
            self.vertices.extend(STRIDE.pack(*xyz, u, v, *colour, code))
        for i in range(1, len(points) - 1):
            self.indices.extend(TRI.pack(start, start + i, start + i + 1))

    def emit(self, path):
        nv = len(self.vertices) // STRIDE.size
        header = struct.pack("<4sII", b"FS01", nv, self.faces)
        blob = header + self.vertices + self.indices
        # Byte 9 (OS) is kept constant across CPython hosts.
        packed = bytearray(gzip.compress(blob, compresslevel=6, mtime=0))
        packed[9] = 255
        with path.open("xb") as file:
            file.write(packed)
        return dict(
            vertices=nv,
            faces=self.faces,
            at=self.pivot,
            lo=self.minpos,
            hi=self.maxpos,
            raw=len(blob),
            bytes=len(packed),
            sha256=sha(path),
        )


class Studio:
    def __init__(self):
        self.palette = {}
        self.parts = defaultdict(list)
        self.locators = []
        self.lights = []
        self.routes = {}
        self.motion = {}
        self.signs = []
        self.entries = []
        self.complexes = []
        self.vistas = []
        self.doors = []
        self.day = []
        self.streets = []
        self.set("Estuary", solid=False)

    def set(self, label, solid=False, kind="", material="City", stream=False, motion=""):
        # Keep actor folders meaningful and independent of OS paths.
        self.selection = (label, solid, kind, material, stream, motion)

    @contextmanager
    def draw(self, **overrides):
        old = self.selection
        args = dict(zip(("label", "solid", "kind", "material", "stream", "motion"), old))
        self.set(**(args | overrides))
        try:
            yield
        finally:
            self.selection = old

    def face(self, points, n, key):
        label, solid, kind, material, stream, motion = self.selection
        colour = self.palette[key]
        style = kind or DEFAULT_KIND.get(key, "plain")
        if material == "Sea":
            style = "water"
        if material == "Pane":
            style = "glass"
        if stream and (solid or motion or material != "City"):
            raise ValueError("Only ornamental city details may stream")
        if motion and solid:
            raise ValueError("Ambient motion cannot own collision")
        if stream:
            x, y, z = as_cm(points[0])
            cell = (math.floor(x / 26000), math.floor(y / 33000))
            pivot = [int(cell[0] * 26000 + 13000), int(cell[1] * 33000 + 16500), 600]
            label = "Local detail %02d %02d" % (cell[0] + 8, cell[1] + 8)
        elif motion:
            pivot = self.motion[motion]["pivot"]
        else:
            pivot = None
        group = (label, material, solid, stream, motion)
        stack = self.parts[group]
        if not stack or stack[-1].faces + len(points) - 2 > MAX_FACES:
            stack.append(Piece(pivot or [round(a / 1000) * 1000 for a in as_cm(points[0])]))
        stack[-1].add(points, n, colour, style)

    def signal(self, text, x, y, z, yaw=180, size=0.4, zone="Wayfinding", tint="ivory", far=100):
        self.signs.append(
            dict(
                text=text,
                at=ue(x, y, z),
                yaw=yaw,
                size=round(size * 100),
                label=zone,
                rgb=list(self.palette[tint]),
                distance=far * 100,
            )
        )

    def lamp(self, x, y, z, kelvin=3500, lumens=3800, reach=9, draw=54):
        self.lights.append(
            dict(at=ue(x, y, z), kelvin=kelvin, lumens=lumens, radius=reach * 100, draw=draw * 100)
        )

    def action(self, key, name, where, radius, kind, payload=""):
        self.entries.append(
            dict(
                id=key, label=name, at=ue(*where), radius=round(radius * 100), kind=kind, payload=payload
            )
        )

    def moving(self, key, pivot, kind, **options):
        if key in self.motion:
            raise ValueError(key)
        self.motion[key] = dict(pivot=ue(*pivot), kind=kind, **options)
        return self.draw(motion=key, solid=False, material="City", stream=False)

    def emit(self, folder, layout):
        folder.mkdir(parents=True, exist_ok=False)
        geo = folder / "Buffers"
        geo.mkdir()
        models = []
        for (label, mat, solid, stream, motion), pieces in sorted(self.parts.items()):
            for part in pieces:
                index = len(models)
                name = "SM_FS_%04d" % index
                record = dict(
                    name=name,
                    index=index,
                    label=label,
                    material=mat,
                    solid=solid,
                    stream=stream,
                    motion=motion,
                    asset=BASE + ("/Nearby/" if stream else "/Shapes/") + name,
                )
                record.update(part.emit(geo / (name + ".fsmesh.gz")))
                models.append(record)
        batches = [[]]
        budget = 0
        for model in models:
            if budget + model["faces"] > 64000 or len(batches[-1]) >= 28:
                batches.append([])
                budget = 0
            batches[-1].append(model["index"])
            budget += model["faces"]
        box = [-104000, 104000, -132000, 132000]
        record = dict(
            version=1,
            map=LEVEL,
            area_cm=box,
            materials=sorted(set(m["material"] for m in models)),
            models=models,
            batches=batches,
            signs=self.signs,
            lights=self.lights,
            doors=self.doors,
            entries=self.entries,
            complexes=self.complexes,
            vistas=self.vistas,
            animation=self.motion,
            markers=list(layout.landmarks.values()),
            roads=self.streets,
            spawn=self.spawn,
            refuge=self.refuge,
            coasts={name: [ue(x, y, 6) for x, y in polygon] for name, polygon in layout.coasts.items()},
            framing=dict(
                windows=layout.zones,
                full_m=[2640, 2080],
                one_m=[1320, 1040],
                reference="c788d91833253b4365628e371d32bee3153d32d4f64a468d05169288e6dd51e4",
            ),
        )
        write_json(folder / "World.json", record)
        print(
            json.dumps(
                dict(
                    map=LEVEL,
                    sha256=sha(folder / "World.json"),
                    meshes=len(models),
                    triangles=sum(m["faces"] for m in models),
                    streamed_meshes=sum(m["stream"] for m in models),
                    bytes=sum(m["bytes"] for m in models),
                    native_batches=len(batches),
                    signs=len(self.signs),
                    lights=len(self.lights),
                    landmarks=len(layout.landmarks),
                    actions=len(self.entries),
                    rooms=len(self.doors),
                    ambient_meshes=len(self.motion),
                )
            )
        )
        return record


scene = Studio()
