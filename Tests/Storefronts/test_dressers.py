"""Check the two assembled shop backs and their engraved enamel boards in Blender."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


class DresserTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run in Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import dressers
        import menus
        cls.groups, cls.boards = dressers.build(), menus.build()
        bpy.context.view_layer.update()
        cls.v, cls.f, cls.trees, cls.extents = {}, {}, {}, {}
        for group in cls.groups.values():
            for ob in group:
                ob.data.calc_loop_triangles()
                verts = [ob.matrix_world @ v.co for v in ob.data.vertices]
                faces = [tuple(f.vertices) for f in ob.data.loop_triangles]
                cls.v[ob], cls.f[ob] = verts, faces
                cls.trees[ob] = BVHTree.FromPolygons(verts, faces, all_triangles=True)
                cls.extents[ob] = [(min(axis), max(axis)) for axis in zip(*verts)]

    def test_bounds_and_budget(self):
        self.assertEqual(set(self.groups), {"LarchDresser", "RiverDresser"})
        for parts in self.groups.values():
            self.assertLess(sum(len(self.f[ob]) for ob in parts), 14900)
            for i, (lo, hi) in enumerate([(-82, 82), (-22, 22), (0, 248)]):
                self.assertAlmostEqual(min(self.extents[ob][i][0] for ob in parts), lo, places=4)
                self.assertAlmostEqual(max(self.extents[ob][i][1] for ob in parts), hi, places=4)

    def test_closed_solids_and_winding(self):
        import bmesh
        for ob, faces in self.f.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(ob.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
                self.assertGreater(bm.calc_volume(signed=True), 0., ob.name)
            finally:
                bm.free()
            self.assertGreater(min(t.area for t in ob.data.loop_triangles), .0001, ob.name)
            for t in ob.data.loop_triangles:
                self.assertGreater(t.normal.dot(ob.data.polygons[t.polygon_index].normal), .99)
            tree = self.trees[ob]
            self.assertFalse(any(set(faces[i]).isdisjoint(faces[j])
                                 for i, j in tree.overlap(tree)), ob.name)

    def test_all_parts_connected_and_no_penetration(self):
        for parts in self.groups.values():
            from mathutils.bvhtree import BVHTree
            contacts = {ob: BVHTree.FromPolygons(self.v[ob], self.f[ob], all_triangles=True,
                                                   epsilon=.0002) for ob in parts}
            attachments = {ob: set() for ob in parts}
            for a, b in combinations(parts, 2):
                depth = [min(q, t)-max(p, s) for (p, q), (s, t)
                         in zip(self.extents[a], self.extents[b])]
                if min(depth) < -.0002:
                    continue
                if contacts[a].overlap(contacts[b]):
                    self.assertLess(min(depth), .0002, (a.name, b.name))
                    attachments[a].add(b)
                    attachments[b].add(a)
            grounded = {o for o in parts if self.extents[o][2][0] < .0001}
            self.assertEqual([o.name.partition(".")[0] for o in grounded], ["Toe kick"])
            queue = list(grounded)
            while queue:
                joint = attachments[queue.pop()]
                queue.extend(joint - grounded)
                grounded.update(joint)
            self.assertEqual(set(parts), grounded)

    def test_clear_counter(self):
        for parts in self.groups.values():
            worktop = next(o for o in parts if o.name.startswith("Solid oak top"))
            for x in range(-72, 73, 3):
                for y in range(-21, 17):
                    hit, normal, *_ = self.trees[worktop].ray_cast((x, y, 112), (0, 0, -1))
                    self.assertIsNotNone(hit)
                    self.assertAlmostEqual(hit.z, 108., places=4)
                    self.assertGreater(normal.z, .999)
            # Reserve the entire rectangle up to the sign's lower edge.
            for ob in parts:
                (x0, x1), (y0, y1), (z0, z1) = self.extents[ob]
                self.assertFalse(x0 < 72 and x1 > -72 and y0 < 16 and y1 > -21 and
                                 z1 > 108.001 and z0 < 150, ob.name)

    def test_menus_rest_flush(self):
        from mathutils import Vector
        from mathutils.bvhtree import BVHTree
        for dresser, menu in (("LarchDresser", "LarchMenu"), ("RiverDresser", "RiversideMenu")):
            group = self.groups[dresser]
            back = next(ob for ob in group if ob.name.startswith("Menu backing"))
            for ob in self.boards[menu]:
                v = [ob.matrix_world @ p.co + Vector((0, 15.5, 150)) for p in ob.data.vertices]
                self.assertLessEqual(max(u.y for u in v), 18.0001)
                if ob.name.startswith("Wall back"):
                    self.assertAlmostEqual(max(u.y for u in v), 18.)
                faces = [tuple(f.vertices) for f in ob.data.polygons]
                board = BVHTree.FromPolygons(v, faces, epsilon=.0002)
                for part in group:
                    if self.trees[part].overlap(board):
                        self.assertIs(part, back)
                        self.assertTrue(ob.name.startswith("Wall back"))
            for x in (-65, 0, 65):
                for z in (151, 192, 233):
                    hit, normal, *_ = self.trees[back].ray_cast((x, 0, z), (0, 1, 0))
                    self.assertIsNotNone(hit)
                    self.assertAlmostEqual(hit.y, 18.)
                    self.assertLess(normal.y, -.999)

    def test_final_atlas_and_print(self):
        import kit
        import export_stock
        paints = {m.name: kit.PAINTS[m.name] for ob in self.trees for m in ob.data.materials}
        self.assertTrue(all(key.startswith("Dresser") for key in paints))
        _, boxes = export_stock.package(paints)
        self.assertLessEqual(sum(w*h for x, y, w, h in boxes.values()), 480000)
        for group in self.groups.values():
            split, printed = 0, 0
            for ob in group:
                positions, normals, uv, tris = export_stock.part(ob, boxes)
                split += len(positions)
                self.assertEqual(len(tris), len(self.f[ob]))
                self.assertGreater(uv.min(), 0.)
                self.assertLess(uv.max(), 1.)
                for face in ob.data.polygons:
                    if ob.data.materials[face.material_index].name.endswith("Motif"):
                        self.assertLess(face.normal.y, -.999)
                        printed += 1
                        for li in face.loop_indices:
                            v = ob.data.vertices[ob.data.loops[li].vertex_index].co
                            s, t = ob.data.uv_layers.active.data[li].uv
                            self.assertGreater(v.x*(s-.5), 0)
                            self.assertGreater(v.z*(t-.5), 0)
            self.assertGreater(printed, 0)
            self.assertLess(split, 65535)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(DresserTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Dresser test failed")
