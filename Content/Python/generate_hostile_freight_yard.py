"""Run via Unreal Editor > File > Execute Python Script.

Builds the isolated Hostile City Freight Yard & approach blockout level
(/Game/Generated/HostileCity/L_HostileCity_FreightYard) from
Design/HostileCity/freight_yard_layout.json.

Strict safety & Option D gating rules:
- Separate level ONLY; never edits Friendly City, Woodland, V1, or live builds.
- Zero Friendly City furnishings.
- All six Option D join anchors (world_origin, scale, riverbank, bridge_landing,
  road_height, rail_alignment) and d3_location default to UNCONFIRMED (None).
- Connecting roads (bridgehead join, riverbank quay join, external rail join)
  are STRICTLY GATED and NOT placed until all six join inputs are supplied.
- D3 Flooded Works entrance and its connecting approach road are STRICTLY GATED
  and NOT placed until d3_location is explicitly supplied.
"""

from __future__ import annotations

import json
import math
import os
from pathlib import Path
from typing import Any

import unreal

REPO_ROOT = Path(__file__).resolve().parents[2]
LAYOUT_PATH = REPO_ROOT / "Design" / "HostileCity" / "freight_yard_layout.json"

CUBE_ASSET = "/Engine/BasicShapes/Cube.Cube"
CYLINDER_ASSET = "/Engine/BasicShapes/Cylinder.Cylinder"
NON_CONTENT_ACTORS = {"WorldSettings", "LevelScriptActor", "Brush"}

REQUIRED_JOIN_KEYS = (
    "world_origin",
    "scale",
    "riverbank",
    "bridge_landing",
    "road_height",
    "rail_alignment",
)

ROOT_FOLDER = "HostileCity_FreightYard"


def load_layout(path: Path = LAYOUT_PATH) -> dict[str, Any]:
    with path.open("r", encoding="utf-8") as fh:
        return json.load(fh)


def resolve_join_config(
    join_config: dict[str, Any] | None = None,
    config_path: str | Path | None = None,
) -> dict[str, Any]:
    """Load optional configurable join inputs from dict, file, or env var."""
    merged: dict[str, Any] = {}
    env_path = os.environ.get("EBM_HOSTILE_JOIN_CONFIG")
    source_path = config_path or env_path
    if source_path:
        with Path(source_path).open("r", encoding="utf-8") as fh:
            loaded = json.load(fh)
            if not isinstance(loaded, dict):
                raise ValueError("join_config JSON file must contain an object")
            merged.update(loaded)
    if join_config is not None:
        if not isinstance(join_config, dict):
            raise ValueError("join_config must be a dict or None")
        merged.update(join_config)
    return merged


def evaluate_gates(
    layout: dict[str, Any],
    config: dict[str, Any],
) -> dict[str, Any]:
    """Determine which gated inputs are present and whether connecting roads/D3 unlock."""
    missing_join: list[str] = []
    for key in REQUIRED_JOIN_KEYS:
        val = config.get(key)
        if val is None:
            missing_join.append(key)

    join_unlocked = len(missing_join) == 0
    if join_unlocked:
        scale = float(config["scale"])
        if scale <= 0:
            raise ValueError("join_config.scale must be > 0")
        origin = config["world_origin"]
        if not (isinstance(origin, (list, tuple)) and len(origin) == 3):
            raise ValueError("join_config.world_origin must be a 3-element [x, y, z] list")
        road_height = float(config["road_height"])
    else:
        scale = 1.0
        origin = [0.0, 0.0, 0.0]
        road_height = 0.0

    d3_raw = config.get("d3_location")
    d3_unlocked = d3_raw is not None
    d3_resolved: dict[str, Any] | None = None
    if d3_unlocked:
        candidates = layout["d3_flooded_works"]["candidates"]
        if isinstance(d3_raw, str):
            if d3_raw not in candidates:
                raise ValueError(
                    f"Unknown d3_location candidate '{d3_raw}'; expected one of {sorted(candidates)} or {{x, y, z}}"
                )
            cand = candidates[d3_raw]
            d3_resolved = {
                "mode": d3_raw,
                "label": cand["label"],
                "entrance_location_cm": list(cand["entrance_location_cm"]),
                "cistern_center_cm": list(cand["cistern_center_cm"]),
                "approach_road_points_cm": [list(pt) for pt in cand["approach_road_points_cm"]],
            }
        elif isinstance(d3_raw, dict) and all(k in d3_raw for k in ("x", "y", "z")):
            ex, ey, ez = float(d3_raw["x"]), float(d3_raw["y"]), float(d3_raw["z"])
            d3_resolved = {
                "mode": "custom",
                "label": "Custom configured D3 Flooded Works location",
                "entrance_location_cm": [ex, ey, ez],
                "cistern_center_cm": [ex - 1200.0, ey - 1000.0, ez],
                "approach_road_points_cm": [
                    [ex, ey + 2600.0, ez],
                    [ex, ey, ez],
                ],
            }
        else:
            raise ValueError("d3_location must be a candidate key string or {'x', 'y', 'z'} dict")

    missing_all = list(missing_join)
    if not d3_unlocked:
        missing_all.append("d3_location")

    return {
        "join_unlocked": join_unlocked,
        "missing_join_inputs": missing_join,
        "d3_unlocked": d3_unlocked,
        "d3_resolved": d3_resolved,
        "missing_required_inputs": missing_all,
        "origin_cm": [float(origin[0]), float(origin[1]), float(origin[2])],
        "scale": scale,
        "road_height_cm": road_height,
    }


