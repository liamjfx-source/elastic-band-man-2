"""Late binding in the disposable recipient kit. This file has no UE imports at install time."""
from __future__ import annotations

import argparse
import os
from pathlib import Path
import sys

from basis import (Context, HERE, asset, code, digest, item_tag, private, read, require, verify_file)
from pb_contract import (FORMAT, LOCAL, PARENT, copy_files, far_jobs, fingerprint, identity,
                         low_key, only_files, pending, portable, regular, separate, view, windows)


def binding(ctx, deep=False):
    require(HERE.name == "WorldResidency", "Only the independent recipient kit can bind Q01")
    kit = HERE.parents[1]
    config = read(HERE/"pb_binding.json")
    files = read(kit/"private-kit.json")
    require(files["format"] == config["format"] == FORMAT and
            files["parent"] == config["parent"] == PARENT and
            files["binding"] == config["bundle"] and files["original"] == config["source"],
            "Different recipient recipe")
    for name, value in files["files"].items():
        verify_file(kit/name, value)
    folder = private(config["folder"])
    separate(kit, folder, ctx.out, ctx.parent, ctx.project)
    data = portable(folder, config["bundle"], config["source"], deep)
    require(data["identity"] == config["identity"] == identity(ctx, deep) and
            data["labels"] == ctx.req["labels"] and data["camera"] == ctx.req["fit"]["camera"] and
            data["intake"] == config["intake"], "Different original project, native module or tile table")
    return config, data


def before_survey(ctx, editor):
    # Avoid spending a full load on a recipient that cannot accept the payload.
    _, data = binding(ctx, True)
    verify_file(editor, data["provenance"]["editor"])
    far_jobs(ctx)
    for key, stamp in data["inputs"].items():
        require(fingerprint(ctx.content, key) == stamp, "Changed dependency before survey " + key)
    print("PB_RECIPIENT_MATCH", ctx.token, data["schedule"], flush=True)


def install(stage, approved, bundle):
    """Run outside Unreal, only after the real survey, proposal, extraction and plan."""
    from stage import complete, measured
    from selection import request
    require(sys.platform == "win32", "Independent recipient on Windows required")
    ctx = Context(private(stage), full=True)
    cfg, data = binding(ctx, True)
    require(cfg["bundle"] == bundle, "Approve the exact bundle.json digest")
    verify_file(ctx.path("plan"), approved)
    plan = ctx.plan()
    require(not ctx.path("pb_import").exists() and not ctx.path("sealed").exists() and
            not ctx.path("clone").exists() and not asset(ctx.content, ctx.map, True).exists() and
            not (ctx.content/LOCAL).exists(), "Require a pristine Q01 recipient before pack")
    survey = complete(ctx, "survey")
    proposal = request(ctx, plan["proposal"])
    samples = measured(ctx, proposal)
    require(survey["actor_count"] == len(survey["protected"]) == 10775 and
            len(survey["resident"]) == ctx.audit["reachable"] and
            len(set(survey["owners"].values())) == 547 and set(survey["owners"]) == set(ctx.items) and
            proposal["selected"] == windows(ctx) and proposal["nomination"] is None and
            len(samples) == 37 and code(samples) == data["measurements"] and
            plan["inherited"] == 161 and not plan["rejected"] and
            view(plan, survey["owners"]) == data["projection"],
            "Full #215 ownership, measurement or layout diverged. Do not import.")
    require({k:n for k,n in survey["runtime"].items() if k.startswith("/Game/")} == data["physical"],
            "Real native terrain or solid-town dependency inventory differs from preparation")
    for record in samples:
        verify_file(ctx.out/"shapes"/record["far"]["file"], record["far"]["sha"])
    jobs = far_jobs(ctx)
    runs = data["provenance"]["receipts"]
    expected = {"index", "cold"} | {key+"/%04d" % i for key,n in
                                    (("far",len(jobs)),("measure",37),("window",37)) for i in range(n)}
    require(set(runs) == expected and all(not t["summary"]["stop"] and t["summary"]["exit"] == 0
                                         for t in runs.values()), "Missing producer evidence")
    roots = {w["key"] for w in windows(ctx)} | {ctx.material}
    require(set(data["deps"]) == roots and set(data["inputs"]).isdisjoint(
            set(ctx.req["tiles"])-roots), "Different native ownership")
    for key, stamp in data["inputs"].items():
        require(fingerprint(ctx.content, key) == stamp, "Changed recipient asset or sidecar " + key)
    # Stage outside Content. There is exactly one rename on the same private
    # volume. Windows refuses to replace an existing destination directory.
    regular(ctx.content, True)
    target = ctx.content/LOCAL
    target.parent.mkdir(exist_ok=True)
    regular(target.parent, True)
    temporary = ctx.project/(".PB_"+ctx.token)
    temporary.mkdir()
    copy_files(Path(cfg["folder"])/"Content", temporary, data["outputs"])
    only_files(temporary, data["outputs"])
    ctx.donor()
    require(not target.exists(), "Recipient acquired an existing Q01")
    (temporary/LOCAL).rename(target)
    only_files(ctx.content, data["outputs"], LOCAL)
    ctx.done("pb_import", bundle=bundle, schedule=data["schedule"], actor_inventory=code(survey["protected"]),
             assets=code(data["outputs"]), dependencies=code(data["inputs"]), source=cfg["source"],
             input_files=data["inputs"], far_files={k:v for k,v in data["outputs"].items() if ".uasset" in v})
    print("PB_IMPORTED_PENDING", digest(ctx.path("pb_import")), "requires pack and cold reopen")


