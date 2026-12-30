"""Build an empty private recipient from chapter source and pre-approved exports.
No editor calls, writes to the donor, live project search, junctions or in-place updates.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import os
import shutil
import stat
import wave
import zipfile

ROOT = Path(__file__).resolve().parents[1]
INTAKE = json.loads((ROOT / "Assets/Intake.v1.json").read_text(encoding="utf8"))
CUES = json.loads((ROOT / "Assets/CaptionCues.v1.json").read_text(encoding="utf8"))
NATIVE = json.loads((ROOT / "Assets/Native.v1.json").read_text(encoding="utf8"))
MANIFEST = "Assets/Recipient.v1.json"
INCLUDE = "Source/BornToEscape/Core/Borrowed/"


def require(ok, why):
    if not ok:
        raise ValueError(why)


def clean(path):
    p = Path(path).absolute()
    require(".." not in p.parts and not any(":" in part or part.endswith((".", " "))
            for part in p.parts[1:]), f"Non-canonical path {p}")
    for item in [p, *p.parents]:
        require(not item.is_symlink() and not (item.exists() and
                getattr(item.stat(), "st_file_attributes", 0) &
                stat.FILE_ATTRIBUTE_REPARSE_POINT), f"Linked path {item}")
    return p.resolve()


def receipt(file):
    p = clean(file)
    require(p.is_file(), f"Missing approved input {p.name}")
    with p.open("rb") as stream:
        digest = hashlib.sha256()
        for chunk in iter(lambda: stream.read(1024*1024), b""):
            digest.update(chunk)
        return [stream.tell(), digest.hexdigest()]


def check(root, inventory):
    root = clean(root)
    require(bool(inventory), "Missing input table")
    for name, expected in inventory.items():
        require(re.fullmatch(r"[A-Za-z0-9/_ .-]+", name) and
                Path(name).as_posix() == name and not Path(name).is_absolute(), "Invalid intake member")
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


def neutral(folder):
    p = clean(folder)
    for base in (p, *p.parents):
        require(not any(item.suffix.lower()==".uproject" for item in base.iterdir()),
                "A neutral folder outside any Unreal project is required")
    return p


def regular_paths(root):
    root=clean(root)
    require(root.is_dir(), f"Missing directory {root.name}")
    result=set()
    for folder,subdirs,files in os.walk(root,followlinks=False):
        for name in [*subdirs,*files]:
            path=clean(Path(folder)/name)
            require(path.is_relative_to(root), "Path escaped detached root")
            if name in files:
                require(path.is_file(), "Non-file input")
                result.add(path.relative_to(root).as_posix())
    return result


def public_inputs(root):
    root=clean(root)
    spec=json.loads(clean(root/MANIFEST).read_text(encoding="utf8"))
    require("BornToEscape.uproject" in spec and "Tools/author.py" in spec and
            all(k.startswith(("Source/","Assets/","Tools/","Config/")) or k=="BornToEscape.uproject" for k in spec),
            "Bad chapter source manifest")
    check(root,spec)
    return {**spec,MANIFEST:receipt(root/MANIFEST)}


def borrowed(root):
    pins={}
    for name,digest in NATIVE["borrowed"].items():
        src=clean(root/name)
        actual=receipt(src)
        require(src.is_relative_to(root) and actual[1]==digest,
                f"Shared header drift at {name}. Use the branch checkout with LF endings")
        pins[INCLUDE+src.name]=(src,actual)
    return pins


def stage(library, donor, out):
    spec = timed_script(library)
    if out is None and donor is None:
        print(spec, end="")
        return
    require(out and donor, "Provide both --hero-export and --out")
    library,donor,out=clean(library),clean(donor),clean(out)
    require(not out.exists() and out.parent.is_dir(), "Choose a new child under an existing staging root")
    for base in (library, donor, ROOT, ROOT.parents[1]):
        require(not out.is_relative_to(base), "Stage outside all inputs and the source checkout")
    neutral(out.parent)
    neutral(donor)
    require(regular_paths(donor)==set(INTAKE["private_hero"]),
            "Supply a detached export with just the approved 31 files")
    check(donor, INTAKE["private_hero"])
    files=public_inputs(ROOT)
    includes=borrowed(ROOT.parents[1])
    expected={**files,**INTAKE["private_hero"],**{k:v[1] for k,v in includes.items()}}
    require(len(expected)==len(files)+len(INTAKE["private_hero"])+len(includes),"Two sources target one path")
    out.mkdir()
    for name in sorted(expected):
        if name in includes:
            src=includes[name][0]
        else:
            src=(ROOT if name in files else donor)/name
        dest=clean(out/name)
        require(dest.is_relative_to(out) and not dest.exists(),"Staging collision")
        dest.parent.mkdir(parents=True,exist_ok=True)
        shutil.copyfile(src,dest)
    check(out,expected)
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
