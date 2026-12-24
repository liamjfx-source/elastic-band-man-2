"""Offline validation and mocked-Unreal dry-run tests for Hostile City Freight Yard Art Pass."""
from __future__ import annotations

import csv
import json
import math
from pathlib import Path
import sys
import types
import unittest

REPO_ROOT = Path(__file__).resolve().parents[1]
PYTHON_DIR = REPO_ROOT / "Content" / "Python"
if str(PYTHON_DIR) not in sys.path:
    sys.path.insert(0, str(PYTHON_DIR))

ART_PASS_JSON = REPO_ROOT / "Design" / "HostileCity" / "freight_yard_art_pass.json"
ART_PASS_CSV = REPO_ROOT / "Design" / "HostileCity" / "freight_yard_art_placement_list.csv"
ART_PASS_MD = REPO_ROOT / "Design" / "HostileCity" / "FREIGHT_YARD_ART_PLACEMENT_LIST.md"
BLOCKOUT_JSON = REPO_ROOT / "Design" / "HostileCity" / "freight_yard_layout.json"
INTAKE_CONTRACT = REPO_ROOT / "Design" / "Art" / "intake_contract.json"


def _collect_blockout_anchor_ids(layout: dict) -> set[str]:
    ids: set[str] = set()
    for b in layout["building_index"]:
        ids.add(b["id"])
    for s in layout["internal_industrial_streets"]:
        ids.add(s["id"])
    fy = layout["freight_yard_b5"]
    ids.add(fy["id"])
    ids.add(fy["main_gate"]["id"])
    ids.add(fy["boss_arena"]["id"])
    for group in ("structures", "gantries", "internal_rail_sidings", "rolling_stock", "industrial_props"):
        for item in fy[group]:
            ids.add(item["id"])
    for r in layout["rooftop_shortcuts"]:
        ids.add(r["id"])
        for seg in r["segments"]:
            ids.add(seg["id"])
    return ids


