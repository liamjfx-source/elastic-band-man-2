"""Dot's private staging CLI. Authoring only, never starts the game or a cook."""
from __future__ import annotations
import argparse
import os
from pathlib import Path
import subprocess
import sys
import time

from basis import (Context, HERE, POLICY, digest, private, require, start, verify_file)
from bake_native import known_pair, room
from selection import propose, request
from layout import build

SAMPLE = 8
PACK = 10
ROOTS = 8


def invoke(ctx, args, record=None, **settings):
    """Store commandlet outcomes including a narrowly reviewed #213 exception."""
    require(sys.platform=="win32", "Use the private Windows native candidate")
    editor = args.editor.resolve()
    require(editor.is_file() and editor.name.lower()=="unrealeditor-cmd.exe", "Expected UE 5.9 Editor-Cmd")
    require(not ctx.path("sealed").exists(), "Never re-author a sealed candidate")
    name = record or args.action
    attempt, passed = "attempts/" + name, "runs/" + name
    if ctx.path(passed).exists():
        complete(ctx, name)
        return
    logs = ctx.out / "logs"
    logs.mkdir(exist_ok=True)
    if not ctx.path(attempt).exists():
        require(not ctx.path(name).exists(), "Unconfirmed partial output " + name)
        policy = dict(ctx.base["policy"])
        if args.action in ("survey","clone","assemble","audit"):
            policy.update(min_available_mib=8192,commit_headroom_mib=12288)
        room(policy)
        log = logs / (name.replace("/", "_") + "_" + str(time.time_ns()) + ".log")
        env = dict(os.environ, WR_FOLDER=str(ctx.out), WR_STEP=args.action, WR_RECORD=name,
                   PYTHONDONTWRITEBYTECODE="1")
        env.update({("WR_" + k.upper()):str(v) for k,v in settings.items()})
        # The already sealed #213 material is reused. No renderer-capable step.
        command = [str(editor), str(ctx.project / "ElasticBandManV2.uproject"),
                   "-run=pythonscript", "-script=" + str(HERE / "editor.py"),
                   "-unattended", "-nosound", "-nullrhi", "-nop4", "-nosplash", "-abslog=" + str(log)]
        print("WR_BEGIN", name, log, flush=True)
        result = subprocess.run(command, cwd=ctx.project, env=env, check=False)
        ctx.donor()
        require(log.is_file() and ctx.path(name).is_file(), "Missing receipt. Preserve attempt " + str(log))
        ctx.put(attempt, file=log.name, log=digest(log), exit=result.returncode, receipt=digest(ctx.path(name)))
    entry = ctx.take(attempt)
    log = logs / entry["file"]
    verify_file(log, entry["log"])
    verify_file(ctx.path(name), entry["receipt"])
    ctx.take(name)
    require("WR_COMPLETE " + args.action + " " + ctx.token + " " + name in
            log.read_text(encoding="utf-8-sig", errors="replace"), "Missing completion marker")
    exception = None
    if entry["exit"]:
        prior = [p for p in logs.glob("*.log") if args.reviewed_fire_log and digest(p)==args.reviewed_fire_log]
        require(entry["exit"]==1 and prior and known_pair(log)==known_pair(prior[0]),
                "Nonzero exit. Review this attempt with the #213 FireSafety policy " + str(log))
        exception = args.reviewed_fire_log
    ctx.put(passed, receipt=entry["receipt"], attempt=digest(ctx.path(attempt)),
            exit=entry["exit"], reviewed_hint_log=exception)
    print("WR_RECEIPT", name, entry["receipt"], "exit", entry["exit"], flush=True)


def complete(ctx, name):
    ticket = ctx.take("runs/" + name)
    verify_file(ctx.path(name), ticket["receipt"])
    attempt="attempts/"+name
    verify_file(ctx.path(attempt),ticket["attempt"])
    rec=ctx.take(attempt)
    require(rec["exit"]==ticket["exit"] and rec["receipt"]==ticket["receipt"] and
            (rec["exit"]==0 or (rec["exit"]==1 and ticket["reviewed_hint_log"])),
            "Unapproved editor result "+name)
    verify_file(ctx.out/"logs"/rec["file"],rec["log"])
    return ctx.take(name)


