"""Offline validation and mocked-Unreal dry-run tests for Hostile City Freight Yard.

Run from repo root:
    python3 Tests/test_hostile_freight_yard.py
"""

from __future__ import annotations

import importlib
import json
import os
import re
import sys
import tempfile
import types
import unittest
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parents[1]
LAYOUT_PATH = REPO_ROOT / "Design" / "HostileCity" / "freight_yard_layout.json"
GEN_DIR = REPO_ROOT / "Content" / "Python"

REQUIRED_JOIN_KEYS = (
    "world_origin",
    "scale",
    "riverbank",
    "bridge_landing",
    "road_height",
    "rail_alignment",
)


def _install_mock_unreal() -> tuple[types.ModuleType, dict]:
    """Install a faithful lightweight mock of the UE 5.9 Python API."""
    state: dict = {
        "created_levels": [],
        "current_level": None,
        "saved_levels": [],
        "actors": [],
        "logs": [],
        "default_game_mode": None,
    }

    mod = types.ModuleType("unreal")

    class Name(str):
        pass

    class Vector:
        def __init__(self, x=0.0, y=0.0, z=0.0):
            self.x, self.y, self.z = float(x), float(y), float(z)

    class Rotator:
        def __init__(self, pitch=0.0, yaw=0.0, roll=0.0):
            self.pitch, self.yaw, self.roll = float(pitch), float(yaw), float(roll)

    class StaticMesh:
        def __init__(self, path):
            self.path = path

    class _ClassObj:
        def __init__(self, name):
            self._name = name

        def get_name(self):
            return self._name

    class GameModeBase:
        _cls = _ClassObj("GameModeBase")

        @classmethod
        def static_class(cls):
            return cls._cls

    class _MeshComp:
        def __init__(self):
            self.static_mesh = None
            self.use_default_collision = True
            self.collision_profile = None

        def set_static_mesh(self, mesh):
            self.static_mesh = mesh

        def set_editor_property(self, k, v):
            setattr(self, k, v)

        def set_collision_profile_name(self, name):
            self.collision_profile = str(name)

    class _TextComp:
        def __init__(self):
            self.text = ""
            self.world_size = 100.0

        def set_text(self, text):
            self.text = str(text)

        def set_world_size(self, sz):
            self.world_size = float(sz)

    class _ActorBase:
        def __init__(self, cls_name, location, rotation):
            self._cls = _ClassObj(cls_name)
            self.location = location
            self.rotation = rotation
            self.scale = Vector(1, 1, 1)
            self.label = ""
            self.folder = ""
            self.tags = []
            self.collision_enabled = True
            self.static_mesh_component = _MeshComp()
            self.text_render = _TextComp()

        def get_class(self):
            return self._cls

        def set_actor_label(self, label):
            self.label = str(label)

        def set_folder_path(self, folder):
            self.folder = str(folder)

        def set_editor_property(self, k, v):
            setattr(self, k, v)

        def get_editor_property(self, k):
            return getattr(self, k)

        def set_actor_scale3d(self, v):
            self.scale = v

        def set_actor_enable_collision(self, enabled):
            self.collision_enabled = bool(enabled)

    class StaticMeshActor(_ActorBase):
        pass

    class TextRenderActor(_ActorBase):
        pass

    class PlayerStart(_ActorBase):
        pass

    class _WorldSettings:
        def set_editor_property(self, k, v):
            if k == "default_game_mode":
                state["default_game_mode"] = v

    class _World:
        def __init__(self, path):
            self._path = path
            self._settings = _WorldSettings()

        def get_path_name(self):
            leaf = self._path.rsplit("/", 1)[-1]
            return f"{self._path}.{leaf}"

        def get_world_settings(self):
            return self._settings

    class LevelEditorSubsystem:
        def new_level(self, target, is_partitioned_world=False):
            state["created_levels"].append((target, bool(is_partitioned_world)))
            state["current_level"] = _World(target)
            state["actors"] = []
            return True

        def save_current_level(self):
            if state["current_level"] is None:
                return False
            state["saved_levels"].append(state["current_level"].get_path_name().split(".")[0])
            return True

    class UnrealEditorSubsystem:
        def get_game_world(self):
            return None

        def get_editor_world(self):
            return state["current_level"]

    class EditorActorSubsystem:
        def get_all_level_actors(self):
            return list(state["actors"])

        def spawn_actor_from_class(self, cls, loc, rot):
            a = cls(cls.__name__, loc, rot)
            state["actors"].append(a)
            return a

    class EditorAssetSubsystem:
        def load_asset(self, path):
            return StaticMesh(path)

        def does_asset_exist(self, path):
            return False

    class EditorLoadingAndSavingUtils:
        @staticmethod
        def get_dirty_map_packages():
            return []

    subsystems = {
        LevelEditorSubsystem: LevelEditorSubsystem(),
        UnrealEditorSubsystem: UnrealEditorSubsystem(),
        EditorActorSubsystem: EditorActorSubsystem(),
        EditorAssetSubsystem: EditorAssetSubsystem(),
    }

    mod.Name = Name
    mod.Vector = Vector
    mod.Rotator = Rotator
    mod.StaticMesh = StaticMesh
    mod.GameModeBase = GameModeBase
    mod.StaticMeshActor = StaticMeshActor
    mod.TextRenderActor = TextRenderActor
    mod.PlayerStart = PlayerStart
    mod.LevelEditorSubsystem = LevelEditorSubsystem
    mod.UnrealEditorSubsystem = UnrealEditorSubsystem
    mod.EditorActorSubsystem = EditorActorSubsystem
    mod.EditorAssetSubsystem = EditorAssetSubsystem
    mod.EditorLoadingAndSavingUtils = EditorLoadingAndSavingUtils
    mod.get_editor_subsystem = lambda cls: subsystems.get(cls)
    mod.log = lambda msg: state["logs"].append(str(msg))

    sys.modules["unreal"] = mod
    return mod, state


