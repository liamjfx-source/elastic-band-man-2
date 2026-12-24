"""Physical face, clearance and edge checks for modular shop wall panels."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


class LiningTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run with Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import linings
        import kit
        import export_stock as atlas
        cls.groups = linings.build()
        bpy.context.view_layer.update()
        _, boxes = atlas.package(kit.PAINTS, 1024, 2048)
        cls.objects = {}
        for objs in cls.groups.values():
            for obj in objs:
                v, n, uv, f = atlas.part(obj, boxes, 1024, 2048)
                tree = BVHTree.FromPolygons(v.tolist(), f.tolist(), all_triangles=True)
                cls.objects[obj] = (v, n, uv, f, tree)

    def test_closed_and_split_budget(self):
        import bmesh
        for objs in self.groups.values():
            self.assertLessEqual(sum(len(self.objects[o][3]) for o in objs), 1500)
            for obj in objs:
                v, normal, tex, f, _ = self.objects[obj]
                bm = bmesh.new()
                try:
                    bm.from_mesh(obj.data)
                    self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges))
                    self.assertGreater(bm.calc_volume(signed=True), 0.)
                finally:
                    bm.free()
                self.assertGreater((normal**2).sum(axis=1).min(), .999)
                self.assertTrue(0 < tex.min() < tex.max() < 1)

    def test_back_and_rail_bearings(self):
        for objs in self.groups.values():
            bounds = []
            for o in objs:
                points = self.objects[o][0]
                bounds.append(tuple(zip(points.min(axis=0), points.max(axis=0))))
            self.assertEqual(len([b for b in bounds if b[1][1] > 1.39]), 1)
            for i, (a, b) in enumerate(((-108., 108.), (-1.4, 1.4), (0., 112.))):
                self.assertAlmostEqual(min(p[i][0] for p in bounds), a, places=4)
                self.assertAlmostEqual(max(p[i][1] for p in bounds), b, places=4)
            for x in (-107.9, 0., 107.9):
                for z in (.1, 106., 111.9):
                    point, normal, _, _ = self.objects[objs[0]][-1].ray_cast((x, 2., z), (0., -1., 0.))
                    self.assertAlmostEqual(point.y, 1.4, places=4)
                    self.assertAlmostEqual(normal.y, 1., places=5)
            for a, b in combinations(bounds, 2):
                self.assertLess(min(min(v, t)-max(u, s) for (u, v), (s, t) in zip(a, b)), .0002)

    def test_all_reeds_and_panels_touch_backing(self):
        for objs in self.groups.values():
            fixed = {objs[0]}
            for obj in objs[1:]:
                v = self.objects[obj][0]
                self.assertTrue(any(self.objects[t][-1].find_nearest(pt, .0002)[0] is not None
                                    for t in fixed for pt in v), obj.name)
                fixed.add(obj)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(LiningTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Lining validation failed")
