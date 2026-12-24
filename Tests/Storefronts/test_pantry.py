"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P this_file.py."""
from itertools import combinations
import json
from pathlib import Path
import sys
import unittest


# Article count and number of pieces per article (e.g. one body, ridge and cap).
ITEMS = {
    "Preserves": (10, 1),
    "TeaCaddies": (8, 1),
    "JuiceCartons": (11, 3),
    "OatBoxes": (8, 2),
    "CoffeeBags": (8, 2),
}


ART = Path(__file__).resolve().parents[2] / "Art" / "Storefronts"


def _fixtures():
    """Load just the two local-space mesh buffers from the project's catalogue."""
    import numpy as np
    from mathutils.bvhtree import BVHTree

    gltf = json.loads((ART / "Ready/Fittings.gltf").read_bytes())
    blob = (ART / "Ready/Fittings.bin").read_bytes()

    def array(index):
        a = gltf["accessors"][index]
        view = gltf["bufferViews"][a["bufferView"]]
        return np.frombuffer(
            blob, dtype={5123: "<u2", 5126: "<f4"}[a["componentType"]],
            count=a["count"] * {"SCALAR": 1, "VEC3": 3}[a["type"]],
            offset=view["byteOffset"] + a.get("byteOffset", 0)).reshape((-1, 3))

    result = {}
    for mesh in gltf["meshes"]:
        if mesh["name"] in {"PineCubby", "MarketRack"}:
            primitive, = mesh["primitives"]
            # glTF metres, Y up -> authoring centimetres, Z up.
            points = array(primitive["attributes"]["POSITION"])[:, [0, 2, 1]] * [100, -100, 100]
            faces = array(primitive["indices"])
            result[mesh["name"]] = BVHTree.FromPolygons(
                points.tolist(), faces.tolist(), all_triangles=True)
    return result


class PantryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Run this test in Blender") from exc
        sys.path.insert(0, str(ART))
        import kit
        import pantry

        cls.assets = pantry.build()
        cls.prints = {name: spec[-1] for name, spec in kit.PAINTS.items()
                      if name.startswith("Pantry") and spec[-1] is not None}
        bpy.context.view_layer.update()

    def test_stock_and_cubby_clearance(self):
        self.assertEqual(self.assets.keys(), ITEMS.keys())
        for name, objects in self.assets.items():
            count, pieces = ITEMS[name]
            self.assertEqual(len(objects), count * pieces)
            triangles = sum(len(f.vertices)-2 for o in objects for f in o.data.polygons)
            self.assertLessEqual(triangles, 7000, name)
            points = [o.matrix_world @ v.co for o in objects for v in o.data.vertices]
            width = 48 if name == "OatBoxes" else 31.5
            for axis, limit in enumerate((width, 31, 34)):
                values = [p[axis] for p in points]
                lo, hi = min(values), max(values)
                self.assertLessEqual(hi-lo, limit, name)
                self.assertAlmostEqual(lo if axis == 2 else hi+lo, 0, places=4)

    def test_manifold_and_non_degenerate(self):
        import bmesh
        for objects in self.assets.values():
            for obj in objects:
                bm = bmesh.new()
                try:
                    bm.from_mesh(obj.data)
                    self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges),
                                    obj.name)
                    self.assertGreater(bm.calc_volume(signed=True), 0., obj.name)
                finally:
                    bm.free()
                obj.data.calc_loop_triangles()
                self.assertGreater(min(t.area for t in obj.data.loop_triangles), 1.e-6, obj.name)

    def test_no_floating_or_intersecting_products(self):
        from mathutils.bvhtree import BVHTree
        for name, objects in self.assets.items():
            pieces = ITEMS[name][1]
            products = []
            for start in range(0, len(objects), pieces):
                product = []
                for obj in objects[start:start+pieces]:
                    verts = [obj.matrix_world @ v.co for v in obj.data.vertices]
                    faces = [list(f.vertices) for f in obj.data.polygons]
                    tree = BVHTree.FromPolygons(verts, faces, epsilon=.005)
                    if not product:
                        self.assertAlmostEqual(min(p.z for p in verts), 0., places=5)
                    else:
                        self.assertTrue(tree.overlap(product[0][1]), obj.name+" missing support")
                    product.append((obj.name, tree))
                products.append(product)
            for first, second in combinations(products, 2):
                for a, bvh_a in first:
                    for b, bvh_b in second:
                        self.assertFalse(bvh_a.overlap(bvh_b), f"{a} intersects {b}")

    def test_real_shelf_support_and_drawer_exclusion(self):
        from mathutils import Vector
        from mathutils.bvhtree import BVHTree

        shelves = _fixtures()

        def fits(fixture, objects, x, y, z):
            # 0.05 mm test epsilon separates touching triangles for the overlap query.
            shift = Vector((x, y, z+.005))
            for obj in objects:
                verts = [obj.matrix_world @ v.co + shift for v in obj.data.vertices]
                tree = BVHTree.FromPolygons(verts, [list(f.vertices) for f in obj.data.polygons])
                if tree.overlap(fixture):
                    return False
                for v in verts:
                    if v.z < z+.01:
                        hit, normal, _, _ = fixture.ray_cast(
                            (v.x, v.y, v.z+.05), (0, 0, -1), .08)
                        if hit is None or abs(hit.z-z) > .001 or normal.z < .99:
                            return False
            return True

        for name, objects in self.assets.items():
            for x in (-25., 25.):
                for z in (13.39606, 63.96775, 114.60330, 165.22469):
                    self.assertTrue(fits(shelves["MarketRack"], objects, x, -6., z), (name, x, z))
            if name != "OatBoxes":
                for x in (-35.1, 0., 35.1):
                    for z in (41.34502, 78.97052, 116.46394):
                        self.assertTrue(fits(shelves["PineCubby"], objects, x, 0., z), (name, x, z))
                    # The low horizontal hit is inside a drawer, never a usable shelf.
                    self.assertFalse(fits(shelves["PineCubby"], objects, x, 0., 5.07838))

    def test_print_resolution_and_orientation(self):
        self.assertLessEqual(sum(im.width*im.height for im in self.prints.values()), 820000)
        used = set()
        for name, objects in self.assets.items():
            for body in objects[::ITEMS[name][1]]:
                mesh = body.data
                front = []
                for face in mesh.polygons:
                    paint = mesh.materials[face.material_index].name
                    if paint not in self.prints:
                        continue
                    used.add(paint)
                    if face.normal.y < -.95:
                        for idx in face.loop_indices:
                            uv = mesh.uv_layers.active.data[idx].uv
                            p = mesh.vertices[mesh.loops[idx].vertex_index].co
                            front.append((p.x, p.z, uv.x, uv.y))
                self.assertGreaterEqual(len(front), 4, body.name)
                for axis in (0, 1):
                    ordered = sorted(front, key=lambda pt: pt[axis])
                    self.assertLess(ordered[0][axis+2], ordered[-1][axis+2], body.name)
        self.assertEqual(used, set(self.prints))


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(PantryTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Pantry validation failed")
