"""Build the original source inputs and a self-contained Unreal 5.9 authoring project."""

from __future__ import annotations
import argparse
from pathlib import Path
import subprocess
import shutil
import sys

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE / "Bake"))
from contract import BASE, Stage, inventory, new_place, read, write, obj, check, hash_file


def author(path):
    root = new_place(path)
    shutil.copytree(HERE / "Template", root, dirs_exist_ok=True)
    for key in ("Bake", "Walk"):
        shutil.copytree(
            HERE / key,
            root / "Kit" / key,
            ignore=shutil.ignore_patterns("__pycache__", "*.pyc", ".DS_Store"),
        )
    (root / "Records").mkdir()
    subprocess.run([sys.executable, "-B", str(HERE / "Art/author.py"), str(root / "Input")], check=True)
    data = read(root / "Input/World.json")
    pilot = {
        k: data[k]
        for k in (
            "version",
            "map",
            "area_cm",
            "coasts",
            "doors",
            "entries",
            "complexes",
            "vistas",
            "animation",
            "markers",
            "roads",
            "spawn",
            "refuge",
        )
    }
    pilot["near"] = [
        dict(asset=obj(m["asset"]), at=m["at"], lo=m["lo"], hi=m["hi"])
        for m in data["models"]
        if m["stream"]
    ]
    pilot["motion_parts"] = sum(1 for m in data["models"] if m["motion"])
    pilot["origin_sha256"] = hash_file(root / "Input/World.json")
    guide = root / "Content/FourShores/Guide/Pilot.json"
    guide.parent.mkdir(parents=True)
    write(guide, pilot)
    write(root / "FS01.json", dict(type=BASE, files=inventory(root)))
    stage = Stage(root)
    for m in stage.models:
        stage.payload(m)
    stage.check_content({})
    print("FS01 project", root, "\nFS01 ticket", stage.token, "\nNative endpoints", *stage.jobs)
    return stage


def main():
    check(sys.version_info >= (3, 10), "Python 3.10 or later required")
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path, help="Short new directory outside any project")
    author(parser.parse_args().destination)


if __name__ == "__main__":
    main()
