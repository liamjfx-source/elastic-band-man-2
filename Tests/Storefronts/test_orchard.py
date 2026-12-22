"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P this_file.py"""
from itertools import combinations
from pathlib import Path
import sys
import unittest


class ProduceTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Blender is required") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import orchard
        cls.assets = orchard.build()
        bpy.context.view_layer.update()
        cls.crates = {}
        for name, objects in cls.assets.items():
            parts = []
            for obj in objects:
                verts = [obj.matrix_world @ v.co for v in obj.data.vertices]
                obj.data.calc_loop_triangles()
                faces = [list(f.vertices) for f in obj.data.loop_triangles]
                parts.append((obj.name, verts, faces, BVHTree.FromPolygons(verts, faces)))
            cls.crates[name] = parts

    def test_watertight_and_outward(self):
        import bmesh
        for objects in self.assets.values():
            for obj in objects:
                bm = bmesh.new()
                try:
                    bm.from_mesh(obj.data)
                    self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges),
                                    obj.name)
                    self.assertGreater(bm.calc_volume(signed=True), 0., obj.name)
                finally:
                    bm.free()
                for tri in obj.data.loop_triangles:
                    self.assertGreater(tri.area, 1.e-6, obj.name)
                    # Reject inverted corners on nonplanar quads after triangulation.
                    self.assertGreater(tri.normal.dot(obj.data.polygons[tri.polygon_index].normal),
                                       0., obj.name)

    def test_connected_to_shelf(self):
        from mathutils.bvhtree import BVHTree
        for name, parts in self.crates.items():
            loose, stack = {}, []
            for part, pts, faces, _ in parts:
                component = BVHTree.FromPolygons(pts, faces, epsilon=.001)
                if min(p.z for p in pts) <= .001:
                    stack.append(component)
                else:
                    # The loft solver returns the first clear height. A
                    # hundredth of a millimetre down must make contact.
                    if part.split(".")[0] == name.removeprefix("Orchard"):
                        down = [(p.x, p.y, p.z-.001) for p in pts]
                        loose[part] = component, BVHTree.FromPolygons(down, faces)
                    else:
                        loose[part] = component, component
            while stack:
                support = stack.pop()
                for key, (_, item) in list(loose.items()):
                    if support.overlap(item):
                        stack.append(loose.pop(key)[0])
            self.assertEqual(list(loose), [], name)

    def test_composition_and_pivot(self):
        counts = {"Apples": 27, "Pears": 19, "Carrots": 18, "Oranges": 27}
        self.assertEqual(set(self.crates), {"Orchard"+c for c in counts} | {"OrchardHerbs"})
        for crop, count in counts.items():
            parts = self.crates["Orchard"+crop]
            names = [name.split(".")[0] for name, *_ in parts]
            self.assertEqual(names.count(crop), count)
            self.assertEqual(names.count("Chalk ticket"), 1)
            self.assertEqual(names.count("Handhold"), 2)
            self.assertLess(sum(len(f)-2 for _, _, fs, _ in parts for f in fs), 9000)
            for axis, limit in enumerate((47, 33, 20)):
                values = [p[axis] for _, vs, _, _ in parts for p in vs]
                self.assertLess(max(values)-min(values), limit)
                self.assertAlmostEqual(min(values) if axis == 2 else max(values)+min(values),
                                       0., places=4)

    def test_seated_and_clear(self):
        from mathutils.bvhtree import BVHTree
        for name, parts in self.crates.items():
            if name == "OrchardHerbs":
                continue
            crop = name.removeprefix("Orchard")
            bodies = [p for p in parts if p[0].split(".")[0] == crop]
            shelf = [p for p in parts if p[0].startswith("Tray floor")]
            # The assembly is in laying order. Dropping each piece by 0.2 mm
            # must strike an existing support. It should clear all other fruit.
            for body, pts, faces, tree in bodies:
                shifted = BVHTree.FromPolygons([(p.x, p.y, p.z-.02) for p in pts], faces)
                self.assertTrue(any(shifted.overlap(s) for _, _, _, s in shelf), body)
                shelf.append((body, pts, faces, tree))
            for (a, _, _, one), (b, _, _, two) in combinations(bodies, 2):
                self.assertFalse(one.overlap(two), f"{a} against {b}")
            for block, _, _, solid in parts:
                if block.split(".")[0] in {crop, "Stalk", "Calyx", "Tray floor"}:
                    continue
                for body, _, _, tree in bodies:
                    self.assertFalse(tree.overlap(solid), f"{body} against {block}")

    def test_herb_tray(self):
        parts = self.crates["OrchardHerbs"]
        pots = [p for p in parts if p[0].startswith("Terracotta")]
        tags = [p for p in parts if p[0].startswith(("Herb name", "Plant label"))]
        self.assertEqual(len(pots), 3)
        self.assertEqual(len(tags), 6)
        self.assertLess(sum(len(f)-2 for _, _, fs, _ in parts for f in fs), 9000)
        for axis, limit in enumerate((31.5, 30, 33)):
            values = [p[axis] for _, vs, _, _ in parts for p in vs]
            self.assertLess(max(values)-min(values), limit)
            self.assertAlmostEqual(min(values) if axis == 2 else max(values)+min(values),
                                   0., places=4)
        for _, verts, _, _ in pots:
            self.assertAlmostEqual(min(v.z for v in verts), .6, places=4)
        for (_, _, _, a), (_, _, _, b) in combinations(pots, 2):
            self.assertFalse(a.overlap(b))
        for label, _, _, tag in tags:
            for name, _, _, leaf in parts:
                if not name.startswith(("Herb name", "Plant label", "Bamboo stake")):
                    self.assertFalse(tag.overlap(leaf), f"{label} against {name}")


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(ProduceTests)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Produce validation failed")
