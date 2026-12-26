"""Private, append-only handoff. The #213 stage and D01/D02 remain read-only."""
from __future__ import annotations

import hashlib
import math
import os
from pathlib import Path
import re
import sys

HERE = Path(__file__).resolve().parent
DS = HERE.parent / "DistrictStream"
sys.path.insert(0, str(DS))
from streamkit import (MIB, contract, digest, encode, item_tag, object_path, package_path,
                       private, read, require, verify_file, verify_record, write)
from freeze import header

POLICY = read(HERE / "POLICY.json")
MODULE = "Source/ElasticBandManV2"
MATERIAL = "/Common/M_StreetColour"


def code(value):
    return hashlib.sha256(encode(value)).hexdigest()


def recipe():
    sources = sorted(p for p in HERE.rglob("*") if p.suffix in (".py", ".json", ".inl", ".h", ".cpp"))
    return {p.relative_to(HERE).as_posix():digest(p) for p in sources}


def source(path):
    return path.read_text(encoding="utf-8-sig").replace("\r\n", "\n")


def asset(content, package, world=False):
    return package_path(content, package, ".umap" if world else ".uasset")


def verify_kit():
    # All of #211 plus Dot's cold-process and renderer changes. Do not import
    # district_editor, which runs its own action when executed as a commandlet.
    manifest = DS.parents[1] / "Design/DistrictStream/MANIFEST.json"
    verify_file(manifest,POLICY["upstream"]["manifest_sha256"])
    files = read(manifest)["files"]
    for row in files:
        if row["path"].startswith("Tools/DistrictStream/"):
            verify_file(DS.parents[1] / row["path"], row["sha256"])


def parent_files(folder, project, phone_review=None, full=False):
    plan = contract(folder)
    audit = verify_record(folder, plan, "audit")
    stamp = read(folder / "freeze.json")
    stage_id = digest(folder / "freeze.json")
    require(stamp["audit"] == digest(folder / "audit.json") and
            stamp["plan"] == digest(folder / "plan.json") and
            stamp["map"] == plan["map"] and stamp["tier"] == plan["tier"] and
            audit["hard_pins"] == 0 and audit["parked"] == 112 and
            audit["registry"] == "fresh-process-hard-package-closure", "Unsealed #213 input")
    art = plan["root"] + MATERIAL
    require(set(audit["packages"]) == {c["package"] for c in plan["cells"]} and
            set(audit["assets"]) == {art} | {i[k] for i in plan["items"] for k in ("low", "high")},
            "Incomplete asset or level inventory")
    if plan["tier"] == "Desktop":
        pin = POLICY["desktop"]
        require((stage_id, stamp["plan"], stamp["audit"], audit["sha256"], audit["protected"],
                 audit["assets"][art], len(plan["cells"]), len(plan["items"]), audit["reachable"]) ==
                (pin["freeze"], pin["plan"], pin["audit"], pin["map"], pin["protected"],
                 pin["material"], pin["cells"], pin["items"], pin["hard_packages"]), "Expected Dot's sealed D01")
    else:
        require(plan["tier"] == "Phone" and phone_review == stage_id,
                "D02 requires its own reviewed private freeze file digest")
    content = project / "Content"
    require((project / "ElasticBandManV2.uproject").is_file(), "Private project root expected")
    maps = {plan["map"]:audit["sha256"], **audit["packages"]}
    sizes = {key:asset(content, key, True).stat().st_size for key in maps}
    seal, cpp = header(plan, audit, sizes)
    require(stamp["seal"] == seal and hashlib.sha256(cpp.encode()).hexdigest() == stamp["catalog_sha256"],
            "Original catalog does not reproduce")
    verify_file(folder / "DistrictStreamCatalog.inl", stamp["catalog_sha256"])
    if full:
        verify_file(asset(content, plan["source"], True), plan["source_sha256"])
        for key, sha in maps.items():
            verify_file(asset(content, key, True), sha)
        for key, sha in audit["assets"].items():
            verify_file(asset(content, key), sha)
    else:
        verify_file(asset(content, plan["map"], True), audit["sha256"])
        verify_file(asset(content, art), audit["assets"][art])
    return plan, audit, stamp


