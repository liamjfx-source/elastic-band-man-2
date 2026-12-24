"""Native handover replay with deliberate failures. No Editor or licensed data."""
from dataclasses import replace
from pathlib import Path
import sys
import unittest

sys.path[:0] = [str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts")]
from fit import Body, discover, envelopes
from geometry import READY, read_groups
from high_street import (NEW, PROBES, dress_terrace, focus, furniture, recognise)
from rehearsal import handover, rehearsal_surfaces
from test_fit import old_terrace


class StreetTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock, _ = read_groups(p.stem for p in sorted(READY.glob("*.json")))
        cls.source = handover(cls.stock)
        cls.rooms = recognise(cls.source, cls.stock)
        cls.db = rehearsal_surfaces(cls.rooms, cls.stock)

    def test_prior_map_gates(self):
        self.assertEqual([len(r.previous) for r in self.rooms], [19, 6])
        self.assertEqual(sum(map(len, PROBES.values())), 10)
        base = self.rooms[0].fixtures["BreadWindow"]
        for variant in [[], [replace(base, tags=())], [replace(base, mesh="/Game/Other.BakeCounter")],
                        [replace(base, center=(840, 56785, 2260))], [replace(base, yaw=-90)],
                        [replace(base, tags=(NEW,))]]:
            with self.assertRaises(ValueError):
                recognise([a for a in self.source if a.key != base.key]+variant, self.stock)
        with self.assertRaises(ValueError):
            recognise(self.source+[base], self.stock)
        with self.assertRaises(ValueError):
            recognise([a for a in self.source if a.key != base.key+" collision"], self.stock)

    def test_whole_layout_fits(self):
        for room in self.rooms:
            rows, notes = furniture(room, self.source, self.stock, self.db, False)
            self.assertEqual(notes, [])
            self.assertEqual([r.preset for r in rows],
                             ["LarchBack", "FreshFlowers"] if room.name == "Larch" else
                             ["RiverBack", "CafeTent", "TeaForTwo", "BistroChair", "BistroChair",
                              "CoffeeShelf"])
            before = []
            for row in rows:
                area = envelopes(row.preset, self.stock, row.pos, row.yaw)
                self.assertFalse(any(area.overlaps(b) for b in (*room.guards, *before)))
                self.assertFalse(any(area.overlaps(b) for b in self.source))
                before.append(area)
                self.assertAlmostEqual(row.pos[2], next(b.top for b in self.source
                                                        if b.key == row.support))
        self.assertFalse(self.db.skipped)

    def test_shelf_sign_needs_full_support(self):
        room = self.rooms[1]
        db = rehearsal_surfaces(self.rooms, self.stock)
        db.read = lambda b: []
        rows, notes = furniture(room, self.source, self.stock, db, False)
        self.assertFalse(any(r.slot == "Card" for r in rows))
        self.assertIn("Card", [n[1] for n in notes])

    def test_no_chairs_if_one_floor_trace_fails(self):
        def reject_seat(floor, area):
            return area.key != "BistroChair" or area.center[0] < 24000
        db = rehearsal_surfaces(self.rooms, self.stock, reject_seat)
        rows, notes = furniture(self.rooms[1], self.source, self.stock, db, False)
        self.assertEqual([r.slot for r in rows], ["Back", "Card", "CoffeeShelf"])
        self.assertIn("Table", [n[1] for n in notes])

    def test_preserve_amenities(self):
        cafe = self.rooms[1]
        vending = Body("vending", "Vending", (24470, 7550, 145), (40, 50, 80), kind="protected")
        rows, notes = furniture(cafe, self.source+[vending], self.stock, self.db, False)
        self.assertNotIn("Back", [r.slot for r in rows])
        self.assertIn("Back", [n[1] for n in notes])

    def test_pendant_requires_ceiling(self):
        for room in self.rooms:
            base = next(iter(room.fixtures.values()))
            def lamp(low, mobile=False):
                roof = next(b for b in self.source if b.label.startswith(base.label.split(" |")[0])
                            and b.label.endswith(" ceiling"))
                return focus(room.name, base, room.floor, room.yaw, self.source, self.stock,
                             (lambda xy: (room.floor.top+low, roof.key) if low else None), mobile)
            pendant, light = lamp(320)
            self.assertAlmostEqual(pendant.pos[2]+self.stock[pendant.preset].size[2],
                                   room.floor.top+320.)
            self.assertGreaterEqual(pendant.pos[2]-room.floor.top, 228.)
            self.assertTrue(light.mounted and light.shadow)
            self.assertGreater(light.position[2], light.target[2])
            for height in (None, 270., 590.):
                absent, fill = lamp(height)
                self.assertIsNone(absent)
                self.assertFalse(fill.mounted)
            self.assertIsNone(lamp(320., True)[1])
            self.assertEqual(lamp(None, True), (None, None))

    def test_lower_profile(self):
        rows, _ = furniture(self.rooms[1], self.source, self.stock, self.db, True)
        self.assertEqual([r.preset for r in rows], ["RiverBack", "CafeTent"])

    def test_trim_only_matching_original_decks(self):
        for yaw in (0., 90., 180., 270.):
            sample = old_terrace(1257., -271., 1500., yaw)
            old = discover(sample)[0][0]
            def fit(room):
                return dress_terrace(room, sample, self.stock,
                                     rehearsal_surfaces([room], self.stock))
            rows = fit(old)
            self.assertEqual([r.preset for r in rows], ["TerraceRackFrame", "TerraceCounterFront"])
            counter = next(x for x in sample if x.key == "shop.counter")
            apron = envelopes(rows[-1].preset, self.stock, rows[-1].pos, rows[-1].yaw)
            self.assertFalse(counter.overlaps(apron))
            self.assertTrue(counter.overlaps(apron, .03))
            shifted = tuple(replace(b, center=(*b.center[:2], b.center[2]+1.))
                            if b.key == "shop.shelf.1" else b for b in old.fixtures)
            self.assertEqual([r.slot for r in fit(replace(old, fixtures=shifted))], ["Apron"])


if __name__ == "__main__":
    unittest.main()
