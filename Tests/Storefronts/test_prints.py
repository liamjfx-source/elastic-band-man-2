"""Blender checks for the shop prints, their wall fit and their actual atlas tiles."""
from pathlib import Path
import sys
import unittest


TITLES = {"RiverPrint": "RIVERSIDE", "AlpinePrint": "HIGH RIDGE", "TerracePrint": "OLD TERRACE"}


class PrintTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as error:
            raise unittest.SkipTest("Run in Blender") from error
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import export_stock as atlas
        import kit
        import prints
        models = prints.build()
        bpy.context.view_layer.update()
        cls.objects, cls.vertices, cls.faces, cls.trees = {}, {}, {}, {}
        paints = {}
        for name, (obj,) in models.items():
            mesh = obj.data
            mesh.calc_loop_triangles()
            cls.objects[name] = obj
            cls.vertices[name] = [obj.matrix_world @ v.co for v in mesh.vertices]
            cls.faces[name] = [tuple(t.vertices) for t in mesh.loop_triangles]
            cls.trees[name] = BVHTree.FromPolygons(cls.vertices[name], cls.faces[name],
                                                   all_triangles=True)
            paints.update({m.name: kit.PAINTS[m.name] for m in mesh.materials})
        cls.atlas = atlas
        cls.paints = paints
        (cls.base, _, _), cls.boxes = atlas.package(paints, 1024, 2048)

    def test_wall_plane_pivot_and_budget(self):
        self.assertEqual(self.objects.keys(), TITLES.keys())
        for name, pts in self.vertices.items():
            self.assertLess(len(self.faces[name]), 3000, name)
            for coords, limits in zip(zip(*pts), ((-38, 38), (-2, 2), (0, 100))):
                self.assertAlmostEqual(min(coords), limits[0], places=5)
                self.assertAlmostEqual(max(coords), limits[1], places=5)
            for x in (-37, 0, 37):
                for z in (1, 50, 99):
                    hit, normal, _, _ = self.trees[name].ray_cast((x, 3, z), (0, -1, 0))
                    self.assertIsNotNone(hit, name)
                    self.assertAlmostEqual(hit.y, 2., places=5)
                    self.assertGreater(normal.y, .9999)

    def test_one_connected_solid_without_penetrations(self):
        import bmesh
        for name, obj in self.objects.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), name)
                self.assertGreater(bm.calc_volume(signed=True), 0., name)
                seen, todo = set(), [next(iter(bm.verts))]
                while todo:
                    v = todo.pop()
                    if v not in seen:
                        seen.add(v)
                        todo.extend(e.other_vert(v) for e in v.link_edges)
                self.assertEqual(len(seen), len(bm.verts), name)
            finally:
                bm.free()
            tree, faces = self.trees[name], self.faces[name]
            self.assertFalse(any(set(faces[i]).isdisjoint(faces[j])
                                 for i, j in tree.overlap(tree)), name)

    def test_print_is_visible_at_walking_angles(self):
        from mathutils import Vector
        for name, obj in self.objects.items():
            mesh = obj.data
            face, = [f for f in mesh.polygons if self.paints[mesh.materials[f.material_index].name][-1]]
            self.assertLess(face.normal.y, -.9999, name)
            self.assertAlmostEqual(face.area, 62.4*84.2, places=2)
            for x in (-31.1, 0, 31.1):
                for z in (8.5, 50.5, 92.5):
                    target = Vector((x, face.center.y, z))
                    for approach in ((0, -1, 0), (1.7, -1, .4), (-1.7, -1, -.4)):
                        offset = Vector(approach)*40
                        hit, normal, _, _ = self.trees[name].ray_cast(target+offset, -offset)
                        self.assertIsNotNone(hit, name)
                        self.assertLess((hit-target).length, .0001, (name, x, z, approach))
                        self.assertLess(normal.y, -.9999)

    def test_export_normals_and_glTF_uvs(self):
        import numpy as np
        self.assertTrue(all(m.startswith("Print") for m in self.paints))
        for name, obj in self.objects.items():
            points, normals, uv, faces = self.atlas.part(obj, self.boxes, 1024, 2048)
            self.assertTrue(0 < uv.min() < uv.max() < 1)
            self.assertTrue(np.allclose(np.linalg.norm(normals, axis=1), 1))
            self.assertEqual(len(faces), len(self.faces[name]))
            a, b, c = points[faces].transpose(1, 0, 2)
            cross = np.cross(b-a, c-a)
            area = np.linalg.norm(cross, axis=1)
            self.assertGreater(area.min(), .0001)
            self.assertTrue(np.allclose(normals[faces], (cross/area[:, None])[:, None], atol=.0001))
            # Verify orientation after packing, where the origin moves to top left.
            key = "Print"+name.removesuffix("Print")
            x, y, w, h = self.boxes[key]
            pad = self.atlas.PADDING
            self.assertEqual((w-2*pad, h-2*pad), (624, 842))
            pixels = uv*[2048, 1024]-[x+pad+.5, y+pad+.5]
            for u, v in ((0, 0), (1, 0), (1, 1), (0, 1)):
                row, = np.flatnonzero(np.all(np.isclose(pixels, [623*u, 841*v]), axis=1))
                self.assertTrue(np.allclose(points[row, [0, 2]], [62.4*u-31.2, 92.6-84.2*v]))

    def test_title_contrast_and_separation_at_quarter_scale(self):
        import numpy as np
        from PIL import Image
        for name, title in TITLES.items():
            x, y, w, h = self.boxes["Print"+name.removesuffix("Print")]
            pad = self.atlas.PADDING
            tile = self.base.crop((x+pad, y+pad, x+w-pad, y+h-pad))
            small = tile.convert("L").resize((156, 211), Image.Resampling.LANCZOS)
            letters = np.asarray(small)[174:193]
            self.assertGreater(np.percentile(letters, 90)-np.percentile(letters, 10), 175)
            lit = letters.max(axis=0) >= 180
            self.assertFalse(lit[:8].any() or lit[-8:].any(), title)
            self.assertEqual(np.count_nonzero(~lit[:-1] & lit[1:]), len(title.replace(" ", "")))


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(PrintTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Shop print tests failed")
