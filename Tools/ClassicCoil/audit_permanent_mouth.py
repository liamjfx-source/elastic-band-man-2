"""Read-only frontal cavity visibility audit of the approved private Classic Coil blend.
Run with its authorised Blender Python environment; no model or texture is distributed.
This checks rest-space shape geometry, not Unreal rendering or shader behaviour.
"""
import sys
import bpy as b
import numpy as np
from mathutils import Vector
from mathutils.bvhtree import BVHTree

b.ops.wm.open_mainfile(filepath=sys.argv[-1], load_ui=False)
cases = [
    ("rest", {}),
    ("old_closed", {"Close": 1.0}),
    ("new_idle", {"Smile": .30, "Close": .12}),
    ("new_impact", {"Close": .12, "Squash": .28}),
    ("new_aim", {"Purse": .20, "Squash": .28}),
    ("new_surprise", {"Surprise": .91, "Stretch": .75}),
    ("new_mix", {"Smile": .30, "Close": .12, "Purse": .20, "Squash": .28, "Stretch": .75}),
]
for lod in range(3):
    obj = b.data.objects["SK_Coil_LOD" + str(lod)]
    mesh, keys = obj.data, obj.data.shape_keys.key_blocks
    def coords(key):
        a = np.empty(len(key.data) * 3, np.float32)
        key.data.foreach_get("co", a)
        return a.reshape(-1, 3)
    base = coords(keys["Basis"])
    ds = {k.name: coords(k) - base for k in list(keys)[1:]}
    uv = mesh.uv_layers.active.data
    faces, tiles = [], []
    for f in mesh.polygons:
        ids = tuple(f.vertices)
        if base[list(ids), 2].max() < 127:
            continue
        p = uv[f.loop_start].uv
        tiles.append(int(p.x * 4) + 4 * int(p.y * 4))
        faces.append(ids)
    black = np.unique([v for f, t in zip(faces, tiles) if t == 12 for v in f])
    x0, z0 = base[black][:, [0, 2]].min(0)
    x1, z1 = base[black][:, [0, 2]].max(0)
    xs, zs = np.linspace(x0 - 2, x1 + 2, 64), np.linspace(z0 - 2, z1 + 2, 64)
    counts = {}
    backfaces = {}
    for label, weights in cases:
        p = base.copy()
        for name, weight in weights.items():
            p += weight * ds[name]
        tree = BVHTree.FromPolygons(p.tolist(), faces, all_triangles=False)
        hits = 0
        back = 0
        for x in xs:
            for z in zs:
                hit = tree.ray_cast(Vector((float(x), -60, float(z))), Vector((0, 1, 0)), 100)
                if hit[2] is not None and tiles[hit[2]] == 12:
                    hits += 1
                    back += int(hit[1].y > 0)
        counts[label] = hits
        backfaces[label] = back
    assert counts["rest"] > 2000 and counts["old_closed"] < 20, counts
    assert min(counts[n] for n in counts if n.startswith("new_")) >= .75 * counts["rest"], counts
    assert backfaces["rest"] == counts["rest"], backfaces
    print("LOD", lod, counts, "back-facing cavity hits", backfaces)
