"""Read-only level and rig check inside the isolated EB2 Editor build."""

import json
import os
from pathlib import Path

RIG = "/Game/Characters/EBM/EBM_Character"
CLIPS = ("/Game/Characters/EBM/EBM_Walk", "/Game/Characters/EBM/EBM_Run")


def check_world(ue, package):
    editor = ue.get_editor_subsystem(ue.LevelEditorSubsystem)
    if not editor.load_level(package):
        raise RuntimeError("Unreal failed to open the selected map")
    world = ue.get_editor_subsystem(ue.UnrealEditorSubsystem).get_editor_world()
    if not world or world.get_path_name().split(".", 1)[0] != package:
        raise RuntimeError("The selected map resolved to another world")

    def load(path, expected_type):
        obj = ue.EditorAssetLibrary.load_asset(path)
        if not isinstance(obj, expected_type) or obj.get_path_name().split(".", 1)[0] != path:
            raise RuntimeError(f"Missing, redirected or incorrect asset type at {path}")
        return obj

    mesh = load(RIG, ue.SkeletalMesh)
    skeleton = mesh.get_editor_property("skeleton")
    if not skeleton:
        raise RuntimeError("Original character has no skeleton")
    for path in CLIPS:
        clip = load(path, ue.AnimSequence)
        if clip.get_editor_property("skeleton") != skeleton:
            raise RuntimeError(f"Different skeleton on {path}")
    return {
        "schema": 1,
        "map": package,
        "character": RIG,
        "skeleton": skeleton.get_path_name(),
        "clips": list(CLIPS),
    }


def main():
    import unreal

    result = check_world(unreal, os.environ["EBM_QA_MAP"])
    with Path(os.environ["EBM_QA_REPORT"]).open("x", encoding="utf-8") as stream:
        json.dump(result, stream, indent=2)
    unreal.log("EB2 world and character package checks passed")


if __name__ == "__main__":
    main()
