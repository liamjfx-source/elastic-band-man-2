"""Rotate the complete 013D shop, and reject unsupported finishing work."""
from dataclasses import replace
from itertools import combinations
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts"))
from fit import Body, CUBE, along, discover, envelopes, plan, project
from geometry import read_groups
from high_street import recognise
from native_assets import FRESH, ORIGINAL
from rehearsal import handover, old_terrace
from shopfront import measured
from surfaces import SurfaceDB
from trade_trim import ends, line_walls, surrounds


class TrimTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock, _ = read_groups(ORIGINAL+FRESH)
        cls.db = SurfaceDB(lambda b: [], {"shop.floor"}, lambda *_: True)

    def test_till_ends_touch_the_short_sides_only(self):
        for yaw in (0, 90, 180, 270):
            bodies = old_terrace(34567., 123456., 567., yaw)
            room = discover(bodies)[0][0]
            props = ends(room, bodies, self.stock, self.db, [])
            self.assertEqual([p.preset for p in props], ["TerraceDeliveryEnd", "TerraceDrawerEnd"])
            till = next(b for b in bodies if b.key == "shop.counter")
            for item in props:
                area = envelopes(item.preset, self.stock, item.pos, item.yaw)
                self.assertFalse(till.overlaps(area))
                self.assertAlmostEqual(area.bottom, till.bottom)
                self.assertAlmostEqual(project(area.center, till.center, item.yaw)[1]
                                       + area.size(item.yaw)[1]/2, -202.5, places=3)
                self.assertFalse(area.overlaps(room.lane()))
            shifted = replace(till, center=along(till.center, room.yaw, up=3.))
            self.assertFalse(ends(replace(room, fixtures=(shifted,)), bodies, self.stock, self.db, []))
            blocker = replace(till, key="QueuePost", center=props[0].pos, extent=(10., 10., 50.))
            self.assertEqual([p.preset for p in ends(room, bodies+[blocker], self.stock, self.db, [])],
                             ["TerraceDrawerEnd"])

    def test_wall_lining_stops_at_corners(self):
        for yaw in (0, 90, 180, 270):
            bodies = old_terrace(34567., 123456., 567., yaw)
            room = discover(bodies)[0][0]
            walls = {b.key: b for b in bodies}
            strips = line_walls(room, bodies, self.stock, self.db, [])
            self.assertEqual(len(strips), 19)
            self.assertEqual({p.support for p in strips}, {"shop.rear", "shop.left", "shop.right"})
            bounds = []
            for p in strips:
                area = envelopes(p.preset, self.stock, p.pos, p.yaw)
                wall = walls[p.support]
                self.assertTrue(room.floor.contains_xy(area, 1.))
                self.assertAlmostEqual(area.bottom, room.floor.top, places=3)
                self.assertAlmostEqual(project(p.pos, wall.center, p.yaw)[1]+area.size(p.yaw)[1]/2,
                                       -wall.size(p.yaw)[1]/2, places=4)
                bounds.append(area)
            self.assertFalse(any(a.overlaps(b, -.01) for a, b in combinations(bounds, 2)))

    def test_sash_sits_on_sill_and_matches_display(self):
        for yaw in (0, 90, 180, 270):
            bodies = old_terrace(17342., 59563., 310., yaw)
            room = discover(bodies)[0][0]
            bays = measured(room, bodies, lambda *_: True)
            rows = plan([room], bodies, self.stock, self.db, windows={w.pane for w in bays})[0]
            panels = surrounds(room, bodies, self.stock, self.db, rows, bays)
            self.assertEqual([p.preset for p in panels], ["HarvestSash", "BreadSash"])
            actual = {b.key: b for b in bodies}
            for trim, window in zip(panels, bays):
                sill = actual[trim.support]
                area = envelopes(trim.preset, self.stock, trim.pos, trim.yaw)
                self.assertAlmostEqual(area.bottom, sill.top, places=4)
                self.assertTrue(sill.contains_xy(area, 1.))
                self.assertFalse(area.overlaps(actual[window.pane]))
                self.assertFalse(area.overlaps(room.lane()))
            for planned, windows in [([], bays), (rows, []), (rows, bays[:1])]:
                self.assertFalse(surrounds(room, bodies, self.stock, self.db, planned, windows))
            obstacle = Body("shutter", "Shutter", panels[0].pos, (43, 43, 90), kind="protected")
            self.assertEqual(len(surrounds(room, bodies+[obstacle], self.stock, self.db, rows, bays)), 1)

    def test_lining_rejects_doors_and_stops_at_equipment(self):
        bodies = handover(self.stock)
        room = recognise(bodies, self.stock)[1]
        wall = next(b for b in bodies if b.key == "Riverside Coffee rear wall")
        strips = line_walls(room, bodies, self.stock, self.db, [])
        self.assertEqual(len(strips), 4)
        for title in ("Window wall", "Door panel", "Rear shutter"):
            changed = [replace(b, label=title) if b == wall else b for b in bodies]
            self.assertFalse(line_walls(room, changed, self.stock, self.db, []))
        equipment = Body("c", "Cabinet", strips[0].pos, (12., 15., 50.), mesh=CUBE)
        self.assertEqual(len(line_walls(room, bodies+[equipment], self.stock, self.db, [])), 3)
        self.assertFalse(line_walls(room, bodies, self.stock, self.db, [], mobile=True))


if __name__ == "__main__":
    unittest.main()