def _build_mock_unreal(level_exists: bool = True, in_pie: bool = False, dirty_maps: list | None = None):
    mod = types.ModuleType("unreal")

    class Name(str):
        pass

    class Vector:
        def __init__(self, x=0.0, y=0.0, z=0.0):
            self.x, self.y, self.z = x, y, z

    class Rotator:
        def __init__(self, pitch=0.0, yaw=0.0, roll=0.0):
            self.pitch, self.yaw, self.roll = pitch, yaw, roll

    class LinearColor:
        def __init__(self, r=0.0, g=0.0, b=0.0, a=1.0):
            self.r, self.g, self.b, self.a = r, g, b, a

    class StaticMesh:
        def __init__(self, path):
            self.path = path

    class Material:
        def __init__(self, name, pkg_path):
            self.name = name
            self.pkg_path = pkg_path
            self.expressions = []
            self.connections = {}
            self.compiled = False
            self.saved = False

    class MaterialFactoryNew:
        pass

    class MaterialExpression:
        def __init__(self, kind, x, y):
            self.kind = kind
            self.x, self.y = x, y
            self.props = {}

        def set_editor_property(self, k, v):
            self.props[k] = v

    class MaterialExpressionConstant3Vector(MaterialExpression):
        pass

    class MaterialExpressionConstant(MaterialExpression):
        pass

    class MaterialProperty:
        MP_BASE_COLOR = "MP_BASE_COLOR"
        MP_METALLIC = "MP_METALLIC"
        MP_ROUGHNESS = "MP_ROUGHNESS"
        MP_SPECULAR = "MP_SPECULAR"

    class MaterialEditingLibrary:
        @staticmethod
        def create_material_expression(mat, cls, x, y):
            expr = cls(cls.__name__, x, y)
            mat.expressions.append(expr)
            return expr

        @staticmethod
        def connect_material_property(expr, out_name, prop):
            # Track on the expression itself; tests inspect mat.expressions & connections
            expr.props["_connected_to"] = prop
            return True

        @staticmethod
        def recompile_material(mat):
            mat.compiled = True

    class StaticMeshComponent:
        def __init__(self):
            self.mesh = None
            self.materials = {}
            self.props = {}
            self.collision_profile = None

        def set_static_mesh(self, mesh):
            self.mesh = mesh

        def set_material(self, idx, mat):
            self.materials[idx] = mat

        def set_editor_property(self, k, v):
            self.props[k] = v

        def set_collision_profile_name(self, name):
            self.collision_profile = str(name)

    class StaticMeshActor:
        def __init__(self, loc, rot):
            self.location = loc
            self.rotation = rot
            self.scale = Vector(1, 1, 1)
            self.label = ""
            self.folder = ""
            self.props = {"tags": [], "static_mesh_component": StaticMeshComponent()}

        def set_actor_label(self, label):
            self.label = label

        def set_folder_path(self, folder):
            self.folder = folder

        def get_folder_path(self):
            return self.folder

        def set_actor_scale3d(self, scale):
            self.scale = scale

        def set_editor_property(self, k, v):
            self.props[k] = v

        def get_editor_property(self, k):
            return self.props.get(k)

    # Shared state for subsystems
    assets_store: dict[str, object] = {
        "/Engine/BasicShapes/Cube.Cube": StaticMesh("/Engine/BasicShapes/Cube.Cube"),
        "/Engine/BasicShapes/Cylinder.Cylinder": StaticMesh("/Engine/BasicShapes/Cylinder.Cylinder"),
    }
    if level_exists:
        assets_store["/Game/Generated/HostileCity/L_HostileCity_FreightYard"] = object()

    level_actors: list[StaticMeshActor] = []
    saved_levels: list[str] = []
    loaded_levels: list[str] = []

    class AssetTools:
        def create_asset(self, name, root, cls, factory):
            pkg = f"{root}/{name}"
            mat = cls(name, pkg)
            assets_store[pkg] = mat
            return mat

    class AssetToolsHelpers:
        @staticmethod
        def get_asset_tools():
            return AssetTools()

    class LevelEditorSubsystem:
        def load_level(self, path):
            loaded_levels.append(path)
            return True

        def save_current_level(self):
            saved_levels.append(loaded_levels[-1] if loaded_levels else "")
            return True

    class UnrealEditorSubsystem:
        def get_game_world(self):
            return object() if in_pie else None

    class EditorActorSubsystem:
        def get_all_level_actors(self):
            return list(level_actors)

        def spawn_actor_from_class(self, cls, loc, rot):
            actor = cls(loc, rot)
            level_actors.append(actor)
            return actor

        def destroy_actor(self, actor):
            level_actors.remove(actor)

    class EditorAssetSubsystem:
        def does_asset_exist(self, path):
            return path in assets_store

        def load_asset(self, path):
            return assets_store.get(path)

        def save_loaded_asset(self, asset, only_if_is_dirty=False):
            if hasattr(asset, "saved"):
                asset.saved = True
            return True

    class EditorLoadingAndSavingUtils:
        @staticmethod
        def get_dirty_map_packages():
            return list(dirty_maps or [])

    subsystems = {
        LevelEditorSubsystem: LevelEditorSubsystem(),
        UnrealEditorSubsystem: UnrealEditorSubsystem(),
        EditorActorSubsystem: EditorActorSubsystem(),
        EditorAssetSubsystem: EditorAssetSubsystem(),
    }

    mod.Name = Name
    mod.Vector = Vector
    mod.Rotator = Rotator
    mod.LinearColor = LinearColor
    mod.StaticMesh = StaticMesh
    mod.Material = Material
    mod.MaterialFactoryNew = MaterialFactoryNew
    mod.MaterialExpressionConstant3Vector = MaterialExpressionConstant3Vector
    mod.MaterialExpressionConstant = MaterialExpressionConstant
    mod.MaterialProperty = MaterialProperty
    mod.MaterialEditingLibrary = MaterialEditingLibrary
    mod.StaticMeshActor = StaticMeshActor
    mod.AssetToolsHelpers = AssetToolsHelpers
    mod.LevelEditorSubsystem = LevelEditorSubsystem
    mod.UnrealEditorSubsystem = UnrealEditorSubsystem
    mod.EditorActorSubsystem = EditorActorSubsystem
    mod.EditorAssetSubsystem = EditorAssetSubsystem
    mod.EditorLoadingAndSavingUtils = EditorLoadingAndSavingUtils
    mod.get_editor_subsystem = lambda cls: subsystems[cls]
    mod._state = {
        "assets": assets_store,
        "actors": level_actors,
        "loaded_levels": loaded_levels,
        "saved_levels": saved_levels,
    }
    return mod


