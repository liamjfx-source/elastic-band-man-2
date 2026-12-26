"""Dot's isolated Q01 preparation CLI. No game, editor GUI or host map load."""
from __future__ import annotations

import argparse
from pathlib import Path

from pb_inputs import Batch, FIRST_INTAKE, init
from basis import code, digest, private, require, write
from pb_contract import (FORMAT, LIMITS, LOCAL, PARENT, copy_files, expected, far_jobs,
                         low_key, only_files, separate, sha, validate_files)
from pb_layout import approved, project, schedule
from pb_runner import invoke, proof


def job(action, ix):
    return action + "/%04d" % ix


def readings(b):
    records = []
    for ix, row in enumerate(b.windows):
        result = proof(b, job("measure", ix))
        require(result["key"] == row["key"], "Wrong native table order")
        records.append(result["measurement"])
    return records


def compiled(b, token):
    layout = approved(b, token)
    samples = readings(b)
    require(b.take("schedule")["measurements"] == code(samples) and
            layout == project(b, samples), "Layout does not reproduce from actual samples")
    return layout


def verify_outputs(b, token):
    layout = compiled(b, token)
    outputs = {}
    require(b.jobs == far_jobs(b.original), "Changed D01 batch boundaries")
    for ix, keys in enumerate(b.jobs):
        result = proof(b, job("far", ix))
        require(result["keys"] == keys and
                set(result["outputs"]) == {low_key(b.keys[key]) for key in keys}, "Wrong D01 group")
        outputs.update(result["outputs"])
    for ix, cell in enumerate(layout["cells"][161:]):
        result = proof(b, job("window", ix))
        require(result["key"] == cell["key"] and result["schedule"] == token and
                set(result["outputs"]) == {cell["package"], low_key(cell)}, "Wrong cell result")
        outputs.update(result["outputs"])
    validate_files(layout["cells"], outputs)
    only_files(b.content, outputs, LOCAL)
    return layout, outputs


def evidence(b):
    names = ["index", "cold"]
    for action, batches in (("far", len(b.jobs)), ("measure", 37), ("window", 37)):
        names.extend(job(action, i) for i in range(batches))
    proof_rows = {}
    baseline = b.take("started/index")["editor"]
    for name in names:
        require(b.take("started/"+name)["editor"] == baseline, "Changed editor executable")
        rec = b.take("attempts/"+name)
        proof_rows[name] = dict(log=rec["log"], trace=rec["trace"], summary=rec["summary"],
                                receipt=digest(b.path("runs/"+name)))
    return dict(editor=baseline, engine=b.take("results/index")["engine"], receipts=proof_rows)


def seal(b, token, destination):
    destination = private(destination)
    separate(destination, b.out, b.original.project, b.original.out, b.parent)
    require(not destination.exists(), "Never reuse a portable package directory")
    index, cold = proof(b, "index"), proof(b, "cold")
    b.validate_project("cold", deep=True)
    layout, outputs = verify_outputs(b, token)
    require(cold["schedule"] == token and cold["scope"] == "scratch-outputs-only" and
            set(cold["hard_game"]) == set(expected(layout["cells"])), "Missing cold metadata")
    require(b.check_sources(b.content, index["inputs"]) == index["inputs"],
            "Input dependency changed before export")
    proof_rows = evidence(b)
    target = destination/"Content"
    target.mkdir(parents=True)
    copy_files(b.content, target, outputs)
    only_files(target, outputs)
    # This is intentionally neither a stock stage nor a cook manifest.
    record = destination/"bundle.json"
    write(record, dict(format=FORMAT, parent=PARENT, source=b.ticket["source"], limits=LIMITS,
          identity=b.ticket["identity"], intake=b.ticket["reviewed"], preparation=b.token,
          labels=b.req["labels"], camera=b.req["fit"]["camera"],
          schedule=token, measurements=b.take("schedule")["measurements"], projection=layout,
          inputs=index["inputs"], deps=index["edges"], outputs=outputs, cold=cold["hard_game"],
          physical=index["physical"],
          provenance=proof_rows, provisional=True))
    value = digest(record)
    b.put("sealed", bundle=value, schedule=token, outputs=len(outputs))
    print("PB_PRIVATE_BUNDLE", value, "packages", len(outputs), "requires real Q01 survey and late binding")


def run(args):
    action = args.action
    if action == "init":
        init(args.stage, args.intake, args.request)
        return
    b = Batch(args.stage, full=action in ("index","seal"))
    require(not b.path("sealed").exists(), "Completed preparation")
    if action == "index":
        result = invoke(b, args.editor, "index", 0)
        if not b.path("worker").is_file():
            b.create_worker(result)
        b.validate_project("far", deep=True)
        print("PB_WORKER", len(result["inputs"]), "verified input packages")
        return
    proof(b, "index")
    b.validate_project("far")
    if action == "schedule":
        schedule(b, readings(b))
        return
    token = sha(args.schedule) if hasattr(args, "schedule") else ""
    if action == "cold":
        verify_outputs(b, token)
        invoke(b, args.editor, "cold", 0, token)
    elif action == "seal":
        seal(b, token, args.destination)
    else:
        if action == "window":
            compiled(b, token)
        count = len(b.jobs) if action == "far" else 37
        if action == "far":
            require(b.jobs == far_jobs(b.original), "Wrong Meridian batch boundaries")
        advanced = 0
        for ix in range(count):
            name = job(action, ix)
            if b.path("runs/"+name).exists():
                proof(b, name)
                continue
            if advanced >= args.jobs:
                print("PB_NEXT", name, "of", count)
                return
            invoke(b, args.editor, name, ix, token)
            advanced += 1
        print("PB_FINISHED", action, count)


def parse():
    cli = argparse.ArgumentParser(description=__doc__)
    actions = cli.add_subparsers(dest="action", required=True)
    for name in ("init","index","far","measure","schedule","window","cold","seal"):
        sub = actions.add_parser(name)
        sub.add_argument("stage", type=Path)
        if name == "init":
            sub.add_argument("intake", type=Path, help="read-only stock #215 Q01 intake directory")
            sub.add_argument("--request", default=FIRST_INTAKE, help="reviewed original request SHA-256")
        if name in ("index","far","measure","window","cold"):
            sub.add_argument("editor", type=Path)
        if name in ("far","measure","window"):
            sub.add_argument("--jobs", type=int, choices=range(1,162), default=1, metavar="N",
                             help="at most N new sequential commandlets, default one")
        if name in ("window","cold","seal"):
            sub.add_argument("--schedule", required=True, help="reviewed schedule.json digest")
        if name == "seal":
            sub.add_argument("destination", type=Path)
    return cli.parse_args()


if __name__ == "__main__":
    run(parse())
