"""Emit opt-in cook and device-profile fragments for a private, sealed trial.

Neither a target selector nor an editor. Nothing is installed in the project.
"""
from __future__ import annotations

import argparse
from pathlib import Path
import re

from freeze import freeze
from streamkit import contract, digest, private, require, write


def prepare(stage, project, platform, parent):
    stamp = freeze(stage, project, True)
    plan = contract(stage)
    tier = plan["policy"]
    phone = plan["tier"] == "Phone"
    require(phone or platform == "Windows", "D01 may not target a phone")
    require(re.fullmatch(r"[A-Za-z0-9_.-]+", parent) and not parent.startswith("EBM_DS_"),
            "Pass the exact active device profile from the matching native baseline")
    profile = "EBM_DS_" + tier["revision"] + "_" + platform
    dest = stage / ("cook_" + platform)
    dest.mkdir(exist_ok=False)
    maps = (stage / "maps.txt").read_text(encoding="utf-8").splitlines()
    require(maps == [plan["map"], *(c["package"] for c in plan["cells"])], "Wrong cook list")

    # Opt-in profile. No change to DeviceProfileSelector, render path,
    # atmosphere, exposure, emissive colour or the persistent shell.
    settings = [
        "r.TextureStreaming=1",
        "r.Streaming.PoolSize=" + str(tier["texture_pool_mib"]),
        "r.Streaming.MaxTempMemoryAllowed=" + str(tier["texture_temp_mib"]),
        "r.Streaming.LimitPoolSizeToVRAM=1",
        "r.Streaming.FullyLoadUsedTextures=0",
        "r.Streaming.UsePerTextureBias=1",
    ]
    if phone:
        settings += ["r.Streaming.MipBias=1", "r.MaxAnisotropy=2", "r.MotionBlurQuality=0",
                     "r.DepthOfFieldQuality=0", "r.SSR.Quality=0"]
    device = ["[DeviceProfiles]", "+DeviceProfileNameAndTypes=" + profile + "," + platform, "",
              "[" + profile + " DeviceProfile]", "DeviceType=" + platform, "BaseProfileName=" + parent,
              *("+CVars=" + v for v in settings)]
    packages = ["[/Script/UnrealEd.ProjectPackagingSettings]", "bCookAll=False",
                *('+MapsToCook=(FilePath="' + p + '")' for p in maps)]
    # Never clear the project's map array or set its persistent startup path.
    # Review existing maps, Asset Manager rules and additional directories
    # separately. The exclusion list applies to this Meridian trial only.
    exclude = {plan["source"], *(r["mesh"] for r in plan["retired"])}
    if phone:
        exclude.update(r["source"] for r in plan["items"])
    expected = set(maps) | {plan["root"] + "/Common/M_StreetColour"}
    expected.update(r[k] for r in plan["items"] for k in ("low", "high"))
    require(not (expected & exclude), "Inconsistent cook scope")
    ledger = {}
    for name, lines in (("DefaultDeviceProfiles.fragment.ini", device),
                        ("DefaultGame.fragment.ini", packages),
                        ("required.txt", sorted(expected)), ("excluded.txt", sorted(exclude))):
        path = dest / name
        with path.open("xb") as f:
            f.write(("\n".join(lines) + "\n").encode())
        ledger[name] = digest(path)
    write(dest / "receipt.json", dict(schema=1, seal=stamp["seal"], platform=platform,
          profile=profile, base=parent, expected_cvars=settings, files=ledger))
    print("EBM_DS_COOK_INPUTS", profile, "maps", len(maps), "packages", len(expected))


def compare(stage, platform, cooked):
    """Read an explicit one-long-package-name-per-line export of the actual cook."""
    from streamkit import read
    folder = stage / ("cook_" + platform)
    stamp = read(folder / "receipt.json")
    require(stamp["seal"] == read(stage / "freeze.json")["seal"] and
            all(digest(folder / key) == val for key,val in stamp["files"].items()), "Wrong fragments")
    def names(path):
        rows = set(path.read_text(encoding="utf-8-sig").splitlines())
        require(rows and all(re.fullmatch(r"/[A-Za-z0-9_]+/[^.:\r\n]+", p) for p in rows),
                "Expected full package names only, no file extensions or object suffixes")
        return rows
    present = names(cooked)
    missing = names(folder / "required.txt") - present
    unwanted = names(folder / "excluded.txt") & present
    plan = contract(stage)
    other = {p for p in present if p.startswith("/Game/DistrictStream/") and
             not p.startswith(plan["root"] + "/")}
    write(folder / "comparison.json", dict(schema=1, seal=stamp["seal"], inventory=digest(cooked),
          missing=sorted(missing), excluded_present=sorted(unwanted), different_tier=sorted(other)))
    require(not (missing or unwanted or other), "Cook differs from plan. See comparison.json")
    print("EBM_DS_COOK_INVENTORY", platform, "package names only")


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("stage", type=Path)
    cli.add_argument("project", type=Path)
    cli.add_argument("platform", choices=("Windows", "Android", "IOS"))
    action = cli.add_mutually_exclusive_group(required=True)
    action.add_argument("--parent", help="Exact native device profile name to inherit")
    action.add_argument("--compare", type=Path, help="Cooked package inventory, one full name per line")
    args = cli.parse_args()
    root = private(args.stage)
    if args.compare:
        freeze(root, args.project.resolve(), True)
        compare(root, args.platform, args.compare)
    else:
        prepare(root, args.project.resolve(), args.platform, args.parent)