def _load_generator():
    if str(GEN_DIR) not in sys.path:
        sys.path.insert(0, str(GEN_DIR))
    if "generate_hostile_freight_yard" in sys.modules:
        return importlib.reload(sys.modules["generate_hostile_freight_yard"])
    return importlib.import_module("generate_hostile_freight_yard")


def _sample_full_join_config(d3_location="nw_pump_house_b1"):
    return {
        "world_origin": [10000.0, -5000.0, 0.0],
        "scale": 1.0,
        "riverbank": {
            "east_bank_x_cm": 15000.0,
            "water_z_cm": -350.0,
            "quay_top_z_cm": 0.0,
            "channel_width_cm": 4600.0,
        },
        "bridge_landing": {
            "x_cm": 15400.0,
            "y_cm": 7200.0,
            "z_cm": 120.0,
            "deck_width_cm": 950.0,
        },
        "road_height": 0.0,
        "rail_alignment": {
            "entry_x_cm": 15000.0,
            "entry_y_cm": -2400.0,
            "z_cm": 40.0,
            "gauge_cm": 143.5,
            "heading_deg": 0.0,
        },
        "d3_location": d3_location,
    }


class TestHostileFreightYardLayout(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.layout = json.loads(LAYOUT_PATH.read_text(encoding="utf-8"))

    def test_isolated_level_policy(self):
        pol = self.layout["isolated_level_policy"]
        self.assertTrue(pol["separate_level_only"])
        self.assertFalse(pol["is_partitioned_world"])
        self.assertEqual(pol["default_game_mode"], "GameModeBase")
        self.assertFalse(pol["touches_friendly_city"])
        self.assertFalse(pol["touches_woodland"])
        self.assertFalse(pol["touches_v1"])
        self.assertFalse(pol["touches_live_build"])
        self.assertEqual(
            self.layout["target_level"],
            "/Game/Generated/HostileCity/L_HostileCity_FreightYard",
        )

    def test_all_six_join_anchors_unconfirmed_and_null(self):
        anchors = self.layout["join_anchors"]
        self.assertEqual(set(anchors.keys()), set(REQUIRED_JOIN_KEYS))
        for k in REQUIRED_JOIN_KEYS:
            self.assertEqual(anchors[k]["status"], "UNCONFIRMED_INPUT_REQUIRED", k)
            self.assertIsNone(anchors[k]["value"], f"{k} must not guess a default value")

    def test_d3_flooded_works_unconfirmed_with_both_candidates(self):
        d3 = self.layout["d3_flooded_works"]
        self.assertEqual(d3["status"], "UNCONFIRMED_INPUT_REQUIRED")
        self.assertIsNone(d3["selected_location"])
        self.assertIn("nw_pump_house_b1", d3["candidates"])
        self.assertIn("ne_industrial_belt", d3["candidates"])
        self.assertEqual(d3["map_discrepancy"]["id"], "D3_FLOODED_WORKS_MAP_CLASH")

    def test_all_six_building_index_entries_present(self):
        bldgs = self.layout["building_index"]
        self.assertEqual(len(bldgs), 6)
        expected = {
            (1, "B1", "1 Pump House B1"),
            (2, "D2", "2 Central Research Lab D2"),
            (3, "C3", "3 Freight Dispatch Office C3"),
            (4, "C2", "4 Authority Administration C2"),
            (5, "B3", "5 Quay Repair Shed B3"),
            (6, "B2", "6 Bridgehead Gatehouse B2"),
        }
        actual = {(b["index"], b["grid"], b["name"]) for b in bldgs}
        self.assertEqual(actual, expected)

    def test_b5_freight_yard_contents_and_arena_clearance(self):
        fy = self.layout["freight_yard_b5"]
        self.assertEqual(fy["grid"], "C4/D4")
        self.assertGreaterEqual(len(fy["internal_rail_sidings"]), 3)
        self.assertGreaterEqual(len(fy["gantries"]), 2)
        self.assertGreaterEqual(len(fy["rolling_stock"]), 3)
        self.assertGreaterEqual(fy["boss_arena"]["radius_cm"], 2000)

    def test_rooftop_shortcuts_clearance_and_no_b5_bypass(self):
        fy_b = self.layout["freight_yard_b5"]["bounds_cm"]
        for route in self.layout["rooftop_shortcuts"]:
            self.assertGreaterEqual(route["min_clearance_cm"], 500)
            self.assertFalse(route["bypasses_freight_yard"])
            for seg in route["segments"]:
                cx, cy, cz = seg["center_cm"]
                self.assertGreaterEqual(cz, 500, seg["id"])
                in_fy = (fy_b["min_x"] <= cx <= fy_b["max_x"]) and (fy_b["min_y"] <= cy <= fy_b["max_y"])
                self.assertFalse(in_fy, f"Rooftop segment {seg['id']} must stop short of B5 Freight Yard")

    def test_zero_friendly_city_furnishings_in_layout_and_assets(self):
        forbidden = self.layout["forbidden_friendly_city_terms"]
        # Scan all structural IDs, kinds, names, and asset_list entries
        corpus_parts: list[str] = []
        for b in self.layout["building_index"]:
            corpus_parts.extend([b["id"], b["name"], b["entrance_sign"]])
        fy = self.layout["freight_yard_b5"]
        for group in ("structures", "rolling_stock", "industrial_props"):
            for item in fy[group]:
                corpus_parts.extend([item["id"], item["kind"]])
        for blk in self.layout["industrial_infill_blocks"]:
            corpus_parts.extend([blk["id"], blk["kind"]])
        for route in self.layout["rooftop_shortcuts"]:
            for seg in route["segments"]:
                corpus_parts.extend([seg["id"], seg["kind"]])
        for asset in self.layout["asset_list"]:
            corpus_parts.extend([asset["asset_id"], asset["category"], asset["usage"]])

        # Note: "Pump House" / "Gatehouse" / "boiler_house" are valid industrial building names;
        # guard specifically against standalone residential/friendly-city furnishing terms.
        industrial_whitelist = {"pump house", "pump_house", "gatehouse", "boiler_house", "warehouse"}
        text = " ".join(corpus_parts).lower()
        for allowed in industrial_whitelist:
            text = text.replace(allowed, "")

        for term in forbidden:
            pattern = rf"(?<![a-z]){re.escape(term.lower())}(?![a-z])"
            self.assertIsNone(
                re.search(pattern, text),
                f"Forbidden Friendly City term '{term}' found in Hostile City layout/assets",
            )


class TestHostileFreightYardGeneratorMockedUE(unittest.TestCase):
    def setUp(self):
        _, self.state = _install_mock_unreal()
        self.gen = _load_generator()

    def test_default_unconfigured_places_zero_connecting_roads_and_zero_d3(self):
        summary = self.gen.generate()
        self.assertEqual(summary["map"], "/Game/Generated/HostileCity/L_HostileCity_FreightYard")
        self.assertEqual(self.state["created_levels"], [("/Game/Generated/HostileCity/L_HostileCity_FreightYard", False)])
        self.assertEqual(self.state["saved_levels"], ["/Game/Generated/HostileCity/L_HostileCity_FreightYard"])
        self.assertEqual(self.state["default_game_mode"].get_name(), "GameModeBase")

        # Strict gating assertions
        self.assertFalse(summary["join_unlocked"])
        self.assertEqual(summary["connecting_roads_placed"], 0)
        self.assertFalse(summary["d3_entrance_placed"])
        self.assertEqual(summary["d3_actors_spawned"], 0)
        self.assertIsNone(summary["d3_resolved_mode"])
        self.assertEqual(set(summary["missing_required_inputs"]), set(REQUIRED_JOIN_KEYS) | {"d3_location"})

        # Verify no connecting-road or D3 actors exist in spawned actor list
        all_tags = [str(t) for a in self.state["actors"] for t in a.tags]
        self.assertNotIn("hc_connecting_road", all_tags)
        self.assertNotIn("hc_d3_flooded_works", all_tags)

        # Verify internal Freight Yard, Building Index, Rooftop Shortcuts, and Gate Beacons spawned
        self.assertIn("hc_building_index", all_tags)
        self.assertIn("hc_b5_freight_yard", all_tags)
        self.assertIn("hc_b5_boss_arena", all_tags)
        self.assertIn("hc_internal_street", all_tags)
        self.assertIn("hc_rooftop_shortcut", all_tags)
        self.assertIn("hc_unconfirmed_join_gate", all_tags)
        self.assertGreater(summary["actors_spawned"], 80)

        # Verify Outliner folder organization
        folders = set(summary["outliner_folders"])
        self.assertIn("HostileCity_FreightYard/00_Unconfirmed_Join_Gates", folders)
        self.assertIn("HostileCity_FreightYard/01_Building_Index", folders)
        self.assertIn("HostileCity_FreightYard/02_B5_Freight_Yard", folders)
        self.assertIn("HostileCity_FreightYard/03_Internal_Industrial_Streets", folders)
        self.assertIn("HostileCity_FreightYard/05_Rooftop_Shortcuts", folders)
        self.assertNotIn("HostileCity_FreightYard/06_Connecting_Roads_Configured", folders)
        self.assertNotIn("HostileCity_FreightYard/07_D3_Flooded_Works_Configured", folders)

    def test_partial_config_keeps_connecting_roads_gated(self):
        partial = {
            "world_origin": [0, 0, 0],
            "scale": 1.0,
            "road_height": 0.0,
        }
        summary = self.gen.generate(join_config=partial)
        self.assertFalse(summary["join_unlocked"])
        self.assertEqual(summary["connecting_roads_placed"], 0)
        self.assertFalse(summary["d3_entrance_placed"])
        self.assertEqual(
            set(summary["missing_required_inputs"]),
            {"riverbank", "bridge_landing", "rail_alignment", "d3_location"},
        )

    def test_fully_configured_nw_candidate_places_connecting_roads_and_d3(self):
        cfg = _sample_full_join_config("nw_pump_house_b1")
        summary = self.gen.generate(join_config=cfg)
        self.assertTrue(summary["join_unlocked"])
        self.assertGreater(summary["connecting_roads_placed"], 0)
        self.assertTrue(summary["d3_entrance_placed"])
        self.assertGreater(summary["d3_actors_spawned"], 0)
        self.assertEqual(summary["d3_resolved_mode"], "nw_pump_house_b1")
        self.assertEqual(summary["missing_required_inputs"], [])

        folders = set(summary["outliner_folders"])
        self.assertIn("HostileCity_FreightYard/06_Connecting_Roads_Configured", folders)
        self.assertIn("HostileCity_FreightYard/07_D3_Flooded_Works_Configured", folders)
        self.assertNotIn("HostileCity_FreightYard/00_Unconfirmed_Join_Gates", folders)

    def test_configured_ne_candidate_and_custom_coords_and_config_file(self):
        # NE candidate via config file path
        cfg_ne = _sample_full_join_config("ne_industrial_belt")
        with tempfile.NamedTemporaryFile("w", suffix=".json", delete=False) as tf:
            json.dump(cfg_ne, tf)
            cfg_path = tf.name
        try:
            summary_ne = self.gen.generate(config_path=cfg_path)
            self.assertEqual(summary_ne["d3_resolved_mode"], "ne_industrial_belt")
            self.assertTrue(summary_ne["d3_entrance_placed"])
            self.assertGreater(summary_ne["connecting_roads_placed"], 0)
        finally:
            os.unlink(cfg_path)

        # Custom {x, y, z} coordinates
        cfg_custom = _sample_full_join_config({"x": 29500.0, "y": 5000.0, "z": 0.0})
        summary_custom = self.gen.generate(join_config=cfg_custom)
        self.assertEqual(summary_custom["d3_resolved_mode"], "custom")
        self.assertTrue(summary_custom["d3_entrance_placed"])

        # Invalid candidate raises ValueError
        with self.assertRaises(ValueError):
            self.gen.generate(join_config=_sample_full_join_config("invalid_d3_spot"))


if __name__ == "__main__":
    unittest.main(verbosity=2)
