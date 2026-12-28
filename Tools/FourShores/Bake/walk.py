"""Copy only cold-accepted packages and the isolated walk module into a new project."""

from __future__ import annotations
import argparse
import shutil
from pathlib import Path
from contract import Stage, PROJECT, MAP, secure, new_place, fingerprint, read, write, check, hash_file

ROOT = Path(__file__).resolve().parents[2]
GUIDE = "Content/FourShores/Guide/Pilot.json"


def create(request):
    stage = Stage(ROOT)
    for m in stage.models:
        stage.payload(m)
    packages = stage.confirm("cold")
    evidence = stage.receipt("cold")["details"]
    check(evidence["near_pins"] == 0 and evidence["hard_game_packages"] > 0, "no cold recipient audit")
    guide = read(ROOT / GUIDE)
    check(
        guide["origin_sha256"] == hash_file(ROOT / "Input/World.json") and guide["map"] == MAP,
        "guide mismatch",
    )
    dest = new_place(request)
    desc = read(ROOT / PROJECT)
    desc.pop("Plugins")
    desc["Description"] = "Four Shores FS01. Isolated walk candidate for Unreal Engine 5.9"
    desc["Modules"] = [dict(Name="FourShores", Type="Runtime", LoadingPhase="Default")]
    write(dest / PROJECT, desc)
    (dest / "Config").mkdir()
    for key, old, new in [
        ("DefaultGame.ini", "B89BC4B75FC949739AB6B2F61340A850", "326D9001D9AE499CB06B2DABE44B90A7"),
        ("DefaultEngine.ini", "/Script/Engine.GameModeBase", "/Script/FourShores.FS01Mode"),
    ]:
        cfg = (ROOT / "Config" / key).read_text(encoding="utf-8-sig")
        check(cfg.count(old) == 1, "config source mismatch")
        if key == "DefaultEngine.ini":
            check(cfg.count("GameDefaultMap=/Engine/Maps/Entry") == 1, "wrong authoring level")
            cfg = cfg.replace("GameDefaultMap=/Engine/Maps/Entry", "GameDefaultMap=" + MAP)
        (dest / "Config" / key).write_text(cfg.replace(old, new), encoding="utf-8")
    source = ROOT / "Kit/Walk/Source"
    check((source / "FourShores/FourShores.Build.cs").is_file(), "walk source missing")
    shutil.copytree(source, dest / "Source")
    files = packages | {GUIDE: stage.ticket["files"][GUIDE]}
    for name, stamp in files.items():
        dst = secure(dest, dest / name)
        dst.parent.mkdir(exist_ok=True, parents=True)
        src = secure(ROOT, ROOT / name)
        check(fingerprint(src) == stamp, "package changed " + name)
        with src.open("rb") as r, dst.open("xb") as w:
            shutil.copyfileobj(r, w)
        check(fingerprint(dst) == stamp, "copy changed " + name)
    write(
        dest / "Origin-FS01.json",
        dict(ticket=stage.token, cold=hash_file(stage.logs / "cold.json"), packages=files),
    )
    print("FS01 isolated walkthrough source", dest / PROJECT)
    print("Native build and physical review required. Keep the authoring project unchanged.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "destination", type=Path, help="A separate new directory, outside all other projects"
    )
    create(parser.parse_args().destination)