def _xform_point(pt: list[float] | tuple[float, float, float], gate: dict[str, Any]) -> tuple[float, float, float]:
    s = gate["scale"]
    ox, oy, oz = gate["origin_cm"]
    rz = gate["road_height_cm"]
    return (ox + float(pt[0]) * s, oy + float(pt[1]) * s, oz + rz + float(pt[2]) * s)


def _xform_size(sz: list[float] | tuple[float, float, float], gate: dict[str, Any]) -> tuple[float, float, float]:
    s = gate["scale"]
    return (float(sz[0]) * s, float(sz[1]) * s, float(sz[2]) * s)


def _same_level(world: Any, target: str) -> bool:
    return world is not None and world.get_path_name().split(".")[0] == target


def _actor_records(actor_subsystem: Any) -> list[Any]:
    return [
        a for a in actor_subsystem.get_all_level_actors()
        if a.get_class().get_name() not in NON_CONTENT_ACTORS
    ]


class _Spawner:
    def __init__(self, actors_sub: Any, cube_mesh: Any, cyl_mesh: Any, gate: dict[str, Any]) -> None:
        self.actors_sub = actors_sub
        self.cube_mesh = cube_mesh
        self.cyl_mesh = cyl_mesh
        self.gate = gate
        self.spawned: list[Any] = []
        self.folders: set[str] = set()
        self.connecting_road_actors: int = 0
        self.d3_actors: int = 0

    def _tag_and_file(self, actor: Any, label: str, folder: str, tags: list[str]) -> Any:
        full_folder = f"{ROOT_FOLDER}/{folder}"
        actor.set_actor_label(label)
        actor.set_folder_path(full_folder)
        actor.set_editor_property("tags", [unreal.Name(t) for t in tags])
        self.folders.add(full_folder)
        self.spawned.append(actor)
        return actor

    def spawn_box(
        self,
        label: str,
        folder: str,
        center_cm: list[float] | tuple[float, float, float],
        size_cm: list[float] | tuple[float, float, float],
        yaw_deg: float = 0.0,
        tags: list[str] | None = None,
        collision: str = "BlockAll",
        world_space: bool = False,
    ) -> Any:
        loc = tuple(center_cm) if world_space else _xform_point(center_cm, self.gate)
        sz = tuple(size_cm) if world_space else _xform_size(size_cm, self.gate)
        actor = self.actors_sub.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(*loc),
            unreal.Rotator(pitch=0.0, yaw=float(yaw_deg), roll=0.0),
        )
        if actor is None:
            raise RuntimeError(f"Failed to spawn box actor {label}")
        mesh = actor.get_editor_property("static_mesh_component")
        mesh.set_static_mesh(self.cube_mesh)
        mesh.set_editor_property("use_default_collision", False)
        actor.set_actor_scale3d(unreal.Vector(sz[0] / 100.0, sz[1] / 100.0, sz[2] / 100.0))
        mesh.set_collision_profile_name(unreal.Name(collision))
        return self._tag_and_file(actor, label, folder, tags or [])

    def spawn_cylinder(
        self,
        label: str,
        folder: str,
        center_cm: list[float] | tuple[float, float, float],
        diameter_cm: float,
        height_cm: float,
        tags: list[str] | None = None,
        collision: str = "BlockAll",
        world_space: bool = False,
    ) -> Any:
        loc = tuple(center_cm) if world_space else _xform_point(center_cm, self.gate)
        s = 1.0 if world_space else self.gate["scale"]
        actor = self.actors_sub.spawn_actor_from_class(
            unreal.StaticMeshActor,
            unreal.Vector(*loc),
            unreal.Rotator(pitch=0.0, yaw=0.0, roll=0.0),
        )
        if actor is None:
            raise RuntimeError(f"Failed to spawn cylinder actor {label}")
        mesh = actor.get_editor_property("static_mesh_component")
        mesh.set_static_mesh(self.cyl_mesh)
        mesh.set_editor_property("use_default_collision", False)
        d_scaled = float(diameter_cm) * s
        h_scaled = float(height_cm) * s
        actor.set_actor_scale3d(unreal.Vector(d_scaled / 100.0, d_scaled / 100.0, h_scaled / 100.0))
        mesh.set_collision_profile_name(unreal.Name(collision))
        return self._tag_and_file(actor, label, folder, tags or [])

    def spawn_sign(
        self,
        label: str,
        folder: str,
        location_cm: list[float] | tuple[float, float, float],
        text: str,
        yaw_deg: float = 0.0,
        world_size: float = 120.0,
        tags: list[str] | None = None,
        world_space: bool = False,
    ) -> Any:
        loc = tuple(location_cm) if world_space else _xform_point(location_cm, self.gate)
        actor = self.actors_sub.spawn_actor_from_class(
            unreal.TextRenderActor,
            unreal.Vector(*loc),
            unreal.Rotator(pitch=0.0, yaw=float(yaw_deg), roll=0.0),
        )
        if actor is None:
            raise RuntimeError(f"Failed to spawn signage actor {label}")
        text_comp = actor.get_editor_property("text_render")
        if text_comp is not None:
            text_comp.set_text(text)
            text_comp.set_world_size(float(world_size))
        actor.set_actor_enable_collision(False)
        return self._tag_and_file(actor, label, folder, tags or [])

    def spawn_polyline_strip(
        self,
        prefix: str,
        folder: str,
        points_cm: list[list[float]],
        width_cm: float,
        thickness_cm: float,
        tags: list[str],
        world_space: bool = False,
        is_connecting_road: bool = False,
        is_d3: bool = False,
    ) -> int:
        count = 0
        for idx in range(len(points_cm) - 1):
            p0, p1 = points_cm[idx], points_cm[idx + 1]
            dx = float(p1[0]) - float(p0[0])
            dy = float(p1[1]) - float(p0[1])
            length = math.hypot(dx, dy)
            if length < 1.0:
                continue
            mid = [
                (float(p0[0]) + float(p1[0])) / 2.0,
                (float(p0[1]) + float(p1[1])) / 2.0,
                (float(p0[2]) + float(p1[2])) / 2.0,
            ]
            yaw = math.degrees(math.atan2(dy, dx))
            self.spawn_box(
                label=f"{prefix}_seg{idx + 1}",
                folder=folder,
                center_cm=mid,
                size_cm=[length, width_cm, thickness_cm],
                yaw_deg=yaw,
                tags=tags,
                world_space=world_space,
            )
            count += 1
            if is_connecting_road:
                self.connecting_road_actors += 1
            if is_d3:
                self.d3_actors += 1
        return count


