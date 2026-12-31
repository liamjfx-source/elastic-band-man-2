"""Regenerate the public code-only recipient table after reviewing chapter changes.

Developer operation only. Never run against a detached recipient. In the
delivery checkout stage the intended changes before issuing --write.
"""
from pathlib import Path
import hashlib
import json
import re
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
TARGET = ROOT/"Assets/Recipient.v1.json"
PACKET = ROOT.parents[1]/"BornToEscape-Source.json"
PUBLIC = (
    "BornToEscape.uproject", "Config/DefaultEngine.ini", "Config/DefaultGame.ini",
    "Config/DefaultInput.ini", "Source/BornToEscape.Target.cs",
    "Source/BornToEscapeEditor.Target.cs", "Source/BornToEscape/BornToEscape.Build.cs",
    "Source/BornToEscape/BornToEscape.cpp",
    *(f"Assets/{x}.v1.json" for x in ("Broadcast","CaptionCues","Dialogue","Foley","Intake","Native","Surfaces")),
    *(f"Tools/{x}.py" for x in ("author","audit","contract","foley","prepare","sequence","stage","surfaces")),
)


def table():
    if (ROOT/"PrivateIntake").exists() or (ROOT/"Saved").exists():
        raise ValueError("Use the isolated, source-only branch")
    if PACKET.exists():
        # A detached packet has no Git repository. Check its exact source set
        # even when a subsequent make check has populated PortableBuild.
        import stage
        import packet
        members=json.loads(stage.clean(PACKET).read_text(encoding="utf8"))["members"]
        packet.check(members)
        entries=["Source/"+p for p in sorted(stage.regular_paths(ROOT/"Source"))]
        if set(entries)!={k[len(packet.LOCAL):] for k in members if k.startswith(packet.LOCAL+"Source/")}:
            raise ValueError("Detached source membership differs from the sealed packet")
    else:
        entries = subprocess.check_output(
            ["git", "ls-files", "-z", "--", "Source"],cwd=ROOT
        ).decode("utf-8").rstrip("\0").split("\0")
    names=set(PUBLIC)
    for name in entries:
        if name not in PUBLIC and not re.fullmatch(
            r"Source/BornToEscape/(?:Core|Runtime|Stage)/BTE[A-Za-z0-9]+\.(?:h|cpp)",name
        ):
            raise ValueError(f"Review unexpected source input {name}")
        names.add(name)
    result={}
    for name in sorted(names):
        path=ROOT/name
        if path.is_symlink() or not path.is_file():
            raise ValueError(f"Missing regular source file {name}")
        data=path.read_bytes()
        data.decode("utf-8")
        if b"\r" in data or b"\0" in data:
            raise ValueError(f"Non-canonical bytes {name}")
        result[name]=[len(data),hashlib.sha256(data).hexdigest()]
    return json.dumps(result,sort_keys=True,indent=2)+"\n"


if __name__=="__main__":
    expected=table()
    if sys.argv[1:]==["--write"]:
        if PACKET.exists():
            raise ValueError("A detached source packet is read-only")
        if TARGET.is_symlink():
            raise ValueError("Linked manifest")
        TARGET.write_text(expected,encoding="utf-8",newline="\n")
    elif sys.argv[1:] or not TARGET.is_file() or TARGET.read_bytes()!=expected.encode("utf-8"):
        raise SystemExit("Recipient manifest drift. Review the source and update Tools/pin.py.")
    print(len(json.loads(expected)),"public recipient inputs pinned")
