"""Check finished menu signs, their fixings and print direction in the atlas."""
from itertools import combinations
from pathlib import Path
import sys
import unittest

ART = Path(__file__).resolve().parents[2] / "Art" / "Storefronts"


class MenuTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as error:
            raise unittest.SkipTest("Run in Blender") from error
        sys.path.insert(0, str(ART))
        import kit
        import menus
        import export_stock as atlas
        cls.assets = menus.build()
        bpy.context.view_layer.update()
        cls.meshes = {}
        cls.bounds = {}
        for parts in cls.assets.values():
            for obj in parts:
                pts = [obj.matrix_world @ v.co for v in obj.data.vertices]
                obj.data.calc_loop_triangles()
                indices = [t.vertices[:] for t in obj.data.loop_triangles]
                cls.meshes[obj] = BVHTree.FromPolygons(pts, indices, all_triangles=True)
                cls.bounds[obj] = [(min(axis), max(axis)) for axis in zip(*pts)]
        cls.atlas = atlas
        _, cls.boxes = atlas.package(kit.PAINTS)

    def test_dimensions_pivots_and_triangle_budget(self):
        sizes = {"LarchMenu": (132., 5., 84.), "RiversideMenu": (132., 5., 84.),
                 "CafeTent": (18., 6.8, 20.5)}
        self.assertEqual(sizes.keys(), self.assets.keys())
        for name, parts in self.assets.items():
            self.assertLess(sum(len(o.data.loop_triangles) for o in parts), 3500, name)
            for i, n in enumerate(sizes[name]):
                low = min(self.bounds[o][i][0] for o in parts)
                high = max(self.bounds[o][i][1] for o in parts)
                self.assertAlmostEqual(low, -n*.5 if i < 2 else 0, places=4)
                self.assertAlmostEqual(high, n*.5 if i < 2 else n, places=4)

    def test_solid_geometry(self):
        import bmesh
        for obj in self.meshes:
            bm = bmesh.new()
            try:
                bm.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), obj.name)
                self.assertGreater(bm.calc_volume(signed=True), 0., obj.name)
                self.assertTrue(all(f.calc_area() > .000001 for f in bm.faces), obj.name)
            finally:
                bm.free()

    def test_seated_assembly(self):
        def touches(a, b):
            if self.meshes[a].overlap(self.meshes[b]):
                return True
            # Flat washers on nested flat surfaces can have no edge crossings.
            for one, other in ((a, b), (b, a)):
                for face in one.data.polygons:
                    p = one.matrix_world @ face.center
                    if self.meshes[other].find_nearest(p, .0003)[0] is not None:
                        return True
            return False

        for name, parts in self.assets.items():
            joins = {o: set() for o in parts}
            for a, b in combinations(parts, 2):
                overlap = min(min(hi, end)-max(lo, start) for (lo, hi), (start, end)
                              in zip(self.bounds[a], self.bounds[b]))
                self.assertLessEqual(overlap, .0001, (name, a.name, b.name))
                if overlap >= -.0001 and touches(a, b):
                    joins[a].add(b)
                    joins[b].add(a)
            # Wall signs sit flush at +Y. The footed sign rests on its plinth.
            if name == "CafeTent":
                fitted = {o for o in parts if self.bounds[o][2][0] < .0001}
            else:
                fitted = {o for o in parts if self.bounds[o][1][1] > 2.4999}
            self.assertEqual(len(fitted), 1)
            rest = set(parts)-fitted
            while fitted:
                attached = joins[fitted.pop()] & rest
                rest -= attached
                fitted |= attached
            self.assertFalse(rest, [o.name for o in rest])

    def test_printed_faces_and_uv_orientation(self):
        from mathutils import Vector
        seen = set()
        for name, parts in self.assets.items():
            panel, = [o for o in parts if len(o.data.materials) > 1]
            paint = panel.data.materials[1].name
            self.assertNotIn(paint, seen)
            seen.add(paint)
            x, y, width, height = self.boxes[paint]
            px = self.atlas.PADDING
            a, b = (width-2*px, height-2*px)
            self.assertEqual((a, b), (248, 276) if name == "CafeTent" else (960, 588))
            verts, _, uv, _ = self.atlas.part(panel, self.boxes)
            directions = []
            for face in panel.data.polygons:
                if face.material_index != 1:
                    continue
                side = round(face.normal.y)
                directions.append(side)
                self.assertAlmostEqual(face.normal.y, side, places=6)
                for i in face.loop_indices:
                    v = panel.data.vertices[panel.data.loops[i].vertex_index].co
                    s, t = panel.data.uv_layers.active.data[i].uv
                    self.assertGreater(-side*v.x*(s-.5), 0.)
                    self.assertGreater(v.z*(t-.5), 0.)
                    # glTF uses a top-left UV origin and a half-texel inset.
                    texel_x = x+px+.5+(a-1)*s
                    texel_y = y+px+.5+(b-1)*(1-t)
                    self.assertTrue(any((Vector(pt)-panel.matrix_world @ v).length < .0001
                                        and abs(u*self.atlas.SIZE-texel_x) < .0001
                                        and abs(q*self.atlas.SIZE-texel_y) < .0001
                                        for pt, (u, q) in zip(verts, uv)))
                    # A sample just in front of each quadrant must hit the
                    # actual enamel face before it hits hardware or trim.
                    point = panel.matrix_world @ (face.center.lerp(v, .88))
                    origin = point + Vector((0, 5*side, 0))
                    hits = [self.meshes[o].ray_cast(origin, (0, -side, 0))[3] for o in parts]
                    self.assertAlmostEqual(min(d for d in hits if d is not None), 5., places=4)
            self.assertEqual(sorted(directions), [-1, 1] if name == "CafeTent" else [-1])


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(MenuTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Menu tests failed")