def _spawn_portal_frame(
    spawner: _Spawner,
    prefix: str,
    folder: str,
    center_cm: list[float],
    opening_width_cm: float,
    lintel_height_cm: float,
    sign_text: str,
    tags: list[str],
    is_d3: bool = False,
) -> None:
    half_w = opening_width_cm / 2.0
    pillar_w = 120.0
    cx, cy, cz = float(center_cm[0]), float(center_cm[1]), float(center_cm[2])
    spawner.spawn_box(
        f"{prefix}_pillar_L", folder,
        [cx - half_w, cy, cz + lintel_height_cm / 2.0],
        [pillar_w, pillar_w, lintel_height_cm],
        tags=tags + ["hc_entrance_frame"],
    )
    spawner.spawn_box(
        f"{prefix}_pillar_R", folder,
        [cx + half_w, cy, cz + lintel_height_cm / 2.0],
        [pillar_w, pillar_w, lintel_height_cm],
        tags=tags + ["hc_entrance_frame"],
    )
    spawner.spawn_box(
        f"{prefix}_lintel", folder,
        [cx, cy, cz + lintel_height_cm + 50.0],
        [opening_width_cm + pillar_w * 2.0, pillar_w + 40.0, 100.0],
        tags=tags + ["hc_entrance_frame"],
    )
    spawner.spawn_sign(
        f"{prefix}_sign", folder,
        [cx, cy, cz + lintel_height_cm + 160.0],
        sign_text,
        world_size=130.0,
        tags=tags + ["hc_entrance_sign"],
    )
    if is_d3:
        spawner.d3_actors += 4


