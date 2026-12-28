"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Alpine/test_polaris_cab.py"""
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


def _solids(mesh):
    """Resolve the disconnected components of each material batch."""
    points = [v.co.copy() for v in mesh.vertices]
    links = defaultdict(list)
    for edge in mesh.edges:
        a, b = edge.vertices
        links[a].append(b)
        links[b].append(a)
    parent = {}
    for index in links:
        if index in parent:
            continue
        stack = [index]
        while stack:
            i = stack.pop()
            if i not in parent:
                parent[i] = index
                stack.extend(links[i])
    groups = defaultdict(list)
    for tri in mesh.loop_triangles:
        groups[parent[tri.vertices[0]]].append(tri.vertices[:])
    for group in groups.values():
        indices = {v: i for i, v in enumerate(sorted({n for face in group for n in face}))}
        yield [points[v] for v in indices], [tuple(indices[n] for n in f) for f in group]


@unittest.skipIf(bpy is None, "Blender required")
class TestCab(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        before = set(bpy.context.scene.objects)
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Alpine"))
        try:
            import polaris_cab
        finally:
            sys.path.pop(0)
        if before != set(bpy.context.scene.objects):
            raise AssertionError("Unexpected change at import")
        cls.parts = polaris_cab.build()
        bpy.context.view_layer.update()
        if before | set(cls.parts) != set(bpy.context.scene.objects):
            raise AssertionError("Unexpected cab build side effects")
        cls.ends = defaultdict(dict)
        for ob in cls.parts:
            ob.data.calc_loop_triangles()
            cls.ends[ob.name.split(" / ")[0]][ob.data.materials[0].name] = ob.data

    @classmethod
    def tearDownClass(cls):
        for ob in cls.parts:
            mesh = ob.data
            bpy.data.objects.remove(ob, do_unlink=True)
            if not mesh.users:
                bpy.data.meshes.remove(mesh)

    def test_pairing_and_budget(self):
        self.assertEqual(set(self.ends), {"CabA", "CabB"})
        a, b = self.ends["CabA"], self.ends["CabB"]
        self.assertEqual(a.keys(), b.keys())
        self.assertEqual(2*len(a), len(self.parts))
        self.assertLessEqual(len(a), 20)
        self.assertLessEqual(sum(len(m.loop_triangles) for m in a.values()), 28000)
        for ob in self.parts:
            self.assertEqual(ob.name, ob.data.name)
            self.assertIn(ob.name, bpy.context.collection.objects)
            self.assertTrue(ob.matrix_world.is_identity)
            self.assertEqual(len(ob.data.materials), 1)
            self.assertTrue(ob.data.materials[0].name.startswith("P.cab."))
        for key in a:
            for p, q in zip(a[key].vertices, b[key].vertices, strict=True):
                self.assertEqual((-p.co.x, -p.co.y, p.co.z), q.co[:])

    def test_solids_and_fastening(self):
        for ob in self.parts:
            mesh = ob.data
            self.assertGreater(min(t.area for t in mesh.loop_triangles), 1.e-11, ob.name)
            self.assertTrue(all(t.normal.dot(mesh.corner_normals[i].vector) > 0
                                for t in mesh.loop_triangles for i in t.loops), ob.name)
            bm = bmesh.new()
            try:
                bm.from_mesh(mesh)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
            finally:
                bm.free()
        # The two ends are rigid 180-degree copies. Check each distinct solid
        # of the A end for self intersections, winding, and an unbroken path
        # back to the shell, allowing only 0.1 mm for floating point error.
        pieces = []
        for mesh in self.ends["CabA"].values():
            for points, faces in _solids(mesh):
                local = [p-points[0] for p in points]
                signed = sum(local[i].dot(local[j].cross(local[k])) for i, j, k in faces)
                self.assertGreater(signed, 0., mesh.name)
                tree = BVHTree.FromPolygons(points, faces, all_triangles=True)
                self.assertFalse(any(set(faces[i]).isdisjoint(faces[j])
                                     for i, j in tree.overlap(tree)), mesh.name)
                contact = BVHTree.FromPolygons(points, faces, all_triangles=True, epsilon=.0001)
                pieces.append((contact, mesh.name))
        pending = set(range(len(pieces)))
        stack = [pending.pop()]
        while stack:
            tree = pieces[stack.pop()][0]
            for i in list(pending):
                if tree.overlap(pieces[i][0]):
                    pending.remove(i)
                    stack.append(i)
        self.assertFalse(pending, [pieces[i][1] for i in pending])

    def test_joint_and_keepouts(self):
        meshes = self.ends["CabA"].values()
        points = [v.co.copy() for m in meshes for v in m.vertices]
        self.assertAlmostEqual(min(p.x for p in points), 14.67, places=5)
        self.assertTrue(16.98 < max(p.x for p in points) <= 16.99)
        self.assertAlmostEqual(max(abs(p.y) for p in points), 1.325, places=5)
        self.assertAlmostEqual(max(p.z for p in points), 3.5, places=5)
        self.assertGreater(min(p.z for p in points), .19)
        for sign in (-1, 1):
            for j in range(13):
                angle = math.pi*j/24
                y = sign*(1.025+.3*math.cos(angle))
                z = 3.12+.38*math.sin(angle)
                self.assertTrue(any(abs(v.x-14.67) < 1.e-5 and abs(v.y-y) < 1.e-5
                                    and abs(v.z-z) < 1.e-5 for v in points))
        # The whole triangle must lie beyond at least one face of either
        # exclusion box. This also rejects a flange bridging the centreline.
        for mesh in meshes:
            coords = [v.co for v in mesh.vertices]
            for tri in mesh.loop_triangles:
                vs = [coords[i] for i in tri.vertices]
                low = min(p.z for p in vs)
                if low > .80999:
                    continue
                ys = [v.y for v in vs]
                gap = max(min(ys), -max(ys))
                self.assertTrue(min(v.x for v in vs) >= 16.28 or gap >= 1.07, mesh.name)
                self.assertTrue(low >= .63 or gap >= .70, mesh.name)

    def test_optical_layers_and_asymmetric_end_door(self):
        def hit(key, y, z):
            mesh = self.ends["CabA"]["P.cab."+key]
            tree = BVHTree.FromPolygons([v.co for v in mesh.vertices],
                                        [t.vertices[:] for t in mesh.loop_triangles],
                                        all_triangles=True)
            return tree.ray_cast((17.4, y, z), (-1, 0, 0))[0]

        for key in ("Laminated screen", "Thermal film"):
            material = self.ends["CabA"]["P.cab."+key].materials[0]
            shader = material.node_tree.nodes["Principled BSDF"].inputs
            self.assertGreater(shader["Transmission Weight"].default_value, .95)
        for y in (-.78, .31, .72):
            glass = hit("Laminated screen", y, 2.32)
            tint = hit("Thermal film", y, 2.32)
            partition = hit("Cab interior", y, 2.32)
            self.assertTrue(.021 < glass.x-tint.x < .025)
            self.assertGreater(tint.x-partition.x, 1.95)
        self.assertIsNone(hit("Laminated screen", -.37, 2.32))
        self.assertGreater(hit("Aluminium", -.37, 2.32).x, 16.75)
        self.assertGreater(hit("Vermilion", -.77, 1.4).x, 16.8)
        self.assertIsNone(hit("Vermilion", .77, 1.4))


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(TestCab)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("POLARIS cab tests failed")
