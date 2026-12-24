"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P this_file.py"""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys
import unittest


class FloristTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Blender is required") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import florist
        import kit
        cls.assets = florist.build()
        cls.prints = {key: m[-1] for key, m in kit.PAINTS.items()
                      if key.startswith("Floral") and m[-1] is not None}
        cls.geom = {}
        bpy.context.view_layer.update()
        for parts in cls.assets.values():
            for ob in parts:
                vertices = [ob.matrix_world @ v.co for v in ob.data.vertices]
                ob.data.calc_loop_triangles()
                faces = [list(t.vertices) for t in ob.data.loop_triangles]
                cls.geom[ob] = (vertices, faces, BVHTree.FromPolygons(vertices, faces))

    def test_size_ground_and_placement_budget(self):
        self.assertEqual(set(self.assets), {"FloristBench", "TulipBucket", "DaffodilBucket"})
        for name, parts in self.assets.items():
            bench = name == "FloristBench"
            self.assertLess(sum(len(self.geom[o][1]) for o in parts), 4000 if bench else 14000)
            for i, limit in enumerate((100, 45, 54) if bench else (43, 42, 66)):
                coords = [v[i] for o in parts for v in self.geom[o][0]]
                self.assertAlmostEqual(min(coords) if i == 2 else min(coords)+max(coords),
                                       0., places=4, msg=name)
                if bench:
                    self.assertAlmostEqual(max(coords)-min(coords), limit, places=4, msg=name)
                else:
                    self.assertLessEqual(max(coords)-min(coords), limit, name)

    def test_closed_meshes_and_export_diagonals(self):
        import bmesh
        for obj, (_, faces, tree) in self.geom.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), obj.name)
                self.assertGreater(bm.calc_volume(signed=True), 0, obj.name)
            finally:
                bm.free()
            for t in obj.data.loop_triangles:
                self.assertGreater(t.area, 1.e-6, obj.name)
                self.assertGreater(t.normal.dot(obj.data.polygons[t.polygon_index].normal), 0.,
                                   obj.name)
            # Detect the inside of a curved petal breaking through its outer face.
            self.assertFalse(any(set(faces[a]).isdisjoint(faces[b]) for a, b in tree.overlap(tree)),
                             obj.name)

    def test_all_parts_attached(self):
        from mathutils.bvhtree import BVHTree
        for parts in self.assets.values():
            stack, loose = [], {}
            for ob in parts:
                vertices, faces, _ = self.geom[ob]
                tree = BVHTree.FromPolygons(vertices, faces, epsilon=.0005)
                if min(p.z for p in vertices) < .001:
                    stack.append(tree)
                else:
                    loose[ob] = tree
            while stack:
                support = stack.pop()
                for ob, tree in list(loose.items()):
                    if support.overlap(tree):
                        stack.append(loose.pop(ob))
            self.assertEqual([ob.name for ob in loose], [])

    def test_buckets_bridge_the_central_plank_gap(self):
        from mathutils.bvhtree import BVHTree
        top = [self.geom[ob][2] for ob in self.assets["FloristBench"]
               if ob.name.startswith("Elm plank")]
        self.assertEqual(len(top), 4)
        for name, offset in (("TulipBucket", -24), ("DaffodilBucket", 24)):
            shell, = [p for p in self.assets[name] if p.name.startswith("Rolled pail")]
            vertices, faces, _ = self.geom[shell]
            for height in (53.98, 54.02):
                tree = BVHTree.FromPolygons([(p.x+offset, p.y, p.z+height) for p in vertices], faces)
                hits = [i for i, plank in enumerate(top) if tree.overlap(plank)]
                self.assertEqual(hits, [1, 2] if height < 54 else [], name)

    def test_cut_stems_are_separate_and_submerged(self):
        for name, petal in (("TulipBucket", "Tulip petal"), ("DaffodilBucket", "Daffodil petal")):
            flowers, pail = [], []
            for obj in self.assets[name]:
                if obj.name.startswith("Stem"):
                    flowers.append([])
                (flowers[-1] if flowers else pail).append(obj)
            self.assertEqual(len(flowers), 14)
            for flower in flowers:
                stem = flower[0]
                counts = Counter(p.name.split(".")[0] for p in flower)
                self.assertEqual(counts[petal], 6)
                self.assertEqual(counts["Lance leaf"], 2)
                self.assertEqual(counts["Fluted trumpet"], int(name == "DaffodilBucket"))
                for piece in flower:
                    if piece != stem:
                        self.assertTrue(self.geom[piece][2].overlap(self.geom[stem][2]), piece.name)
                    for item in pail:
                        self.assertEqual(bool(self.geom[piece][2].overlap(self.geom[item][2])),
                                         piece == stem and item.name.startswith("Water"),
                                         (piece.name, item.name))
            for left, right in combinations(flowers, 2):
                for a in left:
                    for b in right:
                        self.assertFalse(self.geom[a][2].overlap(self.geom[b][2]), (a.name, b.name))

    def test_prints_face_customer_and_read_left_to_right(self):
        self.assertLessEqual(sum(im.width*im.height for im in self.prints.values()), 512*250)
        spans = {key: [] for key in self.prints}
        for obj in self.geom:
            mesh = obj.data
            for poly in mesh.polygons:
                paint = mesh.materials[poly.material_index].name
                if paint not in self.prints:
                    continue
                self.assertLess(poly.normal.y, -.88)
                pairs = [(mesh.vertices[mesh.loops[j].vertex_index].co,
                          mesh.uv_layers.active.data[j].uv) for j in poly.loop_indices]
                for (p, u), (q, v) in combinations(pairs, 2):
                    if u.y == v.y:
                        self.assertGreater((u.x-v.x)*(p.x-q.x), 0.)
                    else:
                        self.assertGreater((u.y-v.y)*(p.z-q.z), 0.)
                spans[paint].append((min(p.x for p, _ in pairs), min(uv.x for _, uv in pairs),
                                      max(uv.x for _, uv in pairs)))
        self.assertEqual(set(spans), {"FloralApron", "FloralTulipTicket", "FloralDaffodilTicket"})
        for key, segments in spans.items():
            self.assertEqual(len(segments), 1 if key == "FloralApron" else 6)
            cursor = 0.
            for _, low, high in sorted(segments):
                self.assertAlmostEqual(low, cursor)
                cursor = high
            self.assertAlmostEqual(cursor, 1.)


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(FloristTests)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Florist display validation failed")
