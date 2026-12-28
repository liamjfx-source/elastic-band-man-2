"""Blender checks for the POLARIS saloons. Run with --python-exit-code 1."""
from itertools import combinations
from pathlib import Path
import sys
import unittest


TOL = 1.e-5


def _floated(parts, floor):
    """Trace every separate solid to a floor fixing, including fasteners."""
    links = [set() for _ in parts]
    seen = {i for i, (_, _, b, _) in enumerate(parts) if abs(b[2][0]-floor) < TOL}
    active = set()
    for i in sorted(range(len(parts)), key=lambda k: parts[k][2][0][0]):
        pts, tree, bounds, _ = parts[i]
        active = {j for j in active if parts[j][2][0][1]+TOL >= bounds[0][0]}
        for j in active:
            other, target, envelope, _ = parts[j]
            if any(min(b, d)+TOL < max(a, c) for (a, b), (c, d) in zip(bounds, envelope)):
                continue
            if (tree.overlap(target) or
                    any(target.find_nearest(pt, TOL)[0] is not None for pt in pts) or
                    any(tree.find_nearest(pt, TOL)[0] is not None for pt in other)):
                links[i].add(j)
                links[j].add(i)
        active.add(i)
    todo = list(seen)
    while todo:
        found = links[todo.pop()]-seen
        todo.extend(found)
        seen.update(found)
    return [bounds for i, (_, _, bounds, _) in enumerate(parts) if i not in seen]


class PolarisInteriorTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
        except ImportError as exc:
            raise unittest.SkipTest("Run the saloon tests inside Blender") from exc
        from mathutils.bvhtree import BVHTree
        here = Path(__file__).resolve()
        sys.path[:0] = [str(here.parents[2] / "Art" / "Alpine"), str(here.parent)]
        import polaris_interior
        from test_polaris_roof import shells

        cls.existing = set(bpy.context.scene.objects)
        cls.collection = bpy.context.collection
        cls.objects = polaris_interior.build()
        bpy.context.view_layer.update()
        cls.components = {}
        cls.trees = {}
        for obj in cls.objects:
            mesh = obj.data
            mesh.calc_loop_triangles()
            cls.trees[obj] = BVHTree.FromPolygons([v.co for v in mesh.vertices],
                                                   [tuple(f.vertices) for f in mesh.polygons])
            cls.components[obj] = list(shells(mesh))

    def test_scene_preserved_and_geometry_bounded(self):
        import bpy
        self.assertTrue(self.existing <= set(bpy.context.scene.objects))
        self.assertEqual(len(set(self.objects)), len(self.objects))
        self.assertLess(sum(len(ob.data.loop_triangles) for ob in self.objects), 85000)
        for ob in self.objects:
            self.assertTrue(ob.name.startswith(("InteriorA / ", "InteriorB / ")))
            self.assertIn(ob.name, self.collection.objects)
            self.assertEqual(ob.type, "MESH")
            self.assertTrue(ob.matrix_world.is_identity)
            self.assertFalse(ob.modifiers)
            self.assertTrue(all(m.name.startswith("P.interior.") for m in ob.data.materials))
            sign = 1 if ob.name.startswith("InteriorA") else -1
            for v in ob.data.vertices:
                self.assertTrue(.32 <= sign*v.co.x <= 14.67, ob.name)
                self.assertLessEqual(abs(v.co.y), 1.229)
                self.assertLessEqual(v.co.z, 3.05)

    def test_closed_positive_solids_and_floor_fixing(self):
        import bmesh
        for obj in self.objects:
            bm = bmesh.new()
            try:
                bm.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), obj.name)
            finally:
                bm.free()
            self.assertGreater(min(t.area for t in obj.data.loop_triangles), 1.e-8)
            solids = self.components[obj]
            self.assertGreater(min(volume for _, _, _, volume in solids), 1.e-10)
            level = .58 if " / Entry " in obj.name else .82
            self.assertAlmostEqual(min(b[2][0] for _, _, b, _ in solids), level, places=5)
            loose = _floated(solids, level)
            self.assertFalse(loose, (obj.name, loose[:3]))

    def test_luggage_clear_of_seats_and_separate_assemblies(self):
        for first, second in combinations(self.objects, 2):
            self.assertFalse(self.trees[first].overlap(self.trees[second]),
                             (first.name, second.name))

    def test_door_cross_aisle_ramps_and_centreline(self):
        # Check whole physical pieces. A bar spanning the opening has clear
        # endpoints yet would still obstruct the door.
        for ob, solids in self.components.items():
            for _, _, bounds, _ in solids:
                x, end = sorted(abs(v) for v in bounds[0])
                self.assertGreaterEqual(min(map(abs, bounds[1])), .26)
                self.assertGreater(bounds[1][0]*bounds[1][1], 0.)
                if " / Entry " in ob.name:
                    self.assertTrue(3.73 <= x <= end < 3.98 or 5.72 < x <= end <= 5.97,
                                    (ob.name, bounds))
                else:
                    self.assertTrue(end <= 3.0 or x >= 6.7, (ob.name, bounds))

    def test_two_clear_level_wheelchair_places(self):
        for sign, label in ((1, "InteriorA"), (-1, "InteriorB")):
            groups = [ob for ob in self.objects if ob.name.startswith(label)]
            self.assertEqual(sum(ob["wheelchair_places"] for ob in groups), 1)
            # 1.4 x 0.82 m beside the entry ramp and clear to the aisle.
            for ob in groups:
                for _, _, bounds, _ in self.components[ob]:
                    x, end = sorted(sign*v for v in bounds[0])
                    y, side = sorted(sign*v for v in bounds[1])
                    self.assertTrue(end < 1.48 or x > 2.88 or side < 0. or y > 1.12,
                                    (ob.name, bounds))
            markers = [f for ob in groups if ob["wheelchair_places"] for f in ob.data.polygons
                       if ob.data.materials[f.material_index].name == "P.interior.ivory"]
            self.assertTrue(markers)

    def test_physical_seats_and_headrests_facing_windows(self):
        for half in ("InteriorA", "InteriorB"):
            all_pads = []
            for ob in self.objects:
                if not ob.name.startswith(half) or not ob["seat_count"]:
                    continue
                mesh = ob.data
                caps = [f for f in mesh.polygons if f.normal.z > .999 and
                        abs(f.center.z-2.044) < TOL and
                        mesh.materials[f.material_index].name == "P.interior.leather"]
                self.assertEqual(len(caps), ob["seat_count"])
                for f in caps:
                    x, y, _ = f.center
                    all_pads.append((round(x, 3), round(y, 3)))
                    self.assertTrue(.54 < abs(x) < 3.65 or 6.03 < abs(x) < 14.40)
                    side = 1 if y > 0 else -1
                    if abs(y) > .9:
                        # From the window plane across the outboard headrest.
                        pt, _, _, _ = self.trees[ob].ray_cast((x, side*1.229, 1.953),
                                                               (0, -side, 0))
                        self.assertIsNotNone(pt)
                        self.assertGreater(side*pt.y, 1.15)
                    _, _, index, _ = self.trees[ob].ray_cast((x, y, 2.2), (0, 0, -1))
                    self.assertEqual(index, f.index)
                seats = [f for f in mesh.polygons if f.normal.z > .999 and
                         abs(f.center.z-1.277) < TOL and
                         mesh.materials[f.material_index].name == "P.interior.weave"]
                self.assertEqual(len(seats), ob["seat_count"])
                for f in seats:
                    # Solid cushion under each occupant at 457 mm above deck.
                    x, y, _ = f.center
                    _, _, index, _ = self.trees[ob].ray_cast((x, y, 1.8), (0, 0, -1))
                    self.assertEqual(index, f.index)
            self.assertEqual(len(set(all_pads)), 52)

    def test_two_pairs_of_restrained_skis(self):
        for section in ("InteriorA", "InteriorB"):
            pairs = []
            for ob, solids in self.components.items():
                if not ob.name.startswith(section) or " / Luggage " not in ob.name:
                    continue
                skis = [b for _, _, b, _ in solids if b[0][1]-b[0][0] > 1.7 and
                        b[1][1]-b[1][0] > .12 and b[2][0] > 2.64]
                if skis:
                    self.assertEqual(len(skis), 2)
                    self.assertTrue(all(b[2][1]-b[2][0] > .1 for b in skis))
                    pairs.append(ob)
            self.assertEqual(len(pairs), 1)

    def test_tables_sockets_lit_racks_and_bags(self):
        tables = outlets = bags = strips = 0
        for ob in self.objects:
            for face in ob.data.polygons:
                mat = ob.data.materials[face.material_index]
                if " / Panorama " in ob.name:
                    tables += int(mat.name == "P.interior.oak" and face.normal.z > .999)
                    outlets += int(mat.name == "P.interior.rubber" and
                                   abs(abs(face.center.y)-1.082) < TOL)
                if " / Luggage " in ob.name:
                    bags += int(mat.name == "P.interior.rubber" and face.normal.z < -.999 and
                                abs(face.center.z-2.597) < TOL)
                    if mat.name == "P.interior.lamp" and face.normal.z < -.999:
                        strips += 1
                        nodes = mat.node_tree.nodes
                        self.assertGreater(nodes["Principled BSDF"].inputs[
                            "Emission Strength"].default_value, 0.)
        self.assertEqual((tables, outlets, bags, strips), (20, 40, 12, 20))


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(PolarisInteriorTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("POLARIS interior checks failed")
