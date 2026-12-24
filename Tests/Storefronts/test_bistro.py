"""Inspect the café furniture and flowers in Blender's factory scene."""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys
import unittest


def label(obj):
    return obj.name.partition(".")[0]


class BistroTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run in Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import bistro
        cls.groups = bistro.build()
        bpy.context.view_layer.update()
        cls.points, cls.faces, cls.trees, cls.adjacent = {}, {}, {}, {}
        for parts in cls.groups.values():
            for ob in parts:
                ob.data.calc_loop_triangles()
                cls.points[ob] = [ob.matrix_world @ p.co for p in ob.data.vertices]
                cls.faces[ob] = [tuple(f.vertices) for f in ob.data.loop_triangles]
                cls.trees[ob] = BVHTree.FromPolygons(cls.points[ob], cls.faces[ob], all_triangles=True)
                cls.adjacent[ob] = set()
            for a, b in combinations(parts, 2):
                if cls.trees[a].overlap(cls.trees[b]):
                    cls.adjacent[a].add(b)
                    cls.adjacent[b].add(a)

    def test_measured_bounds_and_budget(self):
        measured = {"BistroTable": (70., 70., 75.), "BistroChair": (42.84, 46.24, 87.44),
                    "TablePosy": (12.065, 7.517, 22.72)}
        self.assertEqual(measured.keys(), self.groups.keys())
        for name, parts in self.groups.items():
            self.assertLess(sum(len(self.faces[ob]) for ob in parts), 12000)
            for axis, span in enumerate(measured[name]):
                row = [p[axis] for ob in parts for p in self.points[ob]]
                self.assertAlmostEqual(max(row)-min(row), span, delta=.01)
                self.assertAlmostEqual(min(row)+(max(row) if axis < 2 else 0), 0., places=4)

    def test_all_parts_are_closed_and_do_not_cross_themselves(self):
        import bmesh
        for ob, tree in self.trees.items():
            mesh = bmesh.new()
            try:
                mesh.from_mesh(ob.data)
                self.assertTrue(all(e.is_contiguous and e.is_manifold for e in mesh.edges), ob.name)
                self.assertGreater(mesh.calc_volume(signed=True), 0., ob.name)
            finally:
                mesh.free()
            self.assertGreater(min(t.area for t in ob.data.loop_triangles), 1.e-6, ob.name)
            faces = self.faces[ob]
            self.assertFalse(any(set(faces[i]).isdisjoint(faces[j])
                                 for i, j in tree.overlap(tree)), ob.name)

    def test_no_floating_parts(self):
        feet = {"BistroTable": {"Table glide": 4}, "BistroChair": {"Chair ferrule": 4},
                "TablePosy": {"Stoneware bud vase": 1}}
        for name, parts in self.groups.items():
            grounded = {ob for ob in parts if min(p.z for p in self.points[ob]) < .0001}
            self.assertEqual(Counter(map(label, grounded)), feet[name])
            queue = list(grounded)
            while queue:
                node = queue.pop()
                queue.extend(self.adjacent[node] - grounded)
                grounded.update(self.adjacent[node])
            self.assertEqual(set(parts), grounded)

    def test_cane_over_under_clearance(self):
        def reeds(direction):
            return [ob for ob in self.groups["BistroChair"] if label(ob) == "Cane "+direction]

        def mid(ob, axis):
            row = [p[axis] for p in self.points[ob]]
            return .5*(min(row)+max(row))

        warp, weft = reeds("warp"), reeds("weft")
        self.assertEqual((len(warp), len(weft)), (13, 13))
        for reed in warp+weft:
            self.assertEqual([label(o) for o in self.adjacent[reed]], ["Bent seat rail"])
        # Interrogate the visible crossings on the finished seat.
        crossings = 0
        for i, a in enumerate(warp):
            for j, b in enumerate(weft):
                x, y = mid(a, 0), mid(b, 1)
                if (x-mid(warp[6], 0))**2 + (y-mid(weft[6], 1))**2 > 17**2:
                    continue
                pa, pb = [self.trees[o].ray_cast((x, y, 46), (0, 0, -1))[0] for o in (a, b)]
                self.assertIsNotNone(pa)
                self.assertIsNotNone(pb)
                self.assertAlmostEqual(pa.z-pb.z, .24 if (i+j) % 2 else -.24, places=3)
                crossings += 1
        self.assertGreater(crossings, 120)
        seat = next(ob for ob in self.trees if label(ob) == "Bent seat rail")
        self.assertAlmostEqual(max(v.z for v in self.points[seat]), 45.)
        hoop = next(ob for ob in self.trees if label(ob) == "Back hoop")
        self.assertGreater(min(v.y for v in self.points[hoop] if v.z > 50), 0.)

    def test_floral_arrangement(self):
        posy = self.groups["TablePosy"]
        counts = Counter(map(label, posy))
        self.assertEqual(counts["Daisy eye"], 3)
        self.assertEqual(counts["Ray floret"], 30)
        self.assertEqual(counts["Laurel leaf"], 6)
        for ob in posy:
            contacts = Counter(map(label, self.adjacent[ob]))
            if label(ob) in ("Daisy floret", "Ray floret"):
                self.assertEqual(contacts, {"Daisy eye": 1})
            elif label(ob) == "Laurel leaf":
                self.assertEqual(contacts, {"Cut stem": 1})
            elif label(ob) == "Cut stem":
                self.assertEqual(contacts, {"Laurel leaf": 2, "Water line": 1, "Daisy eye": 1})

    def test_level_table_and_chair_spacing(self):
        from math import cos, sin, tau
        deck = next(ob for ob in self.trees if label(ob) == "Walnut bullnose")
        top = self.trees[deck]
        for radius in (0., 2.4, 12., 23., 34.):
            for i in range(16):
                x, y = radius*cos(i*tau/16), radius*sin(i*tau/16)
                hit, normal, *_ = top.ray_cast((x, y, 80.), (0., 0., -1.))
                self.assertIsNotNone(hit)
                self.assertAlmostEqual(hit.z, 75.)
                self.assertGreater(normal.z, .999)
        # Opposing chairs 60 cm to either side, facing the table along X.
        for sign in (-1, 1):
            nearest = min(60 + p.y*sign for ob in self.groups["BistroChair"] for p in self.points[ob])
            self.assertGreater(nearest, 35. + 1.5)

    def test_atlas_and_veneer_uvs(self):
        import kit
        import export_stock
        paints = {m.name: kit.PAINTS[m.name] for ob in self.trees for m in ob.data.materials}
        self.assertTrue(all(name.startswith("Bistro") for name in paints))
        self.assertLessEqual(sum(im.width*im.height for *_, im in paints.values() if im), 256**2)
        _, boxes = export_stock.package(paints)
        for ob in self.trees:
            vertices, normals, uv, tris = export_stock.part(ob, boxes)
            self.assertEqual(len(tris), len(self.faces[ob]))
            self.assertEqual(len(vertices), len(normals))
            self.assertGreater(uv.min(), 0.)
            self.assertLess(uv.max(), 1.)
            for f in ob.data.polygons:
                if ob.data.materials[f.material_index].name == "BistroMarquetry":
                    self.assertAlmostEqual(f.normal.z, 1., places=6)
                    for i in f.loop_indices:
                        p = ob.data.vertices[ob.data.loops[i].vertex_index].co
                        s, t = ob.data.uv_layers.active.data[i].uv
                        self.assertAlmostEqual((s-.5)*66.9, p.x, places=4)
                        self.assertAlmostEqual((t-.5)*66.9, p.y, places=4)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(BistroTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Café furniture validation failed")
