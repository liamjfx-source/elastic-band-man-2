"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P this_file.py"""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys
import unittest


HEIGHTS = (35, 77, 119, 161)
PRODUCTS = {
    "OrchardJuices": ("Press bottle", 28, "ChillPress", 3),
    "DairyDrinks": ("Milk carton", 28, "ChillDairy", 3),
    "MineralWater": ("Water bottle", 24, "ChillWaterLabel", 2),
}


def kind(obj):
    return obj.name.split(".")[0]


def bounds(points):
    return [(min(a), max(a)) for a in zip(*points)]


class ChillerTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Blender is required") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import chiller
        import export_stock
        import kit
        cls.groups = chiller.build()
        cls.case = cls.groups["ColdCabinet"]
        cls.paints = {k: v for k, v in kit.PAINTS.items() if k.startswith("Chill")}
        _, cls.boxes = export_stock.package(cls.paints, 1024, 1024)
        cls.points, cls.faces, cls.trees = {}, {}, {}
        bpy.context.view_layer.update()
        for parts in cls.groups.values():
            for obj in parts:
                obj.data.calc_loop_triangles()
                pts = [obj.matrix_world @ v.co for v in obj.data.vertices]
                faces = [tuple(t.vertices) for t in obj.data.loop_triangles]
                cls.points[obj] = pts
                cls.faces[obj] = faces
                cls.trees[obj] = BVHTree.FromPolygons(pts, faces)

    def test_pivot_size_and_triangle_bounds(self):
        self.assertEqual(set(self.groups), {"ColdCabinet", *PRODUCTS})
        for name, parts in self.groups.items():
            self.assertLess(sum(len(self.faces[o]) for o in parts), 14950, name)
            axes = bounds([v for o in parts for v in self.points[o]])
            for axis, (lo, hi) in enumerate(axes):
                self.assertAlmostEqual(lo if axis == 2 else lo+hi, 0., places=4, msg=name)
                if name == "ColdCabinet":
                    self.assertAlmostEqual(hi-lo, (176, 78, 220)[axis], places=4)
                else:
                    self.assertLessEqual(hi-lo, (72, 45, 34)[axis], name)
                    self.assertGreaterEqual(hi-lo, (67, 39, 24)[axis], name)

    def test_solid_continuous_shelves_and_clear_stock_volumes(self):
        decks = [o for o in self.case if kind(o) == "Shelf deck"]
        self.assertEqual(len(decks), 4)
        for z, shelf in zip(HEIGHTS, decks):
            # One unbroken, horizontal top face with the four corners outside
            # the required rectangle. Bevels and price rails stay off this face.
            top = max(shelf.data.polygons, key=lambda f: f.normal.z*f.area)
            corners = [self.points[shelf][j] for j in top.vertices]
            self.assertEqual(len(corners), 4)
            self.assertEqual({(p.x > 0, p.y > 0) for p in corners},
                             {(False, False), (False, True), (True, False), (True, True)})
            for pt in corners:
                self.assertAlmostEqual(pt.z, z)
                self.assertGreaterEqual(abs(pt.x), 77.)
                self.assertTrue(pt.y <= -32 or pt.y >= 26)
            for ob in self.case:
                (x, right), (y, back), (bottom, high) = bounds(self.points[ob])
                self.assertTrue(x >= 77 or right <= -77 or y >= 26 or back <= -32 or
                                high <= z or bottom >= z+34, (ob.name, z))

    def test_every_product_sits_on_each_deck(self):
        from mathutils.bvhtree import BVHTree
        decks = [o for o in self.case if kind(o) == "Shelf deck"]
        for z, deck in zip(HEIGHTS, decks):
            for name, (product, _, _, _) in PRODUCTS.items():
                for ob in self.groups[name]:
                    if kind(ob) != product:
                        continue
                    for dx in (-37, 37):
                        for dz in (-.015, .015):
                            pts = [(p.x+dx, p.y-8, p.z+z+dz) for p in self.points[ob]]
                            tree = BVHTree.FromPolygons(pts, self.faces[ob])
                            self.assertEqual(bool(self.trees[deck].overlap(tree)), dz < 0,
                                             (ob.name, z, dx, dz))

    def test_case_ground_contact_and_fittings(self):
        from mathutils.bvhtree import BVHTree
        stack, loose = [], {}
        for obj in self.case:
            tree = BVHTree.FromPolygons(self.points[obj], self.faces[obj], epsilon=.0005)
            if min(p.z for p in self.points[obj]) < .0001:
                stack.append(tree)
            else:
                loose[obj] = tree
        while stack:
            base = stack.pop()
            for obj, tree in list(loose.items()):
                if base.overlap(tree):
                    stack.append(loose.pop(obj))
        self.assertEqual([o.name for o in loose], [])
        features = Counter(map(kind, self.case))
        self.assertEqual(features["Lamp strip"], 4)
        self.assertEqual(features["Vertical strip"], 2)
        self.assertGreaterEqual(features["Intake louvre"], 6)
        self.assertEqual(features["Shop sign"], 1)

    def test_distinct_stock_and_seated_caps(self):
        for name, (product, expected, brand, variants) in PRODUCTS.items():
            pieces = self.groups[name]
            packages = [o for o in pieces if kind(o) == product]
            self.assertEqual(len(packages), expected)
            self.assertGreater(len({round(o.rotation_euler.z, 3) for o in packages}), expected//2)
            labels = {m.name for o in packages for m in o.data.materials}
            self.assertTrue({brand+str(i) for i in range(variants)} <= labels)
            contacts = [(a, b) for a, b in combinations(pieces, 2)
                        if self.trees[a].overlap(self.trees[b])]
            if name == "DairyDrinks":
                self.assertEqual(contacts, list(zip(pieces[::2], pieces[1::2])))
                self.assertTrue(all(kind(b) == "Milk closure" for a, b in contacts))
            else:
                self.assertEqual(contacts, [])

    def test_closed_meshes_without_inverted_or_crossing_faces(self):
        import bmesh
        for obj, tree in self.trees.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), obj.name)
                self.assertGreater(bm.calc_volume(signed=True), 0., obj.name)
            finally:
                bm.free()
            for tri in obj.data.loop_triangles:
                self.assertGreater(tri.area, 1.e-6, obj.name)
                self.assertGreater(tri.normal.dot(obj.data.polygons[tri.polygon_index].normal),
                                   0., obj.name)
            faces = self.faces[obj]
            self.assertFalse(any(set(faces[i]).isdisjoint(faces[j]) for i, j in tree.overlap(tree)),
                             obj.name)

    def test_uv_normals_and_customer_facing_art(self):
        import export_stock
        import numpy as np
        seen = set()
        for obj in self.trees:
            pos, normals, uv, tris = export_stock.part(obj, self.boxes, 1024, 1024)
            self.assertTrue(all(np.isfinite(arr).all() for arr in (pos, normals, uv)))
            self.assertTrue(np.allclose(np.linalg.norm(normals, axis=1), 1.))
            self.assertGreaterEqual(uv.min(), 0.)
            self.assertLessEqual(uv.max(), 1.)
            a, b, c = uv[tris].transpose(1, 0, 2)
            self.assertGreater(np.abs(np.linalg.det(np.stack((b-a, c-a), axis=1))).min(),
                               1.e-13, obj.name)
            mesh = obj.data
            for face in mesh.polygons:
                name = mesh.materials[face.material_index].name
                seen.add(name)
                if self.paints[name][-1] is None or face.normal.y > -.78:
                    continue
                if name in ("ChillFrostMedal", "ChillPressStamp"):
                    continue
                pairs = [(mesh.vertices[mesh.loops[j].vertex_index].co,
                          mesh.uv_layers.active.data[j].uv) for j in face.loop_indices]
                for (p, u), (q, v) in combinations(pairs, 2):
                    if u.x != v.x:
                        self.assertGreater((u.x-v.x)*(p.x-q.x), 0., obj.name)
                    if u.y != v.y:
                        self.assertGreater((u.y-v.y)*(p.z-q.z), 0., obj.name)
        self.assertEqual(seen, set(self.paints))


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(ChillerTests)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Cold drinks validation failed")
