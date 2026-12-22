"""Use Blender 4.3+ in background mode with --python-exit-code 1 -P this_file.py."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


LIMITS = {
    "CounterTill": (40, 37, 35),
    "CardReader": (11, 18, 15),
    "MarketScale": (32, 32, 33),
    "BasketStack": (44, 31, 28)
}


def _label(obj):
    return obj.name.split(".")[0]


class CheckoutTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Blender is required") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import checkout
        import kit
        cls.assets = checkout.build()
        bpy.context.view_layer.update()
        cls.points, cls.trees, cls.bounds = {}, {}, {}
        cls.paints = {n: p for n, p in kit.PAINTS.items() if n.startswith("Till")}
        for pieces in cls.assets.values():
            for ob in pieces:
                ob.data.calc_loop_triangles()
                points = [ob.matrix_world @ v.co for v in ob.data.vertices]
                cls.points[ob] = points
                cls.bounds[ob] = [(min(axis), max(axis)) for axis in zip(*points)]
                cls.trees[ob] = BVHTree.FromPolygons(
                    points, [tuple(t.vertices) for t in ob.data.loop_triangles], all_triangles=True)

    def test_scale_pivot_and_budget(self):
        self.assertEqual(self.assets.keys(), LIMITS.keys())
        self.assertLessEqual(len(self.paints), 40)
        self.assertLessEqual(sum(im.width*im.height for *_, im in self.paints.values()
                                 if im is not None), 390000)
        for name, pieces in self.assets.items():
            self.assertLessEqual(sum(len(ob.data.loop_triangles) for ob in pieces), 8000)
            for i in range(3):
                lo = min(self.bounds[ob][i][0] for ob in pieces)
                hi = max(self.bounds[ob][i][1] for ob in pieces)
                self.assertAlmostEqual(lo+hi if i < 2 else lo, 0., places=4)
                self.assertLessEqual(hi-lo, LIMITS[name][i])
                self.assertGreater(hi-lo, LIMITS[name][i]*.9)

    def test_closed_meshes(self):
        import bmesh
        for parts in self.assets.values():
            for ob in parts:
                bm = bmesh.new()
                try:
                    bm.from_mesh(ob.data)
                    self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
                    self.assertGreater(bm.calc_volume(signed=True), 0., ob.name)
                finally:
                    bm.free()
                for tri in ob.data.loop_triangles:
                    self.assertGreater(tri.area, 1.e-6, ob.name)
                    face = ob.data.polygons[tri.polygon_index]
                    self.assertGreater(tri.normal.dot(face.normal), 0., ob.name)

    def _touch(self, a, b):
        # A flat rubber foot on a wider base has coplanar contact without a
        # crossing. Check vertex distance on both sides to within .01 mm.
        tol = .001
        if any(h1 < l2-tol or h2 < l1-tol
               for (l1, h1), (l2, h2) in zip(self.bounds[a], self.bounds[b])):
            return False
        if self.trees[a].overlap(self.trees[b]):
            return True
        return any(self.trees[target].find_nearest(v, tol)[0] is not None
                   for src, target in ((a, b), (b, a)) for v in self.points[src])

    def test_grounding(self):
        for name, parts in self.assets.items():
            loose = {ob for ob in parts if self.bounds[ob][2][0] > .001}
            stack = list(set(parts) - loose)
            self.assertTrue(stack, name)
            while stack:
                ob = stack.pop()
                connected = [other for other in loose if self._touch(ob, other)]
                stack.extend(connected)
                loose.difference_update(connected)
            self.assertEqual(sorted(ob.name for ob in loose), [], name)

    def test_button_clearance(self):
        for name, count in (("CounterTill", 25), ("CardReader", 16)):
            keys = [ob for ob in self.assets[name] if ob.name.startswith("Button ")]
            self.assertEqual(len(keys), count)
            for a, b in combinations(keys, 2):
                self.assertFalse(self._touch(a, b), (a.name, b.name))

    def test_nesting(self):
        baskets = [ob for ob in self.assets["BasketStack"] if _label(ob) == "Slotted basket"]
        self.assertEqual(len(baskets), 4)
        for a, b in combinations(baskets, 2):
            self.assertFalse(self._touch(a, b), (a.name, b.name))
        for i, basket in enumerate(baskets):
            self.assertAlmostEqual(min(v.z for v in self.points[basket]), i*3.6, places=4)
        self.assertEqual(sum(_label(o) == "Grip sleeve" for o in self.assets["BasketStack"]), 8)

    def test_uvs_and_viewing_direction(self):
        targets = {"TillAmount": 2, "TillScreen": 1, "TillPlaque": 1,
                   "TillDial": 1, "TillReceipt": 6, "TillKeys": 41}
        seen = {key: 0 for key in targets}
        for name, parts in self.assets.items():
            for ob in parts:
                for face in ob.data.polygons:
                    mat = ob.data.materials[face.material_index].name
                    if mat not in targets:
                        continue
                    layer = ob.data.uv_layers.active.data
                    uv = [layer[index].uv for index in face.loop_indices]
                    for u, v in uv:
                        self.assertTrue(-1.e-5 <= u <= 1.00001 and -1.e-5 <= v <= 1.00001)
                    area = sum(a.x*b.y-a.y*b.x for a, b in zip(uv, uv[1:]+uv[:1]))
                    self.assertGreater(area, .0001, ob.name)
                    normal = ob.matrix_world.to_3x3() @ face.normal
                    if mat in ("TillDial", "TillScreen", "TillPlaque"):
                        self.assertLess(normal.y, -.48)
                    if mat in ("TillReceipt", "TillKeys"):
                        self.assertGreater(normal.y if name == "CounterTill" else -normal.y, .01)
                    seen[mat] += 1
        self.assertEqual(seen, targets)


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(CheckoutTests)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Checkout model checks failed")
