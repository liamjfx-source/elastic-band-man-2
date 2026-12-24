"""Build an offline source overlay for Dot's private Woodland / Classic Coil copy.

Requires Python 3.10+. Only the new output directory is written. Never imports
the donor, runs an engine, edits a project, copies content or opens save files.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path

HERE = Path(__file__).resolve().parent
REPOSITORY = HERE.parents[2]
MODULE = Path("Source", "ElasticBandManV2")
PUBLIC = REPOSITORY / MODULE
NEW = ("EBMProfileStore.h", "EBMProfileStore.cpp", "EBMSaveInternal.h",
       "EBMStartMenu.h", "EBMStartMenu.cpp", "EBMStartMenuView.cpp", "EBMStartMenuGuide.cpp",
       "EBMWoodlandGuideRules.h", "EBMWoodlandGuide.h", "EBMWoodlandGuide.cpp",
       "EBMWoodlandGuideView.cpp")
BRIDGE = "EBMStartMenuBridge.inl"

# Published Git object names before #78, with the private selector removed.
# Accept both the #25 starter and #26 zoom upgrade. No unknown code is erased.
BASES = {
    "EBMProgression.h": {"f05695f9e6ba29c936330fae53ed1b7c545ba89b"},
    "EBMAdventureRules.h": {"319f4a5821a0de246e9043dbeb977cc6ddf911da"},
    "EBMSaveCodec.h": {"fd6c8e01633d35262e4f6ff8d77179e660a7824b"},
    "EBMSaveRules.h": {"6b727b20f168ce18c56167d753b8c6cbac30f214",
                       "03be2a7c531d1c878f3dc155f0e90104daba478f"},
    "EBMSaveGame.cpp": {"69392a806475a31e4c2db8ec1521ce4399d9b96f",
                        "a84a0d139015ba7a24c7066da4762187675151f9"},
    "EBMSaveGame.h": {"86cf03bc89f03e83d16e886a438239082db27924"},
}


def read(path: Path) -> str:
    return path.read_text(encoding="utf-8-sig")


def git_blob(text: str) -> str:
    data = text.encode("utf-8")
    return hashlib.sha1(f"blob {len(data)}\0".encode("ascii") + data).hexdigest()


def replace(text: str, anchor: str, new: str, name: str) -> str:
    if text.count(anchor) != 1:
        raise ValueError(f"{name} needs a manual merge at {anchor[:64]!r}")
    return text.replace(anchor, new, 1)


def published_base(name: str, text: str) -> str:
    """Remove only the five known edits from patch_option1_runtime.py in memory."""
    if name == "EBMSaveGame.h" and "HeroPaletteIndex" in text:
        return replace(text, "    UPROPERTY(SaveGame) int32 HeroPaletteIndex = -1;\n", "", name)
    if name != "EBMSaveGame.cpp" or "HeroPaletteIndex" not in text:
        return text
    for old, new in (
        (" || HeroPaletteIndex < -1 || HeroPaletteIndex >= 6", ""),
        ("HeroPaletteIndex != Other.HeroPaletteIndex || Inventory.Num()", "Inventory.Num()"),
        ("    Data->HeroPaletteIndex = Player.HeroPaletteIndex;\n", ""),
        ("    if(Data.HeroPaletteIndex>=0&&Player.bOption1Hero)"
         "Player.ApplyHeroPalette(Data.HeroPaletteIndex,true);\n", ""),
    ):
        text = replace(text, old, new, name)
    return text


def legacy_palette(source: str) -> str:
    """Preserve the old launcher's colour behaviour only in its own two calls."""
    name = "EBMSaveGame.cpp"
    text = replace(source, "    Capture(*Data, Player, State);",
                   "    Capture(*Data, Player, State);\n"
                   "    Data->HeroPaletteIndex = Player.HeroPaletteIndex;", name)
    return replace(text, "    Restore(Player, Data, OutState);",
                   "    Restore(Player, Data, OutState);\n"
                   "    if (Data.HeroPaletteIndex >= 0 && Player.bOption1Hero)\n"
                   "        Player.ApplyHeroPalette(Data.HeroPaletteIndex, true);", name)


