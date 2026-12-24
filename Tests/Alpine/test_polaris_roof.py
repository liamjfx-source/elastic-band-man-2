"""Blender checks of the POLARIS roof fits and the two collector poses."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


ROOF = 3.50
TOL = .00001


def shells(mesh):
    """Separate physical pieces without mutating the production mesh."""
    import numpy as np
    from mathutils.bvhtree import BVHTree

    # A single mesh per assembly can still contain a floating fastener.
    links = [set() for _ in mesh.vertices]
    for edge in mesh.edges:
        a, b = edge.vertices
        links[a].add(b)
        links[b].add(a)
    labels = [None]*len(links)
    indices = []
    for i in range(len(links)):
        if labels[i] is not None:
            continue
        todo = [i]
        while todo:
            v = todo.pop()
            if labels[v] is None:
                labels[v] = len(indices)
                todo.extend(links[v])
        indices.append([])
    for t in mesh.loop_triangles:
        indices[labels[t.vertices[0]]].append(tuple(t.vertices))
    for triangles in indices:
        vertices = dict.fromkeys(i for t in triangles for i in t)
        ids = {v: i for i, v in enumerate(vertices)}
        points = [mesh.vertices[v].co.copy() for v in vertices]
        faces = [tuple(ids[i] for i in t) for t in triangles]
        tree = BVHTree.FromPolygons(points, faces, all_triangles=True, epsilon=TOL)
        xyz = np.asarray([tuple(v) for v in points], dtype=np.float64)
        a, b, c = (xyz-xyz.mean(axis=0))[faces].transpose(1, 0, 2)
        volume = (a*np.cross(b, c)).sum()/6
        bounds = [(min(d), max(d)) for d in zip(*points)]
        yield points, tree, bounds, volume


class PolarisRoofTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
        except ImportError as exc:
            raise unittest.SkipTest("Run the roof tests inside Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Alpine"))
        import polaris_roof
        cls.existing = set(bpy.context.scene.objects)
        cls.collection = bpy.context.collection
        cls.poses = {height: polaris_roof.build(raised)
                     for height, raised in ((3.695, False), (4.80, True))}
        bpy.context.view_layer.update()
        for group in cls.poses.values():
            for obj in group:
                obj.data.calc_loop_triangles()

    def test_scene_ownership_and_budget(self):
        import bpy
        self.assertTrue(self.existing <= set(bpy.context.scene.objects))
        for objects in self.poses.values():
            self.assertLess(sum(len(o.data.loop_triangles) for o in objects), 45000)
            self.assertEqual(len(set(objects)), len(objects))
            for obj in objects:
                self.assertIn(obj.name, self.collection.objects)
                self.assertTrue(obj.name.startswith(("RoofA / ", "RoofB / ")), obj.name)
                self.assertEqual(obj.type, "MESH")
                self.assertFalse(obj.modifiers)
                self.assertTrue(all(m.name.startswith("P.roof.") for m in obj.data.materials))
                self.assertTrue(obj.matrix_world.is_identity)

    def test_flat_bearings_and_articulation_clearance(self):
        for top, group in self.poses.items():
            x, y, z = zip(*(tuple(v.co) for o in group for v in o.data.vertices))
            self.assertAlmostEqual(min(x), -16.39, places=5)
            self.assertAlmostEqual(max(x), 16.39, places=5)
            self.assertAlmostEqual(min(z), ROOF, places=5)
            self.assertAlmostEqual(max(z), top, places=5)
            self.assertLessEqual(max(map(abs, y)), 1.025)
            for obj in group:
                direction = 1 if obj.name.startswith("RoofA") else -1
                self.assertTrue(all(.5-TOL <= direction*v.co.x <= 16.39+TOL
                                    for v in obj.data.vertices), obj.name)
                seats = [f for f in obj.data.polygons if all(abs(obj.data.vertices[i].co.z-ROOF) < TOL
                                                              for i in f.vertices)]
                self.assertGreater(sum(f.area for f in seats), .001, obj.name)
                for face in seats:
                    self.assertLess(face.normal.z, -.999)
                    for index in face.vertices:
                        pt = obj.data.vertices[index].co
                        # The cab's front corners turn inboard at X=16.25.
                        self.assertTrue(abs(pt.x) < 16.25 or abs(pt.y) < .89, obj.name)

    def test_closed_outward_components(self):
        import bmesh
        for group in self.poses.values():
            for obj in group:
                bm = bmesh.new()
                try:
                    bm.from_mesh(obj.data)
                    self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), obj.name)
                finally:
                    bm.free()
                self.assertGreater(min(t.area for t in obj.data.loop_triangles), 1.e-8)
                for _, _, bounds, volume in shells(obj.data):
                    self.assertGreater(volume, 1.e-10, (obj.name, bounds))

    def test_every_component_is_attached(self):
        for group in self.poses.values():
            for obj in group:
                parts = list(shells(obj.data))
                adjacent = [set() for _ in parts]
                for i, j in combinations(range(len(parts)), 2):
                    pts, tree, bounds, _ = parts[i]
                    other, target, envelope, _ = parts[j]
                    if any(min(b, d)+TOL < max(a, c) for (a, b), (c, d) in zip(bounds, envelope)):
                        continue
                    if (tree.overlap(target) or any(tree.find_nearest(pt, TOL)[0] is not None
                                                    for pt in other)
                            or any(target.find_nearest(pt, TOL)[0] is not None for pt in pts)):
                        adjacent[i].add(j)
                        adjacent[j].add(i)
                seated = {i for i, (_, _, b, _) in enumerate(parts) if abs(b[2][0]-ROOF) < TOL}
                todo = list(seated)
                while todo:
                    next_parts = adjacent[todo.pop()]-seated
                    seated.update(next_parts)
                    todo.extend(next_parts)
                loose = [p[2] for i, p in enumerate(parts) if i not in seated]
                self.assertFalse(loose, (obj.name, loose[:3]))

    def test_two_contacts_on_each_wire_at_each_station(self):
        from mathutils.bvhtree import BVHTree
        for top, group in self.poses.items():
            contacts = {}
            for obj in group:
                if " / Collector " not in obj.name:
                    continue
                mesh = obj.data
                pads = [f for f in mesh.polygons if all(abs(mesh.vertices[i].co.z-top) < TOL
                                                         for i in f.vertices)]
                self.assertEqual(len(pads), 2)
                x = round(sum(f.center.x for f in pads)/2, 4)
                y = round(sum(f.center.y for f in pads)/2, 4)
                self.assertNotIn((x, y), contacts)
                contacts[x, y] = obj
                tree = BVHTree.FromPolygons([v.co for v in mesh.vertices],
                                             [tuple(f.vertices) for f in mesh.polygons])
                for dx in (-.078, .078):
                    pt, normal, index, _ = tree.ray_cast((x+dx, y, top+.25), (0, 0, -1))
                    self.assertIsNotNone(pt)
                    self.assertAlmostEqual(pt.z, top, places=5)
                    self.assertGreater(normal.z, .999)
                    self.assertEqual(mesh.materials[mesh.polygons[index].material_index].name,
                                     "P.roof.carbon")
            self.assertEqual(set(contacts), {(x, y) for x in (-12.55, 2.75, 12.55)
                                             for y in (-.42, .42)})

    def test_end_fans_and_continuous_edge_fittings(self):
        for group in self.poses.values():
            for half, sign in (("A", 1), ("B", -1)):
                objs = [obj for obj in group if obj.name.startswith("Roof"+half+" / ")]
                vents = [obj for obj in objs if "Cab ventilation" in obj.name]
                self.assertEqual(len(vents), 1)
                # Each fan guard has a machined central cap, clear of the
                # stowed limit. Both must stay supported on the cab roof.
                caps = [f.center for f in vents[0].data.polygons
                        if f.normal.z > .999 and abs(f.center.z-3.691) < TOL]
                self.assertEqual(len(caps), 2)
                self.assertEqual({(round(q.x, 3), round(q.y, 3)) for q in caps},
                                 {(16.*sign, y) for y in (-.298, .298)})
                edges = [obj for obj in objs if " / Edge " in obj.name]
                self.assertEqual(len(edges), 2)
                for ob in edges:
                    # One uninterrupted tray per side, including cab ends.
                    self.assertTrue(any(f.normal.z < -.999 and
                                        abs(f.center.z-ROOF) < TOL and
                                        abs(abs(f.center.y)-.734) < TOL and
                                        abs(f.area-15.89*.116) < TOL
                                        for f in ob.data.polygons), ob.name)

    def test_fixed_length_links_and_unchanged_nonmoving_equipment(self):
        import numpy as np

        def edges(obj):
            points = np.array([tuple(v.co) for v in obj.data.vertices])
            indices = [tuple(e.vertices) for e in obj.data.edges]
            start, end = points[indices].transpose(1, 0, 2)
            return points, np.linalg.norm(end-start, axis=1)

        low, high = self.poses.values()
        for folded, raised in zip(low, high, strict=True):
            a, closed = edges(folded)
            b, opened = edges(raised)
            if " / Collector " not in folded.name:
                self.assertTrue(np.array_equal(a, b))
            else:
                self.assertGreater(abs(a[:, 2]-b[:, 2]).max(), 1.)
            self.assertTrue(np.allclose(closed, opened, atol=3.e-6), folded.name)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(PolarisRoofTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("POLARIS roof tests failed")
