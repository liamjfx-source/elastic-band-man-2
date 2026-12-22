"""Non-destructive UE5.9 recovery candidate for Motion_v1 compressed pose drift.

EBM_MOTION_REPAIR_MODE=diagnose (default), repair, or verify.
Never modifies the original rig, source sequences, project settings or maps.
"""
from datetime import datetime, timezone
import hashlib
import json
import os
from pathlib import Path

from ebm_motion import generate as gen


VERSION = "Motion_v2"
DESTINATION = f"{gen.HERO}/{VERSION}"
OUTPUTS = {clip: f"{DESTINATION}/AN_EBM_{clip}" for clip in gen.FRAMES}
SETTINGS = f"{DESTINATION}/BCS_EBM_Precision"
CODEC = "/Script/Engine.AnimCompress_BitwiseCompressOnly"
TAG = "EBM_Motion_Repair"
FORMATS = ("translation_compression_format", "rotation_compression_format",
           "scale_compression_format")


def ensure_fresh(ue, content):
    for path in (*OUTPUTS.values(), SETTINGS):
        base = gen.package_base(content, path)
        if ue.EditorAssetLibrary.does_asset_exist(path) or any(base.parent.glob(base.name + ".*")):
            raise RuntimeError(f"Recovery target already exists: {path}. Retain it and use a fresh copy.")


def precision_format(ue):
    # Resolve the reflected enum, not an integer with an assumed mapping.
    return ue.AnimationCompressionFormat.ACF_NONE


def verify_settings(ue, settings):
    gen.require_asset(settings, SETTINGS, ue.AnimBoneCompressionSettings)
    codecs = settings.get_editor_property("codecs")
    if len(codecs) != 1 or codecs[0].get_class().get_path_name() != CODEC:
        raise RuntimeError("Expected exactly the precision bitwise codec")
    codec = codecs[0]
    if codec.get_outer() != settings:
        raise RuntimeError("Codec must be owned by the new settings asset")
    expected = precision_format(ue)
    if any(codec.get_editor_property(prop) != expected for prop in FORMATS):
        raise RuntimeError("Precision format did not persist")
    return settings


def create_settings(ue):
    cls = ue.load_class(None, CODEC)
    if cls is None:
        raise RuntimeError("Bitwise compression codec unavailable")
    expected = precision_format(ue)
    settings = ue.AssetToolsHelpers.get_asset_tools().create_asset(
        SETTINGS.rsplit("/", 1)[-1], DESTINATION, ue.AnimBoneCompressionSettings,
        ue.AnimBoneCompressionSettingsFactory(), overwrite_existing=False)
    gen.require_asset(settings, SETTINGS, ue.AnimBoneCompressionSettings)
    codec = ue.new_object(cls, outer=settings, name="EBMPrecisionCodec")
    if codec is None:
        raise RuntimeError("Could not create precision codec")
    for prop in FORMATS:
        codec.set_editor_property(prop, expected)
    settings.set_editor_property("codecs", [codec])
    return verify_settings(ue, settings)


def source_signature(input_hashes):
    sources = {key: gen.sha256(Path(gen.__file__).with_name(key)) for key in
               ("__init__.py", "generate.py", "pose.py", "choreography.py")}
    return hashlib.sha256(json.dumps([sources, input_hashes], sort_keys=True).encode()).hexdigest()


def repair_signature(protected, profile):
    # The new assets are linked to the exact old clip packages, rig, precision
    # settings and revision of the repair script, not merely to their names.
    payload = [protected, profile, gen.sha256(Path(__file__))]
    return hashlib.sha256(json.dumps(payload, sort_keys=True).encode()).hexdigest()


