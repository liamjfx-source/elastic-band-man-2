"""FS01 write boundary shared by the publisher, unattended editor and coordinator."""

from __future__ import annotations
import hashlib
import json
import os
import re
from pathlib import Path

PROJECT = "FourShores.uproject"
PREFIX = "/Game/FourShores"
MAP = PREFIX + "/Maps/FS01"
MATERIALS = ["City", "Pane", "Sea", "Sky", "Vapour"]
BASE = "FS01-UE59"
ITEM_MAX_TRIANGLES = 8000
MIB = 1024 * 1024


def check(condition, reason):
    if not condition:
        raise RuntimeError("FS01 " + str(reason))


def normal(path):
    return path.resolve(strict=True)


def hash_file(path):
    dig = hashlib.sha256()
    with path.open("rb") as f:
        for part in iter(lambda: f.read(MIB), b""):
            dig.update(part)
    return dig.hexdigest()


def read(path):
    return json.loads(path.read_text(encoding="utf-8-sig"))


def write(path, record):
    with path.open("x", encoding="utf-8", newline="\n") as f:
        json.dump(record, f, sort_keys=True, separators=(",", ":"), ensure_ascii=False, allow_nan=False)
        f.write("\n")
        f.flush()
        os.fsync(f.fileno())


def obj(pkg):
    return pkg + "." + pkg.rsplit("/", 1)[-1]


def mat_key(mat):
    check(mat in MATERIALS, "unrecognised shader")
    return PREFIX + "/Palette/M_" + mat


def file_key(pkg):
    check(
        re.fullmatch(
            r"/Game/FourShores/(Maps/FS01|Palette/M_(City|Pane|Sea|Sky|Vapour)|(Shapes|Nearby)/SM_FS_[0-9]{4})",
            pkg,
        ),
        "unrecognised package " + pkg,
    )
    return Path("Content") / (pkg[6:] + (".umap" if pkg == MAP else ".uasset"))


def fingerprint(path):
    return [path.stat().st_size, hash_file(path)]


def is_link(path):
    return (
        path.is_symlink()
        or (hasattr(path, "is_junction") and path.is_junction())
        or bool(getattr(path.lstat(), "st_file_attributes", 0) & 0x400)
    )


def secure(root, path):
    # Inspect every ancestor inside the newly created project, including junctions.
    relative = path.relative_to(root)
    check(".." not in relative.parts, "parent component")
    cur = root
    for item in relative.parts:
        cur = cur / item
        check(not cur.is_symlink() and (not cur.exists() or not is_link(cur)), "linked project path")
    check(path.resolve() == path, "project path changed")
    return path


def new_place(path):
    raw = Path(os.path.abspath(path))
    check(raw.parent.is_dir(), "destination parent missing")
    check(not raw.exists() and not raw.is_symlink(), "use an entirely new project directory")
    check(
        not any(list(parent.glob("*.uproject")) for parent in raw.parents),
        "do not nest a candidate inside a project",
    )
    check(raw.parent.resolve() == raw.parent, "use a direct physical parent path")
    check(
        len(str(raw)) <= 112 and not any(i in str(raw) for i in ['"', "'", "\n", "\r"]),
        "use a short direct path",
    )
    raw.mkdir()
    return raw.resolve()


def assert_root(root):
    check(root == root.resolve() and not is_link(root), "project root link")
    check([p.name for p in root.glob("*.uproject")] == [PROJECT], "unexpected project identity")
    check(not any(list(p.glob("*.uproject")) for p in root.parents), "project nested inside another game")
    for folder in (
        "Content",
        "Config",
        "Kit",
        "Input",
        "Records",
        "Saved",
        "Intermediate",
        "DerivedDataCache",
    ):
        secure(root, root / folder)
    check(
        not any(
            (root / v).exists()
            for v in ["Source", "Plugins", "Binaries", "Content/Maps", "Content/Characters"]
        ),
        "not the isolated, code-free authoring project",
    )
    check(not list((root / "Content").glob("*.umap")), "foreign map in candidate")


def inventory(root):
    result = {}
    for key in [
        PROJECT,
        "Config/DefaultEngine.ini",
        "Config/DefaultGame.ini",
        "Input/World.json",
        "Content/FourShores/Guide/Pilot.json",
    ]:
        p = secure(root, root / key)
        result[key] = fingerprint(p)
    for p in sorted((root / "Kit").rglob("*")):
        if "__pycache__" in p.parts or p.suffix == ".pyc":
            continue
        secure(root, p)
        if p.is_file():
            result[p.relative_to(root).as_posix()] = fingerprint(p)
    return result


