"""Check finished export triangles after conversion to the native basis."""
from itertools import combinations
import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts"))
import geometry
import displays


def placed(g, item, dz=0., dy=0.):
    from mathutils.bvhtree import BVHTree
    a = math.radians(-item.angle)
    s, c = math.sin(a), math.cos(a)
    pts = [(c*x-s*y-item.right, s*x+c*y+item.back+dy, z+item.up+dz) for x, y, z in g.vertices]
    return BVHTree.FromPolygons(pts, g.faces, all_triangles=True)


class DisplayTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        try:
            from mathutils.bvhtree import BVHTree
        except ImportError as exc:
            raise unittest.SkipTest("Run in Blender") from exc
        cls.stock = {}
        for group in sorted(geometry.READY.glob("*.json")):
            cls.stock.update(geometry.catalogue(group.stem)[0])

    def test_shelf_contact(self):
        for key, parts in displays.ORDER.items():
            rack = placed(self.stock[parts[0].asset], parts[0])
            for i, item in enumerate(parts[1:], 1):
                if i == 2 and parts[0].asset in displays.BAY_BASES:
                    rack = placed(self.stock[parts[1].asset], parts[1])
                geo = self.stock[item.asset]
                with self.subTest(group=key, stock=item):
                    # Move 0.2 mm either side of contact. A missing shelf or
                    # side-wall intrusion fails one of the two assertions.
                    if item.asset in {"RiversideMenu", "LarchMenu"}:
                        self.assertFalse(rack.overlap(placed(geo, item, dy=-.02)))
                        self.assertTrue(rack.overlap(placed(geo, item, dy=.02)))
                    else:
                        self.assertFalse(rack.overlap(placed(geo, item, .02)))
                        self.assertTrue(rack.overlap(placed(geo, item, -.02)))

    def test_separation(self):
        for key, parts in displays.ORDER.items():
            first_product = 2 if parts[0].asset in displays.BAY_BASES else 1
            geos = [(p, placed(self.stock[p.asset], p)) for p in parts[first_product:]]
            for (p, a), (q, b) in combinations(geos, 2):
                self.assertFalse(a.overlap(b), (key, p, q))

    def test_no_overhang(self):
        for name, parts in displays.ORDER.items():
            w, d, h = displays.dimensions(name, self.stock)
            self.assertLessEqual(w, self.stock[parts[0].asset].size[0] + .01, name)
            self.assertLessEqual(d, self.stock[parts[0].asset].size[1] + .01, name)
            self.assertLess(h, 250)


if __name__ == "__main__":
    suite = unittest.defaultTestLoader.loadTestsFromTestCase(DisplayTests)
    if not unittest.TextTestRunner(verbosity=2).run(suite).wasSuccessful():
        raise RuntimeError("Display test failed")