def installed(ctx):
    cfg, data = binding(ctx)
    record = ctx.receipt("pb_import")
    require(record["bundle"] == cfg["bundle"] and record["schedule"] == data["schedule"] and
            record["source"] == cfg["source"] and record["assets"] == code(data["outputs"]) and
            record["dependencies"] == code(data["inputs"]) and
            record["actor_inventory"] == code(ctx.take("survey")["protected"]) and
            view(ctx.plan(), ctx.take("survey")["owners"]) == data["projection"],
            "Recipient binding changed")
    return data


def final_tags(ctx, row):
    from pack import annotation
    return ["EBM_DS_DETAIL", item_tag(row["uid"]), annotation(ctx)]


def bake(ctx, first, count):
    """Called only by the genuine #215 launcher inside the derived recipient."""
    import unreal as u
    from pack import check, fresh
    from pb_ue import check_mesh, detail, engine, graph, hard_game, verify_edges
    from survey import L, current, open_level
    fresh(ctx.map)
    data, plan = installed(ctx), ctx.plan()
    require(engine() == data["provenance"]["engine"], "Different installed engine build")
    record = os.environ["WR_RECORD"]
    reopening = record == "reopen/%05d" % first
    require((reopening or record == "pack/%05d" % first) and 0 <= first < 198 and 1 <= count <= 10,
            "Unexpected batch")
    cells = plan["cells"][first:first+count]
    table = {r["uid"]:r for r in plan["items"]}
    hard, editor = graph(ctx.content), graph(ctx.content, True)
    keys, receipts = [], {}
    for cell in cells:
        key, package = cell["key"], cell["package"]
        row = table[cell["items"][0]]
        low = low_key(cell)
        new = row["region"] == "alpine"
        require(row["lead"] and row["low"] == low and
                fingerprint(ctx.content,low) == data["outputs"][low] and
                sorted(hard_game(hard,low)) == data["cold"][low], "Different grouped art or references")
        sources = [ctx.material]
        if new:
            sources.append(row["high"])
        inputs = verify_edges(editor, sources, set(data["deps"]), data["deps"], data["inputs"])
        for source in inputs:
            require(fingerprint(ctx.content,source) == data["inputs"][source],
                    "Changed recipient dependency " + source)
        faces = row["far"]["faces"] if new else sum(ctx.items[uid]["proxy"]["faces"]
                                                     for uid in cell["items"])
        check_mesh(low, ctx.material, faces)
        ref = "cells/"+key
        assets = {low: data["outputs"][low][".uasset"][1]}
        if reopening:
            rec = check(ctx, cell)
            require(rec["imported"] == digest(ctx.path("pb_import")) and
                    rec["faces"] == faces and rec["new"] == new and
                    rec["level_files"] == fingerprint(ctx.content,package,True), "Cold inventory mismatch")
        else:
            require(not ctx.path(ref).exists(), "Never reuse a partially bound batch")
        if new:
            require(sorted(hard_game(hard,package)) == data["cold"][package],
                    "Different Alpine detail references")
            if not reopening:
                require(fingerprint(ctx.content,package,True) == data["outputs"][package],
                        "Provisional world changed")
            assets[row["high"]] = data["inputs"][row["high"]][".uasset"][1]
            open_level(package)
            wanted = final_tags(ctx, row)
            if not reopening:
                actor = detail(cell, row, [pending(data["schedule"])])
                actor.set_editor_property("tags", [u.Name(t) for t in wanted])
                require(current() == package and L.save_current_level(), "Cannot bind detail tag")
            detail(cell, row, wanted)
        else:
            verify_file(asset(ctx.content,package,True), ctx.audit["packages"][package])
        if reopening:
            require(rec["assets"] == assets, "Different package list")
        else:
            stamp = fingerprint(ctx.content,package,True)
            ctx.done(ref, key=key, package=package, sha=stamp[".umap"][1], level_files=stamp,
                     items=cell["items"], assets=assets, faces=faces, new=new,
                     imported=digest(ctx.path("pb_import")))
        keys.append(key)
        receipts[key] = digest(ctx.path(ref))
    ctx.done(record, keys=keys, imported=digest(ctx.path("pb_import")), cells=receipts)


def confirmed(ctx, plan, complete, count):
    """Before clone, assembly, audit and catalog seal, require all real cold receipts."""
    imported = digest(ctx.path("pb_import"))
    imported_row = ctx.receipt("pb_import")
    for key, stamp in imported_row["input_files"].items():
        require(fingerprint(ctx.content,key) == stamp, "Dependency or sidecar drift " + key)
    only_files(ctx.content, imported_row["far_files"], LOCAL+"/Far")
    pending_files = {}
    for first in range(0,len(plan["cells"]),count):
        group = plan["cells"][first:first+count]
        hashes = {cell["key"]:digest(ctx.path("cells/"+cell["key"])) for cell in group}
        for step in ("pack", "reopen"):
            name = step+"/%05d" % first
            result = complete(ctx, name)
            require(result == ctx.receipt(name) and result["cells"] == hashes and
                    result["keys"] == list(hashes) and result["imported"] == imported,
                    "Missing cold evidence " + name)
        for cell in group:
            rec = ctx.receipt("cells/"+cell["key"])
            require(fingerprint(ctx.content,cell["package"],True) == rec["level_files"],
                    "Detail world or sidecars changed after verification")
            if rec["new"]:
                pending_files[cell["package"]] = rec["level_files"]
    require(len(pending_files) == 37, "Missing bound maps")
    only_files(ctx.content, pending_files, LOCAL+"/Cells")


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("stage", type=Path)
    cli.add_argument("--plan", required=True)
    cli.add_argument("--bundle", required=True)
    args = cli.parse_args()
    install(args.stage, args.plan, args.bundle)
