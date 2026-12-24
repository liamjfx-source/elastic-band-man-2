"""Blender checks for the two Old Terrace surrounds and their painted signs."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


class SashTests(unittest.TestCase):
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
        import sash
        cls.assets = sash.build()
        bpy.context.view_layer.update()
        cls.paints = {m.name: kit.PAINTS[m.name] for parts in cls.assets.values()
                      for obj in parts for m in obj.data.materials}
        (cls.base, _, _), cls.tiles = atlas.package(cls.paints, 1024, 2048)
        cls.pad = atlas.PADDING
        cls.export, cls.bounds, cls.trees = {}, {}, {}
        for parts in cls.assets.values():
            for obj in parts:
                cls.export[obj] = atlas.part(obj, cls.tiles, 1024, 2048)
                vertices, _, _, faces = cls.export[obj]
                cls.bounds[obj] = [(min(d), max(d)) for d in vertices.T]
                cls.trees[obj] = BVHTree.FromPolygons(vertices.tolist(), faces.tolist(),
                                                       all_triangles=True)

    def test_sill_origin_and_budgets(self):
        self.assertEqual(set(self.assets), {"BreadSash", "HarvestSash"})
        self.assertTrue(all(k.startswith("Sash") for k in self.paints))
        self.assertLessEqual(sum(w*h for _, _, w, h in self.tiles.values()), 720000)
        for parts in self.assets.values():
            self.assertLess(sum(len(self.export[o][3]) for o in parts), 12000)
            self.assertLess(sum(len(self.export[o][0]) for o in parts), 65535)
            for axis, (lo, hi) in enumerate(((-178, 178), (-5.5, 5.5), (0, 164))):
                self.assertAlmostEqual(min(self.bounds[o][axis][0] for o in parts), lo, places=4)
                self.assertAlmostEqual(max(self.bounds[o][axis][1] for o in parts), hi, places=4)

    def test_empty_window(self):
        for parts in self.assets.values():
            # Even the bounding boxes of the trim and the raised badges lie
            # outside the open interval, including the old central mullion.
            for obj in parts:
                (left, right), _, (bottom, _) = self.bounds[obj]
                self.assertTrue(bottom >= 135.5 or right <= -160 or left >= 160, obj.name)
            for x in (-159.9, -80, 0, 80, 159.9):
                for z in (.1, 65, 135.4):
                    for obj in parts:
                        hit = self.trees[obj].ray_cast((x, -10, z), (0, 1, 0))[0]
                        self.assertIsNone(hit, (obj.name, x, z))

    def test_solids_and_exported_normals(self):
        import bmesh
        import numpy as np
        for obj, (pts, normals, uv, faces) in self.export.items():
            mesh = bmesh.new()
            try:
                mesh.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in mesh.edges), obj.name)
                self.assertGreater(mesh.calc_volume(signed=True), 0., obj.name)
            finally:
                mesh.free()
            self.assertTrue(0 < uv.min() < uv.max() < 1, obj.name)
            self.assertTrue(np.allclose(np.linalg.norm(normals, axis=1), 1), obj.name)
            a, b, c = pts[faces].transpose(1, 0, 2)
            cross = np.cross(b-a, c-a)
            size = np.linalg.norm(cross, axis=1)
            self.assertGreater(size.min(), .00001, obj.name)
            alignment = (normals[faces] * (cross/size[:, None])[:, None]).sum(axis=2)
            self.assertGreater(alignment.min(), .99, obj.name)
            s, t, u = uv[faces].transpose(1, 0, 2)
            self.assertGreater(abs(np.linalg.det(np.stack([t-s, u-s], axis=1))).min(), 0.)

    def test_one_connected_surround_and_two_bearings(self):
        def span(obj, start, end):
            # The cornice and foot project beyond their own flat panels.
            # Bound only the section of timber shared with the other piece.
            points = [obj.matrix_world @ v.co for v in obj.data.vertices]
            section = [p for p in points if start <= p.z <= end]
            for edge in obj.data.edges:
                a, b = (points[i] for i in edge.vertices)
                if a.z > b.z:
                    a, b = b, a
                for z in (start, end):
                    if a.z < z < b.z:
                        section.append(a.lerp(b, (z-a.z)/(b.z-a.z)))
            return [(min(c), max(c)) for c in zip(*section)]

        def touching(a, b):
            if self.trees[a].overlap(self.trees[b]):
                return True
            # Nested flush surfaces may meet without crossing an edge.
            for one, other in ((a, b), (b, a)):
                for f in one.data.polygons:
                    pt = one.matrix_world @ f.center
                    if self.trees[other].find_nearest(pt, .00025)[0] is not None:
                        return True
            return False

        for parts in self.assets.values():
            graph = {obj: set() for obj in parts}
            for a, b in combinations(parts, 2):
                common = min(min(v, w)-max(u, t) for (u, v), (t, w)
                             in zip(self.bounds[a], self.bounds[b]))
                if common > .00025:
                    start = max(self.bounds[o][2][0] for o in (a, b))
                    end = min(self.bounds[o][2][1] for o in (a, b))
                    limits = zip(span(a, start, end), span(b, start, end))
                    common = min(min(v, w)-max(u, t) for (u, v), (t, w) in limits)
                    self.assertLess(common, .00025, (a.name, b.name))
                if common > -.00025 and touching(a, b):
                    graph[a].add(b)
                    graph[b].add(a)
            feet = [o for o in parts if self.bounds[o][2][0] < .0001]
            self.assertEqual(len(feet), 2)
            # Follow both posts to the same head. Check real bearing area
            # on each sill by probing four points well away from its centre.
            for post, x in zip(sorted(feet, key=lambda o: self.bounds[o][0]), (-169, 169)):
                for dx in (-7, 7):
                    for y in (-4, 4):
                        hit, normal, _, _ = self.trees[post].ray_cast((x+dx, y, -1), (0, 0, 1))
                        self.assertIsNotNone(hit)
                        self.assertAlmostEqual(hit.z, 0., places=4)
                        self.assertLess(normal.z, -.999)
            seen, active = {feet[0]}, [feet[0]]
            while active:
                joined = graph[active.pop()] - seen
                active.extend(joined)
                seen.update(joined)
            self.assertFalse([o.name for o in parts if o not in seen])

    def test_painted_side_and_atlas_orientation(self):
        import numpy as np
        from PIL import Image
        for name, parts in self.assets.items():
            obj, face = self._painted_face(parts)
            self.assertLess(face.normal.y, -.9999)
            paint = obj.data.materials[face.material_index].name
            self.assertEqual(paint, "Sash"+name.removesuffix("Sash"))
            x, y, w, h = self.tiles[paint]
            width, height = w-2*self.pad, h-2*self.pad
            self.assertEqual((width, height), (1856, 114))
            vertices, _, uv, _ = self.export[obj]
            pixels = uv*[2048, 1024]-[x+self.pad+.5, y+self.pad+.5]
            for index in face.vertices:
                v = obj.data.vertices[index].co
                row, = np.flatnonzero(np.all(np.isclose(vertices, tuple(obj.matrix_world @ v)), axis=1)
                                      & (pixels[:, 0] >= -.001) & (pixels[:, 0] < width)
                                      & (pixels[:, 1] >= -.001) & (pixels[:, 1] < height))
                self.assertAlmostEqual(pixels[row, 0]/(width-1), .5+v.x/316.2, places=5)
                self.assertAlmostEqual(pixels[row, 1]/(height-1), .5-v.z/19.45, places=5)
            tile = self.base.crop((x+self.pad, y+self.pad, x+w-self.pad, y+h-self.pad))
            # Verify that the lettering and both flourishes still contrast
            # with the paint at one quarter of atlas resolution.
            mini = np.asarray(tile.convert("L").resize((464, 29), Image.Resampling.LANCZOS))
            for strip in (mini[:, :68], mini[:, 88:-88], mini[:, -68:]):
                self.assertGreater(np.percentile(strip, 95)-np.percentile(strip, 10), 140)

    def _painted_face(self, parts):
        result, = [(o, f) for o in parts for f in o.data.polygons
                   if self.paints[o.data.materials[f.material_index].name][-1] is not None]
        return result

    def test_pavement_sightlines(self):
        from mathutils import Vector
        for parts in self.assets.values():
            board, face = self._painted_face(parts)
            for x in (-145, -55, 0, 55, 145):
                for z in (-8.8, 0, 8.8):
                    point = board.matrix_world @ (face.center+Vector((x, 0, z)))
                    for eye_x in (-200, 0, 200):
                        # Eye height is relative to the retained sill.
                        eye = Vector((eye_x, -240, 70))
                        hits = [(self.trees[o].ray_cast(eye, point-eye)[3], o) for o in parts]
                        nearest = min((d, o.name) for d, o in hits if d is not None)
                        self.assertEqual(nearest[1], board.name)
                        self.assertAlmostEqual(nearest[0], (point-eye).length, delta=.001)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(SashTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Old Terrace sash tests failed")
