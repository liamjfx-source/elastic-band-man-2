"""Inspect MorningStand solids, page registration, supports and sight lines."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


class MorningStandTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            import numpy as np
            from mathutils import Matrix
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run in Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import kit
        import newsstand
        import export_stock as atlas

        cls.parts = newsstand.build()["MorningStand"]
        bpy.context.view_layer.update()
        cls.paints = {key: v for key, v in kit.PAINTS.items() if key.startswith("News")}
        _, cls.tiles = atlas.package(cls.paints, 1024, 1024)
        cls.export, cls.trees, cls.bounds = {}, {}, {}
        rack = Matrix.Translation(newsstand.ROOT) @ Matrix.Rotation(-newsstand.ANGLE, 4, "X")
        inv = rack.inverted()
        for ob in cls.parts:
            exported = atlas.part(ob, cls.tiles, 1024, 1024)
            cls.export[ob] = exported
            v, _, _, faces = exported
            cls.trees[ob] = BVHTree.FromPolygons(v.tolist(), faces.tolist(), all_triangles=True,
                                                 epsilon=.0002)
            local = v @ np.array(inv.to_3x3()).T + np.array(inv.translation)
            # Test the shared axes of both the level plinth and the tilted rack.
            axes = np.column_stack((v, local[:, 1:]))
            cls.bounds[ob] = list(zip(axes.min(axis=0), axes.max(axis=0)))
        cls.padded = atlas.PADDING+.5

    def test_bounds_and_budget(self):
        self.assertLessEqual(sum(w*h for _, _, w, h in self.tiles.values()), 520000)
        self.assertLess(sum(len(result[3]) for result in self.export.values()), 14950)
        self.assertLess(sum(len(result[0]) for result in self.export.values()), 65535)
        for i, (lo, hi) in enumerate(((-50., 50.), (-21., 21.), (0., 154.))):
            self.assertAlmostEqual(min(b[i][0] for b in self.bounds.values()), lo, places=4)
            self.assertAlmostEqual(max(b[i][1] for b in self.bounds.values()), hi, places=4)

    def test_closed_surfaces(self):
        import bmesh
        for ob, (_, normal, uv, _) in self.export.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(ob.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
                self.assertGreater(bm.calc_volume(signed=True), 0., ob.name)
            finally:
                bm.free()
            self.assertGreater(min(t.area for t in ob.data.loop_triangles), .000001, ob.name)
            self.assertGreater((normal**2).sum(axis=1).min(), .999, ob.name)
            self.assertTrue(0 < uv.min() <= uv.max() < 1)

    def test_support_and_clearance(self):
        def touch(a, b):
            if self.trees[a].overlap(self.trees[b]):
                return True
            # Coplanar contacts between studs and the long narrow reed do not
            # necessarily cross triangle edges. Check the actual surface too.
            for obj, other in ((a, b), (b, a)):
                pts = [v.co for v in obj.data.vertices]+[f.center for f in obj.data.polygons]
                if any(self.trees[other].find_nearest(obj.matrix_world @ pt, .0002)[0]
                       is not None for pt in pts):
                    return True
            return False

        links = {o: set() for o in self.parts}
        for a, b in combinations(self.parts, 2):
            depth = min(min(hi, t)-max(lo, s) for (lo, hi), (s, t)
                        in zip(self.bounds[a], self.bounds[b]))
            self.assertLess(depth, .0002, (a.name, b.name))
            if depth > -.0002 and touch(a, b):
                links[a].add(b)
                links[b].add(a)
        grounded = {o for o in self.parts if self.bounds[o][2][0] < .0001}
        self.assertEqual(len(grounded), 1)
        active = list(grounded)
        while active:
            linked = links[active.pop()] - grounded
            active.extend(linked)
            grounded.update(linked)
        self.assertFalse([o.name for o in self.parts if o not in grounded])
        copies = [o for o in self.parts if o.name.startswith("Copy ")]
        self.assertEqual(len(copies), 48)
        for copy in copies:
            shelf, = [o for o in links[copy] if o.name.split(".")[0] == "Shelf"]
            self.assertAlmostEqual(self.bounds[shelf][4][1], self.bounds[copy][4][0], places=4)

    def test_print_tiles_and_folds(self):
        from mathutils import Vector
        seen = set()
        for ob, (verts, _, uv, _) in self.export.items():
            mesh = ob.data
            for f in mesh.polygons:
                name = mesh.materials[f.material_index].name
                if self.paints[name][-1] is None:
                    continue
                self.assertLess((ob.matrix_world.to_3x3() @ f.normal).y, -.98)
                x, y, w, h = self.tiles[name]
                levels = {mesh.uv_layers.active.data[i].uv.y for i in f.loop_indices}
                centre = (min(levels)+max(levels))/2
                for i in f.loop_indices:
                    v = mesh.vertices[mesh.loops[i].vertex_index].co
                    s, t = mesh.uv_layers.active.data[i].uv
                    self.assertGreater(v.x*(s-.5), 0.)
                    self.assertGreater(v.z*(t-centre), 0.)
                    # glTF UVs are top-left based. Check the exported vertex
                    # carries the actual half-texel inset, even on a half fold.
                    u = x+self.padded+s*(w-2*self.padded)
                    q = y+self.padded+(1-t)*(h-2*self.padded)
                    self.assertTrue(any((Vector(pt)-ob.matrix_world @ v).length < .0001
                                        and abs(iu*1024-u) < .0001 and abs(iv*1024-q) < .0001
                                        for pt, (iu, iv) in zip(verts, uv)), ob.name)
                seen.add((name, tuple(sorted(levels))))
        expected = {(n, (0., 1.)) for n, p in self.paints.items() if p[-1] is not None}
        self.assertEqual(len(expected), 9)
        self.assertEqual(seen, expected | {("NewsPost", (0., .5)), ("NewsPost", (.5, 1.))})

    def test_customer_view(self):
        from mathutils import Vector
        fronts = {}
        for ob, b in self.bounds.items():
            if not ob.name.startswith(("Copy ", "Masthead")):
                continue
            # Pick the nearest copy from each physical pocket.
            slot = (round(sum(b[0])/20), round(b[4][0]))
            if slot not in fronts or self.bounds[fronts[slot]][3][0] > b[3][0]:
                fronts[slot] = ob
        self.assertEqual(len(fronts), 11)
        for ob in fronts.values():
            f, = [f for f in ob.data.polygons
                  if self.paints[ob.data.materials[f.material_index].name][-1] is not None]
            for frac in (0., .34):
                target = f.center.copy()
                target.z += frac*ob.dimensions.z
                target = ob.matrix_world @ target
                for x in (-65., 65.):
                    eye = Vector((x, -230., 152.))
                    hits = [(tree.ray_cast(eye, target-eye)[3], obj.name)
                            for obj, tree in self.trees.items()]
                    closest = min((d, key) for d, key in hits if d is not None)
                    self.assertEqual(closest[1], ob.name)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(MorningStandTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("MorningStand tests failed")
