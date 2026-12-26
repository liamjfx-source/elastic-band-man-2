"""Private-stage primitives. Importable from stdlib Python or Unreal Python."""
from __future__ import annotations

import hashlib
import json
import os
from pathlib import Path
import re

HERE = Path(__file__).resolve().parent
MIB = 1024 ** 2


def require(ok, reason):
    if not ok:
        raise RuntimeError(reason)


def digest(path):
    h = hashlib.sha256()
    with Path(path).open("rb") as inp:
        for block in iter(lambda: inp.read(1024 * 1024), b""):
            h.update(block)
    return h.hexdigest()


def read(path):
    with Path(path).open(encoding="utf-8-sig") as inp:
        return json.load(inp)


def encode(data):
    return json.dumps(data, sort_keys=True, ensure_ascii=False, allow_nan=False,
                      separators=(",", ":")).encode("utf-8")


def write(path, value):
    # Publish only complete artifacts. A partial attempt cannot become a valid input.
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    require(not path.exists(), "Use another private stage. Already exists " + path.name)
    part = path.with_name(path.name + ".writing")
    with part.open("xb") as f:
        f.write(encode(value) + b"\n")
    part.rename(path)


def private(path):
    stage = Path(path).resolve()
    for p in (stage, *stage.parents):
        require(not (p / ".git").exists() and not list(p.glob("*.uproject")),
                "Private output must be outside Git and the project")
    return stage


def package_path(content, package, ext=".umap"):
    require(re.fullmatch(r"/Game/[A-Za-z0-9_/]+", package) and len(package) < 260, "Bad package")
    location = Path(content).resolve() / (package[6:] + ext)
    if os.name == "nt" and not str(location).startswith("\\\\?\\"):
        name = str(location)
        return Path("\\\\?\\UNC\\" + name[2:] if name.startswith("\\\\") else "\\\\?\\" + name)
    return location


def object_path(package):
    return package + "." + package.rsplit("/", 1)[1]


def verify_file(path, sha):
    require(Path(path).is_file() and digest(path) == sha, "Missing or changed input " + str(path))


def recipe():
    files = [HERE / "STAGE.json", HERE / "streamkit.py", HERE / "author.py",
             HERE / "district_editor.py"]
    return {p.name: digest(p) for p in files}


def contract(stage):
    cfg = read(HERE / "STAGE.json")
    plan = read(stage / "plan.json")
    tier = cfg["tiers"][plan["tier"]]
    rev = tier["revision"]
    require(plan["schema"] == 1 and plan["source"] == cfg["host"] and
            plan["source_sha256"] == cfg["host_sha256"] and plan["policy"] == tier and
            plan["map"] == cfg["host"][:-3] + rev and plan["root"] == "/Game/DistrictStream/" + rev
            and plan["recipe"] == recipe() and plan["packs"] == cfg["packs"] and
            plan["arrival"]["radius_cm"] == cfg["arrival_radius_cm"],
            "Stage belongs to a different revision or target")
    return plan


def from_env():
    return private(os.environ["EBM_DS_STAGE"])


def cm(point):
    # Reviewed H01 origin and yaw, with no origin rebasing or level offset.
    x, y, z = point
    return [round(135600. + 100. * y, 3), round(-27800. - 100. * x, 3), round(100. * z, 3)]


def source_mesh(pack, entry):
    roots = {"P02": "MeridianFuture", "C1": "MeridianInteriors", "E1": "MeridianMarquee"}
    return "/Game/Generated/{}/{}/{}/SM_{}".format(roots[pack], pack, entry["layer"], entry["id"])


def item_tag(uid):
    return "EBM_DS_" + uid


def verify_record(stage, plan, name):
    row = read(stage / (name + ".json"))
    require(row["plan"] == digest(stage / "plan.json") and row["map"] == plan["map"],
            "Stale stage record " + name)
    return row
