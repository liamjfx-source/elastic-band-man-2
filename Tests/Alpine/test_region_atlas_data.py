"""Regression for exact pinned regional atlas inputs, not native rendering."""
import importlib.util
import json
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
SCRIPT = ROOT / "Tools/Alpine/RegionMap/build_region_atlas.py"
SPEC = importlib.util.spec_from_file_location("atlas", SCRIPT)
atlas = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(atlas)
INPUT = Path(sys.argv.pop(1))


class AtlasTest(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.data = atlas.build(INPUT)
        cls.features = {f["key"]: f for f in cls.data["geometry"]}

    def test_canonical_six_stops(self):
        stops = [f for f in self.data["geometry"] if f["kind"] == "rail_station"]
        self.assertEqual(tuple(f["label"] for f in stops), atlas.STATIONS)
        rail = atlas.read_pinned(INPUT, "rail_profile.json")
        for f, s in zip(stops, rail["stops"]):
            self.assertEqual(f["xy_cm"], [rail["points_cm"][s["index"]][:2]])
            self.assertEqual(f["status"], "rail_trial_verified")

    def test_reference_lifts_complete(self):
        lifts = [f for f in self.data["geometry"] if f["kind"] in ("gondola", "mixed_lift")]
        self.assertEqual({f["key"] for f in lifts},
            {"lift:" + k for k in ("Q", "ME1", "ME2", "ME3", "ME4", "K1", "K2", "GR1", "GR2", "A2")})
        self.assertEqual(len(lifts), 10)
        for f in lifts:
            self.assertEqual(f["status"], "reference_only")
        self.assertEqual({f["key"] for f in lifts if f["relief_coverage"] == "within_relief_crop"},
                         {"lift:Q", "lift:ME1", "lift:A2"})
        self.assertEqual({f["key"] for f in lifts if f["relief_coverage"] == "outside_relief_crop"},
                         {"lift:ME3", "lift:ME4", "lift:K1", "lift:GR1", "lift:GR2"})

    def test_all_geometry_within_overview(self):
        x0, y0, x1, y1 = self.data["overview_cm"]
        samples = 0
        for f in self.features.values():
            for x, y in f["xy_cm"]:
                self.assertLessEqual(x0 + atlas.MARGIN_CM, x)
                self.assertLessEqual(y0 + atlas.MARGIN_CM, y)
                self.assertGreaterEqual(x1 - atlas.MARGIN_CM, x)
                self.assertGreaterEqual(y1 - atlas.MARGIN_CM, y)
                samples += 1
        self.assertGreater(samples, 10000)
        self.assertGreater(y1 - y0, 1100000)
        self.assertGreater(x1 - x0, 700000)
        self.assertEqual(self.data["relief_crop_cm"], atlas.LOCAL)

    def test_valley_axis_and_piste(self):
        source = atlas.read_pinned(INPUT, "valley_paths.json")
        for wid, kind, _a, _b, raw in source["ways"]:
            f = self.features[f"valley:{wid}"]
            self.assertEqual(f["kind"], kind)
            self.assertEqual(f["xy_cm"], [[x, -y] for x, y in raw])
            self.assertEqual(f["status"], "reference_only")
        self.assertEqual(self.features["piste-way:w22941635"]["difficulty"], "easy")
        self.assertEqual(self.features["piste-way:w22941836"]["difficulty"], "intermediate")
        self.assertNotIn("piste-way:w22337636", self.features)

    def test_no_unverified_buildings_or_actions(self):
        self.assertEqual(self.data["native_buildings"], [])
        self.assertIn("no fare", self.data["click_policy"])
        self.assertEqual(len(self.features), len(self.data["geometry"]))
        for f in self.features.values():
            self.assertIn(f["status"], ("reference_only", "rail_trial_verified"))
            self.assertNotIn("teleport", f)
            self.assertNotIn("fare", f)

    def test_cli_creates_only_new_output_and_rejects_changed_sources(self):
        with tempfile.TemporaryDirectory() as d:
            dest = Path(d) / "atlas.json"
            good = subprocess.run([sys.executable, str(SCRIPT), str(INPUT), str(dest)], capture_output=True)
            self.assertEqual(good.returncode, 0, good.stderr.decode())
            original = dest.read_bytes()
            self.assertEqual(json.loads(original), self.data)
            blocked = subprocess.run([sys.executable, str(SCRIPT), str(INPUT), str(dest)], capture_output=True)
            self.assertNotEqual(blocked.returncode, 0)
            self.assertEqual(dest.read_bytes(), original)
            tampered = Path(d) / "source"
            tampered.mkdir()
            for name in atlas.BLOBS:
                (tampered / name).write_bytes((INPUT / name).read_bytes())
            (tampered / "Gondolas.json").write_bytes((INPUT / "Gondolas.json").read_bytes() + b" ")
            failed = subprocess.run([sys.executable, str(SCRIPT), str(tampered), str(Path(d) / "bad.json")], capture_output=True)
            self.assertNotEqual(failed.returncode, 0)
            self.assertIn(b"pinned Git blob mismatch", failed.stderr)
            self.assertFalse((Path(d) / "bad.json").exists())


if __name__ == "__main__":
    unittest.main()
