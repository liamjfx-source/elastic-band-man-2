"""Run from the repository with
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Alpine/test_polaris_chassis.py
"""
import math
from collections import Counter, defaultdict
from pathlib import Path
import sys
import unittest

try:
    import bpy
    import bmesh
    from mathutils.bvhtree import BVHTree
except ModuleNotFoundError:
    bpy = None


def _points(obj):
    return [obj.matrix_world @ v.co for v in obj.data.vertices]


def _tree(obj):
    return BVHTree.FromPolygons(_points(obj), [t.vertices[:] for t in obj.data.loop_triangles],
                                all_triangles=True)


def _shells(obj):
    """Separate the solid components of a joined mesh for contact checks."""
    mesh = obj.data
    parent = list(range(len(mesh.vertices)))

    def find(i):
        while i != parent[i]:
            parent[i] = parent[parent[i]]
            i = parent[i]
        return i

    for e in mesh.edges:
        u, v = e.vertices
        parent[find(u)] = find(v)
    groups = defaultdict(list)
    for t in mesh.loop_triangles:
        groups[find(t.vertices[0])].append(t.vertices[:])
    pts = _points(obj)
    for tris in groups.values():
        local = {v: i for i, v in enumerate(sorted({k for tri in tris for k in tri}))}
        vertices = [pts[i] for i in local]
        faces = [tuple(local[v] for v in tri) for tri in tris]
        yield vertices, faces


def _rack_gap(obj, side, section, edges, step):
    """Minimum vertical gap for the triangulated pinion contour over a rack bar.

    Both profiles are piecewise linear. At each pose the closest approach is
    at an endpoint of a gear chord or at a rack corner inside that chord.
    """
    theta = step / obj["pitch_radius_m"]
    s, c = math.sin(theta), math.cos(theta)
    phase = 0. if side > 0 else .060
    x0, z0 = obj.location.x + step - phase, obj.location.z
    moved = {i: (x0 + c*x + s*z, z0 + c*z - s*x) for i, (x, z) in section.items()}
    smallest = 1.
    for x, z in moved.values():
        dist = abs((x + .060) % .120 - .060)
        height = .025 + .045*min(1., max(0., (.042-dist) / .025))
        smallest = min(smallest, z-height)
    for a, b in edges:
        (x, z), (u, v) = sorted((moved[a], moved[b]))
        if min(z, v) >= .070 + smallest:
            continue
        for corner, height in ((-.042, .025), (-.017, .070), (.017, .070), (.042, .025)):
            cut = (corner-x) % .120
            if 0. < cut < u-x:
                smallest = min(smallest, z + cut/(u-x)*(v-z) - height)
    return smallest


