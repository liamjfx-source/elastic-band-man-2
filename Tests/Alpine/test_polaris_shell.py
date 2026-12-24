"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Alpine/test_polaris_shell.py"""
from math import cos, pi, sin
from pathlib import Path
import sys
import unittest


TOL = .00001


def _deck(x):
    return .82-.24*max(0., min(1., (abs(x)-3.)/.73, (6.7-abs(x))/.73))


def _underside(x):
    # Side bearers seat .5 mm below the neighbouring swivel bearing.
    u = min(1., max(0., (abs(x)-1.59)/.01), max(0., (11.55-abs(x))/.01))
    return _deck(x)-.016-.0005*u


def _tree(objects, opaque_only=False):
    from mathutils.bvhtree import BVHTree
    pts, faces = [], []
    for ob in objects:
        mesh = ob.data
        start = len(pts)
        pts.extend(ob.matrix_world@v.co for v in mesh.vertices)
        for f in mesh.polygons:
            if opaque_only and mesh.materials[f.material_index].name in (
                    "P.shell.Glass", "P.shell.Slider"):
                continue
            faces.append(tuple(start+i for i in f.vertices))
    return BVHTree.FromPolygons(pts, faces)


def _detached(parts):
    """Sweep the X intervals then follow solid contacts from the first piece."""
    links = [set() for _ in parts]
    active = set()
    for i in sorted(range(len(parts)), key=lambda k: parts[k][1][0][0]):
        tree, box, _, points = parts[i]
        active = {j for j in active if parts[j][1][0][1] >= box[0][0]-TOL}
        for j in active:
            other, bounds, _, vertices = parts[j]
            if any(a > d+TOL or c > b+TOL for (a, b), (c, d) in zip(box, bounds)):
                continue
            # A hanger seated flush inside a larger planar cap can have
            # no intersecting triangle edges. Test surface distance too.
            if (tree.overlap(other) or
                    any(tree.find_nearest(p, TOL)[0] is not None for p in vertices) or
                    any(other.find_nearest(p, TOL)[0] is not None for p in points)):
                links[i].add(j)
                links[j].add(i)
        active.add(i)
    pending = set(range(1, len(parts)))
    stack = [0]
    while stack:
        found = links[stack.pop()] & pending
        pending -= found
        stack.extend(found)
    return [parts[i][1:3] for i in sorted(pending)]


