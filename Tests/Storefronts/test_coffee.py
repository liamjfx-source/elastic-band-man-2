"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P this_file.py."""
from collections import Counter
from itertools import combinations
from pathlib import Path
import sys
import unittest


LIMITS = {
    'EspressoMachine': (56., 42.41, 41.83),
    'CoffeeGrinder': (17.8, 26.21, 46.14),
    'FlatWhites': (32.12, 15.78, 7.28),
    'CoffeeCaddy': (32.8, 21.54, 28.84)
}


def part(obj):
    return obj.name.split('.')[0]


class CoffeeTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Blender required") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'Art' / 'Storefronts'))
        import coffee
        import kit
        cls.displays = coffee.build()
        bpy.context.view_layer.update()
        cls.geometry, cls.prints = {}, {}
        cls.contacts = {}
        paints = set()
        for parts in cls.displays.values():
            for ob in parts:
                vs = [ob.matrix_world @ v.co for v in ob.data.vertices]
                ob.data.calc_loop_triangles()
                faces = [tuple(t.vertices) for t in ob.data.loop_triangles]
                tree = BVHTree.FromPolygons(vs, faces, all_triangles=True, epsilon=.0001)
                cls.geometry[ob] = vs, faces, tree
                cls.contacts[ob] = set()
                for paint in ob.data.materials:
                    paints.add(paint.name)
                    if kit.PAINTS[paint.name][-1] is not None:
                        cls.prints[paint.name] = kit.PAINTS[paint.name][-1]
            for a, b in combinations(parts, 2):
                if cls.geometry[a][2].overlap(cls.geometry[b][2]):
                    cls.contacts[a].add(b)
                    cls.contacts[b].add(a)
        cls.paint_names = paints

    def test_pivots_and_budget(self):
        self.assertEqual(self.displays.keys(), LIMITS.keys())
        self.assertTrue(all(name.startswith("Coffee") for name in self.paint_names))
        self.assertLessEqual(len(self.paint_names), 45)
        self.assertLess(sum(im.width*im.height for im in self.prints.values()), 400000)
        for name, parts in self.displays.items():
            self.assertLess(sum(len(self.geometry[o][1]) for o in parts), 12000, name)
            for axis, limit in enumerate(LIMITS[name]):
                bounds = [point[axis] for obj in parts for point in self.geometry[obj][0]]
                self.assertAlmostEqual(min(bounds) if axis == 2 else min(bounds)+max(bounds),
                                       0., places=4, msg=name)
                self.assertAlmostEqual(max(bounds)-min(bounds), limit, delta=.01, msg=name)

    def test_sealed_geometry(self):
        import bmesh
        from mathutils.bvhtree import BVHTree
        for obj, (pts, faces, _) in self.geometry.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(obj.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), obj.name)
                self.assertGreater(bm.calc_volume(signed=True), 0., obj.name)
            finally:
                bm.free()
            self.assertGreater(min(t.area for t in obj.data.loop_triangles), 1.e-6, obj.name)
            tree = BVHTree.FromPolygons(pts, faces, all_triangles=True)
            self.assertFalse(any(set(faces[i]).isdisjoint(faces[j])
                                 for i, j in tree.overlap(tree)), obj.name)

    def test_every_piece_has_a_path_to_the_counter(self):
        for parts in self.displays.values():
            anchored = {o for o in parts if min(v.z for v in self.geometry[o][0]) < .0001}
            queue = list(anchored)
            while queue:
                node = queue.pop()
                queue.extend(self.contacts[node] - anchored)
                anchored.update(self.contacts[node])
            self.assertEqual(set(parts), anchored)

    def test_working_clearance(self):
        # Geometric clearance only. Static props provide no gameplay actions.
        machine = self.displays["EspressoMachine"]
        counts = Counter(map(part, machine))
        self.assertEqual(counts["Portafilter"], 2)
        self.assertEqual(counts["Steam arm"], 2)
        self.assertEqual(counts["Brew switch"], 6)
        self.assertEqual(counts["Glazed coffee cup"], 3)
        group = [v.z for ob in machine if part(ob) == "Twin spout" for v in self.geometry[ob][0]]
        bars = [v.z for ob in machine if part(ob) == "Tray bar" for v in self.geometry[ob][0]]
        self.assertGreater(min(group) - max(bars), 10.)
        for ob in machine:
            if part(ob) == "Steam arm":
                self.assertEqual(set(map(part, self.contacts[ob])),
                                 {"Wand joint", "Steam grip", "Steam nozzle"})
            if part(ob) == "Portafilter":
                self.assertEqual(list(map(part, self.contacts[ob])), ["Brew group"])

    def test_counter_items_and_mise_en_place(self):
        expectations = {
            'FlatWhites': {"Glazed coffee cup": {"Porcelain saucer", "Cup ear"},
                           "Spoon bowl": {"Porcelain saucer", "Teaspoon"}},
            'EspressoMachine': {"Glazed coffee cup": {"Cup warmer", "Cup ear"}},
            'CoffeeGrinder': {"Hopper lid": {"Smoked bean hopper"}},
            'CoffeeCaddy': {key: {"Caddy base"} for key in
                            ("Sleeved takeaway cups", "Birch stirrer", "Snap lids", "Sugar packet")}
        }
        for name, table in expectations.items():
            for key, wanted in table.items():
                objects = [o for o in self.displays[name] if part(o) == key]
                self.assertTrue(objects, key)
                for ob in objects:
                    self.assertEqual(Counter(map(part, self.contacts[ob])), Counter(wanted), ob.name)

    def test_counter_shelf_clearance(self):
        """Catch short headroom against the triangulated delivered rack."""
        from mathutils.bvhtree import BVHTree
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / 'Tools' / 'Storefronts'))
        import geometry
        meshes, _ = geometry.catalogue('Fittings')
        rack = meshes['MarketRack']
        target = BVHTree.FromPolygons([(-x, y, z) for x, y, z in rack.vertices],
                                      rack.faces, all_triangles=True)
        for name, x, y in (('EspressoMachine', -17., -1.5), ('CoffeeGrinder', 26., -6.),
                           ('CoffeeCaddy', -24., -7.), ('FlatWhites', 20., -7.)):
            points, triangles = [], []
            for obj in self.displays[name]:
                vertices, faces, _ = self.geometry[obj]
                triangles.extend(tuple(len(points)+i for i in face) for face in faces)
                points.extend(vertices)

            def touches(z):
                probe = [(px+x, py+y, pz+z) for px, py, pz in points]
                return bool(BVHTree.FromPolygons(probe, triangles, all_triangles=True).overlap(target))

            for shelf in (13.39606, 63.96775, 114.60330, 165.22469):
                # Last bay has only 45.94 cm of headroom for a 46.14 cm grinder.
                blocked = name == 'CoffeeGrinder' and shelf == 165.22469
                self.assertEqual(touches(shelf+.015), blocked, (name, shelf))
                if not blocked:
                    self.assertTrue(touches(shelf-.015), (name, shelf))

    def test_artwork_faces(self):
        used = set()
        for ob in self.geometry:
            mesh = ob.data
            for f in mesh.polygons:
                name = mesh.materials[f.material_index].name
                if name not in self.prints:
                    continue
                used.add(name)
                coords = [mesh.uv_layers.active.data[i].uv for i in f.loop_indices]
                self.assertTrue(all(0 <= p.x <= 1 and 0 <= p.y <= 1 for p in coords), name)
                self.assertGreater(max(c.x for c in coords)-min(c.x for c in coords), .001)
                self.assertGreater(max(c.y for c in coords)-min(c.y for c in coords), .001)
                if name in ("CoffeeBadge", "CoffeeWhite", "CoffeeBrown"):
                    self.assertLess(f.normal.y, -.9999)
                    for li, uv in zip(f.loop_indices, coords):
                        p = mesh.vertices[mesh.loops[li].vertex_index].co
                        self.assertGreater((uv.x-.5)*p.x, 0.)
                        self.assertGreater((uv.y-.5)*p.z, 0.)
                if name in ("CoffeeGauge", "CoffeeHeart", "CoffeeFrond"):
                    normal = ob.matrix_world.to_3x3() @ f.normal
                    self.assertGreater(-normal.y if name == "CoffeeGauge" else normal.z, .9999)
        self.assertEqual(used, set(self.prints))
        self.assertEqual(len(used), 8)


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(CoffeeTests)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Coffee prop validation failed")