class TestFreightYardArtPass(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.art = json.loads(ART_PASS_JSON.read_text(encoding="utf-8"))
        cls.layout = json.loads(BLOCKOUT_JSON.read_text(encoding="utf-8"))
        cls.intake = json.loads(INTAKE_CONTRACT.read_text(encoding="utf-8"))

    def test_01_required_categories_and_schema(self):
        self.assertEqual(self.art["target_level"], "/Game/Generated/HostileCity/L_HostileCity_FreightYard")
        cats = {p["category"] for p in self.art["placements"]}
        self.assertEqual(cats, {"industrial_door", "loading_bay", "rail_prop", "gantry"})
        self.assertGreaterEqual(len(self.art["materials"]), 5)

        mat_ids = {m["id"] for m in self.art["materials"]}
        seen_ids = set()
        for p in self.art["placements"]:
            pid = p["placement_id"]
            self.assertNotIn(pid, seen_ids, f"Duplicate placement_id {pid}")
            seen_ids.add(pid)
            self.assertIn(p["material_id"], mat_ids)
            for vec_key in ("location_cm", "scale"):
                for axis in ("x", "y", "z"):
                    self.assertIsInstance(p[vec_key][axis], (int, float))
            self.assertGreater(p["scale"]["x"], 0)
            self.assertGreater(p["scale"]["y"], 0)
            self.assertGreater(p["scale"]["z"], 0)
            col = p["collision"]
            self.assertIn(col["profile"], {"BlockAll", "BlockAllDynamic", "NoCollision"})
            self.assertIn(col["type"], {"BlockAll", "BlockAllDynamic", "NoCollision_VisualTrim"})
            self.assertIsInstance(col["nav_affecting"], bool)
            self.assertEqual(col["bounds_cm"]["x"], round(p["scale"]["x"] * 100))
            self.assertEqual(col["bounds_cm"]["y"], round(p["scale"]["y"] * 100))
            self.assertEqual(col["bounds_cm"]["z"], round(p["scale"]["z"] * 100))
            self.assertTrue(len(p["dependencies"]) >= 3)

    def test_02_route_anchors_match_blockout_layout(self):
        valid_anchors = _collect_blockout_anchor_ids(self.layout)
        for p in self.art["placements"]:
            self.assertIn(
                p["route_anchor"],
                valid_anchors,
                f"Placement {p['placement_id']} references unknown anchor {p['route_anchor']}",
            )

    def test_03_bridge_join_and_d3_completely_untouched(self):
        policy = self.art["non_destructive_policy"]
        self.assertFalse(policy["modifies_blockout_geometry"])
        self.assertFalse(policy["touches_bridge_join"])
        self.assertFalse(policy["touches_d3_flooded_works"])
        self.assertFalse(policy["touches_friendly_city"])
        self.assertFalse(policy["touches_hospital_shop_morning_build"])

        forbidden_anchors = {
            "bldg_01_pump_house_b1",
            "r3_pipe_bridge_b1",
            "conn_road_bridgehead_join",
            "conn_road_riverbank_quay",
            "conn_rail_external_join",
        }
        exclusion_points = [
            ("bridge_landing", self.layout["join_anchors"]["bridge_landing"]["local_gate_marker_cm"], 2500.0),
            ("riverbank", self.layout["join_anchors"]["riverbank"]["local_gate_marker_cm"], 2500.0),
            ("rail_alignment", self.layout["join_anchors"]["rail_alignment"]["local_gate_marker_cm"], 2500.0),
            ("d3_nw", self.layout["d3_flooded_works"]["candidates"]["nw_pump_house_b1"]["entrance_location_cm"], 3000.0),
            ("d3_ne", self.layout["d3_flooded_works"]["candidates"]["ne_industrial_belt"]["entrance_location_cm"], 3000.0),
        ]
        for p in self.art["placements"]:
            self.assertNotIn(p["route_anchor"], forbidden_anchors)
            self.assertNotIn(p["outliner_folder"], policy["forbidden_outliner_folders"])
            px, py = p["location_cm"]["x"], p["location_cm"]["y"]
            for name, pt, min_dist in exclusion_points:
                dist = math.hypot(px - pt[0], py - pt[1])
                self.assertGreaterEqual(
                    dist,
                    min_dist,
                    f"Placement {p['placement_id']} is too close ({dist:.0f} cm) to excluded zone {name}",
                )

    def test_04_no_friendly_city_hospital_shop_or_fabricated_approvals(self):
        forbidden_terms = (
            "friendly city",
            "hospital",
            "shop",
            "morning build",
            "park bench",
            "flower",
            "cafe",
            "gazebo",
            "picket",
            "lamppost",
        )
        blob = json.dumps(self.art["placements"]).lower()
        for term in forbidden_terms:
            self.assertNotIn(term, blob, f"Forbidden term {term!r} found in art pass placements")

        repo_approved_paths = set(self.intake["scenery_slots"].values()) | {
            s["target"] for s in self.intake["character_slots"]
        }
        for p in self.art["placements"]:
            status = p["approval_status"]
            self.assertIn(status, {"APPROVED_IN_REPO", "UE_ENGINE_FALLBACK_PENDING_INTAKE"})
            if status == "APPROVED_IN_REPO":
                self.assertIn(p["asset_ref"], repo_approved_paths)
            else:
                self.assertTrue(p["asset_ref"].startswith("/Engine/"))
                self.assertTrue(
                    any(d.startswith("PENDING_ART_INTAKE:") for d in p["dependencies"]),
                    f"Fallback placement {p['placement_id']} missing PENDING_ART_INTAKE dependency",
                )

    def test_05_csv_and_markdown_parity(self):
        with ART_PASS_CSV.open("r", encoding="utf-8", newline="") as fh:
            rows = list(csv.DictReader(fh))
        self.assertEqual(len(rows), len(self.art["placements"]))
        by_id = {p["placement_id"]: p for p in self.art["placements"]}
        md_text = ART_PASS_MD.read_text(encoding="utf-8")
        for row in rows:
            pid = row["placement_id"]
            self.assertIn(pid, by_id)
            p = by_id[pid]
            self.assertEqual(row["category"], p["category"])
            self.assertEqual(row["route_anchor"], p["route_anchor"])
            self.assertEqual(row["collision_profile"], p["collision"]["profile"])
            self.assertEqual(row["material_id"], p["material_id"])
            self.assertEqual(float(row["scale_x"]), p["scale"]["x"])
            self.assertIn(f"`{pid}`", md_text)

    def test_06_mocked_unreal_dry_run_and_idempotency(self):
        import apply_hostile_freight_yard_art_pass as applier

        mock_unreal = _build_mock_unreal(level_exists=True)
        # Pre-populate existing blockout + join + D3 actors that MUST remain untouched
        actors_sub = mock_unreal.get_editor_subsystem(mock_unreal.EditorActorSubsystem)
        preserved_folders = [
            "HostileCity_FreightYard/00_UNCONFIRMED_JOIN_ANCHORS",
            "HostileCity_FreightYard/02_B5_FreightYard_Core",
            "HostileCity_FreightYard/06_Connecting_Roads_Configured",
            "HostileCity_FreightYard/07_D3_Flooded_Works_Configured",
        ]
        preserved = []
        for idx, folder in enumerate(preserved_folders):
            a = actors_sub.spawn_actor_from_class(
                mock_unreal.StaticMeshActor, mock_unreal.Vector(idx * 100, 0, 0), mock_unreal.Rotator()
            )
            a.set_actor_label(f"Existing_{idx}")
            a.set_folder_path(folder)
            preserved.append(a)

        old_unreal = sys.modules.get("unreal")
        sys.modules["unreal"] = mock_unreal
        try:
            res1 = applier.apply_art_pass()
            self.assertEqual(res1["total_spawned"], len(self.art["placements"]))
            self.assertEqual(len(res1["materials_created"]), len(self.art["materials"]))
            self.assertEqual(len(res1["materials_reused"]), 0)
            self.assertEqual(res1["removed_prior_art_actors"], 0)
            self.assertEqual(len(mock_unreal._state["actors"]), len(preserved) + len(self.art["placements"]))
            self.assertEqual(len(mock_unreal._state["saved_levels"]), 1)

            # Verify every rusted material compiled, saved, and wired all 4 PBR properties
            for mdef in self.art["materials"]:
                mat = mock_unreal._state["assets"][mdef["package_path"]]
                self.assertTrue(mat.compiled)
                self.assertTrue(mat.saved)
                wired = {e.props.get("_connected_to") for e in mat.expressions}
                self.assertEqual(wired, {"MP_BASE_COLOR", "MP_METALLIC", "MP_ROUGHNESS", "MP_SPECULAR"})

            # Verify all preserved blockout/join/D3 actors are still intact
            for a in preserved:
                self.assertIn(a, mock_unreal._state["actors"])

            # Run a second time to verify idempotency
            res2 = applier.apply_art_pass()
            self.assertEqual(res2["removed_prior_art_actors"], len(self.art["placements"]))
            self.assertEqual(res2["total_spawned"], len(self.art["placements"]))
            self.assertEqual(len(res2["materials_created"]), 0)
            self.assertEqual(len(res2["materials_reused"]), len(self.art["materials"]))
            self.assertEqual(len(mock_unreal._state["actors"]), len(preserved) + len(self.art["placements"]))
            for a in preserved:
                self.assertIn(a, mock_unreal._state["actors"])
        finally:
            if old_unreal is None:
                sys.modules.pop("unreal", None)
            else:
                sys.modules["unreal"] = old_unreal

    def test_07_mocked_unreal_safety_guards(self):
        import apply_hostile_freight_yard_art_pass as applier

        old_unreal = sys.modules.get("unreal")
        try:
            # Missing blockout level
            sys.modules["unreal"] = _build_mock_unreal(level_exists=False)
            with self.assertRaises(RuntimeError):
                applier.apply_art_pass()

            # Active PIE
            sys.modules["unreal"] = _build_mock_unreal(level_exists=True, in_pie=True)
            with self.assertRaises(RuntimeError):
                applier.apply_art_pass()

            # Dirty maps
            sys.modules["unreal"] = _build_mock_unreal(level_exists=True, dirty_maps=["/Game/DirtyMap"])
            with self.assertRaises(RuntimeError):
                applier.apply_art_pass()
        finally:
            if old_unreal is None:
                sys.modules.pop("unreal", None)
            else:
                sys.modules["unreal"] = old_unreal


if __name__ == "__main__":
    unittest.main()
