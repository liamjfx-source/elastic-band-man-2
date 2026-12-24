"""Offline integration and refusal cases. These fixtures cannot certify an Unreal map."""
from pathlib import Path
from types import SimpleNamespace as NS
from unittest.mock import Mock, patch
import json
import random
import sys
import tempfile
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts"))
from geometry import read_groups
from native_assets import ORIGINAL, FRESH, sha
from rehearsal import handover, desk_triangles
from scene_plan import compile_scene, signature
from shop_copy import arguments, verified
import ue_stage as stage
from test_fit import old_terrace


def mock_survey(stock):
    bodies = handover(stock)+old_terrace()
    return NS(bodies=bodies, actors={b.key: b for b in bodies}, mesh=lambda b: desk_triangles(b, stock),
              floor=lambda b, a: True, clear=lambda pt: True, window_eligible=lambda a, b: True)


class RehearsalTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.stock, _ = read_groups(ORIGINAL+FRESH)

    def test_stable_even_when_actor_iteration_changes(self):
        world = mock_survey(self.stock)
        first = compile_scene(world, self.stock, allow_windows=True)
        items = list(first.additions())
        random.Random(2026).shuffle(world.bodies)
        next_run = compile_scene(world, self.stock, allow_windows=True)
        self.assertEqual(signature(first.payload()), signature(next_run.payload()))
        self.assertEqual(len(first.original), 25)
        self.assertEqual(len(first.panes), 2)
        self.assertEqual(len(first.lights), 3)
        self.assertEqual(len(first.probes), 14)
        self.assertEqual(len(items), 68)
        self.assertEqual(sum(a["solid"] for a in items), 9)
        self.assertTrue(all(a["room"] in {"Larch", "Riverside", "OldTerrace"} for a in items))
        self.assertEqual({a["asset"] for a in items if self.stock[a["asset"]].family in FRESH},
                         {n for n, g in self.stock.items() if g.family in FRESH})

    def test_reduced_and_explicit_window_opt_in(self):
        plan = compile_scene(mock_survey(self.stock), self.stock, mobile=True)
        self.assertEqual(plan.panes, [])
        self.assertEqual(plan.lights, [])
        self.assertEqual(len(list(plan.additions())), 37)
        self.assertNotIn("BistroChair", [a["asset"] for a in plan.additions()])

    def test_no_retrofit_on_blocked_route(self):
        survey = mock_survey(self.stock)
        survey.clear = lambda pos: False
        plan = compile_scene(survey, self.stock, allow_windows=True)
        self.assertFalse(plan.panes)
        self.assertNotIn("OldTerrace", {p.room for p in plan.placements})
        self.assertEqual(len(plan.probes), 10)
        with self.assertRaisesRegex(ValueError, "Blocked standing"):
            stage.simple_probe(survey, plan.probes)

    def test_transform_changes_and_old_collision_fail(self):
        tx = (4., 25., 75., 0., 0., 0., 1., 1., 1.)
        original = {"actor": ("Hospital TV", tx, True, ("paired",))}
        stage.preserve(original, original)
        for bad in [{}, {"actor": ("Hospital TV", (4.1, *tx[1:]), True, ("paired",))},
                    {"actor": ("Hospital TV", tx, False, ("paired",))},
                    {"actor": ("Hospital TV", tx, True, ())}]:
            with self.assertRaises(ValueError):
                stage.preserve(original, bad)


class PrivateCopyTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.p = Path(temp.name)
        (self.p/"ElasticBandManV2.uproject").touch()
        self.new = self.p/"Content"/"Maps"/"Test"
        self.new.mkdir(parents=True)
        self.map = self.new/"Copy.umap"
        self.map.write_bytes(b"isolated test level")
        self.target = "/Game/Maps/Test/Copy"
        self.folder = self.p/"Saved"/"ShopArt"/"Check"
        self.folder.mkdir(parents=True)

    def test_native_path_and_flags(self):
        _, dest, receipts = stage.check_paths("PilotA", "verify", self.p, self.p)
        self.assertNotEqual(dest, stage.ROOT)
        self.assertEqual(dest.split("/")[-1], stage.ROOT.split("/")[-1])
        self.assertEqual(receipts.parent.name, "ShopArt")
        for view in ("bakery", "coffee"):
            args = arguments(self.p, self.p, view, dest)
            self.assertIn("-EBMOption1Hero", args)
            self.assertIn("-game", args)
            self.assertIn(dest, args)
            self.assertNotIn(stage.ROOT, args)
        for action in ("survey", "build", "verify"):
            args = arguments(self.p, self.p, action, dest)
            self.assertIn("-run=pythonscript", args)
            self.assertIn("-NullRHI", args)
            self.assertNotIn("-game", args)

    def test_project_guard(self):
        for bad in ("", "../Art", "A/B", "X"*23, "H:"):
            with self.assertRaises(ValueError):
                stage.check_paths(bad, "build", self.p, self.p)
        for name in ("AssetShowroomCandidate-20261223", "DetailedHeroCandidate-20261223"):
            sub = self.p/name
            sub.mkdir()
            (sub/"ElasticBandManV2.uproject").touch()
            with self.assertRaisesRegex(ValueError, "tested project"):
                stage.check_paths("Safe", "build", sub, sub)
        with self.assertRaises(ValueError):
            stage.check_paths("Trial", "build", self.p, self.p.parent)
        with self.assertRaises(ValueError):
            stage.map_hash(self.p, "/Game/Maps/../Hero")

    def test_never_overwrite_receipts(self):
        file = self.folder/"survey.json"
        stage.save_receipt(file, dict(initial=True))
        with self.assertRaises(ValueError):
            stage.save_receipt(file, dict(initial=False))
        self.assertEqual(json.loads(file.read_bytes()), dict(initial=True))

    def test_preview_rejects_changes_and_wrong_profile(self):
        digest = stage.map_hash(self.p, self.target)
        spec = dict(destination=self.target, inputs=stage.inputs(), reduced=False, windows=False)
        build = dict(spec=spec, map_sha256=digest, pre=10, post=10, items=[{}])
        file = self.folder/"build.json"
        stage.save_receipt(file, build)
        verify = dict(spec=spec, map_sha256=digest, checks=10, pieces=1, readback=True,
                      build_sha256=sha(file))
        stage.save_receipt(self.folder/"verify.json", verify)
        self.assertEqual(verified(self.p, self.folder, self.target, False, False), verify)
        with self.assertRaises(ValueError):
            verified(self.p, self.folder, self.target, False, True)
        self.map.write_bytes(b"level changed")
        with self.assertRaises(ValueError):
            verified(self.p, self.folder, self.target, False, False)
        self.map.write_bytes(b"isolated test level")
        file.write_bytes(b"{}")
        with self.assertRaises(ValueError):
            verified(self.p, self.folder, self.target, False, False)

    def test_survey_is_read_only_and_changed_build_never_duplicates(self):
        # Real placement logic with synthetic actor bounds and no Editor I/O.
        stock, images = read_groups(ORIGINAL+FRESH)
        scene = mock_survey(stock)
        editor = Mock()
        api = editor.get_editor_subsystem.return_value
        api.does_asset_exist.return_value = False
        api.does_directory_exist.return_value = False
        with (patch.object(stage, "check_map"), patch.object(stage, "FIRST_COUNT", len(scene.bodies)),
              patch.object(stage, "map_state", return_value={"test": 1}),
              patch.object(stage, "read_groups", return_value=(stock, images)),
              patch.object(stage.Stage, "load", return_value=scene)):
            scan = stage.Stage(editor, self.p, "Check", "survey", self.p, False, True)
            scan.execute()
            receipt = json.loads((self.folder/"survey.json").read_bytes())
            self.assertEqual(len(receipt["items"]), 68)
            self.assertEqual(receipt["pre"], 14)
            api.duplicate_asset.assert_not_called()
            api.save_loaded_asset.assert_not_called()
            api.spawn_actor_from_class.assert_not_called()
            # A different profile invalidates the survey before any asset writes.
            run = stage.Stage(editor, self.p, "Check", "build", self.p, True, True)
            with self.assertRaisesRegex(ValueError, "no longer matches"):
                run.execute()
            api.duplicate_asset.assert_not_called()
            self.assertFalse((self.folder/"GLB").exists())


if __name__ == "__main__":
    unittest.main()
