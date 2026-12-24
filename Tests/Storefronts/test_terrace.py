"""Check Old Terrace fitted woodwork against the original shelf, stock and till volumes."""
from itertools import combinations
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]


def overlap(a, b):
    return min(min(v, t)-max(u, s) for (u, v), (s, t) in zip(a, b))


def local_bounds(body, origin):
    return [(c-o-e, c-o+e) for c, e, o in zip(body.center, body.extent, origin)]


class TerraceTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run in Blender") from exc
        sys.path[:0] = [str(ROOT / "Art" / "Storefronts"), str(Path(__file__).resolve().parent)]
        import terrace
        import kit
        import export_stock
        from test_fit import old_terrace
        from fit import discover

        cls.groups = terrace.build()
        bpy.context.view_layer.update()
        cls.rack = cls.groups["TerraceRackFrame"]
        cls.counter = cls.groups["TerraceCounterFront"]
        cls.bodies = old_terrace()
        cls.room = discover(cls.bodies)[0][0]
        cls.fixtures = {o.key: o for o in cls.room.fixtures}
        cls.origin = (*cls.fixtures["shop.shelf.0"].center[:2], cls.room.floor.top)
        paints = {n: p for n, p in kit.PAINTS.items() if n.startswith("Terrace")}
        _, cls.boxes = export_stock.package(paints, 1024, 1024)
        cls.bounds, cls.contact, cls.export = {}, {}, {}
        for parts in cls.groups.values():
            for obj in parts:
                result = export_stock.part(obj, cls.boxes, 1024, 1024)
                cls.export[obj] = result
                verts, _, _, faces = result
                cls.bounds[obj] = [(min(a), max(a)) for a in zip(*verts)]
                cls.contact[obj] = BVHTree.FromPolygons(verts.tolist(), faces.tolist(),
                                                        all_triangles=True, epsilon=.0002)

    def test_bounds_and_budget(self):
        expected = {"TerraceRackFrame": (256, 88, 240), "TerraceCounterFront": (395, 6, 95)}
        self.assertLessEqual(sum(w*h for _, _, w, h in self.boxes.values()), 415000)
        for name, parts in self.groups.items():
            self.assertLessEqual(sum(len(self.export[o][3]) for o in parts), 14950)
            self.assertLess(sum(len(self.export[o][0]) for o in parts), 65535)
            for i, length in enumerate(expected[name]):
                lo = min(self.bounds[o][i][0] for o in parts)
                hi = max(self.bounds[o][i][1] for o in parts)
                self.assertAlmostEqual(hi-lo, length, places=4)
                self.assertAlmostEqual(lo, -length*.5 if i < 2 else 0., places=4)

    def test_solids_and_normals(self):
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
            self.assertGreater((normals**2).sum(axis=1).min(), .999)
            self.assertTrue(0 < uv.min() <= uv.max() < 1)

    def test_attachment_and_no_overlap(self):
        def touches(a, b):
            if self.contact[a].overlap(self.contact[b]):
                return True
            # Coplanar nested faces (e.g. mouldings on a flat full-length
            # back panel) may not have any intersecting triangle edges.
            return any(self.contact[other].find_nearest(obj.matrix_world @ face.center, .0002)[0]
                       is not None for obj, other in ((a, b), (b, a)) for face in obj.data.polygons)

        for parts in self.groups.values():
            graph = {obj: set() for obj in parts}
            for a, b in combinations(parts, 2):
                depth = overlap(self.bounds[a], self.bounds[b])
                self.assertLess(depth, .0002, (a.name, b.name))
                if depth > -.0002 and touches(a, b):
                    graph[a].add(b)
                    graph[b].add(a)
            grounded = {o for o in parts if self.bounds[o][2][0] < .0001}
            active = list(grounded)
            while active:
                linked = graph[active.pop()] - grounded
                active.extend(linked)
                grounded.update(linked)
            self.assertFalse([o.name for o in parts if o not in grounded])

    def test_retained_decks(self):
        def touches(pos):
            return any(self.contact[o].find_nearest(pos, .0002)[0] is not None for o in self.rack)
        for i in range(3):
            deck = local_bounds(self.fixtures[f"shop.shelf.{i}"], self.origin)
            for ob in self.rack:
                self.assertLess(overlap(deck, self.bounds[ob]), .0002, ob.name)
            (x0, x1), (y0, y1), (z0, z1) = deck
            for x in (x0, x1):
                for y in (y0+1, 0, y1-1):
                    self.assertTrue(touches((x, y, (z0+z1)*.5)))
            if not i:
                for x in (-115., 0., 115.):
                    self.assertTrue(touches((x, 0., z0)))
            self.assertTrue(touches((0., y0, (z0+z1)*.5)))

    def test_shelf_stock_clearance(self):
        from fit import envelopes, plan
        from surfaces import SurfaceDB
        from geometry import read_groups
        stock, _ = read_groups(("Fittings", "Service", "Stock"))
        db = SurfaceDB(lambda b: [], {self.room.floor.key}, lambda *a: True)
        slots, _ = plan([self.room], self.bodies, stock, db)
        items = [r for r in slots if r.support.startswith("shop.shelf.")]
        self.assertEqual(len(items), 12)
        for r in items:
            bounds = local_bounds(envelopes(r.preset, stock, r.pos, r.yaw), self.origin)
            for ob in self.rack:
                self.assertLess(overlap(bounds, self.bounds[ob]), .0002, (r.preset, ob.name))

    def test_counter_mount(self):
        counter = self.fixtures["shop.counter"]
        self.assertGreater(counter.top-self.room.floor.top, 95.)
        self.assertGreater(counter.extent[1]*2, 395.)
        ob = next(o for o in self.counter if o.name.startswith("Contact board"))
        plane = max(ob.data.polygons, key=lambda f: f.normal.y)
        self.assertAlmostEqual(plane.area, 395*95, places=3)
        for index in plane.vertices:
            pt = ob.matrix_world @ ob.data.vertices[index].co
            self.assertAlmostEqual(pt.y, 3., places=5)

    def test_lettering_faces_and_uv(self):
        for name, parts in self.groups.items():
            prints = 0
            for ob in parts:
                mesh = ob.data
                for face in mesh.polygons:
                    paint = mesh.materials[face.material_index].name
                    if paint not in ("TerraceFascia", "TerraceCartouche"):
                        continue
                    prints += 1
                    self.assertLess(face.normal.y, -.9999)
                    for i in face.loop_indices:
                        v = mesh.vertices[mesh.loops[i].vertex_index].co
                        s, t = mesh.uv_layers.active.data[i].uv
                        self.assertGreater(v.x*(s-.5), 0.)
                        self.assertGreater(v.z*(t-.5), 0.)
                    pt = ob.matrix_world @ face.center
                    # The panel trim cannot obscure the text at customer height.
                    for x in (-.33, 0., .33):
                        target = pt.copy()
                        target.x += x*ob.dimensions.x
                        eye = target.copy()
                        eye.y -= 260
                        eye.z = 152.
                        hits = [(p, self.contact[p].ray_cast(eye, target-eye)[3]) for p in parts]
                        self.assertEqual(min((t, p.name) for p, t in hits if t is not None)[1], ob.name)
            self.assertEqual(prints, 1, name)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TerraceTest)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Old Terrace woodwork tests failed")
