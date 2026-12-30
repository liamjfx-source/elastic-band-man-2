"""Build the physically keyed camera, cut and exact 45 s broadcast in the new test map."""
import math
from pathlib import Path
import json
import unreal as ue

MOUNT = "/Game/BornToEscape"


def track_keys(binding, track_type, count, prop=None):
    track = binding.add_track(track_type)
    if prop:
        track.set_property_name_and_path(prop, prop)
    section = track.add_section()
    section.set_range(0, 4501)
    # get_all_channels is the UE5 API, excluding the transform weight channel.
    channels = section.get_all_channels()
    if len(channels) < count:
        raise RuntimeError(f"Channel count {len(channels)} < {count}")
    if not prop:
        for ch in channels[6:9]:
            ch.set_default(1.0)
    return channels[:count]


def key(ch, at, value):
    ch.add_key(time=ue.FrameNumber(at), new_value=float(value),
               time_unit=ue.MovieSceneTimeUnit.DISPLAY_RATE,
               interpolation=ue.MovieSceneKeyInterpolation.LINEAR)


def create(root: Path, tools):
    recipe = json.loads((root / "Assets/Broadcast.v1.json").read_text(encoding="utf8"))
    library = ue.EditorAssetLibrary
    name = "LS_FollowTheLights"
    directory = MOUNT + "/Cinema"
    if library.does_asset_exist(directory + "/" + name):
        raise RuntimeError("Sequence already exists. Refusing to replace a recipient.")
    sequence = tools.create_asset(name, directory, ue.LevelSequence, ue.LevelSequenceFactoryNew())
    if not sequence or recipe["fps"]!=100 or recipe["end"]!=4500:
        raise RuntimeError("Broadcast sequence or duration")
    sequence.set_display_rate(ue.FrameRate(recipe["fps"], 1))
    sequence.set_playback_start(0)
    sequence.set_playback_end(recipe["end"])
    actors = ue.get_editor_subsystem(ue.EditorActorSubsystem)
    camera = actors.spawn_actor_from_class(ue.CineCameraActor, ue.Vector(0, 0, 0))
    camera.set_actor_label("BTE | Live camera")
    camera.set_editor_property("tags", ["BTE_Director"])
    component = camera.get_cine_camera_component()
    settings = component.get_editor_property("focus_settings")
    settings.set_editor_property("focus_method", ue.CameraFocusMethod.DISABLE)
    component.set_editor_property("focus_settings", settings)
    glass = component.get_editor_property("lens_settings")
    glass.set_editor_property("min_focal_length", 8.0)
    glass.set_editor_property("max_focal_length", 150.0)
    component.set_editor_property("lens_settings", glass)
    width = component.get_editor_property("filmback").get_editor_property("sensor_width")
    camera_id = sequence.add_possessable(camera)
    lens_id = sequence.add_possessable(component)
    lens_id.set_parent(camera_id)
    pose = track_keys(camera_id, ue.MovieScene3DTransformTrack, 6)
    focal = track_keys(lens_id, ue.MovieSceneFloatTrack, 1, "CurrentFocalLength")[0]
    for frame, x, y, z, roll, pitch, yaw, fov in recipe["camera"]:
        for channel, v in zip(pose, (x, y, z, roll, pitch, yaw)):
            key(channel, frame, v)
        key(focal, frame, .5 * width / math.tan(math.radians(.5 * fov)))
    camera_track = sequence.add_track(ue.MovieSceneCameraCutTrack)
    cut = camera_track.add_section()
    cut.set_camera_binding_id(sequence.get_binding_id(camera_id))
    cut.set_range(0, recipe["end"])
    # Dialogue is intentionally driven by one game-owned audio component. This
    # permits immediate Skip, assist mode and independent mix without doubling it.
    if not library.save_loaded_asset(sequence, False):
        raise RuntimeError("Could not save chapter sequence")
    return sequence
