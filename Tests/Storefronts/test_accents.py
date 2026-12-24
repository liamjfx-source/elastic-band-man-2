"""Sight lines, non-box wall contact, fixture blocking and fallback checks."""
from dataclasses import replace
import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts"))
from displays import BAY_BASES
from fit import Body, along, discover, envelopes, project
from geometry import read_groups
from high_street import recognise
from native_assets import FRESH, ORIGINAL
from rehearsal import handover, mock_survey, old_terrace
from scene_plan import collision_box, compile_scene
from shopfront import measured
from surfaces import SurfaceDB, Tri
from wall_display import accents, supports_picture, wall_print


def quads(origin, yaw, lo, hi, y, bottom=132, top=258):
    # Clockwise from inside the shop. Each point is a real world coordinate.
    a, b, c, d = [along(origin, yaw, right, y, z) for right, z in
                  ((lo, bottom), (hi, bottom), (hi, top), (lo, top))]
    return [Tri.make((a, b, c)), Tri.make((a, c, d))]


class ShopAccents(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock, _ = read_groups(ORIGINAL+FRESH)
        cls.source = handover(cls.stock)
        cls.desktop = compile_scene(mock_survey(cls.stock), cls.stock, allow_windows=True)
        cls.items = {i["asset"]: i for i in cls.desktop.additions() if i["solid"]}

    def test_non_box_wall_check_requires_full_back(self):
        for yaw in (-90, 0, 90, 180):
            origin = (12800., -98123., 201.)
            panel = Body("p", "Shop rear wall", along(origin, yaw, 4., 160., 198.),
                         (201., 9., 108.), mesh="/Game/Test.Wall")
            full = quads(origin, yaw, -60., 60., 151.)
            left = quads(origin, yaw, -60., 34., 151.)
            slot = quads(origin, yaw, 34.5, 60., 151.)
            spike = quads(origin, yaw, -6., -3.2, 150.25)
            for mesh, ok in ((full, True), ([], False), (left+slot, False),
                             (full+spike, False), (full+full, False)):
                db = SurfaceDB(lambda _: mesh, [], None)
                self.assertEqual(supports_picture(db, panel, origin, yaw, 4., 151., 202.,
                                                 self.stock["AlpinePrint"].size), ok)

    def test_no_print_on_windows_doors_or_unsupported_walls(self):
        room = recognise(self.source, self.stock)[0]
        fixture = room.fixtures["BreadWindow"]
        origin = (*fixture.center[:2], fixture.bottom)
        wall = next(b for b in self.source if b.key == "Larch Bakery rear wall")
        db = SurfaceDB(lambda _: [], [], None)
        self.assertIsNotNone(wall_print(room, origin, [wall], [], self.stock, db))
        for bad in [replace(wall, label="Rear wall window"), replace(wall, tags=("EXIT_DOOR",)),
                    replace(wall, label="Rear shutter"), replace(wall, kind="protected"),
                    replace(wall, yaw=170), replace(wall, mesh=""), replace(wall, mesh="/Game/Test")]:
            self.assertIsNone(wall_print(room, origin, [bad], [], self.stock, db))

    def test_planter_centres_follow_pot_and_exclude_the_crown(self):
        for name, diameter, height in (("WindowFern", 29.2, 22.), ("CafeFicus", 42.4, 36.)):
            for turn in (0, 90, 180, -90):
                item = dict(self.items[name], yaw=turn)
                centre, size = collision_box(item, self.stock)
                x, y = project(centre, item["pos"], turn)
                contact = [(a+x, b-y) for a, b, c in self.stock[name].vertices if c < .01]
                self.assertGreater(len(contact), 8)
                for axis in zip(*contact):
                    self.assertAlmostEqual(min(axis)+max(axis), 0., places=4)
                self.assertLess(max(math.hypot(*t) for t in contact), diameter/2)
                self.assertEqual(size, (diameter, diameter, height))
                self.assertAlmostEqual(centre[2]-height/2, item["pos"][2], places=4)
                self.assertLess(max(size), min(self.stock[name].size))

    def test_raised_counter_blocks_up_to_its_deck(self):
        for bottom, counter in BAY_BASES.items():
            item = self.items[bottom]
            centre, size = collision_box(item, self.stock)
            self.assertAlmostEqual(centre[2]-size[2]/2, item["pos"][2], places=3)
            self.assertAlmostEqual(size[2], 36+self.stock[counter].size[2], places=3)
            self.assertGreater(size[0], self.stock[counter].size[0])
            self.assertGreater(size[1], self.stock[counter].size[1])
            raised = [it for it in self.desktop.additions() if it["asset"] == counter
                      and it["pos"][:2] == item["pos"][:2]]
            self.assertEqual(len(raised), 1)
            self.assertFalse(raised[0]["solid"])
            self.assertAlmostEqual(raised[0]["pos"][2], item["pos"][2]+36.)
        self.assertEqual(self.items["MorningStand"]["room"], "OldTerrace")
        with self.assertRaises(ValueError):
            collision_box(dict(self.items["MorningStand"], yaw=35), self.stock)

    def test_terrace_floor_pieces_avoid_route_after_rotation(self):
        for yaw in (0, 90, 180, 270):
            bodies = old_terrace(-47829., 54009., 314., yaw)
            room = discover(bodies)[0][0]
            db = SurfaceDB(lambda _: [], [room.floor.key], lambda *_: True)
            rows, notes = accents(room, bodies, self.stock, db, [], False)
            self.assertFalse(notes)
            self.assertEqual([r.preset for r in rows], ["TerracePrint", "MorningStand"])
            for row in rows:
                area = envelopes(row.preset, self.stock, row.pos, row.yaw)
                self.assertFalse(area.overlaps(room.lane(), 4.))
                self.assertTrue(room.floor.contains_xy(area, 1.))
                if row.preset == "MorningStand":
                    self.assertEqual(area.bottom, room.floor.top)
            db = SurfaceDB(lambda _: [], [room.floor.key], lambda *_: False)
            rows, notes = accents(room, bodies, self.stock, db, [], False)
            self.assertEqual([r.preset for r in rows], ["TerracePrint"])
            self.assertIn("MorningStand", notes[0])

    def test_no_bay_work_if_sill_mullion_or_glass_moves(self):
        original = old_terrace()
        room = discover(original)[0][0]
        for key in ("sill_left", "mullion_left", "pane_right"):
            changed = [replace(b, center=along(b.center, 0, back=3.5))
                       if b.key == "shop."+key else b for b in original]
            self.assertEqual(measured(room, changed, lambda *_: True), [])
            scene = mock_survey(self.stock)
            scene.bodies = self.source + changed
            result = compile_scene(scene, self.stock, allow_windows=True)
            self.assertFalse(result.panes)
            self.assertFalse({p["asset"] for p in result.additions()}.intersection(BAY_BASES))

    def test_reduced_uses_pictures_without_floor_accents(self):
        reduced = compile_scene(mock_survey(self.stock), self.stock, mobile=True)
        names = {i["asset"] for i in reduced.additions()}
        self.assertTrue({"TerracePrint", "AlpinePrint", "RiverPrint"} <= names)
        self.assertFalse(names & {"CafeFicus", "MorningStand", "WindowFern", *BAY_BASES})


if __name__ == "__main__":
    unittest.main()
