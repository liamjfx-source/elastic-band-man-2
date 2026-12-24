"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P this_file.py"""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys
import unittest


def kind(ob):
    return ob.name.split(".")[0]


class PlanterTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Blender is required") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import export_stock
        import kit
        import planters
        cls.assets = planters.build()
        bpy.context.view_layer.update()
        cls.paints = {k: v for k, v in kit.PAINTS.items() if k.startswith("Plant")}
        _, cls.boxes = export_stock.package(cls.paints, 1024, 1024)
        cls.geom = {}
        for parts in cls.assets.values():
            for ob in parts:
                points = [ob.matrix_world @ v.co for v in ob.data.vertices]
                ob.data.calc_loop_triangles()
                faces = [tuple(tri.vertices) for tri in ob.data.loop_triangles]
                cls.geom[ob] = points, faces, BVHTree.FromPolygons(points, faces)

    def test_pivots_rims_and_budget(self):
        self.assertEqual(set(self.assets), {"CafeFicus", "WindowFern"})
        for name, parts in self.assets.items():
            ficus = name == "CafeFicus"
            self.assertLess(sum(len(self.geom[ob][1]) for ob in parts), 14800)
            points = [v for ob in parts for v in self.geom[ob][0]]
            for axis in (0, 1):
                coords = [v[axis] for v in points]
                self.assertAlmostEqual(min(coords)+max(coords), 0., places=4)
                self.assertLessEqual(max(coords)-min(coords), 72.)
            self.assertAlmostEqual(min(v.z for v in points), 0.)
            self.assertTrue((135. <= max(v.z for v in points) <= 155.) if ficus
                            else (45. <= max(v.z for v in points) <= 65.))
            pot, = [o for o in parts if kind(o) == "Planter"]
            base, = [o for o in parts if kind(o) == "Saucer"]
            self.assertLess(pot.location.xy.length, 5.)
            self.assertEqual(pot.location.xy, base.location.xy)
            self.assertAlmostEqual(max(v.z for v in self.geom[pot][0]), 36. if ficus else 22.)
            self.assertAlmostEqual(max(v.co.xy.length for v in pot.data.vertices),
                                   21.2 if ficus else 14.6, places=4)

    def test_closed_outward_surfaces(self):
        import bmesh
        for ob, (_, faces, tree) in self.geom.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(ob.data)
                self.assertGreater(bm.calc_volume(signed=True), 0., ob.name)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
            finally:
                bm.free()
            for tri in ob.data.loop_triangles:
                self.assertGreater(tri.area, 1.e-6, ob.name)
                self.assertGreater(tri.normal.dot(ob.data.polygons[tri.polygon_index].normal),
                                   0., ob.name)
            self.assertFalse(any(set(faces[a]).isdisjoint(faces[b]) for a, b in tree.overlap(tree)),
                             ob.name)

    def test_all_parts_reach_the_saucer(self):
        from mathutils.bvhtree import BVHTree
        for parts in self.assets.values():
            stack, loose = [], {}
            for ob in parts:
                points, faces, _ = self.geom[ob]
                tree = BVHTree.FromPolygons(points, faces, epsilon=.0005)
                if min(v.z for v in points) < .0001:
                    self.assertEqual(kind(ob), "Saucer")
                    stack.append(tree)
                else:
                    loose[ob] = tree
            while stack:
                support = stack.pop()
                for ob, tree in list(loose.items()):
                    if support.overlap(tree):
                        stack.append(loose.pop(ob))
            self.assertEqual([o.name for o in loose], [])

    def test_separate_branches_and_leaf_blades(self):
        # A leaf must only meet its own stalk. Other foliage and the glazed
        # rim must stay clear even where the fern droops over the side.
        for parts in self.assets.values():
            parent = {}
            for ob in parts:
                if kind(ob) in ("Rachis", "Petiole"):
                    stalk = ob
                elif kind(ob) in ("Pinna", "Ficus leaf"):
                    parent[ob] = stalk
                    self.assertTrue(self.geom[ob][2].overlap(self.geom[stalk][2]), ob.name)
            for a, b in combinations(parts, 2):
                if a in parent or b in parent:
                    if parent.get(a) != b and parent.get(b) != a:
                        self.assertFalse(self.geom[a][2].overlap(self.geom[b][2]), (a.name, b.name))

    def test_crowns_and_leaf_variation(self):
        for name, parts in self.assets.items():
            counts = Counter(kind(ob) for ob in parts)
            ficus = name == "CafeFicus"
            self.assertGreaterEqual(counts["Gravel"], 25)
            self.assertGreaterEqual(counts["Ficus stem" if ficus else "Rachis"], 3 if ficus else 15)
            self.assertGreaterEqual(counts["Stipule" if ficus else "Fiddlehead"], 2)
            blades = [o for o in parts if kind(o) == ("Ficus leaf" if ficus else "Pinna")]
            self.assertGreaterEqual(len(blades), 32 if ficus else 250)
            self.assertGreaterEqual(len({o.data.materials[0].name for o in blades}), 3)
            sizes = {round(sum(f.area for f in o.data.polygons), 2) for o in blades}
            self.assertGreater(len(sizes), len(blades)*.75)
            for ob in blades:
                top, back = [next(f for f in ob.data.polygons if f.material_index == i)
                             for i in (0, 1)]
                self.assertLess(top.normal.dot(back.normal), -.97, ob.name)
                self.assertLess(ob.data.materials[0].roughness, .5)

    def test_export_atlas_and_uvs(self):
        import export_stock
        import numpy as np
        self.assertLessEqual(sum(w*h for x, y, w, h in self.boxes.values()), 365000)
        for ob in self.geom:
            pos, normal, uv, indices = export_stock.part(ob, self.boxes, 1024, 1024)
            self.assertTrue(all(np.isfinite(a).all() for a in (pos, normal, uv)))
            self.assertTrue(np.allclose(np.linalg.norm(normal, axis=1), 1.))
            self.assertGreaterEqual(uv.min(), 0.)
            self.assertLessEqual(uv.max(), 1.)
            a, b, c = uv[indices].transpose(1, 0, 2)
            areas = np.linalg.det(np.stack((b-a, c-a), axis=1))
            self.assertGreater(np.abs(areas).min(), 1.e-13, ob.name)


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(PlanterTests)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Shop greenery validation failed")