def controller(source: str) -> str:
    name = "EBMWorld.cpp"
    if "UEBMStartMenu" in source or BRIDGE in source:
        raise ValueError("Menu hooks already present. Start with another clean duplicate.")
    tick = "void AEBMController::PlayerTick(float Dt){Super::PlayerTick(Dt);"
    for token in ("TickHeroPalette(*Hero)", "EBMAlpineSkiGear::Mounted", "EBMArcade::",
                  "StarterJournal", "EBMLocalSave::Save(*P,State)", "EBMLocalSave::Load(*P,State)"):
        if token not in source:
            raise ValueError(f"Expected #25 and Classic Coil hooks. Missing {token} in {name}")
    text = replace(source, '#include "EBMWorld.h"',
                   '#include "EBMWorld.h"\n#include "EBMStartMenu.h"', name)
    text = replace(text, tick, tick + f'\n#include "{BRIDGE}"\n', name)
    # Leave all #25 controls and movement in place. Gate only the lesson
    # record on a charged jump and require evidence for both launch sources.
    text = replace(text, "if(AdventureEnabled()) StarterJournal.Record(L);",
                   "if(!AdventureEnabled())return;\n"
                   "    if(L==EBMAdventure::Lesson::Launch && UEBMStartMenu::AwaitLaunch(*this))return;\n"
                   "    StarterJournal.Record(L);", name)
    jump = "RecordStarter(EBMAdventure::Lesson::Launch);LaunchCharacter(FVector(0,0,480+Charge*380+"
    text = replace(text, jump,
                   "if(Charge>.4f || !UEBMStartMenu::HasTutorial(*this)){"
                   "RecordStarter(EBMAdventure::Lesson::Launch);}LaunchCharacter(FVector(0,0,480+Charge*380+", name)
    legacy = "if(P->AdventureEnabled() && P->bStarterGuide && !PC->bMiniMapExpanded &&"
    text = replace(text, legacy, legacy + " !UEBMStartMenu::HasTutorial(*P) &&", name)
    return replace(text, "if(SaveKey || LoadKey) {",
                   "if(!UEBMStartMenu::Enabled(GetWorld()) && (SaveKey || LoadKey)) {", name)


def palette(source: str) -> str:
    if "/Game/Characters/ClassicCoil/M_%s.M_%s" not in source:
        raise ValueError("Classic Coil selector is missing. Do not patch a different rig.")
    anchor = "void AEBMCharacter::InitializeHeroPalette()\n{\n if(!bOption1Hero)return;"
    return replace(source, anchor, anchor + """
 if(UEBMStartMenu::Enabled(GetWorld())){
    bHeroPalettePicker=false;
    HeroPaletteIndex=-1;
    return;
 }""", "EBMHeroPalette.inl")


def dependencies(text: str) -> str:
    name = "ElasticBandManV2.Build.cs"
    missing = [dep for dep in ('"Slate"', '"SlateCore"') if dep not in text]
    if not missing:
        return text
    marker = "PCHUsageMode.UseExplicitOrSharedPCHs;"
    line = "PrivateDependencyModuleNames.AddRange(new string[]{" + ",".join(missing) + "});"
    return replace(text, marker, marker + "\n        " + line, name)


