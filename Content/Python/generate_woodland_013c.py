"""Run via Unreal Editor > File > Execute Python Script. Never edits the prototype."""

import json
import runpy
from pathlib import Path
import sys

import unreal

SCRIPTS = Path(__file__).resolve().parent
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))
from woodland_013c.geometry import (Anchor, LAYOUT_DIR, MARKER_PREFIX, check_actor_inventory,
                                   geometry)


CUBE = "/Engine/BasicShapes/Cube.Cube"
NON_CONTENT_ACTORS = {"WorldSettings", "LevelScriptActor", "Brush"}


def same_class(a, cls):
    return a.get_class() == cls.static_class()


def vector(coords):
    return unreal.Vector(*coords)


def actor_records(subsystem):
    return [a for a in subsystem.get_all_level_actors()
            if a.get_class().get_name() not in NON_CONTENT_ACTORS]


def same_level(world, target):
    # get_path_name of a World is commonly '/Game/.../Map.Map'.
    return world is not None and world.get_path_name().split(".")[0] == target


def inspect_map(actors, settings, plan, cube):
    if settings.get_editor_property("default_game_mode") != unreal.GameModeBase.static_class():
        raise RuntimeError("Generated blockout is not using the isolated preview game mode")
    check_actor_inventory((a.get_editor_property("tags") for a in actors), plan)
    # Check the persistent physical transforms and profiles on both initial generation
    # and reuse, without silently importing manually edited geometry as a valid preview.
    by_id = {p.key: p for p in plan.placements}
    for a in actors:
        tags = [str(tag) for tag in a.get_editor_property("tags")]
        key = next(t[len(MARKER_PREFIX):] for t in tags if t.startswith(MARKER_PREFIX))
        p = by_id[key]
        cls = unreal.StaticMeshActor if p.size else (
            unreal.PlayerStart if p.role == "player_start" else unreal.TargetPoint)
        if not same_class(a, cls):
            raise RuntimeError(f"Wrong actor class for {key}")
        xyz = a.get_actor_location()
        if any(abs(v - ref) > 0.1 for v, ref in zip((xyz.x, xyz.y, xyz.z), p.location)):
            raise RuntimeError(f"Unexpected actor transform for {key}")
        rot = a.get_actor_rotation()
        if any(abs((v - ref + 180) % 360 - 180) > 0.05
               for v, ref in zip((rot.pitch, rot.yaw, rot.roll), (p.pitch, p.yaw, 0))):
            raise RuntimeError(f"Unexpected actor rotation for {key}")
        if p.size:
            mesh = a.get_editor_property("static_mesh_component")
            if mesh.get_editor_property("static_mesh") != cube:
                raise RuntimeError(f"Unexpected mesh for {key}")
            scale = a.get_actor_scale3d()
            if any(abs(v - ref / 100) > 0.001
                   for v, ref in zip((scale.x, scale.y, scale.z), p.size)):
                raise RuntimeError(f"Unexpected mesh scale for {key}")
            if str(mesh.get_collision_profile_name()) != p.collision:
                raise RuntimeError(f"Unexpected collision profile for {key}")


def generate(anchor=Anchor()):
    validation = runpy.run_path(str(LAYOUT_DIR / "validate_layout.py"))
    plan = geometry(validation["read"](LAYOUT_DIR / "starter_layout.json"), anchor, validation["validate"])
    levels = unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
    env = unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
    actors = unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    assets = unreal.get_editor_subsystem(unreal.EditorAssetSubsystem)
    if not all((levels, env, actors, assets)):
        raise RuntimeError("Required Unreal Editor subsystems are unavailable")
    if env.get_game_world():
        raise RuntimeError("Stop Play-in-Editor before generating Woodland")
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Save or close dirty maps before generating Woodland")
    cube = assets.load_asset(CUBE)
    if not isinstance(cube, unreal.StaticMesh):
        raise RuntimeError("Engine BasicShapes Cube is unavailable")

    target = plan.map_path
    if assets.does_asset_exist(target):
        if not same_level(env.get_editor_world(), target) and not levels.load_level(target):
            raise RuntimeError(f"Could not open existing generated level {target}")
        world = env.get_editor_world()
        if not same_level(world, target):
            raise RuntimeError("Unreal did not switch to the requested generated level")
        inspect_map(actor_records(actors), world.get_world_settings(), plan, cube)
        unreal.log(f"Verified existing Woodland blockout: {target}; no actor was changed")
        return target

    if not levels.new_level(target, is_partitioned_world=False):
        raise RuntimeError(f"Could not create standalone level {target}")
    world = env.get_editor_world()
    if not same_level(world, target):
        raise RuntimeError("Unreal did not open the newly generated target")
    if actor_records(actors):
        raise RuntimeError("New level is not blank; refusing to put generated actors over it")
    settings = world.get_world_settings()
    # The project's EBMGameMode spawns the old prototype in StartPlay. This
    # level-specific override intentionally does not make the new map playable.
    settings.set_editor_property("default_game_mode", unreal.GameModeBase.static_class())

    for p in plan.placements:
        cls = unreal.StaticMeshActor if p.size else (
            unreal.PlayerStart if p.role == "player_start" else unreal.TargetPoint)
        a = actors.spawn_actor_from_class(cls, vector(p.location),
                                         unreal.Rotator(pitch=p.pitch, yaw=p.yaw, roll=0))
        if a is None:
            raise RuntimeError(f"Could not place {p.key}")
        a.set_actor_label("WL " + p.key)
        a.set_folder_path("Woodland_013C/" + p.role)
        a.set_editor_property("tags", [unreal.Name(tag) for tag in p.actor_tags(plan.fingerprint)])
        if p.size:
            component = a.get_editor_property("static_mesh_component")
            component.set_static_mesh(cube)
            component.set_editor_property("use_default_collision", False)
            a.set_actor_scale3d(vector(tuple(n / 100 for n in p.size)))
            component.set_collision_profile_name(unreal.Name(p.collision))
        elif p.role != "player_start":
            a.set_actor_enable_collision(False)

    inspect_map(actor_records(actors), settings, plan, cube)
    if not levels.save_current_level():
        raise RuntimeError(f"Could not save generated map {target}")
    unreal.log(json.dumps({"map": target, "fingerprint": plan.fingerprint,
                           "actors": len(plan.placements), "scope": "geometry-only preview"}))
    return target


if __name__ == "__main__":
    generate()
