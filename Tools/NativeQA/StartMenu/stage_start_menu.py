"""Prepare the Woodland backpack overlay for a disposable Classic Coil copy.

Use --from-84 on Dot's named-adventure trial. Python 3.10+ writes only the new
output directory. No project edits, engine, save files or live game access.
An existing Elastic action title stays in place on the #82 and #84 paths.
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
ART = Path("Content", "EBMMenu", "ElasticAction.png")
ART_SHA256 = "4352fb200e2b6141c7ea32522516d653f96efafaae1c513e22a6b34c2a637ef4"
TITLE = "EBMStartMenuTitle.cpp"
BRIDGE = "EBMStartMenuBridge.inl"
RULES = "ElasticBandManV2.Build.cs"
PROFILE = ("EBMProfileStore.h", "EBMProfileStore.cpp")
CHANGED = ("EBMStartMenu.h", "EBMStartMenu.cpp", "EBMStartMenuView.cpp",
           "EBMStartMenuGuide.cpp", "EBMWoodlandGuide.h", "EBMWoodlandGuide.cpp",
           "EBMWoodlandGuideView.cpp")
PACK = ("EBMBackpackRules.h", "EBMBackpack.h", "EBMBackpack.cpp",
        "EBMBackpackView.cpp", "EBMStartMenuPack.cpp")
NEW = (*PROFILE, "EBMSaveInternal.h", *CHANGED, TITLE, "EBMWoodlandGuideRules.h", *PACK)

# #84 already includes #82 and the approved title. The same sources are
# required in each trial even if the overlay will not replace them.
BASE_79 = "8b76b2792fc2e9654796d297a8adae7dfb143a75"
BASE_82 = "036f341575b8adf0294ec0da7fcd6037c91e3a2f"
BASE_84 = "336aec3d591e03afa7a3ea2579be3c4f809a0f89"

# Normalised source blobs at 8b76b2792fc2e9654796d297a8adae7dfb143a75 (#79).
TRIAL = {
    "EBMStartMenu.h": "2b306688bf6901bf20a084bd105eed7b476bccaf",
    "EBMStartMenu.cpp": "ccfaefc78be953a68a820816403dd1da07381064",
    "EBMStartMenuView.cpp": "8be57bf87990671ed8b4835a5f5b49c9f1fbf07d",
    "EBMStartMenuGuide.cpp": "16661e225440cbd0a4049cd76a9e6b8f736cee8e",
    "EBMWoodlandGuideRules.h": "6a49560f41fa06513677764e9b69beaf7e351f32",
    "EBMWoodlandGuide.h": "f10231367ff41a2b021b3d0bd7a502742e78f413",
    "EBMWoodlandGuide.cpp": "87399eb242ea27caaa3d00324a0b9709004c2348",
    "EBMWoodlandGuideView.cpp": "7332b6573b3d6762e0b01fc3cd321708a3b6ba01",
    "EBMProfileStore.h": "a4fdf28a0d353e9184330f19f762c98a9b784820",
    "EBMProfileStore.cpp": "ddcf4ee66f581b37ac8ac016c9a6de01eaa5f827",
    "EBMSaveInternal.h": "9600e2288f894396cd2c076b4322bd6647a085fd",
    "EBMSaveRules.h": "03be2a7c531d1c878f3dc155f0e90104daba478f",
    BRIDGE: "f1511a4bfa4bdaa0acabd9771a52427f720ec623",
}

COMPILED = {
    **TRIAL,
    "EBMStartMenu.h": "2ceb645c3fed0fa2f59bddc074a1ae6fe879fd4c",
    "EBMStartMenu.cpp": "ea1bbfca6dd89a8ded842be6730f11122a66f2d0",
    "EBMStartMenuView.cpp": "5afc21e0e26a83ef1a82949289976dd76e1c5f7c",
    "EBMWoodlandGuideView.cpp": "ebfab1edac2a11bba8aa4015408545a359e6dcab",
    TITLE: "004a690636669452e95ce7a8b090914169815d6f",
    BRIDGE: "aef494d6a9462205c0d3462777193210b5969fb6",
}

NAMED = {
    **COMPILED,
    "EBMStartMenu.h": "ecf7220aaf66d0bcf563454e821817b234e1e754",
    "EBMStartMenu.cpp": "43c0ef8bde327c591ce5b229c709288532037fd9",
    "EBMStartMenuView.cpp": "472ea091b7e612eba89658b7918114122dcce5ca",
    "EBMProfileStore.h": "280221a0f70a9b7c7c28b99e3da860588d00d27e",
    "EBMProfileStore.cpp": "112a9774245fb21304780cd48bd371e512b4813a",
    TITLE: "fde2ba64753db75d39382a5c8ca06fe0775ec900",
}

# Read-only dependencies for every route. Never stage replacements for these.
SHARED = {
    "EBMAdventureRules.h": "319f4a5821a0de246e9043dbeb977cc6ddf911da",
    "EBMProgression.h": "f05695f9e6ba29c936330fae53ed1b7c545ba89b",
    "EBMInventory.h": "7513d0f03a048162fbe99d48a497c71a49cdbf68",
    "EBMRecovery.h": "d544d8bddc26874f2ebd583ea4e91d6e4e685f64",
}

# Published Git object names before #78, with the private selector removed.
# Accept both the #25 starter and #26 zoom upgrade. No unknown code is erased.
BASES = {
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
    if ART.as_posix() in text:
        raise ValueError(f"{name} already mentions the artwork. Reconcile its staging rule first.")
    marker = "PCHUsageMode.UseExplicitOrSharedPCHs;"
    additions = [f'RuntimeDependencies.Add("$(ProjectDir)/{ART.as_posix()}", StagedFileType.UFS);']
    if missing:
        additions.insert(0, "PrivateDependencyModuleNames.AddRange(new string[]{" + ",".join(missing) + "});")
    return replace(text, marker, marker + "\n        " + "\n        ".join(additions), name)


def stage(project: Path, output: Path, *, from_019c: bool = False,
          from_82: bool = False, from_84: bool = False) -> None:
    if sum((from_019c, from_82, from_84)) > 1:
        raise ValueError("Choose one donor revision.")
    incremental = from_82 or from_84
    if from_84:
        mode, revision, required = "update-84", BASE_84, NAMED
    elif from_82:
        mode, revision, required = "update-82", BASE_82, COMPILED
    elif from_019c:
        mode, revision, required = "update-019c", BASE_79, TRIAL
    else:
        mode, revision, required = "clean-donor", None, {}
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

    for name, expected in {**SHARED, **required}.items():
        actual = git_blob(donor(name))
        if actual != expected:
            raise ValueError(f"{mode} expected {expected} at {name}, found {actual}. Preserve this donor.")
    artwork = (REPOSITORY / ART).read_bytes()
    if hashlib.sha256(artwork).hexdigest() != ART_SHA256:
        raise ValueError(f"Expected the published Elastic action PNG at {ART}. Check the branch and checkout.")
    if incremental:
        if hashlib.sha256((project / ART).read_bytes()).hexdigest() != ART_SHA256:
            raise ValueError(f"Preserve the installed {ART}. The artwork differs from the approved trial.")
        if ART.as_posix() not in donor(RULES):
            raise ValueError("Keep the private build rules. The title's UFS staging rule is missing.")
    elif (project / ART).exists():
        raise ValueError(f"Existing {ART} in project. Preserve it and check the donor revision.")

    if required:
        # Never reapply controller rewrites, replace the camera fix or touch
        # saved adventures. Any unknown edits require a deliberate merge.
        if f'#include "{BRIDGE}"' not in donor("EBMWorld.cpp"):
            raise ValueError("Missing the existing menu bridge in the private controller.")
        for name in PACK:
            if (source / name).exists():
                raise ValueError(f"Existing {name}. Keep that work and reconcile the backpack manually.")
        if from_019c and (source / TITLE).exists():
            raise ValueError(f"{TITLE} already exists. Preserve it and check the donor revision.")
        files = (*CHANGED, *PACK) if from_84 else (*CHANGED, *PACK, *PROFILE, TITLE)
        overlay = {name: read(PUBLIC / name) for name in files}
        if from_019c:
            overlay[BRIDGE] = read(HERE / BRIDGE)
    else:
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
    if not incremental:
        overlay[RULES] = dependencies(donor(RULES))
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
    if not incremental:
        (output / ART).parent.mkdir(parents=True)
        with (output / ART).open("xb") as file:
            file.write(artwork)
    receipt = {
        "task": "V2-014B",
        "includes": ["V2-018D", "V2-019C", "V2-018E", "player-display-names"],
        "mode": mode,
        "menu_base": revision,
        "module": MODULE.as_posix(),
        "source_only": incremental,
        "installed_content_sha256": {ART.as_posix(): ART_SHA256} if incremental else {},
        "content_sha256": {} if incremental else {ART.as_posix(): ART_SHA256},
        "donor_sha256": {name: hashlib.sha256(data).hexdigest() for name, data in sorted(existing.items())},
        "overlay_sha256": written,
    }
    with (output / "StartMenuSourceReceipt.json").open("x", encoding="utf-8") as file:
        json.dump(receipt, file, indent=2)
        file.write("\n")
    content = "" if incremental else f" and {ART}"
    print(f"{mode} prepared {len(written)} source files{content} under {output}. Original project unchanged.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", type=Path, required=True, help="Private Woodland / Classic Coil project copy")
    parser.add_argument("--output", type=Path, required=True, help="New private staging directory")
    revisions = parser.add_mutually_exclusive_group()
    revisions.add_argument("--from-84", action="store_true",
                           help="Source only for the named #84 trial. Keeps profiles, title and camera code.")
    revisions.add_argument("--from-82", action="store_true",
                           help="Source only for the compiled #82 trial. Includes player display names.")
    revisions.add_argument("--from-019c", action="store_true",
                           help="Upgrade a #79 duplicate with the title, fixes, names and backpack.")
    args = parser.parse_args()
    try:
        stage(args.project, args.output, from_019c=args.from_019c,
              from_82=args.from_82, from_84=args.from_84)
    except (OSError, ValueError) as problem:
        parser.error(str(problem))