def stage(project: Path, output: Path) -> None:
    project = project.resolve(strict=True)
    output = output.resolve()
    if output.exists() or output.is_relative_to(project) or output.is_relative_to(REPOSITORY):
        raise ValueError("Choose a new directory outside both the private project and this checkout.")
    if not (project / "ElasticBandManV2.uproject").is_file():
        raise ValueError("Point --project at the root of the private Classic Coil duplicate.")
    source = project / MODULE
    existing: dict[str, bytes] = {}

    def donor(name: str) -> str:
        path = source / name
        data = path.read_bytes()
        existing[name] = data
        return data.decode("utf-8-sig").replace("\r\n", "\n")

    for name in (*NEW, BRIDGE):
        if (source / name).exists():
            raise ValueError(f"{name} already exists in the donor. Review its changes first.")
    for name, known in BASES.items():
        baseline = published_base(name, donor(name))
        blob = git_blob(baseline)
        if blob not in known:
            raise ValueError(f"Unrecognised baseline for {name} ({blob}). Keep this file for manual reconciliation.")
    world_header = donor("EBMWorld.h")
    for field in ("bStarterAxe", "bStarterGuide", "StarterJournal", "bHeroPalettePicker",
                  "HeroPaletteIndex", "CameraZoomGoal", "bMiniMapExpanded", "bKeyMarkerSettingsOpen",
                  "bWaitingAfterWorldFall", "StretchFlightOwner", "StretchOwner", "RoofPhase",
                  "RivercrestRider", "RivercrestCoasterRiding", "bLeftOrbit", "bLeftUI",
                  "bLeftHeld", "bStreetInteractQueued", "WasMouse", "WasSpace", "bHeroPaletteTouchDown"):
        if field not in world_header:
            raise ValueError(f"The donor controller differs at {field}. Preserve it and reconcile the bridge.")
    if "Hero.RecordStarter(EBMAdventure::Lesson::Launch)" not in donor("EBMAimedStretch.cpp"):
        raise ValueError("Retain the current stretch solver and reconcile its accepted launch event.")
    if "UEBMCoilAnim::Install" not in donor("EBMCoilAnim.cpp"):
        raise ValueError("Expected the Classic Coil animation driver.")
    overlay = {name: read(PUBLIC / name) for name in NEW}
    for name in ("EBMSaveCodec.h", "EBMSaveRules.h", "EBMSaveGame.h"):
        overlay[name] = read(PUBLIC / name)
    overlay["EBMSaveGame.cpp"] = legacy_palette(read(PUBLIC / "EBMSaveGame.cpp"))
    overlay[BRIDGE] = read(HERE / BRIDGE)
    overlay["EBMWorld.cpp"] = controller(donor("EBMWorld.cpp"))
    overlay["EBMHeroPalette.inl"] = palette(donor("EBMHeroPalette.inl"))
    overlay["ElasticBandManV2.Build.cs"] = dependencies(donor("ElasticBandManV2.Build.cs"))
    # A partial output has no receipt. Never update a donor or a prior overlay.
    output.mkdir(exist_ok=False)
    destination = output / MODULE
    destination.mkdir(parents=True)
    written: dict[str, str] = {}
    for name, text in sorted(overlay.items()):
        original = existing.get(name, b"")
        if b"\r\n" in original:
            text = text.replace("\n", "\r\n")
        payload = text.encode("utf-8-sig" if original.startswith(b"\xef\xbb\xbf") else "utf-8")
        if payload == original:
            continue
        with (destination / name).open("xb") as file:
            file.write(payload)
        written[name] = hashlib.sha256(payload).hexdigest()
    receipt = {
        "task": "V2-019C",
        "includes": ["V2-018D"],
        "module": MODULE.as_posix(),
        "source_only": True,
        "donor_sha256": {name: hashlib.sha256(data).hexdigest() for name, data in sorted(existing.items())},
        "overlay_sha256": written,
    }
    with (output / "StartMenuSourceReceipt.json").open("x", encoding="utf-8") as file:
        json.dump(receipt, file, indent=2)
        file.write("\n")
    print(f"Prepared {len(written)} private source files in {destination}. Original project unchanged.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, required=True, help="Private Woodland / Classic Coil project copy")
    parser.add_argument("--output", type=Path, required=True, help="New private staging directory")
    args = parser.parse_args()
    try:
        stage(args.project, args.output)
    except (OSError, ValueError) as problem:
        parser.error(str(problem))
