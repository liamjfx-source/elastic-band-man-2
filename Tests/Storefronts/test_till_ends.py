"""Check both Old Terrace till ends against the matching long facing."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


class TillEndTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run in Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import export_stock as atlas
        import kit
        import terrace
        import till_ends

        cls.groups = till_ends.build()
        # Keep the test atlas scoped to what the two new meshes actually use.
        cls.paints = {m.name: kit.PAINTS[m.name] for parts in cls.groups.values()
                      for ob in parts for m in ob.data.materials}
        _, cls.tiles = atlas.package(cls.paints, 1024, 1024)
        cls.inset = atlas.PADDING+.5
        cls.front = terrace.build()["TerraceCounterFront"]
        bpy.context.view_layer.update()
        cls.bounds, cls.export, cls.trees = {}, {}, {}
        for parts in cls.groups.values():
            for ob in parts:
                result = atlas.part(ob, cls.tiles, 1024, 1024)
                cls.export[ob] = result
                v, _, _, f = result
                cls.bounds[ob] = list(zip(v.min(axis=0), v.max(axis=0)))
                cls.trees[ob] = BVHTree.FromPolygons(v.tolist(), f.tolist(), all_triangles=True,
                                                     epsilon=.0002)

    def test_size_mount_and_budget(self):
        self.assertEqual(set(self.groups), {"TerraceDrawerEnd", "TerraceDeliveryEnd"})
        self.assertLessEqual(sum(w*h for _, _, w, h in self.tiles.values()), 410000)
        for name, parts in self.groups.items():
            self.assertLess(sum(len(self.export[o][3]) for o in parts), 11000, name)
            self.assertLess(sum(len(self.export[o][0]) for o in parts), 65535, name)
            for i, (lo, hi) in enumerate(((-101., 101.), (-3., 3.), (0., 95.))):
                self.assertAlmostEqual(min(self.bounds[o][i][0] for o in parts), lo, places=4)
                self.assertAlmostEqual(max(self.bounds[o][i][1] for o in parts), hi, places=4)
            mount, = [o for o in parts if self.bounds[o][1][1] > 2.9999]
            back, = [f for f in mount.data.polygons if f.normal.y > .9999]
            self.assertAlmostEqual(back.area, 202*95, places=3)
            for i in back.vertices:
                point = mount.matrix_world @ mount.data.vertices[i].co
                self.assertAlmostEqual(point.y, 3., places=5)

    def test_matching_apron_sections(self):
        def profiles(parts, label):
            return [(ob.data.materials[0].name, sorted((round(p.y, 4), round(p.z, 4))
                     for p in (ob.matrix_world @ v.co for v in ob.data.vertices)))
                    for ob in parts if ob.name.startswith(label)]

        original = profiles(self.front, "Counter apron")
        self.assertEqual(len(original), 6)
        for parts in self.groups.values():
            self.assertEqual(profiles(parts, "End apron"), original)

    def test_closed_solids(self):
        import bmesh
        for ob, (_, normals, uv, _) in self.export.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(ob.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
                self.assertGreater(bm.calc_volume(signed=True), 0., ob.name)
            finally:
                bm.free()
            self.assertGreater(min(t.area for t in ob.data.loop_triangles), .000001, ob.name)
            self.assertGreater((normals**2).sum(axis=1).min(), .999, ob.name)
            self.assertTrue(0 < uv.min() <= uv.max() < 1)

    def test_contacts_and_clearance(self):
        def touch(a, b):
            if self.trees[a].overlap(self.trees[b]):
                return True
            for ob, other in ((a, b), (b, a)):
                pts = [v.co for v in ob.data.vertices]+[f.center for f in ob.data.polygons]
                if any(self.trees[other].find_nearest(ob.matrix_world @ pt, .0002)[0]
                       is not None for pt in pts):
                    return True
            return False

        for parts in self.groups.values():
            graph = {o: set() for o in parts}
            for a, b in combinations(parts, 2):
                depth = min(min(hi, t)-max(lo, s) for (lo, hi), (s, t)
                            in zip(self.bounds[a], self.bounds[b]))
                self.assertLess(depth, .0002, (a.name, b.name))
                if depth > -.0002 and touch(a, b):
                    graph[a].add(b)
                    graph[b].add(a)
            # Every part, including each of the six pulls, must ultimately
            # be attached to the continuous mounting board.
            mounted = {o for o in parts if self.bounds[o][1][1] > 2.9999}
            active = list(mounted)
            while active:
                linked = graph[active.pop()] - mounted
                mounted.update(linked)
                active.extend(linked)
            self.assertFalse([o.name for o in parts if o not in mounted])
            for ob in parts:
                if ob.name.startswith("Brass handle"):
                    self.assertEqual(len(graph[ob]), 2)
                    self.assertTrue(all(o.name.startswith("Gilt boss") for o in graph[ob]))

    def test_customer_view_and_lettering(self):
        from mathutils import Vector
        for name, parts in self.groups.items():
            prints = set()
            for ob in parts:
                mesh = ob.data
                verts, _, uv, _ = self.export[ob]
                for face in mesh.polygons:
                    paint = mesh.materials[face.material_index].name
                    if self.paints[paint][-1] is None:
                        continue
                    self.assertLess(face.normal.y, -.999)
                    self.assertNotIn(paint, prints)
                    prints.add(paint)
                    x, y, w, h = self.tiles[paint]
                    for i in face.loop_indices:
                        v = mesh.vertices[mesh.loops[i].vertex_index].co
                        s, t = mesh.uv_layers.active.data[i].uv
                        self.assertGreater(v.x*(s-.5), 0.)
                        self.assertGreater(v.z*(t-.5), 0.)
                        u = x+self.inset+s*(w-2*self.inset)
                        q = y+self.inset+(1-t)*(h-2*self.inset)
                        self.assertTrue(any((Vector(pt)-ob.matrix_world @ v).length < .0001
                                            and abs(iu*1024-u) < .0001 and abs(iv*1024-q) < .0001
                                            for pt, (iu, iv) in zip(verts, uv)), ob.name)
                    for dx in (-.31, .18):
                        target = ob.matrix_world @ face.center
                        target.x += dx*ob.dimensions.x
                        eye = Vector((0., -220., 150.))
                        hits = [(self.trees[o].ray_cast(eye, target-eye)[3], o.name) for o in parts]
                        first = min((d, key) for d, key in hits if d is not None)
                        self.assertEqual(first[1], ob.name)
            expected = ({"TillBicycle"} if name == "TerraceDeliveryEnd" else
                        {"TillBags", "TillTwine", "TillStamps", "TillLabels", "TillBoxes", "TillPaper"})
            self.assertEqual(prints, expected)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TillEndTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Old Terrace till end checks failed")