class Stage:
    def __init__(self, root, token=None):
        self.root = root
        self.logs = root / "Records"
        assert_root(root)
        lock = root / "FS01.json"
        self.token = hash_file(lock)
        if token is not None:
            check(token == self.token, "ticket mismatch")
        meta = read(lock)
        check(meta["type"] == BASE and meta["files"] == inventory(root), "project sources changed")
        data = read(root / "Input" / "World.json")
        check(
            data["version"] == 1 and data["map"] == MAP and data["materials"] == MATERIALS,
            "world package or shader set changed",
        )
        check(
            len(data["markers"]) == 52
            and len(data["doors"]) == 60
            and len(data["roads"]) == 113
            and len(data["entries"]) == 87
            and len(data["complexes"]) == 8,
            "incomplete layout",
        )
        self.data = data
        self.models = data["models"]
        check(0 < len(self.models) < 2048, "unexpected mesh count")
        phase = 0
        self.jobs = ["palette"]
        for i, batch in enumerate(data["batches"]):
            check(
                0 < len(batch) <= 28 and batch == list(range(phase, phase + len(batch))),
                "non-consecutive batch",
            )
            check(sum(self.models[n]["faces"] for n in batch) <= 64000, "batch budget")
            phase += len(batch)
            self.jobs.append("mesh_%03d" % i)
        check(phase == len(self.models), "asset count mismatch")
        self.jobs += ["map", "cold"]
        for i, r in enumerate(self.models):
            name = "SM_FS_%04d" % i
            check(
                r["name"] == name
                and r["index"] == i
                and r["asset"] == PREFIX + ("/Nearby/" if r["stream"] else "/Shapes/") + name,
                "asset ID mismatch",
            )
            check(
                0 < r["faces"] <= ITEM_MAX_TRIANGLES
                and r["vertices"] <= 3 * r["faces"]
                and r["material"] in MATERIALS,
                "invalid buffer description",
            )
            check(
                r["raw"] == 12 + r["faces"] * 12 + r["vertices"] * 24 and r["raw"] <= MIB,
                "oversize payload",
            )
            check(not (r["stream"] and (r["solid"] or r["motion"])), "dynamic collision owner")
            check(not r["motion"] or r["motion"] in data["animation"], "unknown motion")
        self.ticket = meta

    def job_models(self, job):
        check(job in self.jobs and job.startswith("mesh_"), "invalid batch")
        return [self.models[n] for n in self.data["batches"][int(job[5:])]]

    def outputs(self, job):
        if job == "palette":
            return [mat_key(k) for k in MATERIALS]
        if job == "map":
            return [MAP]
        if job == "cold":
            return []
        return [m["asset"] for m in self.job_models(job)]

    def outputs_before(self, job):
        return {k for j in self.jobs[: self.jobs.index(job)] for k in self.outputs(j)}

    def payload(self, r):
        p = secure(self.root, self.root / "Input" / "Buffers" / (r["name"] + ".fsmesh.gz"))
        check(fingerprint(p) == [r["bytes"], r["sha256"]], "source mesh changed " + r["name"])
        return p

    def packages(self, keys):
        result = {}
        for key in keys:
            p = secure(self.root, self.root / file_key(key))
            check(p.is_file() and p.stat().st_size > 0, "missing output " + key)
            for item in (
                p,
                p.with_suffix(".uexp"),
                p.with_suffix(".ubulk"),
                p.with_suffix(".uptnl"),
                p.with_suffix(".m.ubulk"),
            ):
                if item.exists():
                    result[item.relative_to(self.root).as_posix()] = fingerprint(secure(self.root, item))
        return result

    def check_content(self, expected):
        permitted = set(expected) | {"Content/FourShores/Guide/Pilot.json"}
        for p in (self.root / "Content").rglob("*"):
            secure(self.root, p)
            if p.is_file():
                check(p.relative_to(self.root).as_posix() in permitted, "unexpected content " + str(p))
        for k, stamp in expected.items():
            check(fingerprint(secure(self.root, self.root / k)) == stamp, "previous output changed " + k)

    def receipt(self, job):
        result = read(self.logs / (job + ".json"))
        check(result["ticket"] == self.token and result["job"] == job, "wrong receipt " + job)
        expected = self.packages(self.outputs(job))
        check(result["outputs"] == expected, "changed outputs " + job)
        return result

    def proven(self, job):
        result = self.receipt(job)
        stamp = read(secure(self.root, self.logs / (job + ".ok")))
        stats = secure(self.root, self.logs / (job + ".run.json"))
        info = read(stats)
        check(
            stamp["ticket"] == self.token
            and stamp["receipt"] == hash_file(self.logs / (job + ".json"))
            and stamp["stats"] == hash_file(stats)
            and not info["stop"]
            and info["samples"] > 0
            and info["exit"] == stamp["exit"] == 0,
            "no clean commandlet receipt for " + job,
        )
        return result["outputs"]

    def previous(self, job):
        keys = {}
        for j in self.jobs[: self.jobs.index(job)]:
            keys.update(self.proven(j))
        self.check_content(keys)
        return keys

    def confirm(self, job):
        keys = {}
        for j in self.jobs[: self.jobs.index(job)]:
            keys.update(self.proven(j))
        keys.update(self.proven(job))
        self.check_content(keys)
        return keys