def generate(
    join_config: dict[str, Any] | None = None,
    config_path: str | Path | None = None,
    layout_path: Path = LAYOUT_PATH,
    overwrite_existing: bool = False,
) -> dict[str, Any]:
    """Generate the isolated Hostile City Freight Yard Unreal level."""
    layout = load_layout(layout_path)
    config = resolve_join_config(join_config=join_config, config_path=config_path)
    gate = evaluate_gates(layout, config)

    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    env = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    if not all((levels, env, actors, assets)):
        raise RuntimeError("Required Unreal Editor subsystems are unavailable")
    if env.get_game_world():
        raise RuntimeError("Stop Play-in-Editor before generating Hostile City Freight Yard")
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Save or close dirty maps before generating Hostile City Freight Yard")

    cube_mesh = assets.load_asset(CUBE_ASSET)
    cyl_mesh = assets.load_asset(CYLINDER_ASSET)
    if not isinstance(cube_mesh, unreal.StaticMesh) or not isinstance(cyl_mesh, unreal.StaticMesh):
        raise RuntimeError("Engine BasicShapes Cube/Cylinder meshes are unavailable")

    target = layout["target_level"]
    if assets.does_asset_exist(target) and not overwrite_existing:
        raise RuntimeError(
            f"Target level {target} already exists; pass overwrite_existing=True or delete it manually"
        )

    if not levels.new_level(target, is_partitioned_world=False):
        raise RuntimeError(f"Could not create standalone level {target}")
    world = env.get_editor_world()
    if not _same_level(world, target):
        raise RuntimeError(f"Unreal did not switch to standalone level {target}")
    if _actor_records(actors):
        raise RuntimeError("New level is not blank; refusing to place Hostile City blockout over existing actors")

    settings = world.get_world_settings()
    settings.set_editor_property("default_game_mode", unreal.GameModeBase.static_class())

    spawner = _Spawner(actors, cube_mesh, cyl_mesh, gate)

    # 0. UNCONFIRMED JOIN GATE BEACONS (always emitted for any missing required input)
    for key in gate["missing_join_inputs"]:
        anchor = layout["join_anchors"][key]
        mx, my, mz = anchor["local_gate_marker_cm"]
        spawner.spawn_cylinder(
            label=f"GATE_UNCONFIRMED_{key.upper()}",
            folder="00_Unconfirmed_Join_Gates",
            center_cm=[mx, my, mz + 450.0],
            diameter_cm=120.0,
            height_cm=900.0,
            tags=["hc_unconfirmed_join_gate", f"gate_{key}"],
            collision="NoCollision",
        )
        spawner.spawn_sign(
            label=f"SIGN_UNCONFIRMED_{key.upper()}",
            folder="00_Unconfirmed_Join_Gates",
            location_cm=[mx, my, mz + 980.0],
            text=f"UNCONFIRMED JOIN: {key.upper()} (CONNECTING ROADS GATED)",
            world_size=110.0,
            tags=["hc_unconfirmed_join_gate", f"gate_{key}"],
        )

    if not gate["d3_unlocked"]:
        spawner.spawn_sign(
            label="SIGN_UNCONFIRMED_D3_FLOODED_WORKS",
            folder="00_Unconfirmed_Join_Gates",
            location_cm=[18500.0, 4400.0, 950.0],
            text="UNCONFIRMED: D3 FLOODED WORKS (NW B1 vs NE D1 — NOT PLACED UNTIL CONFIGURED)",
            world_size=120.0,
            tags=["hc_unconfirmed_join_gate", "gate_d3_location"],
        )

    # 1. BUILDING INDEX (all 6 industrial/authority structures + readable entrances)
    for bldg in layout["building_index"]:
        spawner.spawn_box(
            label=f"HC_{bldg['id']}",
            folder=bldg["folder"],
            center_cm=bldg["center_cm"],
            size_cm=bldg["size_cm"],
            yaw_deg=bldg["yaw_deg"],
            tags=["hc_building_index", f"grid_{bldg['grid']}", bldg["id"]],
        )
        _spawn_portal_frame(
            spawner=spawner,
            prefix=f"HC_ENT_{bldg['id']}",
            folder=bldg["folder"],
            center_cm=bldg["entrance_cm"],
            opening_width_cm=420.0,
            lintel_height_cm=380.0,
            sign_text=bldg["entrance_sign"],
            tags=["hc_building_index_entrance", bldg["id"]],
        )

    # 2. B5 FREIGHT YARD (main gate, surface boss arena, sheds, docks, gantries, internal sidings, rolling stock, industrial props)
    fy = layout["freight_yard_b5"]
    mg = fy["main_gate"]
    _spawn_portal_frame(
        spawner=spawner,
        prefix="HC_B5_MAIN_GATE",
        folder="02_B5_Freight_Yard",
        center_cm=mg["center_cm"],
        opening_width_cm=mg["opening_width_cm"],
        lintel_height_cm=mg["lintel_height_cm"],
        sign_text=mg["sign_text"],
        tags=["hc_b5_freight_yard", "hc_b5_main_gate"],
    )

    arena = fy["boss_arena"]
    spawner.spawn_cylinder(
        label="HC_B5_BOSS_ARENA_PAD",
        folder="02_B5_Freight_Yard",
        center_cm=arena["center_cm"],
        diameter_cm=arena["radius_cm"] * 2.0,
        height_cm=arena["pad_height_cm"],
        tags=["hc_b5_freight_yard", "hc_b5_boss_arena"],
    )
    spawner.spawn_sign(
        label="HC_B5_BOSS_ARENA_SIGN",
        folder="02_B5_Freight_Yard",
        location_cm=[arena["center_cm"][0], arena["center_cm"][1], arena["center_cm"][2] + 520.0],
        text=arena["sign_text"],
        world_size=140.0,
        tags=["hc_b5_freight_yard", "hc_b5_boss_arena"],
    )

    for st in fy["structures"]:
        spawner.spawn_box(
            label=f"HC_{st['id']}",
            folder="02_B5_Freight_Yard",
            center_cm=st["center_cm"],
            size_cm=st["size_cm"],
            yaw_deg=st["yaw_deg"],
            tags=["hc_b5_freight_yard", st["kind"]],
        )

    for g in fy["gantries"]:
        gx, gy, gz = g["center_cm"]
        half_span = g["span_cm"] / 2.0
        leg_h = g["leg_height_cm"]
        beam_t = g["beam_thickness_cm"]
        spawner.spawn_box(
            f"HC_{g['id']}_leg_A", "02_B5_Freight_Yard",
            [gx - half_span, gy, gz + leg_h / 2.0], [100, 100, leg_h],
            tags=["hc_b5_freight_yard", "overhead_gantry_crane"],
        )
        spawner.spawn_box(
            f"HC_{g['id']}_leg_B", "02_B5_Freight_Yard",
            [gx + half_span, gy, gz + leg_h / 2.0], [100, 100, leg_h],
            tags=["hc_b5_freight_yard", "overhead_gantry_crane"],
        )
        spawner.spawn_box(
            f"HC_{g['id']}_bridge_beam", "02_B5_Freight_Yard",
            [gx, gy, gz + leg_h + beam_t / 2.0], [g["span_cm"] + 200, 240, beam_t],
            tags=["hc_b5_freight_yard", "overhead_gantry_crane"],
        )

    for sid in fy["internal_rail_sidings"]:
        spawner.spawn_polyline_strip(
            prefix=f"HC_{sid['id']}_ballast",
            folder="02_B5_Freight_Yard",
            points_cm=[sid["start_cm"], sid["end_cm"]],
            width_cm=sid["ballast_width_cm"],
            thickness_cm=25.0,
            tags=["hc_b5_freight_yard", "internal_rail_siding"],
        )

    for rs in fy["rolling_stock"]:
        spawner.spawn_box(
            label=f"HC_{rs['id']}",
            folder="02_B5_Freight_Yard",
            center_cm=rs["center_cm"],
            size_cm=rs["size_cm"],
            yaw_deg=rs["yaw_deg"],
            tags=["hc_b5_freight_yard", "rolling_stock", rs["kind"]],
        )

    for prop in fy["industrial_props"]:
        spawner.spawn_box(
            label=f"HC_{prop['id']}",
            folder="02_B5_Freight_Yard",
            center_cm=prop["center_cm"],
            size_cm=prop["size_cm"],
            yaw_deg=prop["yaw_deg"],
            tags=["hc_b5_freight_yard", "industrial_prop", prop["kind"]],
        )

    # 3. INTERNAL INDUSTRIAL STREETS (non-connecting internal blockout lanes only)
    for street in layout["internal_industrial_streets"]:
        spawner.spawn_polyline_strip(
            prefix=f"HC_{street['id']}",
            folder="03_Internal_Industrial_Streets",
            points_cm=street["points_cm"],
            width_cm=street["width_cm"],
            thickness_cm=street["thickness_cm"],
            tags=["hc_internal_street", street["id"]],
            is_connecting_road=False,
        )

    # 4. INDUSTRIAL INFILL BLOCKS & ROOFTOP SHORTCUTS
    for blk in layout["industrial_infill_blocks"]:
        spawner.spawn_box(
            label=f"HC_{blk['id']}",
            folder="04_Industrial_Infill",
            center_cm=blk["center_cm"],
            size_cm=blk["size_cm"],
            yaw_deg=blk["yaw_deg"],
            tags=["hc_industrial_infill", blk["kind"]],
        )

    for route in layout["rooftop_shortcuts"]:
        for seg in route["segments"]:
            spawner.spawn_box(
                label=f"HC_{seg['id']}",
                folder="05_Rooftop_Shortcuts",
                center_cm=seg["center_cm"],
                size_cm=seg["size_cm"],
                yaw_deg=seg["yaw_deg"],
                tags=["hc_rooftop_shortcut", route["id"], seg["kind"]],
            )

    # 5. INSPECTION PLAYER START (at B5 Freight Yard approach)
    pstart = actors.spawn_actor_from_class(
        unreal.PlayerStart,
        unreal.Vector(*_xform_point([22600.0, 26600.0, 120.0], gate)),
        unreal.Rotator(pitch=0.0, yaw=45.0, roll=0.0),
    )
    if pstart is not None:
        spawner._tag_and_file(pstart, "HC_Inspection_PlayerStart", "02_B5_Freight_Yard", ["hc_player_start"])

    # 6. GATED CONNECTING ROADS (ONLY placed when ALL 6 join inputs are supplied)
    if gate["join_unlocked"]:
        bl = config["bridge_landing"]
        rb = config["riverbank"]
        ra = config["rail_alignment"]

        bridge_pt = [float(bl["x_cm"]), float(bl["y_cm"]), float(bl["z_cm"])]
        target_spine = list(_xform_point(layout["gated_connecting_roads"][0]["internal_target_cm"], gate))
        spawner.spawn_polyline_strip(
            prefix="HC_CONN_bridgehead_join_road",
            folder="06_Connecting_Roads_Configured",
            points_cm=[bridge_pt, target_spine],
            width_cm=float(bl.get("deck_width_cm", 950.0)),
            thickness_cm=25.0,
            tags=["hc_connecting_road", "conn_road_bridgehead_join"],
            world_space=True,
            is_connecting_road=True,
        )

        quay_x = float(rb["east_bank_x_cm"])
        quay_z = float(rb["quay_top_z_cm"])
        quay_pts = [
            [quay_x + 400.0, target_spine[1] + 9000.0 * gate["scale"], quay_z],
            [quay_x + 400.0, bridge_pt[1], quay_z],
            [quay_x + 400.0, target_spine[1] - 7500.0 * gate["scale"], quay_z],
        ]
        spawner.spawn_polyline_strip(
            prefix="HC_CONN_riverbank_quay_road",
            folder="06_Connecting_Roads_Configured",
            points_cm=quay_pts,
            width_cm=800.0 * gate["scale"],
            thickness_cm=25.0,
            tags=["hc_connecting_road", "conn_road_riverbank_quay"],
            world_space=True,
            is_connecting_road=True,
        )

        rail_entry = [float(ra["entry_x_cm"]), float(ra["entry_y_cm"]), float(ra["z_cm"])]
        rail_pts = [rail_entry] + [
            list(_xform_point(pt, gate))
            for pt in layout["gated_connecting_roads"][2]["internal_waypoints_cm"]
        ]
        spawner.spawn_polyline_strip(
            prefix="HC_CONN_external_rail_join",
            folder="06_Connecting_Roads_Configured",
            points_cm=rail_pts,
            width_cm=float(ra.get("gauge_cm", 150.0)) * 2.2,
            thickness_cm=25.0,
            tags=["hc_connecting_road", "conn_rail_external_join"],
            world_space=True,
            is_connecting_road=True,
        )

    # 7. GATED D3 FLOODED WORKS ENTRANCE & APPROACH ROAD (ONLY placed when d3_location is supplied)
    if gate["d3_unlocked"] and gate["d3_resolved"] is not None:
        d3 = gate["d3_resolved"]
        _spawn_portal_frame(
            spawner=spawner,
            prefix="HC_D3_FLOODED_WORKS_PORTAL",
            folder="07_D3_Flooded_Works_Configured",
            center_cm=d3["entrance_location_cm"],
            opening_width_cm=520.0,
            lintel_height_cm=420.0,
            sign_text=f"D3 FLOODED WORKS ({d3['mode'].upper()})",
            tags=["hc_d3_flooded_works", f"d3_mode_{d3['mode']}"],
            is_d3=True,
        )
        spawner.spawn_cylinder(
            label="HC_D3_CISTERN_BASIN",
            folder="07_D3_Flooded_Works_Configured",
            center_cm=d3["cistern_center_cm"],
            diameter_cm=1800.0,
            height_cm=120.0,
            tags=["hc_d3_flooded_works", "d3_cistern_basin"],
        )
        spawner.d3_actors += 1
        spawner.spawn_polyline_strip(
            prefix="HC_CONN_d3_approach_road",
            folder="07_D3_Flooded_Works_Configured",
            points_cm=d3["approach_road_points_cm"],
            width_cm=650.0,
            thickness_cm=20.0,
            tags=["hc_connecting_road", "hc_d3_flooded_works", "conn_road_d3_approach"],
            is_connecting_road=True,
            is_d3=True,
        )

    if not levels.save_current_level():
        raise RuntimeError(f"Could not save generated level {target}")

    summary = {
        "map": target,
        "actors_spawned": len(spawner.spawned),
        "connecting_roads_placed": spawner.connecting_road_actors,
        "d3_entrance_placed": gate["d3_unlocked"],
        "d3_actors_spawned": spawner.d3_actors,
        "d3_resolved_mode": gate["d3_resolved"]["mode"] if gate["d3_resolved"] else None,
        "join_unlocked": gate["join_unlocked"],
        "missing_required_inputs": gate["missing_required_inputs"],
        "outliner_folders": sorted(spawner.folders),
    }
    unreal.log(json.dumps(summary))
    return summary


if __name__ == "__main__":
    generate()