def tile_table(module):
    # Read private source, never manufacture tile IDs, transforms or materials.
    path = module / POLICY["alpine_table"]
    rx = re.compile(r'^\s*\{\s*TEXT\("([^"]+)"\)\s*,\s*FVector\(([^)]+)\)\s*,'
                    r'\s*(true|false)\s*,\s*(true|false)\s*\},?\s*$')
    tiles = []
    for line in source(path).splitlines():
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        hit = rx.fullmatch(line)
        require(hit, "Review private Zermatt tile format")
        name, coords, town, visual = hit.groups()
        pos = [float(k.strip().rstrip("fF")) for k in coords.split(",")]
        mesh = name.split(".")[0]
        require(object_path(mesh) == name and len(pos) == 3 and all(map(math.isfinite, pos)),
                "Invalid native tile")
        kind = "Town" if town == "true" else "Terrain"
        require(mesh.startswith("/Game/Generated/ZermattNative/" + kind + "/"), "Unexpected tile package")
        if visual == "true":
            require(kind == "Town" and re.fullmatch(r"ZTown_[NP]\d+_[NP]\d+_Windows",
                                                   mesh.split("/")[-1]), "Unexpected visual tile")
        tiles.append(dict(mesh=mesh, at=pos, town=town=="true", window=visual=="true"))
    require(len(tiles) == len({t["mesh"] for t in tiles}) == 159 and
            sum(t["town"] for t in tiles) == 104 and sum(t["window"] for t in tiles) == 37,
            "Review the actual Alpine ownership table before extending it")
    return tiles


def donor_fit(project, upstream, stamp):
    fit = upstream / "fit" / "inventory.json"
    applied = read(upstream / "fitted.json")
    ledger = read(fit)
    require(applied["inventory"]==digest(fit) and applied["seal"]==stamp["seal"]==ledger["seal"],
            "Expected the applied #213 native inventory")
    require(Path(ledger["project"]).resolve()!=project and project.is_dir() and
            (project / "Content").resolve().is_relative_to(project) and
            (project / MODULE).resolve().is_relative_to(project), "Use an independent full private copy")
    if stamp["tier"]=="Desktop":
        require(digest(fit)==POLICY["desktop"]["fitted_inventory"], "Different #213 integration")
    camera = {MODULE+"/"+name for name in POLICY["protected_camera"]}
    for name,item in ledger["files"].items():
        require(name.startswith(MODULE+"/") and
                (project/name).resolve().is_relative_to(project/MODULE), "Bad parent source path")
        if name not in camera:
            verify_file(project/name,item["after"])
    return dict(inventory=digest(fit),camera={key:digest(project/key) for key in sorted(camera)})


def module_inventory(module):
    return {p.relative_to(module).as_posix():digest(p) for p in sorted(module.rglob("*"))
            if p.is_file() and p.suffix.lower() in (".cpp",".h",".inl",".cs",".hpp",".ipp")}


def host_snapshot(project, parent):
    module = project / MODULE
    names = [POLICY["alpine_table"], POLICY["window_loader"], POLICY["tree_source"],
             "EBMWoodlandGameMode.cpp", "DistrictStream/DistrictStreamCatalog.inl"]
    for path in sorted((DS / "Runtime").iterdir()):
        if path.suffix not in {".cpp", ".h"}:
            continue
        relative = "DistrictStream/" + path.name
        require(source(module / relative) == source(path), "Preserve and reconcile fitted changes in " + relative)
        names.append(relative)
    verify_file(module / "DistrictStream/DistrictStreamCatalog.inl", parent["catalog_sha256"])
    game = source(module / "EBMWoodlandGameMode.cpp")
    require(all(k in game for k in ("EBMZermattStaticRuntime", "EBMZermattTownPreview", "InstallStaticTiles")),
            "Review current Zermatt activation")
    sources = module_inventory(module)
    require(set(names)<=set(sources), "Missing native source")
    return sources


