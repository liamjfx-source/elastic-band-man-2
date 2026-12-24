"""Support and dimensions of both bay plinths before combining static meshes."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


class RiserTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run with Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import risers
        import export_stock as atlas
        import kit
        cls.models = risers.build()
        bpy.context.view_layer.update()
        _, boxes = atlas.package({k: v for k, v in kit.PAINTS.items() if k.startswith("Bay")},
                                 1024, 1024)
        cls.export, cls.trees, cls.bounds = {}, {}, {}
        for parts in cls.models.values():
            for obj in parts:
                cls.export[obj] = atlas.part(obj, boxes, 1024, 1024)
                v, _, _, faces = cls.export[obj]
                cls.trees[obj] = BVHTree.FromPolygons(v.tolist(), faces.tolist(), all_triangles=True,
                                                      epsilon=.0002)
                cls.bounds[obj] = list(zip(v.min(axis=0), v.max(axis=0)))

    def test_dimensions_and_level_tops(self):
        for key, size in [("BreadPlinth", (174, 88)), ("HarvestPlinth", (120, 84))]:
            parts = self.models[key]
            self.assertLess(sum(len(self.export[o][3]) for o in parts), 5400)
            for i, span in enumerate((*size, 36.)):
                lo, hi = (0, span) if i == 2 else (-span/2, span/2)
                self.assertAlmostEqual(min(self.bounds[o][i][0] for o in parts), lo, places=4)
                self.assertAlmostEqual(max(self.bounds[o][i][1] for o in parts), hi, places=4)
            # A padded BVH returns the inflated contact. Ray-cast the raw
            # mesh for the soffit height while retaining tolerance for joins.
            from mathutils.bvhtree import BVHTree
            v, _, _, f = next(self.export[o] for o in parts if self.bounds[o][2][1] > 35)
            bearing = BVHTree.FromPolygons(v.tolist(), f.tolist(), all_triangles=True)
            for x in (0., size[0]/2-3., 3.-size[0]/2):
                for y in (0., size[1]/2-3., 3.-size[1]/2):
                    point, normal, _, _ = bearing.ray_cast((x, y, 39.), (0., 0., -1.))
                    self.assertAlmostEqual(point.z, 36., places=4)
                    self.assertAlmostEqual(normal.z, 1., places=5)

    def test_winding_normals_and_uvs(self):
        import bmesh
        for obj, (_, n, uv, _) in self.export.items():
            body = bmesh.new()
            try:
                body.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in body.edges), obj.name)
                self.assertGreater(body.calc_volume(signed=True), 0., obj.name)
            finally:
                body.free()
            self.assertGreater((n*n).sum(axis=1).min(), .9999)
            self.assertTrue(0. < uv.min() < uv.max() < 1.)

    def test_grounded_joinery_and_slats(self):
        for parts in self.models.values():
            contacts = {o: set() for o in parts}
            for a, b in combinations(parts, 2):
                gap = max(max(x, u)-min(y, v) for (x, y), (u, v) in zip(self.bounds[a], self.bounds[b]))
                self.assertGreater(gap, -.0002, (a.name, b.name))
                if gap > .0002:
                    continue
                if self.trees[a].overlap(self.trees[b]) or any(
                        self.trees[t].find_nearest(o.matrix_world @ v.co, .0002)[0] is not None
                        for o, t in ((a, b), (b, a)) for v in o.data.vertices):
                    contacts[a].add(b)
                    contacts[b].add(a)
            attached = {o for o in parts if self.bounds[o][2][0] < .0001}
            self.assertEqual(len(attached), 1)
            todo = list(attached)
            while todo:
                new = contacts[todo.pop()] - attached
                attached.update(new)
                todo.extend(new)
            self.assertFalse([obj.name for obj in parts if obj not in attached])


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(RiserTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Riser validation failed")
