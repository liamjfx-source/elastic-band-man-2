"""Verify the packed shop models without the editor, including lamps and seating."""
from itertools import combinations
import json
import math
from pathlib import Path
import struct
import sys
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path[:0] = [str(ROOT / "Tools" / "Storefronts"), str(ROOT / "Art" / "Storefronts")]
from displays import SEATS, dimensions, pieces
from fit import Placement, envelopes
from geometry import READY, read_groups
from sources import validated_files


class InteriorTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock, cls.maps = read_groups(("Lamps", "Interior", "Service", "Stock"))

    def test_small_atlas(self):
        self.assertEqual(len(self.maps["Interior"]), 3)
        for p in self.maps["Interior"]:
            self.assertEqual(struct.unpack(">II", p.read_bytes()[16:24]), (2048, 1024))
        interior = [g for g in self.stock.values() if g.family == "Interior"]
        self.assertEqual(len(interior), 9)
        self.assertEqual(sum(len(g.faces) for g in interior), 52804)
        self.assertTrue(all(len(g.faces) <= 15000 for g in interior))
        self.assertGreater(max(v for g in interior for _, v in g.uv), .89)

    def test_lamp_provenance(self):
        data = json.loads((READY.parent / "pendant.json").read_bytes())
        files = list(validated_files(data))
        self.assertEqual(len(files), 7)
        self.assertEqual(sum(info["size"] for _, _, info in files), 3243654)
        original = {info["sha256"] for _, _, info in files}
        checksums = json.loads((READY / "Lamps.json").read_bytes())["sha256"]
        self.assertEqual(len(self.maps["Lamps"]), 4)
        for m in self.maps["Lamps"]:
            self.assertIn(checksums[m.name], original)

    def test_pendant(self):
        shade = self.stock["ShopPendant"]
        self.assertEqual(len(shade.faces), 8812)
        self.assertLess(math.dist(shade.size, [34.0756, 34.0756, 84.0317]), .001)
        canopy = [pt for pt in shade.vertices if pt[2] >= shade.size[2]-.02]
        self.assertTrue(canopy)
        self.assertTrue(all(math.hypot(x, y) < 8. for x, y, _ in canopy))
        gltf = json.loads((READY / "Lamps.gltf").read_bytes())
        self.assertEqual(len(gltf["materials"]), 1)
        mat = gltf["materials"][0]
        self.assertEqual(mat.get("alphaMode", "OPAQUE"), "OPAQUE")
        self.assertEqual(gltf["textures"][mat["emissiveTexture"]["index"]]["source"], 3)
        self.assertEqual(gltf["images"][3]["uri"], "Lamps_Emissive.jpg")

    def test_seat_sightlines_and_clearance(self):
        for yaw in (0, 90, 180, -90):
            layout = []
            table = Placement("Riverside", "Table", "TeaForTwo", "Floor", (0, 0, 0), yaw)
            layout.append(envelopes(table.preset, self.stock, table.pos, table.yaw))
            for seat in SEATS:
                r = math.radians(yaw)
                x, y = -seat.right*math.cos(r), -seat.right*math.sin(r)
                theta = math.radians(yaw-seat.angle)
                # Both chairs' -Y faces point towards the central pedestal.
                self.assertLess(math.hypot(x+60*math.sin(theta), y-60*math.cos(theta)), .001)
                layout.append(envelopes(seat.asset, self.stock, (x, y, 0), yaw-seat.angle))
            for a, b in combinations(layout, 2):
                self.assertFalse(a.overlaps(b, 1.))

    def test_old_receipt_preserved(self):
        self.assertEqual(sum(len(pieces(label)) for label in
                             ("BreadWindow", "Bakery", "BakeBoard", "CoffeeBar")), 25)
        self.assertEqual(pieces("Takeaway")[:-1], pieces("CoffeeBar"))
        self.assertEqual(pieces("Takeaway")[-1].asset, "CafeTent")
        self.assertAlmostEqual(dimensions("FreshFlowers", self.stock)[0], 100, places=3)


if __name__ == "__main__":
    unittest.main()