def start(folder, project, upstream, phase, phone_review, cook_labels):
    verify_kit()
    require(not folder.exists() and not folder.is_relative_to(upstream) and
            not project.is_relative_to(folder), "Fresh separate output outside the pilot and project required")
    plan, audit, stamp = parent_files(upstream, project, phone_review, True)
    tier = plan["tier"]
    rev = POLICY["phases"][phase][int(tier=="Phone")]
    target = plan["map"][:-3] + rev
    root = "/Game/WorldResidency/" + rev
    require(not asset(project / "Content", target, True).exists() and
            not (project / "Content" / root[6:]).exists(), "Existing output. Use another isolated copy.")
    fit = donor_fit(project,upstream,stamp)
    snapshot = host_snapshot(project, stamp)
    windows = tile_table(project / MODULE)
    tiles = {t["mesh"]:digest(asset(project/"Content",t["mesh"])) for t in windows}
    request = dict(schema=1, project=project.as_posix(), parent=upstream.as_posix(),
                   parent_freeze=digest(upstream / "freeze.json"), parent_plan=stamp["plan"],
                   parent_map=plan["map"], parent_sha=audit["sha256"], tier=tier, phase=phase,
                   revision=rev, map=target, root=root, files=snapshot, table=windows,
                   approval=phone_review, fit=fit, recipe=recipe(), labels=cook_labels, tiles=tiles)
    write(folder / "request.json", request)
    print("WR_REQUEST", target, digest(folder / "request.json"))


class Context:
    def __init__(self, folder, full=False, fitted=False):
        verify_kit()
        self.out = private(folder)
        self.req = read(self.out / "request.json")
        self.token = digest(self.out / "request.json")
        r = self.req
        require(r["schema"] == 1 and recipe() == r["recipe"], "Source changed after stage creation")
        self.project = Path(r["project"]).resolve()
        self.content = self.project / "Content"
        self.parent = private(r["parent"])
        self.module = self.project / MODULE
        self.base, self.audit, self.stamp = parent_files(self.parent, self.project, r["approval"], full)
        rev = POLICY["phases"][r["phase"]][int(self.base["tier"] == "Phone")]
        self.rev, self.tier = rev, self.base["tier"]
        self.budget = POLICY["tiers"][self.tier]
        self.root, self.map = r["root"], r["map"]
        self.material = self.base["root"] + MATERIAL
        require(r["parent_freeze"] == digest(self.parent / "freeze.json") and
                (r["tier"], r["parent_map"], r["parent_sha"], rev, self.map, self.root) ==
                (self.tier, self.base["map"], self.audit["sha256"], r["revision"],
                 self.base["map"][:-3] + rev, "/Game/WorldResidency/" + rev), "Crossed stages")
        if not fitted:
            require(r["fit"] == donor_fit(self.project,self.parent,self.stamp) and
                    r["files"] == host_snapshot(self.project, self.stamp), "Private host drift")
        self.items = {row["uid"]:row for row in self.base["items"]}

    def path(self, key):
        return self.out / (key + ".json")

    def take(self, key):
        row = read(self.path(key))
        require(row.get("request") == self.token, "Wrong stage " + key)
        return row

    def put(self, key, **fields):
        write(self.path(key), dict(request=self.token, **fields))

    def donor(self):
        verify_file(asset(self.content, self.base["map"], True), self.req["parent_sha"])
        verify_file(asset(self.content, self.base["source"], True), self.base["source_sha256"])

    def plan(self):
        row = self.take("plan")
        require(row["survey"] == digest(self.path("survey")) and
                row["map"] == self.map and row["root"] == self.root, "Stale extraction plan")
        return row

    def receipt(self, key):
        row = self.take(key)
        require(row["plan"] == digest(self.path("plan")), "Receipt drift " + key)
        return row

    def done(self, key, **fields):
        self.put(key, plan=digest(self.path("plan")), **fields)