def measured(ctx, proposal):
    output = []
    for first in range(0,len(proposal["selected"]),SAMPLE):
        rec = complete(ctx,"measure/%05d" % first)
        require(rec["proposal"]==digest(ctx.path("proposed")) and rec["first"]==first and
                rec["count"]==SAMPLE, "Old sampling batch")
        output.extend(rec["results"])
    return output


def packed(ctx, plan):
    for first in range(0,len(plan["cells"]),PACK):
        rec = complete(ctx,"pack/%05d" % first)
        require(rec["plan"]==digest(ctx.path("plan")) and
                rec["keys"]==[c["key"] for c in plan["cells"][first:first+PACK]], "Incomplete output")


def parse():
    cli = argparse.ArgumentParser()
    subs = cli.add_subparsers(dest="action", required=True)
    def action(name, editor=False):
        group = subs.add_parser(name)
        group.add_argument("stage", type=Path)
        if editor:
            group.add_argument("editor", type=Path)
            group.add_argument("--reviewed-fire-log")
        return group
    init = action("init")
    init.add_argument("project", type=Path)
    init.add_argument("parent", type=Path)
    init.add_argument("phase", choices=tuple(POLICY["phases"]))
    init.add_argument("--labels",action="store_true",
                      help="Also author explicit cook labels for the 122 runtime-only solid tiles")
    init.add_argument("--phone-review", help="SHA-256 of private D02 freeze.json")
    action("survey", True)
    action("propose").add_argument("--nominations", type=Path)
    for name in ("measure","plan"):
        action(name,name=="measure").add_argument("--approve",required=True,help="Reviewed proposed.json SHA-256")
    for name in ("pack","labels","clone","assemble","audit"):
        action(name,True).add_argument("--plan",required=True,help="Reviewed plan.json SHA-256")
    return cli.parse_args()


def main(args):
    folder = private(args.stage)
    if args.action=="init":
        start(folder, args.project.resolve(), private(args.parent), args.phase, args.phone_review,args.labels)
        return
    ctx = Context(folder)
    if args.action=="survey":
        invoke(ctx, args)
    elif args.action=="propose":
        complete(ctx, "survey")
        propose(ctx, args.nominations)
    elif args.action in ("measure","plan"):
        complete(ctx,"survey")
        proposal = request(ctx,args.approve)
        if args.action=="measure":
            for first in range(0,len(proposal["selected"]),SAMPLE):
                invoke(ctx,args,"measure/%05d" % first,first=first,count=SAMPLE,approve=args.approve)
        else:
            build(ctx,measured(ctx,proposal),proposal)
    else:
        verify_file(ctx.path("plan"),args.plan)
        plan = ctx.plan()
        complete(ctx,"survey")
        proposal = request(ctx,plan["proposal"])
        measured(ctx,proposal)
        if args.action=="pack":
            for first in range(0,len(plan["cells"]),PACK):
                invoke(ctx,args,"pack/%05d" % first,first=first,count=PACK,plan=args.plan)
            packed(ctx,plan)
        else:
            packed(ctx,plan)
            if args.action=="labels":
                require(ctx.req["labels"],"No labels requested for this stage")
                for first in range(0,122,ROOTS):
                    invoke(ctx,args,"labels/%05d"%first,first=first,count=ROOTS,plan=args.plan)
                return
            if ctx.req["labels"]:
                for first in range(0,122,ROOTS):
                    complete(ctx,"labels/%05d"%first)
                    ctx.receipt("labels/%05d"%first)
            for key in ("clone","assemble","audit"):
                if key==args.action:
                    invoke(ctx,args,plan=args.plan)
                    break
                complete(ctx,key)
                ctx.receipt(key)


if __name__=="__main__":
    main(parse())
