"""Mocked early exits only; does not call or validate native Unreal APIs."""
from pathlib import Path
import importlib.util
import sys
from types import SimpleNamespace as N
import unittest
from unittest.mock import Mock, patch

SCRIPTS=Path(__file__).resolve().parents[3]/"Content"/"Python"
sys.path.insert(0,str(SCRIPTS))


class Guards(unittest.TestCase):
    def setUp(self):
        self.levels=Mock()
        self.actors=Mock()
        self.assets=Mock()
        self.assets.does_asset_exist.return_value=False
        self.env=N(get_game_world=lambda:False)
        self.dirty=[]
        subs={"LevelEditorSubsystem":self.levels,"UnrealEditorSubsystem":self.env,
              "EditorActorSubsystem":self.actors,"EditorAssetSubsystem":self.assets}
        fake=N(**{k:k for k in subs},get_editor_subsystem=subs.__getitem__,
               EditorLoadingAndSavingUtils=N(get_dirty_map_packages=lambda:self.dirty),
               StaticMesh=type("Mesh",(),{}))
        modules={"unreal":fake}
        patcher=patch.dict(sys.modules,modules)
        patcher.start()
        self.addCleanup(patcher.stop)
        spec=importlib.util.spec_from_file_location("test_visual_subject",SCRIPTS/"generate_woodland_013d.py")
        self.demo=importlib.util.module_from_spec(spec)
        spec.loader.exec_module(self.demo)

    def verify_no_writes(self):
        self.levels.new_level.assert_not_called()
        self.levels.save_current_level.assert_not_called()
        self.actors.spawn_actor_from_class.assert_not_called()
        self.assets.save_loaded_asset.assert_not_called()

    def test_dirty_map_rejected(self):
        self.dirty=["existing"]
        with self.assertRaisesRegex(RuntimeError,"dirty"):
            self.demo.generate()
        self.verify_no_writes()

    def test_pie_rejected(self):
        self.env.get_game_world=lambda:True
        with self.assertRaisesRegex(RuntimeError,"outside PIE"):
            self.demo.generate()
        self.verify_no_writes()

    def test_existing_visual_map_rejected(self):
        self.assets.does_asset_exist.return_value=True
        with self.assertRaisesRegex(RuntimeError,"already exists"):
            self.demo.generate()
        self.assets.load_asset.assert_not_called()
        self.verify_no_writes()
