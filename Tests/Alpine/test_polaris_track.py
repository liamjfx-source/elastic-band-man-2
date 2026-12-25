"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Alpine/test_polaris_track.py"""
from collections import defaultdict
import math
from pathlib import Path
import sys
import unittest

try:
    import bpy
    import bmesh
    from mathutils.bvhtree import BVHTree
except ModuleNotFoundError:
    bpy = None


def _components(mesh):
    """Return the solid of every triangle and each solid's signed volume."""
    parent = list(range(len(mesh.vertices)))

    def find(i):
        while parent[i] != i:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for e in mesh.edges:
        a, b = e.vertices
        parent[find(a)] = find(b)
    points = [v.co.copy() for v in mesh.vertices]
    local = [v-points[find(i)] for i, v in enumerate(points)]
    volumes = defaultdict(float)
    components = []
    for t in mesh.loop_triangles:
        i, j, k = t.vertices
        group = find(i)
        components.append(group)
        volumes[group] += local[i].dot(local[j].cross(local[k]))/6.
    return components, volumes


def _remove(parts):
    for ob in parts:
        mesh = ob.data
        bpy.data.objects.remove(ob, do_unlink=True)
        if not mesh.users:
            bpy.data.meshes.remove(mesh)


@unittest.skipIf(bpy is None, "Blender required")
class TestTrack(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        before = set(bpy.context.scene.objects)
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Alpine"))
        try:
            import polaris_track
        finally:
            sys.path.pop(0)
        if before != set(bpy.context.scene.objects):
            raise AssertionError("Unexpected change at import")
        cls.track = polaris_track
        cls.parts = cls.track.build(wires=True)
        bpy.context.view_layer.update()
        if before | set(cls.parts) != set(bpy.context.scene.objects):
            raise AssertionError("Unexpected fixture build side effects")
        cls.trees, cls.meshes = {}, {}
        for ob in cls.parts:
            key = ob.name.removeprefix("Track / ")
            mesh = ob.data
            mesh.calc_loop_triangles()
            cls.meshes[key] = mesh
            cls.trees[key] = BVHTree.FromPolygons([v.co for v in mesh.vertices],
                                                 [t.vertices[:] for t in mesh.loop_triangles],
                                                 all_triangles=True)

    @classmethod
    def tearDownClass(cls):
        _remove(cls.parts)

    def surface(self, key, x, y, below=False):
        point, normal, _, _ = self.trees[key].ray_cast(
            (x, y, -.55 if below else 5.), (0., 0., 1. if below else -1.))
        self.assertIsNotNone(point, (key, x, y))
        self.assertTrue(normal.z < 0. if below else normal.z > 0., (key, x, y))
        return point.z

    def test_topology_and_budget(self):
        self.assertEqual(len(self.parts), 7)
        self.assertLess(sum(len(m.loop_triangles) for m in self.meshes.values()), 100000)
        for ob in self.parts:
            self.assertEqual(ob.name, ob.data.name)
            self.assertIn(ob.name, bpy.context.collection.objects)
            self.assertTrue(ob.matrix_world.is_identity)
            self.assertTrue(ob.name.startswith("Track / "))
            self.assertTrue(all(m.name.startswith("P.track.") for m in ob.data.materials))
            self.assertLessEqual(max(abs(v.co.x) for v in ob.data.vertices), 20.)
            self.assertGreater(min(t.area for t in ob.data.loop_triangles), 1.e-9)
            self.assertTrue(all(t.normal.dot(ob.data.corner_normals[i].vector) > 0
                                for t in ob.data.loop_triangles for i in t.loops), ob.name)
            bm = bmesh.new()
            try:
                bm.from_mesh(ob.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
            finally:
                bm.free()
            _, volumes = _components(ob.data)
            self.assertGreater(min(volumes.values()), 0., ob.name)

    def test_gauge_treads_and_flange_gaps(self):
        for x in (-19.99, -14.05, -12.25, -.9, .9, 12.25, 14.05, 19.99):
            for sign in (-1, 1):
                for y in (.501, .530, .559):
                    self.assertAlmostEqual(self.surface("Running rails", x, y*sign), 0., places=6)
                point, _, _, _ = self.trees["Running rails"].ray_cast((x, 0., -.018), (0, sign, 0))
                self.assertAlmostEqual(point.y, .500*sign, places=6)
                # The wheel flange reaches -27 mm, just inside Y = 497 mm.
                self.assertLess(self.surface("Running rails", x, .497*sign), -.027)

    def test_staggered_abt_rack(self):
        rack = self.meshes["Abt rack"]
        for v in rack.vertices:
            self.assertAlmostEqual(abs(abs(v.co.y)-.028), .011, places=6)
        # Sample a complete tooth cycle at each modelled pinion station.
        for x0 in (-14.05, -12.25, -.90, 12.25, 14.05):
            for side in (-1, 1):
                for mm in range(121):
                    x = x0+mm*.001
                    phase = 0. if side > 0 else .060
                    gap = abs((x-phase+.060) % .120-.060)
                    expected = .025+.045*max(0., min(1., (.042-gap)/.025))
                    self.assertAlmostEqual(self.surface("Abt rack", x, side*.028), expected,
                                           delta=.00001)

    def test_attachment_stack_and_ballast(self):
        # All 67 ties along the full length. Match both bearing faces of
        # every support plate to the sleeper, running rail and rack.
        for i in range(-33, 34):
            x = i*.6
            for key, y in (("Running rails", .53), ("Abt rack", .028)):
                for side in (-1, 1):
                    u = y*side
                    base = self.surface(key, x, u, True)
                    clamp = self.surface("Fastenings", x, u)
                    sole = self.surface("Fastenings", x, u, True)
                    tie = self.surface("Sleepers", x, u)
                    self.assertAlmostEqual(base, clamp, places=5)
                    self.assertAlmostEqual(sole, tie, places=5)
                    self.assertAlmostEqual(tie, -.157, places=5)
                    self.assertLess(self.surface("Sleepers", x, u, True),
                                    self.surface("Ballast", x, u))
        components, volumes = _components(self.meshes["Aggregate"])
        contacts = self.trees["Aggregate"].overlap(self.trees["Ballast"])
        self.assertEqual({components[t] for t, _ in contacts}, set(volumes))
        self.assertFalse(self.trees["Aggregate"].overlap(self.trees["Sleepers"]))
        self.assertAlmostEqual(self.surface("Ballast", 0., 0., True), -.410, places=5)
        self.assertAlmostEqual(self.surface("Ballast", 0., 0.), -.208, places=5)

    def test_contact_strips(self):
        for x in (-12.55, 2.75, 12.55):
            for y in (-.42, .42):
                for pad in (-.078, .078):
                    z = self.surface("Contact wires", x+pad, y, True)
                    self.assertAlmostEqual(z, 4.80, places=5)
        self.assertIsNone(self.trees["Contact wires"].ray_cast((0, 0, 4.7), (0, 0, 1))[0])

    def test_cut_length_and_unwired_option(self):
        before = set(bpy.context.scene.objects)
        for invalid in (0., -.1, .3, math.nan, math.inf):
            with self.assertRaises(ValueError):
                self.track.build(invalid)
        self.assertEqual(before, set(bpy.context.scene.objects))
        parts = self.track.build(3.697)
        try:
            self.assertEqual(len(parts), 6)
            for ob in parts:
                self.assertNotIn("Contact wires", ob.name)
                self.assertLessEqual(max(abs(v.co.x) for v in ob.data.vertices), 1.84851)
                if "Abt rack" in ob.name:
                    self.assertAlmostEqual(max(v.co.x for v in ob.data.vertices), 1.8485, places=5)
                    self.assertAlmostEqual(min(v.co.x for v in ob.data.vertices), -1.8485, places=5)
        finally:
            _remove(parts)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TestTrack)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("POLARIS track tests failed")
