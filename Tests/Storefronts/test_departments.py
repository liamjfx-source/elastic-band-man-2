"""Secondary shelf fit and standing positions are measured from the real room frame."""
from dataclasses import replace
import math
from pathlib import Path
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts"))
from departments import departments
from displays import pieces
from fit import Body, along, discover, envelopes, project
from geometry import read_groups
from native_assets import ORIGINAL, FRESH
from rehearsal import old_terrace
from surfaces import SurfaceDB


class InteriorDepartments(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock, _ = read_groups(ORIGINAL+FRESH)

    def solve(self, yaw=0, mobile=False, floor=True, clear=lambda p: True, blocked=()):
        bodies = old_terrace(54713., -67924., 50., yaw)
        room = discover(bodies)[0][0]
        db = SurfaceDB(lambda _: [], [room.floor.key], lambda *_: floor)
        return room, departments(room, bodies+list(blocked), self.stock, db, [], clear, mobile)

    def test_approaches_have_room_after_rotation(self):
        for angle in (0., 90., 180., 270.):
            room, (rows, points, notes) = self.solve(yaw=angle)
            self.assertEqual(notes, [])
            self.assertEqual([r.preset for r in rows], ["ColdDrinks", "Pantry", "Harvest", "FreshFlowers"])
            self.assertEqual(len(points), len(rows)*2)
            occupied = [envelopes(r.preset, self.stock, r.pos, r.yaw) for r in rows]
            for i, (b, r) in enumerate(zip(occupied, rows)):
                self.assertTrue(room.floor.contains_xy(b, 10.))
                self.assertFalse(room.lane().overlaps(b, 4.))
                self.assertEqual(r.pos[2], room.floor.top)
                for pt in points[2*i:2*i+2]:
                    w, d = b.size(r.yaw)
                    dx, dy = project(pt, r.pos, r.yaw)
                    self.assertLess(abs(dx), w/2)
                    self.assertAlmostEqual(-dy-d/2, 65., places=3)
                    for other in occupied:
                        self.assertTrue(any(abs(pt[j]-other.center[j]) > other.extent[j]+38
                                            for j in (0, 1)))

    def test_reduced_and_unproven_space_do_not_stage(self):
        for opts in ({"mobile": True}, {"floor": False}, {"clear": lambda p: False}):
            _, (rows, points, _) = self.solve(**opts)
            self.assertEqual(rows, [])
            self.assertEqual(points, [])

    def test_staff_already_at_cabinet_take_priority(self):
        room, (rows, points, _) = self.solve()
        reserved = Body("t", "Till customer", points[0], (20., 20., 90.), kind="protected")
        _, (changed, revised, _) = self.solve(blocked=[reserved])
        self.assertFalse(any(math.dist(x.pos, rows[0].pos) < 1 for x in changed))
        self.assertFalse(any(math.dist(x, points[0]) < 60. for x in revised))

    def test_untagged_rooms_do_not_get_new_departments(self):
        room, _ = self.solve()
        alternate = replace(room, floor=replace(room.floor, tags=()))
        self.assertEqual(departments(alternate, [], self.stock, None, [], None, False), ([], [], []))

    def test_drink_count_and_shelf_distribution(self):
        items = pieces("ColdDrinks")[1:]
        counts = {"DairyDrinks": 28, "MineralWater": 24, "OrchardJuices": 28}
        self.assertEqual(sum(counts[p.asset] for p in items), 212)
        for level in (35, 77, 119, 161):
            self.assertEqual({p.right for p in items if p.up == level}, {-37., 37.})
            self.assertEqual(len({p.asset for p in items if p.up == level}), 2)


if __name__ == "__main__":
    unittest.main()
