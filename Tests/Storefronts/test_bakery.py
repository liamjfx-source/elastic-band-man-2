"""Run with blender -b -t 1 --factory-startup --python-exit-code 1 -P this_file.py"""
from itertools import combinations
from pathlib import Path
import sys
import unittest


# Count individual products separately from their toppings and packaging.
PRODUCTS = {
    "SourdoughBoard": ("Hand scored loaf", "Ash board", 4, (46, 32.1, 12)),
    "ButterCroissants": ("Laminated croissant", "Greaseproof liner", 9, (44, 32, 6)),
    "CherryBakewells": ("Cherry Bakewell", "Gilded high tea plate", 13, (32, 32, 31)),
    "BaguetteBasket": ("Cuffed kraft sleeve", "Basket floor", 8, (36.61, 25.35, 43)),
}


class BakeryTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            import bpy
            from mathutils.bvhtree import BVHTree
        except ModuleNotFoundError as exc:
            raise unittest.SkipTest("Blender is required") from exc
        sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Art" / "Storefronts"))
        import bakery
        import kit
        cls.assets = bakery.build()
        cls.prints = {name: spec[-1] for name, spec in kit.PAINTS.items()
                      if name.startswith("Bake") and spec[-1] is not None}
        bpy.context.view_layer.update()
        cls.geom = {}
        for objects in cls.assets.values():
            for ob in objects:
                points = [ob.matrix_world @ v.co for v in ob.data.vertices]
                # Match the exported diagonal of each non-planar crest quad.
                ob.data.calc_loop_triangles()
                faces = [list(f.vertices) for f in ob.data.loop_triangles]
                cls.geom[ob] = (points, faces, BVHTree.FromPolygons(points, faces))

    def test_display_extents_and_budget(self):
        self.assertEqual(self.assets.keys(), PRODUCTS.keys())
        for name, objects in self.assets.items():
            for axis, maximum in enumerate(PRODUCTS[name][-1]):
                values = [v[axis] for ob in objects for v in self.geom[ob][0]]
                self.assertLessEqual(max(values)-min(values), maximum+.0001, name)
                self.assertAlmostEqual(min(values) if axis == 2 else max(values)+min(values),
                                       0., places=4, msg=name)
            self.assertLess(sum(len(f)-2 for ob in objects for f in self.geom[ob][1]), 12000, name)

    def test_solid_outward_faces(self):
        import bmesh
        for ob, (_, faces, tree) in self.geom.items():
            bm = bmesh.new()
            try:
                bm.from_mesh(ob.data)
                self.assertTrue(all(e.is_manifold and e.is_contiguous for e in bm.edges), ob.name)
                self.assertGreater(bm.calc_volume(signed=True), 0., ob.name)
            finally:
                bm.free()
            ob.data.calc_loop_triangles()
            self.assertGreater(min(t.area for t in ob.data.loop_triangles), 1.e-6, ob.name)
            self.assertFalse(any(set(faces[i]).isdisjoint(faces[j]) for i, j in tree.overlap(tree)),
                             ob.name)

    def test_seated_and_separated(self):
        from mathutils.bvhtree import BVHTree
        for name, (prefix, deck, count, _) in PRODUCTS.items():
            products = [o for o in self.assets[name] if o.name.startswith(prefix)]
            bases = [self.geom[o][2] for o in self.assets[name] if o.name.startswith(deck)]
            self.assertEqual(len(products), count, name)
            for ob in products:
                vertices, faces, _ = self.geom[ob]
                # A shift of 0.2 mm down must hit the intended shelf or plate.
                down = BVHTree.FromPolygons([(p.x, p.y, p.z-.02) for p in vertices], faces)
                self.assertTrue(any(down.overlap(base) for base in bases), ob.name)
            if name == "BaguetteBasket":
                products = [o for o in self.assets[name] if o.name.startswith("Demi baguette")]
                self.assertEqual(len(products), count)
            for a, b in combinations(products, 2):
                self.assertFalse(self.geom[a][2].overlap(self.geom[b][2]), (a.name, b.name))

    def test_all_pieces_connected_to_counter(self):
        # Include packaging, fasteners, handles, toppings and the plaque.
        from mathutils.bvhtree import BVHTree
        for objects in self.assets.values():
            grounded, trees = set(), {}
            for ob in objects:
                vertices, faces, _ = self.geom[ob]
                trees[ob] = BVHTree.FromPolygons(vertices, faces, epsilon=.001)
                if min(v.z for v in vertices) < .001:
                    grounded.add(ob)
            seen = set()
            while grounded - seen:
                a = next(iter(grounded - seen))
                seen.add(a)
                for b in trees.keys() - grounded:
                    if trees[a].overlap(trees[b]):
                        grounded.add(b)
            self.assertFalse(trees.keys() - grounded)

    def test_food_clear_of_rails_and_stand(self):
        allowed = {"Hand scored loaf": ("Ash board", "Seeded crown"),
                   "Laminated croissant": ("Greaseproof liner",),
                   "Cherry Bakewell": ("Gilded high tea plate", "Glacé cherry"),
                   "Cuffed kraft sleeve": ("Basket floor", "Demi baguette"),
                   "Demi baguette": ("Cuffed kraft sleeve",)}
        for objects in self.assets.values():
            for ob in objects:
                key = ob.name.split(".")[0]
                if key in allowed:
                    for other in objects:
                        if ob == other or other.name.startswith(allowed[key]):
                            continue
                        self.assertFalse(self.geom[ob][2].overlap(self.geom[other][2]),
                                         (ob.name, other.name))
                elif key == "Seeded crown":
                    overlaps = [i for loaf in objects if loaf.name.startswith("Hand scored loaf")
                                for i, _ in self.geom[ob][2].overlap(self.geom[loaf][2])]
                    # Each seed is an individual eight-face shell.
                    self.assertEqual({i // 8 for i in overlaps}, set(range(60)))

    def test_oven_wrap_and_seal(self):
        self.assertLess(sum(im.width*im.height for im in self.prints.values()), 175000)
        used = set()
        for ob in self.geom:
            mesh = ob.data
            for f in mesh.polygons:
                paint = mesh.materials[f.material_index].name
                if paint not in self.prints:
                    continue
                used.add(paint)
                uv = [mesh.uv_layers.active.data[i].uv for i in f.loop_indices]
                self.assertTrue(all(0 <= p.x <= 1 and 0 <= p.y <= 1 for p in uv), paint)
                if paint == "BakeSeal":
                    self.assertLess(f.normal.y, -.99)
                    for i, p in zip(f.loop_indices, uv, strict=True):
                        v = mesh.vertices[mesh.loops[i].vertex_index].co
                        self.assertGreater((p.x-.5)*v.x, 0.)
                        self.assertGreater((p.y-.5)*v.z, 0.)
        self.assertEqual(used, set(self.prints))


if __name__ == "__main__":
    tests = unittest.defaultTestLoader.loadTestsFromTestCase(BakeryTests)
    if not unittest.TextTestRunner(verbosity=2).run(tests).wasSuccessful():
        raise RuntimeError("Bakery validation failed")
