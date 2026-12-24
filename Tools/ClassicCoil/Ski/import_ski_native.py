"""Strict animation-only ski import into a disposable native Unreal candidate.

Call with Unreal Python after setting EBM_SKI_CANDIDATE, EBM_SKI_EXPORT,
EBM_SKI_SOURCE, EBM_SKI_RECEIPT. No default paths; no live edits.
"""
import hashlib
import json
import math
import os
from pathlib import Path
import re
import traceback

DEST = "/Game/Characters/ClassicCoil/Ski"
HERO = "/Game/Characters/ClassicCoil/SK_Coil.SK_Coil"
SKELETON = "/Game/Characters/ClassicCoil/SK_Coil_Skeleton.SK_Coil_Skeleton"
TABLE = "Source/ElasticBandManV2/SkiMotion/SkiClips.inl"
SOURCES = {
    "Tools/ClassicCoil/Ski/author_ski.py",
    "Tools/ClassicCoil/Ski/ski_poses.py",
    "Tools/ClassicCoil/motion.py",
    "Tools/ClassicCoil/skin.py",
    TABLE,
    "Source/ElasticBandManV2/SkiMotion/Fitting.inl",
}


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def preflight(export, source):
    data = json.loads((export / "ski_actions.json").read_text(encoding="utf8"))
    if (data["format"], data["rig"], data["skeleton"], data["directory"], data["fps"], data["unit"]) != (
            1, "Classic Coil", SKELETON, DEST, 30, "centimetre"):
        raise ValueError("wrong rig/export format")
    if int(data["blender"].split(".")[0]) < 5:
        raise ValueError("production import requires Blender 5.x or later")
    bones = data["bones"]
    if len(bones) != 47 or len(set(bones)) != 47 or bones[0] != "root":
        raise ValueError("wrong bone manifest")
    if set(data["source_sha256"]) != SOURCES:
        raise ValueError("source manifest is incomplete or unexpected")
    for name in SOURCES:
        if sha(source / name) != data["source_sha256"][name]:
            raise ValueError("source hash mismatch: " + name)
    table = (source / TABLE).read_text(encoding="utf8")
    clips = {key: (int(n), int(loop))
             for key, n, loop in re.findall(r"COIL_SKI_CLIP\(\s*(\w+)\s*,\s*(\d+)\s*,\s*([01])\s*\)", table)}
    if len(clips) != 26 or len(data["files"]) != 26:
        raise ValueError("expected 26 clips")
    found = set()
    for f in data["files"]:
        k = f["key"]
        if k in found or k not in clips:
            raise ValueError("duplicate or unknown clip: " + k)
        found.add(k)
        n, loop = clips[k]
        if (f["file"], f["intervals"], f["samples"], int(f["loop"])) != (
                "AN_Coil_Ski_" + k + ".fbx", n, n + 1, loop):
            raise ValueError("clip timing or filename mismatch: " + k)
        if sha(export / f["file"]) != f["sha256"]:
            raise ValueError("FBX hash failed: " + k)
    lib = data["action_library"]
    if lib["file"] != "CoilSkiActions.blend" or sha(export / lib["file"]) != lib["sha256"]:
        raise ValueError("action library hash failed")
    return data


def native_import():
    import unreal
    project = Path(os.environ["EBM_SKI_CANDIDATE"]).resolve(strict=True)
    current = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_dir())).resolve(strict=True)
    if project != current or not (project / ".dot-disposable-ski-candidate").is_file():
        raise RuntimeError("explicit disposable candidate marker missing or project mismatch")
    export = Path(os.environ["EBM_SKI_EXPORT"]).resolve(strict=True)
    source = Path(os.environ["EBM_SKI_SOURCE"]).resolve(strict=True)
    receipt = Path(os.environ["EBM_SKI_RECEIPT"]).resolve()
    if receipt.exists():
        raise FileExistsError(receipt)
    data = preflight(export, source)
    lib = unreal.EditorAssetLibrary
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    hero = lib.load_asset(HERO)
    sk = lib.load_asset(SKELETON)
    if not hero or not sk or hero.get_editor_property("skeleton") != sk:
        raise RuntimeError("existing approved Classic Coil skeleton not found")
    # Fail before writing if any prior new animation exists; never overwrite.
    for f in data["files"]:
        if lib.does_asset_exist(DEST + "/" + Path(f["file"]).stem):
            raise RuntimeError("target already exists; use a clean disposable candidate")
    imported = []
    records = []
    try:
        for f in data["files"]:
            name = Path(f["file"]).stem
            target = DEST + "/" + name
            opt = unreal.FbxImportUI()
            opt.automated_import_should_detect_type = False
            opt.import_as_skeletal = True
            opt.import_mesh = False
            opt.import_animations = True
            opt.import_materials = False
            opt.import_textures = False
            opt.mesh_type_to_import = unreal.FBXImportType.FBXIT_ANIMATION
            opt.skeleton = sk
            opt.anim_sequence_import_data.set_editor_property("use_default_sample_rate", True)
            t = unreal.AssetImportTask()
            t.filename = str(export / f["file"])
            t.destination_path = DEST
            t.destination_name = name
            t.automated = True
            t.replace_existing = False
            t.save = False
            t.options = opt
            tools.import_asset_tasks([t])
            a = lib.load_asset(target)
            if not isinstance(a, unreal.AnimSequence):
                raise RuntimeError("animation not imported: " + name)
            if a.get_path_name() != target + "." + name or a.get_editor_property("skeleton") != sk:
                raise RuntimeError("asset path or skeleton mismatch: " + name)
            length = a.get_play_length()
            if not math.isfinite(length) or abs(length - f["intervals"] / 30.) > .002:
                raise RuntimeError("clip timing mismatch: " + name)
            if a.get_editor_property("enable_root_motion"):
                raise RuntimeError("unexpected root motion: " + name)
            imported.append(a)
            records.append(dict(path=a.get_path_name(), seconds=length, sha256=f["sha256"]))
        for a in imported:
            if not lib.save_loaded_asset(a):
                raise RuntimeError("failed to save " + a.get_path_name())
        status = dict(status="IMPORT_ONLY", clips=records, count=len(records),
                      skeleton=sk.get_path_name(), verified_in_game=False)
    except Exception:
        # Partial import is quarantined in this candidate; no destructive auto-cleanup.
        status = dict(status="FAILED_DISCARD_CANDIDATE", clips=records, error=traceback.format_exc())
        with receipt.open("x", encoding="utf8") as out:
            json.dump(status, out, indent=2)
        raise
    with receipt.open("x", encoding="utf8") as out:
        json.dump(status, out, indent=2)
    unreal.log("COIL_SKI_IMPORT_ONLY 26 clips; native motion still pending")


if __name__ == "__main__":
    native_import()
