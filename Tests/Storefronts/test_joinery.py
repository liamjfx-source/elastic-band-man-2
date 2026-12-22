"""Topology and support checks for manufactured window islands and counters."""
from pathlib import Path
import sys
import unittest


class JoineryTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run in Blender") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import joinery
        cls.counters = joinery.build()
        bpy.context.view_layer.update()
        cls.geometry = {}
        for pieces in cls.counters.values():
            for ob in pieces:
                v = [ob.matrix_world @ pt.co for pt in ob.data.vertices]
                ob.data.calc_loop_triangles()
                faces = [list(f.vertices) for f in ob.data.loop_triangles]
                cls.geometry[ob] = v, BVHTree.FromPolygons(v, faces, all_triangles=True, epsilon=.002)

    def test_measures(self):
        expected = {"OrchardStep": (110, 76, 106), "BakeCounter": (164, 80, 96),
                    "CafeCounter": (152, 72, 94), "Checkout": (144, 64, 91)}
        for name, parts in self.counters.items():
            for i, width in enumerate(expected[name]):
                row = [p[i] for ob in parts for p in self.geometry[ob][0]]
                self.assertAlmostEqual(max(row)-min(row), width, places=4)
                self.assertAlmostEqual(min(row) + (max(row) if i != 2 else 0), 0., places=4)
            self.assertLess(sum(len(ob.data.loop_triangles) for ob in parts), 4000)

    def test_connectivity(self):
        def joined(a, b):
            one, two = self.geometry[a][1], self.geometry[b][1]
            if one.overlap(two):
                return True
            # Coplanar faces can nest without a triangle crossing. Test
            # the smaller mating face from both directions within 0.01 mm.
            for obj, other in ((a, two), (b, one)):
                for face in obj.data.polygons:
                    if other.find_nearest(obj.matrix_world @ face.center, .001)[0] is not None:
                        return True
            return False

        for parts in self.counters.values():
            supports = [ob for ob in parts if min(p.z for p in self.geometry[ob][0]) < .0001]
            self.assertEqual(len(supports), 1)
            loose = set(parts) - set(supports)
            while supports:
                base = supports.pop()
                connected = {ob for ob in loose if joined(base, ob)}
                supports.extend(connected)
                loose -= connected
            self.assertEqual([], [ob.name for ob in loose])

    def test_prints_and_enclosed_solids(self):
        import bmesh
        for parts in self.counters.values():
            printed = 0
            for ob in parts:
                m = bmesh.new()
                try:
                    m.from_mesh(ob.data)
                    self.assertTrue(all(e.is_manifold and e.is_contiguous for e in m.edges))
                    self.assertGreater(m.calc_volume(signed=True), 0.)
                finally:
                    m.free()
                for f in ob.data.polygons:
                    if f.material_index:
                        self.assertLess(f.normal.y, -.999)
                        for i in f.loop_indices:
                            u, v = ob.data.uv_layers.active.data[i].uv
                            point = ob.data.vertices[ob.data.loops[i].vertex_index].co
                            self.assertGreater(point.x*(u-.5), 0.)
                            self.assertGreater(point.z*(v-.5), 0.)
                        printed += 1
            self.assertEqual(printed, 1)


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(JoineryTest)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Counter tests failed")