class TestPolarisShell(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
        except ImportError as exc:
            raise unittest.SkipTest("Blender is required") from exc
        here = Path(__file__).resolve()
        sys.path[:0] = [str(here.parents[2] / "Art" / "Alpine"), str(here.parent)]
        try:
            import polaris_shell
            import polaris_cab
            import polaris_chassis
            import polaris_interior
            import polaris_roof
        finally:
            del sys.path[:2]
        cls.existing = set(bpy.context.scene.objects)
        cls.collection = bpy.context.collection
        cls.shell = polaris_shell.build()
        cls.post_shell = set(bpy.context.scene.objects)
        cls.doors = [ob for ob in cls.shell if "slide_m" in ob]
        cls.fixed = [ob for ob in cls.shell if ob not in cls.doors]
        cls.cab = polaris_cab.build()
        cls.chassis = polaris_chassis.build()
        cls.roof = polaris_roof.build(raised=True)
        cls.interior = polaris_interior.build()
        bpy.context.view_layer.update()
        for ob in cls.shell:
            ob.data.calc_loop_triangles()
        cls.carbody = _tree(cls.fixed)

    @classmethod
    def tearDownClass(cls):
        import bpy
        for ob in cls.shell+cls.cab+cls.chassis+cls.roof+cls.interior:
            mesh = ob.data
            bpy.data.objects.remove(ob, do_unlink=True)
            if not mesh.users:
                bpy.data.meshes.remove(mesh)

    def test_identity_transforms_and_envelope(self):
        self.assertEqual(self.existing | set(self.shell), self.post_shell)
        self.assertLess(sum(len(ob.data.loop_triangles) for ob in self.shell), 90000)
        self.assertEqual(len(self.shell), 15)
        for ob in self.shell:
            self.assertIn(ob.name, self.collection.objects)
            self.assertTrue(ob.matrix_world.is_identity, ob.name)
            self.assertFalse(ob.modifiers, ob.name)
            self.assertTrue(all(m.name.startswith("P.shell.") for m in ob.data.materials))
            for v in ob.data.vertices:
                self.assertLessEqual(abs(v.co.x), 14.67+TOL)
                self.assertLessEqual(abs(v.co.y), 1.325+TOL)
                self.assertTrue(.35-TOL <= v.co.z <= 3.5+TOL)

    def test_solid_normals_and_continuous_contacts(self):
        import bmesh
        from mathutils import Vector
        from mathutils.bvhtree import BVHTree
        sys.path.insert(0, str(Path(__file__).resolve().parent))
        try:
            from test_polaris_cab import _solids
        finally:
            sys.path.pop(0)
        fixed, closed, opened = [], [], []
        for ob in self.shell:
            mesh = ob.data
            bm = bmesh.new()
            try:
                bm.from_mesh(mesh)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
            finally:
                bm.free()
            self.assertGreater(min(t.area for t in mesh.loop_triangles), 1.e-10, ob.name)
            self.assertTrue(all(t.normal.dot(mesh.corner_normals[j].vector) > 0.
                                for t in mesh.loop_triangles for j in t.loops), ob.name)
            for points, faces in _solids(mesh):
                local = [v-points[0] for v in points]
                volume = sum(local[i].dot(local[j].cross(local[k])) for i, j, k in faces)
                self.assertGreater(volume, 0., ob.name)
                exact = BVHTree.FromPolygons(points, faces, all_triangles=True)
                self.assertFalse(any(set(faces[i]).isdisjoint(faces[j])
                                     for i, j in exact.overlap(exact)), ob.name)
                for group, dx in ([(closed, 0.), (opened, ob["slide_m"])]
                                  if ob in self.doors else [(fixed, 0.)]):
                    pts = [p+Vector((dx, 0., 0.)) for p in points]
                    bounds = [(min(c), max(c)) for c in zip(*pts)]
                    tree = BVHTree.FromPolygons(pts, faces, all_triangles=True, epsilon=TOL)
                    group.append((tree, bounds, ob.name, pts))
        for moving in (closed, opened):
            loose = _detached(fixed+moving)
            self.assertEqual(len(loose), 0, loose[:4])

    def test_cab_mates_and_roof_contacts(self):
        self.assertAlmostEqual(min(abs(v.co.x) for ob in self.cab for v in ob.data.vertices),
                               14.67, places=5)
        for group in (self.fixed, self.cab):
            seam = [v.co for ob in group for v in ob.data.vertices if abs(abs(v.co.x)-14.67) < TOL]
            for end in (-1, 1):
                for side in (-1, 1):
                    for j in range(13):
                        y = side*(1.025+.300*cos(j*pi/24))
                        z = 3.12+.380*sin(j*pi/24)
                        self.assertTrue(any(v.x*end > 0 and abs(v.y-y) < TOL and abs(v.z-z) < TOL
                                            for v in seam), (end, side, j))
        body = _tree(self.fixed+self.cab)
        for ob in self.roof:
            seats = [v.co for v in ob.data.vertices if abs(v.co.z-3.50) < TOL]
            self.assertTrue(seats)
            for q in seats:
                hit, normal, _, _ = body.ray_cast((q.x, q.y, 3.80), (0, 0, -1))
                self.assertIsNotNone(hit)
                self.assertAlmostEqual(hit.z, 3.50, places=5)
                self.assertGreater(normal.z, .999, (ob.name, q))

    def test_actual_bogie_and_underframe_clearance(self):
        for ob in self.chassis:
            pts = [ob.matrix_world@v.co for v in ob.data.vertices]
            for p in pts:
                if abs(p.x) <= 14.67:
                    self.assertLessEqual(p.z, _underside(p.x)+TOL, (ob.name, p))
                    self.assertLess(abs(p.y), 1.11)
            for edge in ob.data.edges:
                a, b = (pts[i] for i in edge.vertices)
                for u in (3.73, 5.97):
                    x = -u if a.x < 0 else u
                    if min(a.x, b.x) < x < max(a.x, b.x):
                        self.assertLessEqual(a.z+(b.z-a.z)*(x-a.x)/(b.x-a.x),
                                             _underside(x)+TOL, ob.name)
        underside = _tree(self.chassis)
        for end in (-1., 1.):
            for x in (2.98, 3.365, 4.7, 6.335, 6.72):
                for y in (-.864, .864):
                    pos = (end*x, y, 1.)
                    floor = self.carbody.ray_cast(pos, (0, 0, -1))[0]
                    bearer = underside.ray_cast(pos, (0, 0, -1))[0]
                    self.assertAlmostEqual(floor.z, _deck(x), places=5)
                    self.assertAlmostEqual(bearer.z, _underside(x), places=5)

    def test_all_furnishings_seat_on_floor(self):
        self.assertEqual(sum(o["seat_count"] for o in self.interior), 104)
        self.assertEqual(sum(o["wheelchair_places"] for o in self.interior), 2)
        for ob in self.interior:
            count = 0
            for v in ob.data.vertices:
                p = v.co
                self.assertTrue(.32 < abs(p.x) < 14.67 and abs(p.y) < 1.229, ob.name)
                self.assertTrue(_deck(p.x)-TOL <= p.z < 3.028, ob.name)
                if abs(p.z-_deck(p.x)) < TOL:
                    hit, normal, _, _ = self.carbody.ray_cast((p.x, p.y, 1.), (0, 0, -1))
                    self.assertAlmostEqual(hit.z, p.z, places=5)
                    self.assertGreater(normal.z, .999)
                    count += 1
            self.assertGreater(count, 0, ob.name)

    def test_rounded_openings_and_split_glass(self):
        opaque = _tree(self.fixed, opaque_only=True)
        counts = {"Glass": 0, "Slider": 0}
        for ob in self.fixed:
            mesh = ob.data
            for f in mesh.polygons:
                mat = mesh.materials[f.material_index]
                name = mat.name.removeprefix("P.shell.")
                if name in counts and f.normal.y > .999 and f.area > .1:
                    value = mat.node_tree.nodes["Principled BSDF"].inputs["Transmission Weight"]
                    self.assertGreater(value.default_value, .97)
                    counts[name] += 1
        self.assertEqual(counts, {"Glass": 28, "Slider": 28})
        for side in (-1, 1):
            for end in (-1, 1):
                for x in (1.35, 2.744, 6.61, 8.05, 9.86, 11.97, 13.47):
                    for z in (2.135, 2.741):
                        origin = (end*x, side*1.51, z)
                        self.assertIsNone(opaque.ray_cast(origin, (0, -side, 0), .40)[0])
                        glass = self.carbody.ray_cast(origin, (0, -side, 0), .40)[0]
                        self.assertIsNotNone(glass)
                        self.assertAlmostEqual(side*glass.y, 1.263 if z < 2.3 else 1.258, places=5)
        for z in (1.1, 2., 2.72):
            for y in (-.8, 0., .8):
                self.assertIsNone(self.carbody.ray_cast((-.41, y, z), (1, 0, 0), .82)[0])

    def test_doors_and_full_sweep(self):
        self.assertEqual(len(self.doors), 8)
        leaves = _tree(self.doors)
        door_frames = _tree(self.doors, opaque_only=True)
        keys = set()
        for ob in self.doors:
            x, y, z = zip(*(v.co[:] for v in ob.data.vertices))
            side, slide = ob["side_y"], ob["slide_m"]
            self.assertIn(side, (-1, 1))
            self.assertAlmostEqual(abs(slide), .9, places=6)
            sign = 1 if slide > 0 else -1
            station = 4.85 if min(x) > 0 else -4.85
            keys.add((station, side, sign))
            self.assertAlmostEqual((max(x)+min(x))*.5, station+.435*sign, places=5)
            self.assertAlmostEqual(max(x)-min(x), .87, places=5)
            self.assertTrue(min(x)+slide >= station+.90-TOL or max(x)+slide <= station-.90+TOL)
            self.assertGreaterEqual(min(t*side for t in y), 1.294-TOL)
            self.assertGreaterEqual(min(z), .582-TOL)
            self.assertAlmostEqual(max(z), 2.928, places=5)
            mid = station+.435*sign
            ray = (0, -side, 0)
            eye = (mid, side*1.5, 2.135)
            self.assertIsNone(door_frames.ray_cast(eye, ray, .40)[0])
            self.assertAlmostEqual(leaves.ray_cast(eye, ray, .40)[0].y*side, 1.310, places=5)
            panel = door_frames.ray_cast((mid, side*1.5, 1.), ray, .40)[0]
            self.assertAlmostEqual(panel.y*side, 1.318, places=5)
        self.assertEqual(len(keys), 8)
        for ob in self.fixed:
            mesh = ob.data
            for tri in mesh.loop_triangles:
                xyz = [mesh.vertices[i].co for i in tri.vertices]
                x, y, z = zip(*xyz)
                a, b = min(map(abs, x)), max(map(abs, x))
                if max(z) <= .581+TOL or min(z) >= 2.928-TOL:
                    continue
                if a < 6.62 and b > 3.08:
                    # Bounds cover every intermediate lateral guide position.
                    self.assertLess(max(map(abs, y)), 1.294-TOL, (ob.name, xyz))
                if a < 5.72-TOL and b > 3.98+TOL:
                    self.fail(f"Fixed geometry in the entry at {ob.name}, {xyz}")


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(TestPolarisShell)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("POLARIS shell checks failed")