def diagnose(ue, asset, rig, mesh, names):
    """Expose whether the known mismatch is sensitive to retarget evaluation.

    Diagnostic only. Retarget-disabled poses can never satisfy the release gate.
    """
    bone, frame = "spine_03", 1
    if bone not in names:
        raise RuntimeError("Known failure bone is absent")
    expected_local = gen.bake_tracks(rig, "Hang")[frame]
    expected_world = rig.world(expected_local)
    records = {}
    api = ue.AnimPoseExtensions
    for mode in ("RAW", "COMPRESSED"):
        for retarget in (False, True):
            opts = ue.AnimPoseEvaluationOptions(
                evaluation_type=getattr(ue.AnimDataEvalType, mode),
                should_retarget=retarget, optional_skeletal_mesh=mesh)
            pose = api.get_anim_pose_at_frame(asset, frame, opts)
            if not api.is_valid(pose):
                raise RuntimeError(f"Invalid diagnostic pose {mode} {retarget}")
            result = {}
            for space, expected in (("LOCAL", expected_local), ("WORLD", expected_world)):
                actual = gen.transform(api.get_bone_pose(
                    pose, names[bone], getattr(ue.AnimPoseSpaces, space)))
                target = expected[bone]
                result[space.lower()] = {
                    "actual_translation_cm": list(actual.p),
                    "expected_translation_cm": list(target.p),
                    "position_error_cm": gen.distance(actual.p, target.p),
                    "rotation_agreement": abs(gen.dot(actual.q, target.q)),
                    "scale_ratio": actual.s / target.s,
                }
            records[f"{mode.lower()}_retarget_{int(retarget)}"] = result
    return {"clip": "Hang", "frame": frame, "bone": names[bone], "poses": records}


def execute(ue, mode, report):
    if mode not in ("diagnose", "repair", "verify"):
        raise ValueError("Expected diagnose, repair or verify")
    if not ue.SystemLibrary.get_engine_version().startswith("5.9."):
        raise RuntimeError("UE5.9 required")
    lib = ue.EditorAssetLibrary
    content = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve()
    if mode == "repair":
        ensure_fresh(ue, content)
    mesh = gen.require_asset(lib.load_asset(gen.INPUTS["Character"]), gen.INPUTS["Character"], ue.SkeletalMesh)
    skeleton = mesh.get_editor_property("skeleton")
    if not isinstance(skeleton, ue.Skeleton):
        raise RuntimeError("Original skeleton missing")
    for name in ("Walk", "Run"):
        gen.require_asset(lib.load_asset(gen.INPUTS[name]), gen.INPUTS[name], ue.AnimSequence, skeleton)
    inputs = [*gen.INPUTS.values(), skeleton.get_path_name().split(".", 1)[0]]
    before_inputs = gen.input_hashes(ue, content, inputs)
    signature = source_signature(before_inputs)
    protected = gen.input_hashes(ue, content, [*inputs, *gen.OUTPUTS.values()])
    rig, names = gen.read_rig(ue, skeleton, mesh)
    frames = {clip: gen.bake_tracks(rig, clip) for clip in gen.FRAMES}
    originals = {clip: gen.require_asset(lib.load_asset(path), path, ue.AnimSequence, skeleton)
                 for clip, path in gen.OUTPUTS.items()}
    report.update(version=VERSION, mode=mode, stage="source_raw", engine=ue.SystemLibrary.get_engine_version(),
                  protected=protected, source_signature=signature, evaluated={}, saved={})
    for clip, original in originals.items():
        # Before creating anything, require the original bake to match its exact inputs.
        gen.verify_sequence(ue, original, clip, frames[clip], names, mesh, rig, signature, False)
    report["original_hang"] = diagnose(ue, originals["Hang"], rig, mesh, names)
    if gen.input_hashes(ue, content, protected) != protected:
        raise RuntimeError("Protected input changed")
    if mode == "diagnose":
        report["stage"] = "complete"
        return

    report["stage"] = "precision_settings"
    if mode == "repair":
        settings = create_settings(ue)
        if not lib.save_loaded_asset(settings, only_if_is_dirty=False):
            raise RuntimeError("Could not save new compression profile")
    else:
        settings = verify_settings(ue, lib.load_asset(SETTINGS))
    profile = gen.input_hashes(ue, content, [SETTINGS])
    fingerprint = repair_signature(protected, profile)
    report.update(profile=profile, fingerprint=fingerprint)
    if mode == "verify":
        existing = gen.input_hashes(ue, content, OUTPUTS.values())

    candidates = {}
    for clip, path in OUTPUTS.items():
        report["stage"] = f"{mode}_{clip}"
        if mode == "repair":
            # Explicitly duplicate only the validated v1 source. Fresh path guard
            # runs again to catch a conflicting edit during the session.
            base = gen.package_base(content, path)
            if lib.does_asset_exist(path) or any(base.parent.glob(base.name + ".*")):
                raise RuntimeError(f"Output appeared: {path}")
            asset = gen.require_asset(lib.duplicate_asset(gen.OUTPUTS[clip], path),
                                      path, ue.AnimSequence, skeleton)
            asset.set_editor_property("bone_compression_settings", settings)
            asset.set_editor_property("do_not_override_compression", True)
            asset.set_editor_property("allow_frame_stripping", False)
            # The source was validated above; duplicate APIs need not copy metadata.
            lib.set_metadata_tag(asset, gen.TAG, signature)
            lib.set_metadata_tag(asset, TAG, fingerprint)
        else:
            asset = gen.require_asset(lib.load_asset(path), path, ue.AnimSequence, skeleton)
        if (asset.get_editor_property("bone_compression_settings") != settings
                or not asset.get_editor_property("do_not_override_compression")
                or lib.get_metadata_tag(asset, TAG) != fingerprint):
            raise RuntimeError(f"Unexpected recovery profile or provenance: {clip}")
        candidates[clip] = asset
        if clip == "Hang":
            report["candidate_hang"] = diagnose(ue, asset, rig, mesh, names) if mode == "verify" else {}
        # Identical authored raw keys and the original full compressed pose gate.
        # Never accept a retarget-disabled result as a successful repair.
        report["evaluated"][clip] = gen.verify_sequence(
            ue, asset, clip, frames[clip], names, mesh, rig, signature, mode == "verify")

    if gen.input_hashes(ue, content, protected) != protected:
        raise RuntimeError("Protected packages changed during repair")
    if mode == "repair":
        for clip, asset in candidates.items():
            report["stage"] = f"save_{clip}"
            if not lib.save_loaded_asset(asset, only_if_is_dirty=False):
                raise RuntimeError(f"Failed to save recovery clip {clip}")
    report["saved"] = gen.input_hashes(ue, content, OUTPUTS.values())
    if mode == "verify" and report["saved"] != existing:
        raise RuntimeError("Recovery packages changed during independent verification")
    if (gen.input_hashes(ue, content, protected) != protected
            or gen.input_hashes(ue, content, [SETTINGS]) != profile):
        raise RuntimeError("Protected packages or profile changed")
    report["stage"] = "complete"


