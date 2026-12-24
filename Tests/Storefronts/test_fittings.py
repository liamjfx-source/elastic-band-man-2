"""No Blender, network or Editor required."""
from pathlib import Path
import copy
import json
import math
import shutil
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Art" / "Storefronts"))
sys.path.insert(0, str(ROOT / "Tools" / "Storefronts"))
import geometry
import sources


def sub(p, q):
    return tuple(a - b for a, b in zip(p, q))


def ue_normal(q):
    # Clockwise, after conversion to a left-handed system.
    (x, y, z), (a, b, c) = sub(q[2], q[0]), sub(q[1], q[0])
    return y*c - z*b, z*a - x*c, x*b - y*a


class FittingsTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.assets, cls.textures = geometry.catalogue("Fittings")
        cls.manifest = json.loads((sources.HERE / "sources.json").read_bytes())

    def test_free_assets(self):
        entries = list(sources.validated_files(self.manifest))
        self.assertEqual(len(entries), 23)
        self.assertEqual(sum(e["size"] for _, _, e in entries), 8048584)
        self.assertEqual({e["source"] for e in self.manifest.values()},
                         {"https://polyhaven.com/a/" + key for key in self.manifest})

    def test_source_scope(self):
        for key, value in (("size", 2**30), ("url", "https://example.org"),
                           ("url", "https://dl.polyhaven.org/file/../models.bin")):
            altered = copy.deepcopy(self.manifest)
            next(iter(altered["carrot_cake"]["files"].values()))[key] = value
            with self.assertRaises(ValueError):
                list(sources.validated_files(altered))
        with self.assertRaises(ValueError):
            sources.stage(ROOT / "Content", self.manifest)

    def test_ground_and_dimensions(self):
        self.assertEqual(set(self.assets), {"PineCubby", "MarketRack", "CarrotCake",
                                            "BakeBoard", "MarketBoard"})
        self.assertEqual(sum(len(g.faces) for g in self.assets.values()), 26056)
        self.assertEqual(len(self.textures), 3)
        for name, h in (("MarketRack", 214.05), ("CarrotCake", 9.76), ("PineCubby", 155.62),
                        ("MarketBoard", 105.63), ("BakeBoard", 105.63)):
            self.assertAlmostEqual(self.assets[name].size[2], h, delta=.01)

    def test_steel_surfaces(self):
        obj = self.assets["MarketRack"]
        heights = set()
        for f in obj.faces:
            q = [obj.vertices[i] for i in f]
            x, y, z = ue_normal(q)
            if abs(x) + abs(y) < 1 and z > 4000:
                heights.add(round(q[0][2], 1))
        self.assertEqual(heights, {13.4, 64., 114.6, 165.2, 213.1})

    def test_board_print_faces_the_viewer(self):
        ranges = []
        for name in ("BakeBoard", "MarketBoard"):
            obj = self.assets[name]
            outward = []
            for f in obj.faces:
                v = [obj.vertices[i] for i in f]
                _, dy, dz = ue_normal(v)
                if dy < -3000 and dz > 0:
                    outward.extend(f)
            self.assertEqual(len(outward), 6)
            left, right = sorted(outward, key=lambda i: -obj.vertices[i][0])[::5]
            self.assertLess(obj.uv[left][0], obj.uv[right][0])
            bottom, top = sorted(outward, key=lambda i: obj.vertices[i][2])[::5]
            self.assertGreater(obj.uv[bottom][1], obj.uv[top][1])
            ranges.append((obj.uv[left][0], obj.uv[right][0]))
        self.assertLess(ranges[0][1], ranges[1][0])

    def test_changed_texture_aborts(self):
        with tempfile.TemporaryDirectory() as cache:
            for src in geometry.READY.glob("Fittings.*"):
                shutil.copy2(src, cache)
            for src in self.textures:
                shutil.copy2(src, cache)
            (Path(cache) / self.textures[0].name).write_bytes(b"changed")
            with self.assertRaisesRegex(ValueError, "Changed shop file"):
                geometry.catalogue("Fittings", Path(cache))


if __name__ == "__main__":
    unittest.main()
