"""Dot's private, animation-only export entry point. Never open a donor scene."""
import argparse
import hashlib
import json
from pathlib import Path
import sys

import bpy

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(HERE))
from ski_poses import CLIPS, MARK, sample, NATIVE
from skin import rig

PREFIX = "AN_Coil_Ski_"


def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def bake(arm, scene, name, intervals, destination):
    action = bpy.data.actions.new(PREFIX+name)
    action.use_fake_user = True
    arm.animation_data.action = action
    scene.frame_start, scene.frame_end = 1, intervals+1
    previous = {}
    for i in range(intervals+1):
        sample(arm, name, i/intervals).bake(arm, i+1, previous)
    scene.frame_set(1)
    bpy.context.view_layer.objects.active = arm
    arm.select_set(True)
    bpy.context.view_layer.update()
    path = destination/(action.name+".fbx")
    if path.exists():
        raise FileExistsError(path)
    # Match the approved pose axes, sample rate and root of author.py.
    result = bpy.ops.export_scene.fbx(
        filepath=str(path), use_selection=True, object_types={"ARMATURE"},
        apply_unit_scale=True, apply_scale_options="FBX_SCALE_UNITS",
        axis_forward="-Y", axis_up="Z", use_space_transform=False,
        add_leaf_bones=False, use_mesh_modifiers=False,
        bake_anim=True, bake_anim_use_nla_strips=False, bake_anim_use_all_actions=False,
        bake_anim_force_startend_keying=True, bake_anim_step=1.,
        bake_anim_simplify_factor=0., path_mode="STRIP", embed_textures=False)
    if "FINISHED" not in result or not path.is_file():
        raise RuntimeError("Incomplete export "+name)
    arm.animation_data.action = None
    return {"key": name, "file": path.name, "intervals": intervals, "samples": intervals+1,
            "loop": CLIPS[name][1], "sha256": digest(path)}


def export(destination):
    if not bpy.app.background or bpy.data.filepath:
        raise RuntimeError("Use a new factory-startup background process")
    destination = destination.resolve()
    if (destination.exists() or not destination.parent.is_dir() or ROOT in destination.parents
            or any((d/".git").exists() or any(d.glob("*.uproject")) for d in destination.parents)):
        raise ValueError("Use a new private output folder outside any project or checkout")
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = .01
    scene.render.fps = 30
    scene.render.fps_base = 1
    arm = rig()
    if len(arm.data.bones) != 47 or len(scene.objects) != 1 or bpy.data.meshes:
        raise ValueError("Only Classic Coil's public 47-bone armature can be exported")
    arm.animation_data_create()
    destination.mkdir(mode=0o700)
    actions = [bake(arm, scene, key, duration, destination)
               for key, (duration, _) in CLIPS.items()]
    arm.animation_data.action = bpy.data.actions[PREFIX+"Ready"]
    scene.frame_end = CLIPS["Ready"][0]+1
    scene.frame_set(1)
    library = destination/"CoilSkiActions.blend"
    if "FINISHED" not in bpy.ops.wm.save_as_mainfile(filepath=str(library), compress=True):
        raise RuntimeError("Action library save failed")
    sources = (HERE/"author_ski.py", HERE/"ski_poses.py", HERE.parent/"motion.py",
               HERE.parent/"skin.py", NATIVE/"SkiClips.inl", NATIVE/"Fitting.inl")
    manifest = {"format": 1, "rig": "Classic Coil", "bones": [b.name for b in arm.data.bones],
                "skeleton": "/Game/Characters/ClassicCoil/SK_Coil_Skeleton.SK_Coil_Skeleton",
                "directory": "/Game/Characters/ClassicCoil/Ski", "fps": 30, "unit": "centimetre",
                "blender": bpy.app.version_string, "fit_marks_zero_based": MARK,
                "files": actions, "action_library": {"file": library.name, "sha256": digest(library)},
                "source_sha256": {str(p.relative_to(ROOT).as_posix()): digest(p) for p in sources},
                "native_imported": False, "verified_in_engine": False}
    with (destination/"ski_actions.json").open("x", encoding="utf-8") as file:
        json.dump(manifest, file, indent=2)
        file.write("\n")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    export(parser.parse_args(sys.argv[sys.argv.index("--")+1:]).destination)
