"""Portable guard checks for the Motion_v2 recovery candidate."""
from copy import deepcopy
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace as NS
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Content/Python"))
from ebm_motion import repair_compression as repair


class GuardTests(unittest.TestCase):
    def receipt(self, mode):
        return {"status":"passed", "stage":"complete", "mode":mode,
                "started_utc":"20261222T100000Z" if mode == "repair" else "20261222T100100Z",
                "version":repair.VERSION, "engine":"5.9.0", "protected":{"v1":"fixture"},
                "profile":{"settings":"fixture"}, "fingerprint":"fixture",
                "saved":{p: "fixture" for p in repair.OUTPUTS.values()},
                "evaluated":{clip:{"mode":"raw" if mode == "repair" else "compressed",
                                   "samples":n+1, "max_error_in_leg_lengths":0.0,
                                   "reach_ratio":1.87} for clip,n in repair.gen.FRAMES.items()}}

    def test_independent_receipts(self):
        raw, compressed = self.receipt("repair"), self.receipt("verify")
        self.assertTrue(repair.compare(raw, compressed))
        for key in ("protected", "profile", "saved", "fingerprint", "engine"):
            with self.subTest(key=key):
                bad = deepcopy(compressed)
                bad[key] = {}
                with self.assertRaises(ValueError):
                    repair.compare(raw, bad)

    def test_no_relaxing_compressed_gate(self):
        raw, compressed = self.receipt("repair"), self.receipt("verify")
        for key,value in (("max_error_in_leg_lengths", .016), ("mode", "raw"),
                          ("samples", 1), ("max_error_in_leg_lengths", float("nan"))):
            with self.subTest(key=key):
                bad = deepcopy(compressed)
                bad["evaluated"]["Hang"][key] = value
                with self.assertRaises(ValueError):
                    repair.compare(raw, bad)
        compressed["evaluated"]["Stretch"]["reach_ratio"] = 1.0
        with self.assertRaises(ValueError):
            repair.compare(raw, compressed)

    def test_never_overwrite_existing_package(self):
        with TemporaryDirectory() as root:
            content = Path(root).resolve()
            ue = NS(EditorAssetLibrary=NS(does_asset_exist=lambda _: False))
            repair.ensure_fresh(ue, content)
            for package in (repair.SETTINGS, repair.OUTPUTS["Hang"]):
                path = repair.gen.package_base(content, package).with_suffix(".uasset")
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_bytes(b"protected")
                with self.assertRaisesRegex(RuntimeError, "already exists"):
                    repair.ensure_fresh(ue, content)
                self.assertEqual(path.read_bytes(), b"protected")
                path.unlink()
            ue.EditorAssetLibrary.does_asset_exist = lambda p: p == repair.OUTPUTS["Stretch"]
            with self.assertRaises(RuntimeError):
                repair.ensure_fresh(ue, content)
        self.assertFalse(set(repair.OUTPUTS.values()) & set(repair.gen.OUTPUTS.values()))

if __name__ == "__main__":
    unittest.main()
