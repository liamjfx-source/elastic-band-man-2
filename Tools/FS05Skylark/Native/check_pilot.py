"""Blender 5 background check of the #170 action on its public 47-bone rig.

Read only a trusted export made by the pinned author_pilot.py. Close the
Blender process after this check. No avatar mesh or native asset is needed.
"""
from pathlib import Path
import argparse
import math
import sys
import hashlib
import json


def require(ok, message):
    if not ok:
        raise ValueError(message)


def read_sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def pinned(source, name):
    manifest = json.loads((Path(__file__).resolve().parents[1]/"MANIFEST.json").read_text("utf8"))
    expected = next(spec["git_blobs"][name] for spec in manifest["source_dependencies"]
                    if name in spec["git_blobs"])
    data = (source / name).read_bytes()
    receipt = hashlib.sha1(b"blob "+str(len(data)).encode("ascii")+b"\0"+data).hexdigest()
    require(receipt == expected, "Different source file "+name)


def verify(source, export):
    import bpy
    from mathutils import Vector
    require(bpy.app.background and not bpy.data.filepath and bpy.app.version[0] >= 5,
            "Use a clean Blender 5 background process")
    for file in ("Tools/SkyPilot/import_pilot.py", "Tools/SkyPilot/author_pilot.py",
                 "Tools/SkyPilot/steering.py", "Tools/ClassicCoil/motion.py", "Tools/ClassicCoil/skin.py"):
        pinned(source, file)
    import importlib.util
    module = importlib.util.spec_from_file_location("pilot_preflight", source/"Tools/SkyPilot/import_pilot.py")
    tool = importlib.util.module_from_spec(module)
    module.loader.exec_module(tool)
    data = tool.preflight(export, source)
    require(not data["native_imported"] and not data["verified_in_engine"], "Use the untouched input export")
    path = export / data["files"][0]["file"]
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene = bpy.context.scene
    scene.render.fps = 30
    scene.unit_settings.system = "METRIC"
    scene.unit_settings.scale_length = .01
    result = bpy.ops.import_scene.fbx(filepath=str(path), use_anim=True, anim_offset=0.,
                                     ignore_leaf_bones=False, use_prepost_rot=True)
    require("FINISHED" in result and len(scene.objects)==1 and not bpy.data.meshes, "Animation-only FBX expected")
    driver = next(iter(scene.objects))
    require(driver.type=="ARMATURE" and set(driver.data.bones.keys())==set(data["bones"]), "Unexpected skeleton")
    require(len(bpy.data.actions)==1 and driver.animation_data and driver.animation_data.action, "Action missing")
    first, last = driver.animation_data.action.frame_range
    require(abs(last-first-60)<.001 and abs(first-round(first))<.001, "Incorrect animation length")
    max_hand = max_foot = max_hip = 0.
    for sample in range(61):
        scene.frame_set(round(first)+sample)
        pose = driver.pose.bones
        require(all(math.isfinite(v) for bone in pose for row in bone.matrix for v in row), "Non-finite pose")
        require(pose["root"].head.length<.001, "Root motion detected")
        max_hip = max(max_hip, (pose["pelvis"].head-Vector((0.,0.,80.))).length)
        angle = math.radians(38.*(sample/30.-1.))
        for side, suffix in ((-1,"_r"),(1,"_l")):
            # Work in the armature's centimetre coordinates. The local yoke
            # centre is 42 cm forward and 40 cm up from the seated hip.
            centre = Vector((side*18.*math.cos(angle), -42., 120.+side*18.*math.sin(angle)))
            grip = pose["hand"+suffix].head.lerp(pose["middle_01"+suffix].head,.72)
            max_hand = max(max_hand, (grip-centre).length)
            rest = Vector((side*12., -60.+side*2.6, 65.+side))
            max_foot = max(max_foot, (pose["foot"+suffix].head-rest).length)
    print(f"61 poses | 122 grip points | max cm from authored marks: hands {max_hand:.6f}, feet {max_foot:.6f}, hip {max_hip:.6f}")
    require(max_hand<.05 and max_foot<.05 and max_hip<.05, "Check grip, feet or hip drift")
    print("FBX", read_sha(path), "Blender round trip only. Check actual material, skeleton and contact in UE.")


if __name__=="__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--export", type=Path, required=True)
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    verify(args.source.resolve(strict=True),args.export.resolve(strict=True))
