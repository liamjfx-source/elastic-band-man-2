"""Fit to actual checked-in shop actors and to deliberately obstructed surveys."""
import math
from dataclasses import replace
from pathlib import Path
import runpy
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "Tools" / "Storefronts"), str(ROOT / "Content" / "Python")]
from woodland_013c.geometry import Anchor, LAYOUT_DIR
from woodland_013d.visuals import MESHES, plan as visual_plan
from fit import Body, INSTALLED, discover, envelopes, plan
from surfaces import SurfaceDB, Tri, covered
from geometry import read_groups
from displays import RACK


def old_terrace(x=0., y=0., z=0., yaw=0.):
    layout = runpy.run_path(str(LAYOUT_DIR / "validate_layout.py"))
    data = layout["read"](LAYOUT_DIR / "starter_layout.json")
    props = visual_plan(data, layout["validate"], Anchor((x, y, z), yaw)).props
    out = []
    for p in props:
        if not p.key.startswith("shop."):
            continue
        a, b, c = (k*.5 for k in p.size)
        dims = (b, a, c) if round(p.yaw/90) % 2 else (a, b, c)
        out.append(Body(p.key, p.key, p.pos, dims, ("EBM_VISUAL="+p.key,),
                        MESHES[p.mesh], p.yaw, p.roll == 0))
    return out


def deck(x, y, z, w, d):
    a, b, c, e = ((x+u*w*.5, y+v*d*.5, z) for u, v in [(-1, -1), (1, -1), (1, 1), (-1, 1)])
    return [Tri.make((a, c, b)), Tri.make((a, e, c))]


class SurveyTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock, _ = read_groups(("Fittings", "Stock", "Service"))
        cls.bodies = old_terrace()
        cls.room = discover(cls.bodies)[0][0]

    def solve(self, bodies, read=lambda b: [], check=lambda b, a: True, mobile=False):
        rooms, _ = discover(bodies)
        db = SurfaceDB(read, (r.floor.key for r in rooms), check)
        return plan(rooms, bodies, self.stock, db, mobile)[0]

    def test_actual_old_terrace(self):
        rows = self.solve(self.bodies)
        self.assertEqual(self.room.name, "OldTerrace")
        self.assertEqual(len(self.room.fixtures), 4)
        self.assertEqual({p.support for p in rows},
                         {"shop.counter", "shop.floor", "shop.shelf.0", "shop.shelf.1", "shop.shelf.2"})
        self.assertEqual(sum(p.support == "shop.floor" for p in rows), 2)
        self.assertEqual(len({key for r in rows for key, *_ in r.actors()}),
                         sum(len(list(r.actors())) for r in rows))
        occupied = []
        for p in rows:
            area = envelopes(p.preset, self.stock, p.pos, p.yaw)
            self.assertFalse(area.overlaps(self.room.lane()))
            self.assertTrue(self.room.floor.contains_xy(area, 12.))
            self.assertFalse(any(area.overlaps(b) for b in occupied))
            occupied.append(area)

    def test_shift_and_rotation(self):
        origin = self.solve(self.bodies)
        for angle in (90., 180., 270.):
            transformed = self.solve(old_terrace(24500, -12200, 310, angle))
            self.assertEqual([p.preset for p in transformed], [p.preset for p in origin])
            c, s = round(math.cos(math.radians(angle))), round(math.sin(math.radians(angle)))
            for item, after in zip(origin, transformed):
                for (_, _, (x, y, z), a), (_, _, actual, b) in zip(item.actors(), after.actors()):
                    expected = (c*x-s*y+24500, s*x+c*y-12200, z+310)
                    self.assertLess(math.dist(expected, actual), .01)
                    self.assertEqual((a+angle-b) % 360, 0)

    def test_stock_distribution(self):
        rows = self.solve(self.bodies)
        for i in range(3):
            shelf = [p for p in rows if p.support == f"shop.shelf.{i}"]
            self.assertEqual(len(shelf), 4)
            self.assertGreater(max(p.pos[0] for p in shelf)-min(p.pos[0] for p in shelf), 145)
        counter = {p.preset: p for p in rows if p.support == "shop.counter"}
        self.assertLess(math.dist(counter["CounterTill"].pos, counter["CardReader"].pos), 38.)
        self.assertEqual(len({p.preset for p in rows}), len(rows))

    def test_native_displays_are_preserved(self):
        for tag in ("EBM_ASTRA_STOREFRONT", "EBM_ASTRA_STOREFRONT_COLLISION",
                    "EBM_SHOP_DRESSING"):
            display = Body("old", "Visual", (17310, 765, 50), (60, 42, 50), (tag,))
            rooms, errors = discover(self.bodies+[display])
            self.assertEqual(rooms, [])
            self.assertIn("Already dressed", errors["OldTerrace"])
            self.assertEqual(self.solve(self.bodies+[replace(display, center=(0, 0, 50))]),
                             self.solve(self.bodies))

    def test_not_a_shop_by_substring(self):
        sign = Body("label", "CornerMarket sign", (200., 300., 100.), (20., 8., 20.))
        self.assertEqual(self.solve([sign]), [])
        duplicate = replace(self.room.floor, key="ambiguous")
        self.assertEqual(self.solve(self.bodies + [duplicate]), [])
        with self.assertRaises(ValueError):
            discover(self.bodies, {"LarchBakery": {"floor": "shop.floor", "entry": "shop.shelf.0"}})

    def test_occupied_fixture_and_entrance(self):
        blocker = Body("existing", "Staff and equipment", (18290, 1440, 175), (104, 211, 78))
        result = self.solve(self.bodies + [blocker])
        self.assertFalse([p for p in result if p.support == "shop.counter"])
        self.assertGreater(len(result), 0)
        blocked = Body("window", "Window people", (17780, 730, 110), (790, 180, 110), kind="protected")
        result = self.solve(self.bodies + [blocked])
        for row in result:
            if row.support == "shop.floor":
                self.assertGreater(row.pos[1], 1000)

    def test_opaque_and_open_shopfronts(self):
        self.assertEqual([p.yaw for p in self.solve(self.bodies) if p.support == "shop.floor"],
                         [-180, -180])
        db = SurfaceDB(lambda b: [], {"shop.floor"}, lambda *a: True)
        panes = {b.key: b for b in self.bodies if b.key.startswith("shop.pane")}
        rows, _ = plan([self.room], self.bodies, self.stock, db, windows=panes)
        windows = [p for p in rows if p.support == "shop.floor"]
        self.assertEqual([p.yaw for p in windows], [0, 0])
        for pane in panes.values():
            self.assertEqual(sum(abs(p.pos[0]-pane.center[0]) < 12 for p in windows), 1)

    def test_mobile_and_missing_collision(self):
        stock_only = self.solve(self.bodies, check=lambda *a: False)
        self.assertFalse(any(p.support == "shop.floor" for p in stock_only))
        lower = self.solve(self.bodies, mobile=True)
        self.assertEqual(sum(p.support == "shop.floor" for p in lower), 1)
        self.assertLess(len(lower), len(self.solve(self.bodies)))

    def test_existing_owned_market_fitting(self):
        obj = Body("owned", "Shop counter", (17400, 1250, 52), (140, 42, 52), (),
                   INSTALLED+"SM_Supermarket_Counter")
        self.assertFalse([p for p in self.solve(self.bodies+[obj]) if p.support == "owned"])
        result = self.solve(self.bodies+[obj], read=lambda b: deck(*obj.center[:2], obj.top, 280, 84))
        self.assertEqual(result[0].support, "owned")
        self.assertEqual(result[0].preset, "CounterTill")

    def test_combined_shelves(self):
        item = envelopes("TeaCaddies", self.stock, (0., 0., 100.), 0)
        good = deck(0, 0, 100, 60, 40)
        self.assertTrue(covered(good, item))
        self.assertFalse(covered(good+deck(0, 0, 112, 60, 40), item))
        self.assertFalse(covered(deck(-15, 0, 100, 20, 40)+deck(15, 0, 100, 20, 40), item))
        self.assertFalse(covered([replace(t, up=False) for t in good], item))

    def test_no_support_from_duplicate_faces_or_a_narrow_gap(self):
        item = envelopes("TeaCaddies", self.stock, (0., 0., 100.), 0)
        whole = deck(0., 0., 100., 60., 60.)
        self.assertFalse(covered(whole + whole, item))
        # A two-millimetre slit between the old point samples.
        split = deck(-9.5, 0, 100, 21, 40) + deck(10.6, 0, 100, 18.8, 40)
        self.assertFalse(covered(split, item))
        self.assertTrue(covered(whole + [Tri.make(((14, 30, 105), (30, 14, 105),
                                                  (30, 30, 105)))], item))
        self.assertFalse(covered(whole + [Tri.make(((14, 16, 105), (16, 14, 105),
                                                   (30, 30, 105)))], item))

    def test_exported_rack_support_at_world_scale(self):
        x, y, z = 175200., -83746., 2190.
        rack = self.stock["MarketRack"]
        points = [(x+a, y+b, z+c) for a, b, c in rack.vertices]
        mesh = [Tri.make(tuple(points[i] for i in face)) for face in rack.faces]
        for level in RACK:
            item = envelopes("JuiceCartons", self.stock, (x, y, z+level), 0)
            self.assertTrue(covered(mesh, item))
            self.assertFalse(covered(mesh, replace(item, center=(x+51, y, item.center[2]))))
            self.assertFalse(covered(mesh, replace(item, center=(x, y, item.center[2] + .3))))

    def test_missing_inverted_or_stale(self):
        with self.assertRaises(ValueError):
            replace(self.room.floor, center=(1., float("nan"), 0.))
        with self.assertRaises(ValueError):
            discover([*self.bodies, self.bodies[0]])
        bad = [replace(b, yaw=28.) if b.key == "shop.floor" else b for b in self.bodies]
        self.assertEqual(self.solve(bad), [])


if __name__ == "__main__":
    unittest.main()