def compare(repair, verify):
    if (repair.get("status"), repair.get("stage"), repair.get("mode")) != ("passed", "complete", "repair"):
        raise ValueError("Successful repair receipt required")
    if (verify.get("status"), verify.get("stage"), verify.get("mode")) != ("passed", "complete", "verify"):
        raise ValueError("Successful independent verification receipt required")
    if not repair.get("started_utc") or not verify.get("started_utc") or repair["started_utc"] >= verify["started_utc"]:
        raise ValueError("Verification must follow the repair")
    for key in ("version", "engine", "protected", "profile", "fingerprint", "saved"):
        if key not in repair or key not in verify or repair[key] != verify[key]:
            raise ValueError(f"Receipts differ: {key}")
    if repair["version"] != VERSION or set(repair["saved"]) != set(OUTPUTS.values()):
        raise ValueError("Wrong recovery package set")
    for data, evaluation in ((repair, "raw"), (verify, "compressed")):
        if set(data.get("evaluated", {})) != set(gen.FRAMES):
            raise ValueError("Missing clip validation")
        for clip, frames in gen.FRAMES.items():
            value = data["evaluated"][clip]
            if (value.get("mode") != evaluation or value.get("samples") != frames + 1
                    or not 0 <= value.get("max_error_in_leg_lengths", float("inf")) <= 0.015):
                raise ValueError(f"Failed pose gate: {clip}")
        if not abs(data["evaluated"]["Stretch"].get("reach_ratio", 0) - gen.PEAK_REACH) <= 0.035:
            raise ValueError("Stretch reach failed")
    return True


def main():
    import unreal
    mode = os.environ.get("EBM_MOTION_REPAIR_MODE", "diagnose")
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    folder = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir())) / "EBMMotion"
    folder.mkdir(parents=True, exist_ok=True)
    report = {"status": "incomplete", "started_utc": stamp, "stage": "startup"}
    receipt = folder / f"{VERSION}_{stamp}.json"
    try:
        execute(unreal, mode, report)
        report["status"] = "passed"
    except Exception as exc:
        report["error"] = str(exc)
        raise
    finally:
        with receipt.open("x", encoding="utf-8") as stream:
            json.dump(report, stream, sort_keys=True, indent=2, allow_nan=False)
            stream.write("\n")
    unreal.log(f"Motion recovery {mode}: private receipt {receipt.name}")


if __name__ == "__main__":
    main()
