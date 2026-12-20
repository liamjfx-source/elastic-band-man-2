"""Unreal Editor 5.9 Python: Non-destructive art pass for Hostile City Freight Yard.

Dresses the existing separate blockout level:
    /Game/Generated/HostileCity/L_HostileCity_FreightYard

Guardrails:
- Does NOT rebuild or alter blockout geometry.
- Does NOT touch bridge join (00_UNCONFIRMED_JOIN_ANCHORS / 06_Connecting_Roads_Configured)
  or D3 Flooded Works (07_D3_Flooded_Works_Configured).
- Does NOT touch Friendly City, Woodland, hospital, shop, morning build, V1, or live build.
- Idempotent: re-running clears only actors inside 10_ArtPass_* .. 13_ArtPass_*.
"""
from __future__ import annotations

import json
from pathlib import Path
from typing import Any

REPO_ROOT = Path(__file__).resolve().parents[2]
ART_PASS_PATH = REPO_ROOT / "Design" / "HostileCity" / "freight_yard_art_pass.json"
EXPECTED_LEVEL = "/Game/Generated/HostileCity/L_HostileCity_FreightYard"
MATERIAL_ROOT = "/Game/Generated/HostileCity/Materials"

OWNED_ART_PASS_FOLDERS = frozenset(
    {
        "HostileCity_FreightYard/10_ArtPass_IndustrialDoors",
        "HostileCity_FreightYard/11_ArtPass_LoadingBays",
        "HostileCity_FreightYard/12_ArtPass_RailProps",
        "HostileCity_FreightYard/13_ArtPass_Gantries",
    }
)

FORBIDDEN_FOLDERS = frozenset(
    {
        "HostileCity_FreightYard/00_UNCONFIRMED_JOIN_ANCHORS",
        "HostileCity_FreightYard/06_Connecting_Roads_Configured",
        "HostileCity_FreightYard/07_D3_Flooded_Works_Configured",
    }
)

VALID_COLLISION_PROFILES = frozenset({"BlockAll", "BlockAllDynamic", "NoCollision"})


def load_art_pass(path: Path = ART_PASS_PATH) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as fh:
        data = json.load(fh)
    if data.get("target_level") != EXPECTED_LEVEL:
        raise ValueError(f"Unexpected target_level: {data.get('target_level')!r}")
    for p in data.get("placements", []):
        folder = p.get("outliner_folder", "")
        if folder not in OWNED_ART_PASS_FOLDERS:
            raise ValueError(f"Placement {p.get('placement_id')} uses unowned folder {folder!r}")
        if folder in FORBIDDEN_FOLDERS:
            raise ValueError(f"Placement {p.get('placement_id')} targets forbidden folder {folder!r}")
        profile = p.get("collision", {}).get("profile")
        if profile not in VALID_COLLISION_PROFILES:
            raise ValueError(f"Invalid collision profile {profile!r} on {p.get('placement_id')}")
    return data


def hex_to_linear_color(unreal_mod: Any, swatch: str) -> Any:
    def to_linear(channel_hex: str) -> float:
        x = int(channel_hex, 16) / 255.0
        return x / 12.92 if x <= 0.04045 else ((x + 0.055) / 1.055) ** 2.4

    r, g, b = (to_linear(swatch[i : i + 2]) for i in (0, 2, 4))
    return unreal_mod.LinearColor(r, g, b, 1.0)


def ensure_rusted_materials(
    unreal_mod: Any,
    assets_sub: Any,
    material_defs: list[dict[str, Any]],
) -> tuple[dict[str, Any], list[str], list[str]]:
    """Create or load project-original rusted procedural materials under MATERIAL_ROOT."""
    library = unreal_mod.MaterialEditingLibrary
    factory = unreal_mod.MaterialFactoryNew()
    tools = unreal_mod.AssetToolsHelpers.get_asset_tools()

    materials: dict[str, Any] = {}
    created: list[str] = []
    reused: list[str] = []

    for mdef in material_defs:
        mat_id = mdef["id"]
        pkg_path = mdef["package_path"]
        if not pkg_path.startswith(MATERIAL_ROOT + "/"):
            raise ValueError(f"Material {mat_id} path outside {MATERIAL_ROOT}: {pkg_path}")

        if assets_sub.does_asset_exist(pkg_path):
            existing = assets_sub.load_asset(pkg_path)
            if existing is None:
                raise RuntimeError(f"Existing material failed to load: {pkg_path}")
            materials[mat_id] = existing
            reused.append(mat_id)
            continue

        mat = tools.create_asset(mat_id, MATERIAL_ROOT, unreal_mod.Material, factory)
        if not isinstance(mat, unreal_mod.Material):
            raise RuntimeError(f"Cannot create procedural rusted material {mat_id}")

        tint = library.create_material_expression(
            mat, unreal_mod.MaterialExpressionConstant3Vector, -420, -140
        )
        metallic = library.create_material_expression(
            mat, unreal_mod.MaterialExpressionConstant, -420, 40
        )
        roughness = library.create_material_expression(
            mat, unreal_mod.MaterialExpressionConstant, -420, 140
        )
        specular = library.create_material_expression(
            mat, unreal_mod.MaterialExpressionConstant, -420, 240
        )

        tint.set_editor_property("constant", hex_to_linear_color(unreal_mod, mdef["base_color_hex"]))
        metallic.set_editor_property("r", float(mdef["metallic"]))
        roughness.set_editor_property("r", float(mdef["roughness"]))
        specular.set_editor_property("r", float(mdef["specular"]))

        ok = (
            library.connect_material_property(tint, "", unreal_mod.MaterialProperty.MP_BASE_COLOR)
            and library.connect_material_property(metallic, "", unreal_mod.MaterialProperty.MP_METALLIC)
            and library.connect_material_property(roughness, "", unreal_mod.MaterialProperty.MP_ROUGHNESS)
            and library.connect_material_property(specular, "", unreal_mod.MaterialProperty.MP_SPECULAR)
        )
        if not ok:
            raise RuntimeError(f"Failed to connect material properties for {mat_id}")

        library.recompile_material(mat)
        if not assets_sub.save_loaded_asset(mat, only_if_is_dirty=False):
            raise RuntimeError(f"Failed to save generated material {mat_id}")

        materials[mat_id] = mat
        created.append(mat_id)

    return materials, created, reused


