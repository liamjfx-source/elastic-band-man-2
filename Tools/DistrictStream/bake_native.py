"""Dot-only Windows launcher for one isolated #208 copy. Never finds an editor,
changes configuration, compiles, plays, cooks or deploys the game by itself.
"""
from __future__ import annotations

import argparse
import ctypes
import os
from pathlib import Path
import re
import subprocess
import sys
import time

from streamkit import (HERE, MIB, contract, digest, package_path, private, require,
                       verify_file, verify_record, write)


def room(policy):
    from ctypes import wintypes
    class Status(ctypes.Structure):
        _fields_ = [("dwLength", wintypes.DWORD), ("dwMemoryLoad", wintypes.DWORD)] + [
            (name, ctypes.c_ulonglong) for name in ("total", "physical", "total_commit", "commit",
                                                     "address", "unused", "extended")]
    status = Status()
    status.dwLength = ctypes.sizeof(status)
    require(ctypes.windll.kernel32.GlobalMemoryStatusEx(ctypes.byref(status)),
            "Cannot establish Windows headroom")
    # These are preliminary stop lines, not guarantees about #208 peak demand.
    print("Free physical / available commit MiB", status.physical // MIB, status.commit // MIB, flush=True)
    require(status.physical > MIB * policy["min_available_mib"] and
            status.commit > MIB * policy["commit_headroom_mib"],
            "Already below the runtime reserve. Do not start the editor.")


def known_pair(log):
    # The earlier C1, F2 and H01 native receipts explicitly identify two
    # FireSafety Blueprint Hint diagnostics. No generic "accept exit 1".
    body = log.read_text(encoding="utf-8-sig", errors="replace")
    require(not re.search(r"(?i)\bfatal\b|assertion failed|traceback \(most recent call last\)|"
                          r"out of (?:video )?memory|ensure condition failed|unhandled exception", body),
            "Unexpected failure in editor log")
    errors = []
    for line in body.splitlines():
        if not re.search(r"(?i)\berror\s*:", line):
            continue
        # The commandlet repeats the errors inside its LogInit summary.
        hit = re.search(r"(?i)\bLogBlueprint:\s*Error:\s*(.+)", line)
        require(hit and re.search(r"(?i)fire[ _-]?safety", hit[1]) and
                re.search(r"(?i)\bhint\b", hit[1]), "Unrelated error in log " + str(log))
        errors.append(hit[1].strip())
    require(len(set(errors)) == 2 and re.search(r"(?i)\b2 error\(s\)", body),
            "Expected only the two established FireSafety Hint diagnostics")
    return sorted(set(errors))


def run(args):
    require(sys.platform == "win32", "Use the isolated Windows native host")
    require(not args.resume_copy_sha or (args.phase == "assemble" and re.fullmatch(r"[a-f0-9]{64}", args.resume_copy_sha)), "Use a reviewed child SHA only during assembly")
    stage = private(args.stage)
    plan = contract(stage)
    root = args.project.resolve()
    project = root / "ElasticBandManV2.uproject"
    donor = package_path(root / "Content", plan["source"])
    verify_file(donor, plan["source_sha256"])
    editor = args.editor.resolve()
    require(project.is_file() and editor.is_file() and editor.name.lower() == "unrealeditor-cmd.exe",
            "Identify the isolated candidate and its UE 5.9 command-line editor")
    require(not (stage / "freeze.json").exists() and not (stage / "fit").exists(),
            "Sealed stage. Do not re-author.")
    logdir = stage / "editor_logs"
    logdir.mkdir(exist_ok=True)

    baseline = None
    if args.reviewed_fire_log:
        matches = [p for p in logdir.glob("*.log") if digest(p) == args.reviewed_fire_log]
        require(matches, "Use a reviewed log from this exact stage")
        baseline = known_pair(matches[0])

    def invoke(action, receipt, first=0):
        phase_stamp = stage / (receipt + ".json")
        success = stage / "runs" / (receipt + ".json")
        attempt = stage / "attempts" / (receipt + ".json")
        if success.is_file():
            verify_record(stage, plan, receipt)
            require(success.is_file() and verify_record(stage, plan, "runs/" + receipt)["receipt"] ==
                    digest(phase_stamp), "Unconfirmed previous exit. Inspect logs before using a fresh stage.")
            print("Already receipted", receipt, flush=True)
            return
        def accept():
            entry = verify_record(stage, plan, "attempts/" + receipt)
            log = logdir / entry["file"]
            verify_file(log, entry["log"])
            verify_record(stage, plan, receipt)
            verify_file(phase_stamp, entry["receipt"])
            require("EBM_DS_COMPLETE " + action + " " + plan["map"] in
                    log.read_text(encoding="utf-8-sig", errors="replace"), "Missing completion marker")
            if entry["exit_code"] != 0:
                require(entry["exit_code"] == 1 and baseline and known_pair(log) == baseline,
                        "Editor failed. Review the recorded exit and diagnostics in " + str(log))
                print("Known Blueprint diagnostics retained. Original exit 1.", log, flush=True)
                entry["matched_reviewed_log"] = args.reviewed_fire_log
            write(success, entry)

        if attempt.is_file():
            accept()
            return
        require(not phase_stamp.exists(), "Unreceipted previous attempt. Preserve it and use a fresh stage")
        room(plan["policy"])
        env = dict(os.environ)
        env.update(EBM_DS_ACTION=action, EBM_DS_STAGE=str(stage), EBM_DS_PROJECT=str(root),
                   EBM_DS_APPROVE=args.approve or "", EBM_DS_FIRST=str(first),
                   EBM_DS_COUNT=str(args.batch), PYTHONDONTWRITEBYTECODE="1")
        if args.resume_copy_sha:
            env["EBM_DS_RESUME_COPY_SHA"] = args.resume_copy_sha
        script = "recover_assembly.py" if args.resume_copy_sha else "district_editor.py"
        log = logdir / (receipt.replace("/", "_") + "_" + str(time.time_ns()) + ".log")
        command = [str(editor), str(project), "-run=pythonscript", "-script=" + str(HERE / script),
                   "-unattended", "-nosound", "-nop4", "-nosplash", "-abslog=" + str(log)]
        # Only initial material creation needs a renderer. Empty-cell baking, no H01 load.
        # All later cells and large-world survey/assembly/audit stay NullRHI.
        if action == "levels" and first == 0 and not (stage / "material.json").is_file():
            command += ["-AllowCommandletRendering", "-d3d12"]
        else:
            command += ["-nullrhi"]
        print("Running", action, first, log, flush=True)
        result = subprocess.run(command, cwd=root, env=env, check=False)
        verify_file(donor, plan["source_sha256"])
        require(log.is_file() and phase_stamp.is_file(), "Missing log or phase receipt " + str(log))
        write(attempt, dict(plan=digest(stage / "plan.json"), map=plan["map"],
                            receipt=digest(phase_stamp), log=digest(log), file=log.name,
                            exit_code=result.returncode))
        accept()

    if args.phase == "survey":
        invoke("survey", "survey")
        print("Review the survey and proposal before baking. Survey SHA-256", digest(stage / "survey.json"))
        return
    survey = verify_record(stage, plan, "survey")
    require(Path(survey["project"]).resolve() == root and
            verify_record(stage, plan, "runs/survey")["receipt"] == digest(stage / "survey.json"),
            "Use the surveyed project and a completed editor process")
    require(args.approve == digest(stage / "survey.json"), "Review the survey and pass its exact hash")
    if args.phase == "levels":
        for i in range(0, len(plan["cells"]), args.batch):
            invoke("levels", "batches/at_%04d_%02d" % (i, args.batch), i)
    elif args.phase == "assemble":
        for i in range(0, len(plan["cells"]), args.batch):
            status = "batches/at_%04d_%02d" % (i, args.batch)
            require(verify_record(stage, plan, "runs/" + status)["receipt"] ==
                    digest(stage / (status + ".json")), "Incomplete batch " + status)
        invoke("assemble", "assembled")
    elif args.phase == "audit":
        require(verify_record(stage, plan, "runs/assembled")["receipt"] ==
                digest(stage / "assembled.json"), "Incomplete assembly")
        invoke("audit", "audit")


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("stage", type=Path)
    cli.add_argument("project", type=Path)
    cli.add_argument("editor", type=Path)
    cli.add_argument("phase", choices=["survey", "levels", "assemble", "audit"])
    cli.add_argument("--approve", help="Digest printed after the survey")
    cli.add_argument("--reviewed-fire-log", help="SHA-256 of an inspected two-error FireSafety log in this stage")
    cli.add_argument("--resume-copy-sha", help="Explicit SHA of backed-up, cold-reviewed unassembled child")
    cli.add_argument("--batch", type=int, choices=range(1,33), default=12)
    run(cli.parse_args())