@unittest.skipIf(bpy is None, "Blender required")
class TestChassis(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        before = set(bpy.context.scene.objects)
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Alpine"))
        try:
            import polaris_chassis
        finally:
            sys.path.pop(0)
        if before != set(bpy.context.scene.objects):
            raise AssertionError("Import modified the scene")
        cls.objs = polaris_chassis.build()
        bpy.context.view_layer.update()
        if before | set(cls.objs) != set(bpy.context.scene.objects):
            raise AssertionError("Unexpected scene changes in build()")
        cls.groups = defaultdict(list)
        for obj in cls.objs:
            obj.data.calc_loop_triangles()
            cls.groups[obj.name.split(" / ")[0]].append(obj)
        cls.wheels = [o for o in cls.objs if "rolling_radius_m" in o]
        cls.gears = [o for o in cls.objs if "rack_service" in o]

    @classmethod
    def tearDownClass(cls):
        for obj in cls.objs:
            mesh = obj.data
            bpy.data.objects.remove(obj, do_unlink=True)
            if not mesh.users:
                bpy.data.meshes.remove(mesh)

    def test_meshes_and_materials(self):
        self.assertEqual(len(self.objs), 18)
        self.assertEqual(set(self.groups), {"DriveA", "DriveB", "Jacobs", "UnderA", "UnderB"})
        materials = {m.name for o in self.objs for m in o.data.materials}
        self.assertTrue(materials and all(m.startswith("P.ch.") for m in materials))
        self.assertLessEqual(len(materials), 10)
        self.assertLessEqual(sum(len(o.data.loop_triangles) for o in self.objs), 100000)
        for obj in self.objs:
            self.assertIn(obj.name, bpy.context.collection.objects)
            self.assertEqual(obj.scale[:], (1., 1., 1.))
            self.assertEqual(obj.rotation_euler[:], (0., 0., 0.))
            mesh = obj.data
            self.assertGreater(min(t.area for t in mesh.loop_triangles), 1e-9, obj.name)
            self.assertTrue(all(t.normal.dot(mesh.corner_normals[j].vector) > 0
                                for t in mesh.loop_triangles for j in t.loops), obj.name)
            bm = bmesh.new()
            try:
                bm.from_mesh(mesh)
                self.assertTrue(all(e.is_contiguous and e.is_manifold for e in bm.edges), obj.name)
            finally:
                bm.free()

    def test_solids_and_mounts(self):
        # Each bogie is connected. The two underframe sections on either side
        # of a bogie attach separately to the car body, leaving room for yaw.
        for group, objs in self.groups.items():
            solids = []
            for obj in objs:
                for points, faces in _shells(obj):
                    origin = points[0]
                    q = [v-origin for v in points]
                    volume6 = sum(q[a].dot(q[b].cross(q[c])) for a, b, c in faces)
                    self.assertGreater(volume6, 0., obj.name)
                    tree = BVHTree.FromPolygons(points, faces, all_triangles=True)
                    self.assertFalse(any(set(faces[a]).isdisjoint(faces[b])
                                         for a, b in tree.overlap(tree)), obj.name)
                    contact = BVHTree.FromPolygons(points, faces, all_triangles=True, epsilon=.0001)
                    solids.append((contact, max(v.z for v in points)))
            pending = set(range(len(solids)))
            mounts = []
            while pending:
                stack = [pending.pop()]
                top = 0.
                while stack:
                    tree, z = solids[stack.pop()]
                    top = max(z, top)
                    for i in list(pending):
                        if tree.overlap(solids[i][0]):
                            pending.remove(i)
                            stack.append(i)
                mounts.append(top)
            self.assertEqual(len(mounts), 2 if group.startswith("Under") else 1, group)
            self.assertGreater(min(mounts), .801, group)

    def test_coupler_and_body_clearance(self):
        for obj in self.objs:
            points = _points(obj)
            self.assertLess(max(abs(v.y) for v in points), 1.07)
            self.assertLess(max(v.z for v in points), .81)
            if "Automatic coupler" in obj.name:
                self.assertLessEqual(max(v.z for v in points), .59)
                self.assertLessEqual(max(abs(v.y) for v in points), .66)
                self.assertAlmostEqual(max(abs(v.x) for v in points), 17.30, places=5)
                self.assertGreater(min(v.z for v in points), .070)
                self.assertAlmostEqual(abs(obj.location.x), 16.137, places=5)
            else:
                self.assertLess(max(abs(v.x) for v in points), 16.28)
        a, b = self.groups["UnderA"], self.groups["UnderB"]
        self.assertEqual(sum("Automatic coupler" in obj.name for obj in a+b), 2)
        for front, rear in zip(a, b, strict=True):
            for p, q in zip(_points(front), _points(rear), strict=True):
                self.assertEqual((p.x, p.y, p.z), (-q.x, -q.y, q.z))

    def test_low_entry_floor_and_ramps(self):
        for name, sign in (("UnderA", 1), ("UnderB", -1)):
            obj, = [o for o in self.groups[name] if "Bearers" in o.name]
            points = _points(obj)
            # The .58 m entry and .82 m saloon floors reserve a minimum of
            # 16 mm for the interface. Check edges crossing the ramp breaks
            # as well as vertices to reject a beam spanning the lowered deck.
            self.assertGreater(min(p.z for p in points), .100)
            for p in points:
                x = abs(p.x)
                ramp = max(0., 3.73-x, x-5.97)
                limit = min(.804, .564+.24*ramp/.73)
                self.assertLessEqual(p.z, limit)
            for edge in obj.data.edges:
                a, b = (points[i] for i in edge.vertices)
                x, u = abs(a.x), abs(b.x)
                for cut in (3.73, 5.97):
                    if min(x, u) < cut < max(x, u):
                        self.assertLessEqual(a.z+(b.z-a.z)*(cut-x)/(u-x), .564)
            tree = _tree(obj)
            for x, peak in ((2.98, .8035), (3.365, .6835), (4.7, .5635),
                            (6.335, .6835), (6.72, .8035)):
                for lateral in (-.864, .864):
                    hit, _, _, _ = tree.ray_cast((sign*x, lateral, .85), (0., 0., -1.))
                    self.assertIsNotNone(hit)
                    self.assertAlmostEqual(hit.z, peak, places=5)

    def test_bogie_pivots_and_yaw_envelope(self):
        self.assertEqual(len(self.wheels), 6)
        for group, centre in (("DriveA", 13.15), ("DriveB", -13.15), ("Jacobs", 0.)):
            objs = self.groups[group]
            frame, = [o for o in objs if "Bolster" in o.name]
            self.assertAlmostEqual(frame.location.x, centre, places=5)
            self.assertAlmostEqual(frame.location.y, 0.)
            self.assertAlmostEqual(frame.location.z, .804)
            wheels = sorted(o.location.x for o in objs if o in self.wheels)
            self.assertEqual(len(wheels), 2)
            for x, offset in zip(wheels, (-.9, .9)):
                self.assertAlmostEqual(x, centre+offset, places=5)
            points = [(p.x-centre, p.y) for obj in objs for p in _points(obj)]
            for yaw in (-8, -4, 0, 4, 8):
                s, c = math.sin(math.radians(yaw)), math.cos(math.radians(yaw))
                self.assertLess(max(abs(c*x-s*y) for x, y in points), 1.60)
                self.assertLess(max(abs(s*x+c*y) for x, y in points), 1.15)

    def test_tread_contacts_and_flange_relief(self):
        for obj in self.wheels:
            tree = _tree(obj)
            self.assertAlmostEqual(obj.location.y, 0.)
            self.assertAlmostEqual(obj.location.z, obj["rolling_radius_m"])
            for side in (-1, 1):
                for y in (.501, .530, .559):
                    point, normal, _, _ = tree.ray_cast((obj.location.x, side*y, -.06), (0, 0, 1))
                    self.assertIsNotNone(point)
                    self.assertAlmostEqual(point.z, 0., places=6)
                    self.assertLess(normal.z, -.99)
                flange = [p for p in _points(obj) if p.z < -1e-6 and side*p.y > 0.]
                self.assertAlmostEqual(min(v.z for v in flange), -.027, places=6)
                self.assertLess(max(abs(p.y) for p in flange), .497)

    def test_rotors_clear_frame_and_brakes(self):
        # Allow only the shafts to enter bearing and transmission housings.
        for group in ("DriveA", "DriveB", "Jacobs"):
            frame, = [o for o in self.groups[group] if "Bolster" in o.name]
            housing = _tree(frame)
            for obj in self.groups[group]:
                if obj == frame:
                    continue
                limit = .102 if obj in self.gears else .077
                pts = [v.co for v in obj.data.vertices]
                polys = [t.vertices[:] for t in obj.data.loop_triangles]
                for angle in (0., .087, .193, .337):
                    c, s = math.cos(angle), math.sin(angle)
                    world = [(obj.location.x+c*x+s*z, y, obj.location.z+c*z-s*x)
                             for x, y, z in pts]
                    rotor = BVHTree.FromPolygons(world, polys, all_triangles=True)
                    hits = rotor.overlap(housing)
                    self.assertTrue(hits)
                    self.assertLess(max(math.hypot(pts[j].x, pts[j].z)
                                        for face, _ in hits for j in polys[face]), limit, obj.name)

    def test_staggered_abt_pinion_clearance(self):
        self.assertEqual(Counter(o["rack_service"] for o in self.gears), {"drive": 4, "brake": 1})
        for gear in self.gears:
            self.assertEqual(gear.name.startswith("Jacobs"), gear["rack_service"] == "brake")
            wheel, = [w for w in self.wheels if w.location == gear.location]
            self.assertFalse(_tree(gear).overlap(_tree(wheel)), gear.name)
            self.assertAlmostEqual(gear["pitch_radius_m"] * math.tau, .120*16)
            self.assertAlmostEqual(gear.location.z, gear["pitch_radius_m"] + .0475)
            # The unchamfered 24 mm section spans the whole 22 mm rack bar.
            for side in (-1, 1):
                section = {v.index: (v.co.x, v.co.z) for v in gear.data.vertices
                           if abs(v.co.y-(side*.028+.012)) < 1e-6}
                edges = [(a, b) for a, b in (e.vertices for e in gear.data.edges)
                         if a in section and b in section]
                self.assertEqual(len(edges), 16*8)
                self.assertEqual(sum(math.hypot(*p) > gear["pitch_radius_m"]+.019
                                     for p in section.values()), 16*2)
                gaps = [_rack_gap(gear, side, section, edges, step*.001) for step in range(121)]
                self.assertGreater(min(gaps), .0024, gear.name)
                self.assertLess(max(gaps), .0045, gear.name)


if __name__ == "__main__":
    result = unittest.TextTestRunner(verbosity=2).run(unittest.defaultTestLoader.loadTestsFromTestCase(
        TestChassis))
    if not result.wasSuccessful():
        raise RuntimeError("POLARIS chassis tests failed")
