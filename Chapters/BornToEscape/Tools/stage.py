"""Build an empty private recipient from chapter source and pre-approved exports.
No editor calls, writes to the donor, live project search, junctions or in-place updates.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import shutil
import stat
import wave
import zipfile

ROOT = Path(__file__).resolve().parents[1]
INTAKE = json.loads((ROOT / "Assets/Intake.v1.json").read_text(encoding="utf8"))
CUES = json.loads((ROOT / "Assets/CaptionCues.v1.json").read_text(encoding="utf8"))


def require(ok, why):
    if not ok:
        raise ValueError(why)


def clean(path):
    p = Path(path).absolute()
    require(".." not in p.parts, f"Path traversal {p}")
    for item in [p, *p.parents]:
        require(not item.is_symlink() and not (item.exists() and
                getattr(item.stat(), "st_file_attributes", 0) &
                stat.FILE_ATTRIBUTE_REPARSE_POINT), f"Linked path {item}")
    return p.resolve()


def receipt(file):
    p = clean(file)
    require(p.is_file(), f"Missing approved input {file.name}")
    with p.open("rb") as stream:
        return [p.stat().st_size, hashlib.file_digest(stream, "sha256").hexdigest()]


def check(root, inventory):
    for name, expected in inventory.items():
        path = clean(root / name)
        require(path.is_relative_to(root) and receipt(path) == expected,
                f"Wrong version {name}")


def timed_script(library):
    check(library, INTAKE["library"])
    with zipfile.ZipFile(library / "Born-to-Escape-Renders.zip") as archive:
        require(len(archive.namelist()) == 13 and not archive.testzip(), "Reference pair count or CRC")
    with wave.open(str(library / "Freedom-Bridge.wav")) as snd:
        require((snd.getframerate(), snd.getsampwidth(), snd.getnchannels(), snd.getnframes()) ==
                (CUES["clock_hz"], 2, 2, CUES["length"]), "Unexpected broadcast format")
    text = (library / "Astra-EB2-Opening.md").read_text(encoding="utf8")
    parts = [line.split() for line in re.findall(r"^\*\*\d\d:\d\d\*\* (.+)", text, re.M)]
    require(len(parts) == 6, "Voice paragraph count")
    words = sum(parts, [])
    cues, last = [], 0
    for paragraph, on, off, count in CUES["lines"]:
        block = parts[paragraph]
        count = count or len(block)
        require(0 < count <= len(block) and last <= on < off <= 45000, "Caption allocation")
        cues.append((on, off, " ".join(block[:count])))
        del block[:count]
        last = off
    require(" ".join(row[2] for row in cues).split() == words, "Caption gap or repeat")
    return "\n".join(f"{on}\t{off}\t{caption}" for on, off, caption in cues) + "\n"


def stage(library, donor, out):
    spec = timed_script(library)
    if out is None and donor is None:
        print(spec, end="")
        return
    require(out and donor, "Provide both --hero-export and --out")
    require(not out.exists() and out.parent.is_dir(), "Choose a new child under an existing staging root")
    for base in (library, donor, ROOT, ROOT.parents[1]):
        require(not out.is_relative_to(base), "Stage outside all inputs and the source checkout")
    for base in (out.parent, *out.parents, donor):
        require(not any(base.glob("*.uproject")), "Use a detached package export and a neutral parent")
    check(donor, INTAKE["private_hero"])
    files = [ROOT / "BornToEscape.uproject"]
    for folder in ("Config", "Source", "Tools", "Assets"):
        files.extend(p for p in sorted((ROOT / folder).rglob("*")) if p.is_file()
                     and p.suffix in {".ini", ".h", ".cpp", ".cs", ".py", ".json", ".inl", ".ush"})
    shared = ROOT.parents[1] / "Source/ElasticBandManV2/StretchTargeting/EBMStretchTargetRules.h"
    require(receipt(shared)[1] == "5d78eb5f84324656bb4177ac8fe1fe13861d2cfa1703d45f632613e96ec924a9",
            "Use the pinned stretch rules from the chapter checkout")
    pose = ROOT.parents[1] / "Source/ElasticBandManV2/CoilStretch/CoilStretchPose.h"
    require(receipt(pose)[1] == "53d09cb8dfb554194a69f74c9aaed446159cac4ab239d40476ba8c50e6d75fb0",
            "Use the pinned 47-bone Coil pose header from the chapter checkout")
    out.mkdir()
    include = out / "Source/BornToEscape/Core/Borrowed"
    include.mkdir(parents=True)
    shutil.copyfile(shared, include / shared.name)
    shutil.copyfile(pose, include / pose.name)
    for p in files:
        require(clean(p).is_relative_to(ROOT), "Bad source path")
        dest = out / p.relative_to(ROOT)
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(p, dest)
    for name in INTAKE["private_hero"]:
        dest = out / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        shutil.copyfile(donor / name, dest)
    check(out, INTAKE["private_hero"])
    raw = out / "PrivateIntake"
    raw.mkdir()
    data = out / "Content/BornToEscape/Data"
    data.mkdir(parents=True)
    voice = "Freedom-Bridge.wav"
    shutil.copyfile(library / voice, raw / voice)
    check(raw, {voice: INTAKE["library"][voice]})
    (data / "Reporter.tsv").write_text(spec, encoding="utf8", newline="\n")
    seal = {p.relative_to(out).as_posix(): receipt(p) for p in sorted(out.rglob("*")) if p.is_file()}
    (raw / "stage.json").write_text(json.dumps(seal, indent=2), encoding="utf8")
    print("Private staging complete", len(seal), "verified files. Native work still required.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("--library", required=True, type=clean)
    parser.add_argument("--hero-export", type=clean)
    parser.add_argument("--out", type=clean)
    args = parser.parse_args()
    stage(args.library, args.hero_export, args.out)