def _is_owned_art_pass_actor(actor: Any) -> bool:
    folder = str(actor.get_folder_path() or "")
    if folder in FORBIDDEN_FOLDERS:
        return False
    if folder in OWNED_ART_PASS_FOLDERS:
        return True
    tags = actor.get_editor_property("tags") or []
    return any(str(t) == "EBM_FY_ART_PASS=1" for t in tags)


def clear_prior_art_pass_actors(actors_sub: Any) -> int:
    """Idempotently remove only prior art-pass actors; never touch blockout, join, or D3."""
    removed = 0
    for actor in list(actors_sub.get_all_level_actors()):
        if _is_owned_art_pass_actor(actor):
            actors_sub.destroy_actor(actor)
            removed += 1
    return removed


def apply_art_pass(art_pass_path: Path = ART_PASS_PATH) -> dict[str, Any]:
    """Apply the Hostile City Freight Yard art pass onto the existing separate blockout level."""
    import unreal  # Imported inside function so offline validation can inspect helpers cleanly

    spec = load_art_pass(art_pass_path)
    target_level = spec["target_level"]

    get_sub = unreal.get_editor_subsystem
    levels_sub = get_sub(unreal.LevelEditorSubsystem)
    editor_sub = get_sub(unreal.UnrealEditorSubsystem)
    actors_sub = get_sub(unreal.EditorActorSubsystem)
    assets_sub = get_sub(unreal.EditorAssetSubsystem)

    if not all((levels_sub, editor_sub, actors_sub, assets_sub)):
        raise RuntimeError("Unreal Editor subsystems unavailable; run inside UE 5.9 Editor.")
    if editor_sub.get_game_world():
        raise RuntimeError("Run outside Play-In-Editor (PIE).")
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Save or close dirty maps before running the Freight Yard art pass.")
    if not assets_sub.does_asset_exist(target_level):
        raise RuntimeError(
            f"Blockout level {target_level} does not exist. "
            "Run Content/Python/generate_hostile_freight_yard.py first."
        )

    if not levels_sub.load_level(target_level):
        raise RuntimeError(f"Failed to load target level {target_level}")

    materials, created_mats, reused_mats = ensure_rusted_materials(
        unreal, assets_sub, spec["materials"]
    )

    mesh_cache: dict[str, Any] = {}
    for p in spec["placements"]:
        ref = p["asset_ref"]
        if ref not in mesh_cache:
            mesh = assets_sub.load_asset(ref)
            if not isinstance(mesh, unreal.StaticMesh):
                raise RuntimeError(f"Required StaticMesh asset missing or invalid: {ref}")
            mesh_cache[ref] = mesh

    removed_prior = clear_prior_art_pass_actors(actors_sub)

    spawned_by_category: dict[str, int] = {}
    for p in spec["placements"]:
        loc = p["location_cm"]
        rot = p["rotation_deg"]
        sc = p["scale"]
        col = p["collision"]

        actor = actors_sub.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(float(loc["x"]), float(loc["y"]), float(loc["z"])),
            unreal.Rotator(
                pitch=float(rot["pitch"]),
                yaw=float(rot["yaw"]),
                roll=float(rot["roll"]),
            ),
        )
        if actor is None:
            raise RuntimeError(f"Failed to spawn art-pass actor {p['placement_id']}")

        actor.set_actor_label(p["label"])
        actor.set_folder_path(p["outliner_folder"])
        actor.set_actor_scale3d(unreal.Vector(float(sc["x"]), float(sc["y"]), float(sc["z"])))
        actor.set_editor_property(
            "tags",
            [
                unreal.Name("EBM_FY_ART_PASS=1"),
                unreal.Name(f"EBM_FY_ART_ID={p['placement_id']}"),
                unreal.Name(f"EBM_FY_ART_CAT={p['category']}"),
                unreal.Name(f"EBM_FY_ART_ANCHOR={p['route_anchor']}"),
            ],
        )

        comp = actor.get_editor_property("static_mesh_component")
        comp.set_static_mesh(mesh_cache[p["asset_ref"]])
        comp.set_material(0, materials[p["material_id"]])
        comp.set_editor_property("use_default_collision", False)
        comp.set_collision_profile_name(unreal.Name(col["profile"]))
        comp.set_editor_property("cast_shadow", col["profile"] != "NoCollision")

        cat = p["category"]
        spawned_by_category[cat] = spawned_by_category.get(cat, 0) + 1

    if not levels_sub.save_current_level():
        raise RuntimeError(f"Failed to save level {target_level}")

    return {
        "pass_id": spec["pass_id"],
        "target_level": target_level,
        "materials_created": created_mats,
        "materials_reused": reused_mats,
        "removed_prior_art_actors": removed_prior,
        "spawned_by_category": spawned_by_category,
        "total_spawned": sum(spawned_by_category.values()),
    }


if __name__ == "__main__":
    summary = apply_art_pass()
    print(json.dumps(summary, indent=2))
