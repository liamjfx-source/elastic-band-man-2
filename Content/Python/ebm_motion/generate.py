"""Execute in the UE5.9 Python commandlet. EBM_MOTION_MODE defaults to preflight."""
from datetime import datetime, timezone
import hashlib
import json
import math
import os
from pathlib import Path
import re

from ebm_motion.choreography import FPS, FRAMES, LOOPS, PEAK_REACH, bake_tracks
from ebm_motion.pose import Rig, Transform, distance, dot, hierarchy


VERSION = "Motion_v1"
HERO = "/Game/Characters/EBM"
DESTINATION = f"{HERO}/{VERSION}"
OUTPUTS = {clip: f"{DESTINATION}/AN_EBM_{clip}" for clip in FRAMES}
INPUTS = {name: f"{HERO}/EBM_{name}" for name in ("Character", "Walk", "Run")}
TAG = "EBM_Motion_Source"


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as source:
        for chunk in iter(lambda: source.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def package_base(content, package):
    if not re.fullmatch(r"/Game/(?:[a-zA-Z_0-9-]+/)*[a-zA-Z_0-9-]+", package):
        raise ValueError("Expected a project content package")
    path = content / package[len("/Game/"):]
    if path.resolve() != path or not path.is_relative_to(content):
        raise ValueError("Symbolic links are not accepted in motion packages")
    return path


def package_hashes(content, package):
    base = package_base(content, package)
    files = {}
    for ext in (".uasset", ".uexp", ".ubulk"):
        path = base.with_suffix(ext)
        if path.is_symlink():
            raise RuntimeError(f"Linked package {package}")
        if path.is_file():
            files[ext] = {"bytes": path.stat().st_size, "sha256": sha256(path)}
    if ".uasset" not in files or not files[".uasset"]["bytes"]:
        raise RuntimeError(f"No saved project package for {package}")
    return files


def check_new_targets(ue, content):
    # Check both the loaded asset registry and unindexed files before creating anything.
    for path in OUTPUTS.values():
        base = package_base(content, path)
        if ue.EditorAssetLibrary.does_asset_exist(path) or any(base.parent.glob(base.name + ".*")):
            raise RuntimeError(f"Output already exists at {path}. Verify it or use a fresh project copy.")


def require_asset(asset, path, expected, skeleton=None):
    object_path = f"{path}.{path.rsplit('/', 1)[-1]}"
    if not isinstance(asset, expected) or asset.get_path_name() != object_path:
        raise RuntimeError(f"Missing, renamed or wrong type at {path}")
    if skeleton is not None and asset.get_editor_property("skeleton") != skeleton:
        raise RuntimeError(f"Skeleton mismatch at {path}")
    return asset


def vector(value):
    return (value.x, value.y, value.z)


def transform(value):
    scale = vector(value.scale3d)
    if any(not math.isfinite(k) or k <= 0 or abs(k-scale[0]) > 1e-5*scale[0] for k in scale):
        raise ValueError("Unsupported reference or animation scale")
    rotation = value.rotation
    q = (rotation.x, rotation.y, rotation.z, rotation.w)
    p = vector(value.translation)
    if not all(math.isfinite(v) for v in (*p, *q)) or abs(dot(q, q) - 1) > 1e-4:
        raise ValueError("Invalid position or quaternion in skeleton or sequence")
    return Transform(p, q, scale[0])


def read_rig(ue, skeleton, mesh):
    api = ue.AnimPoseExtensions
    ref = api.get_reference_pose(skeleton)
    if not api.is_valid(ref):
        raise RuntimeError("No valid skeleton reference")
    names = {str(name).lower(): str(name) for name in api.get_bone_names(ref)}
    bones = hierarchy(sum(bool(re.fullmatch(r"spine_\d\d", k)) for k in names))
    if set(bones) - names.keys():
        raise ValueError(f"Missing required UE mannequin bones {sorted(set(bones) - names.keys())}")

    def parent_of(key):
        return str(mesh.get_bone_parent(names[key])).lower()

    def world(key):
        return transform(api.get_bone_pose(ref, names[key], ue.AnimPoseSpaces.WORLD))

    twists = {k: parent_of(k) for k in names
              if re.fullmatch(r"(upperarm|lowerarm)_twist_\d+_([lr])", k)}
    for key, expected in bones.items():
        if expected is not None and parent_of(key) != expected:
            raise ValueError(f"Unexpected parent of {key}, expected {expected}")
    root_key = parent_of("pelvis")
    root = Transform() if root_key in ("none", "") else world(root_key)
    local = {k: transform(api.get_bone_pose(ref, names[k], ue.AnimPoseSpaces.LOCAL))
             for k in (*bones, *twists)}
    rig = Rig(local, root, twists)
    for key, expected in rig.rest.items():
        native = world(key)
        if (distance(expected.p, native.p) > rig.stride * 0.0001
                or abs(dot(expected.q, native.q)) < 0.99999):
            raise ValueError(f"Reference hierarchy disagrees with UE at {key}")
    return rig, {k: names[k] for k in rig.parents}


def write_sequence(ue, clip, frames, names, mesh, skeleton, signature):
    """Only a fresh asset from a non-overwriting factory can reach a controller edit."""
    factory = ue.AnimSequenceFactory()
    factory.set_editor_property("target_skeleton", skeleton)
    factory.set_editor_property("preview_skeletal_mesh", mesh)
    tools = ue.AssetToolsHelpers.get_asset_tools()
    path = OUTPUTS[clip]
    asset = tools.create_asset(path.rsplit("/", 1)[-1], DESTINATION, ue.AnimSequence,
                               factory, overwrite_existing=False)
    require_asset(asset, path, ue.AnimSequence, skeleton)
    asset.set_editor_property("enable_root_motion", False)
    asset.set_editor_property("allow_frame_stripping", False)
    asset.set_editor_property("loop", clip in LOOPS)
    controller = asset.get_editor_property("controller")
    controller.open_bracket("Author Elastic Band Man local motion", False)
    try:
        controller.remove_all_bone_tracks(False)
        controller.set_frame_rate(ue.FrameRate(FPS, 1), False)
        controller.set_number_of_frames(ue.FrameNumber(FRAMES[clip]), False)
        for key, name in names.items():
            if not controller.add_bone_curve(name, False):
                raise RuntimeError(f"Cannot add {name} in {clip}")
            track = [frame[key] for frame in frames]
            ok = controller.set_bone_track_keys(
                name, [ue.Vector(*t.p) for t in track], [ue.Quat(*t.q) for t in track],
                [ue.Vector(t.s, t.s, t.s) for t in track], False)
            if not ok:
                raise RuntimeError(f"Cannot write {name} keys in {clip}")
    finally:
        controller.close_bracket(False)
    ue.EditorAssetLibrary.set_metadata_tag(asset, TAG, signature)
    return asset


def verify_sequence(ue, asset, clip, frames, names, mesh, rig, signature, compressed):
    """Compare retargeted component poses against expected FK, including actual stretch."""
    if ue.EditorAssetLibrary.get_metadata_tag(asset, TAG) != signature:
        raise RuntimeError(f"Unrecognised inputs or generator revision for {clip}")
    model = asset.get_editor_property("data_model_interface")
    rate = model.get_frame_rate()
    tracks = {str(name) for name in model.get_bone_track_names()}
    if (tracks != set(names.values()) or rate.denominator <= 0 or rate.numerator != FPS * rate.denominator
            or model.get_number_of_frames() != FRAMES[clip]
            or model.get_number_of_keys() != len(frames)
            or not math.isfinite(model.get_play_length())
            or abs(model.get_play_length() - FRAMES[clip]/FPS) > 1e-5
            or asset.get_editor_property("enable_root_motion")
            or asset.get_editor_property("allow_frame_stripping")
            or asset.get_editor_property("loop") != (clip in LOOPS)):
        raise RuntimeError(f"Unexpected sequence structure or timing in {clip}")

    evaluation = ue.AnimDataEvalType.COMPRESSED if compressed else ue.AnimDataEvalType.RAW
    options = ue.AnimPoseEvaluationOptions(evaluation_type=evaluation,
                                          should_retarget=True, optional_skeletal_mesh=mesh)
    api = ue.AnimPoseExtensions
    max_error = 0.0
    reaches = []
    for i, frame in enumerate(frames):
        expected = rig.world(frame)
        pose = api.get_anim_pose_at_frame(asset, i, options)
        if not api.is_valid(pose):
            raise RuntimeError(f"Invalid UE pose at {clip} frame {i}")
        actual = {}
        for key, name in names.items():
            t = transform(api.get_bone_pose(pose, name, ue.AnimPoseSpaces.WORLD))
            actual[key] = t.p
            error = distance(t.p, expected[key].p) / rig.stride
            agreement = abs(dot(t.q, expected[key].q))
            if (not math.isfinite(error) or error > 0.015
                    or not math.isfinite(agreement) or agreement < 0.995
                    or abs(t.s / expected[key].s - 1.0) > 0.001):
                raise RuntimeError(f"Pose mismatch at {clip} frame {i}, {name}. "
                                   "Check translation retargeting and compression on the staging copy.")
            max_error = max(max_error, error)
        reaches.append(distance(actual["upperarm_r"], actual["hand_r"]))
    metrics = {"samples": len(frames), "max_error_in_leg_lengths": max_error,
               "mode": "compressed" if compressed else "raw"}
    if clip == "Stretch":
        ratio = reaches[18]/reaches[0]
        if (abs(ratio - PEAK_REACH) > 0.035 or reaches.index(max(reaches)) != 18
                or abs(reaches[-1]/reaches[0] - 1) > 0.01):
            raise RuntimeError("Stretch extension, timing or recoil failed")
        metrics["reach_ratio"] = ratio
    return metrics


def input_hashes(ue, content, packages):
    dirty = {str(p.get_name()) for p in ue.EditorLoadingAndSavingUtils.get_dirty_content_packages()}
    if dirty.intersection(packages):
        raise RuntimeError("An input is dirty. Use a clean staging copy with saved assets.")
    return {p: package_hashes(content, p) for p in packages}


def execute(ue, mode, report):
    if mode not in ("preflight", "bake", "verify"):
        raise ValueError("Set EBM_MOTION_MODE to preflight, bake or verify")
    version = ue.SystemLibrary.get_engine_version()
    if not version.startswith("5.9."):
        raise RuntimeError("This script targets UE 5.9")
    content = Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_content_dir())).resolve()
    lib = ue.EditorAssetLibrary
    if mode == "bake":
        check_new_targets(ue, content)

    report["stage"] = "input_validation"
    mesh = require_asset(lib.load_asset(INPUTS["Character"]), INPUTS["Character"], ue.SkeletalMesh)
    skeleton = mesh.get_editor_property("skeleton")
    if not isinstance(skeleton, ue.Skeleton):
        raise RuntimeError("Missing original skeleton")
    for name in ("Walk", "Run"):
        require_asset(lib.load_asset(INPUTS[name]), INPUTS[name], ue.AnimSequence, skeleton)
    packages = [*INPUTS.values(), skeleton.get_path_name().split(".", 1)[0]]
    sources = {key: sha256(Path(__file__).with_name(key)) for key in
               ("__init__.py", "generate.py", "pose.py", "choreography.py")}
    before = input_hashes(ue, content, packages)
    if mode == "verify":
        existing = input_hashes(ue, content, OUTPUTS.values())
    fingerprint = hashlib.sha256(json.dumps([sources, before], sort_keys=True).encode()).hexdigest()
    rig, names = read_rig(ue, skeleton, mesh)
    frames = {clip: bake_tracks(rig, clip) for clip in FRAMES}
    report.update(version=VERSION, engine=version, mode=mode, input_packages=before,
                  skeleton=packages[-1],
                  source_sha256=sources, fingerprint=fingerprint, track_names=list(names.values()),
                  samples={k: len(v) for k, v in frames.items()}, evaluated={}, saved={})

    if mode == "preflight":
        report["stage"] = "complete"
        return
    assets = {}
    for clip, path in OUTPUTS.items():
        report["stage"] = f"{mode}_{clip}"
        if mode == "bake":
            assets[clip] = write_sequence(ue, clip, frames[clip], names, mesh, skeleton, fingerprint)
        else:
            assets[clip] = require_asset(lib.load_asset(path), path, ue.AnimSequence, skeleton)
        report["evaluated"][clip] = verify_sequence(
            ue, assets[clip], clip, frames[clip], names, mesh, rig, fingerprint, mode == "verify")

    # Do not save any output until the complete set passes the raw pose checks.
    # Save only the newly created sequences, never the skeleton, meshes or maps.
    report["stage"] = "input_guard"
    if input_hashes(ue, content, packages) != before:
        raise RuntimeError("Input package changed during motion authoring")
    if mode == "verify":
        report["saved"] = input_hashes(ue, content, OUTPUTS.values())
        if report["saved"] != existing:
            raise RuntimeError("Output changed during verification")
    else:
        for clip, asset in assets.items():
            path = OUTPUTS[clip]
            report["stage"] = f"package_{clip}"
            base = package_base(content, path)
            if any(base.parent.glob(base.name + ".*")):
                raise RuntimeError(f"File appeared while authoring {clip}. Refusing to overwrite.")
            if not lib.save_loaded_asset(asset, only_if_is_dirty=False):
                raise RuntimeError(f"Failed to save {clip}")
            report["saved"][path] = package_hashes(content, path)
        if input_hashes(ue, content, packages) != before:
            raise RuntimeError("Input package changed while saving")
    report["stage"] = "complete"


def main():
    import unreal

    mode = os.environ.get("EBM_MOTION_MODE", "preflight")
    report = {"status": "incomplete", "stage": "startup"}
    directory = Path(unreal.Paths.convert_relative_path_to_full(unreal.Paths.project_saved_dir()))
    directory = directory / "EBMMotion"
    directory.mkdir(parents=True, exist_ok=True)
    stamp = datetime.now(timezone.utc).strftime("%Y%m%dT%H%M%S%fZ")
    report["started_utc"] = stamp
    receipt = directory / f"{VERSION}_{stamp}.json"
    try:
        execute(unreal, mode, report)
        report["status"] = "passed"
    finally:
        with receipt.open("x", encoding="utf-8") as stream:
            json.dump(report, stream, sort_keys=True, indent=2, allow_nan=False)
            stream.write("\n")
    unreal.log(f"EBM motion {mode} checked. Private receipt Saved/EBMMotion/{receipt.name}")


if __name__ == "__main__":
    main()
