"""One unattended map-free process at a time, with an independent outer guard still required."""
from __future__ import annotations

import ctypes as ct
from ctypes import wintypes as wt
import os
from pathlib import Path
import re
import subprocess
import sys
import time

from pb_inputs import HERE, PROJECT
from basis import MIB, digest, require, verify_file
from pb_contract import LIMITS, fingerprint


class Status(ct.Structure):
    _fields_ = [("size", wt.DWORD), ("used", wt.DWORD)] + [
        (name, ct.c_ulonglong) for name in ("total", "physical", "commit_limit", "commit",
                                           "address", "address_free", "extended")]


class Counters(ct.Structure):
    _fields_ = [("cb", wt.DWORD), ("faults", wt.DWORD)] + [
        (name, ct.c_size_t) for name in ("peak_ws", "working", "peak_paged", "paged",
            "peak_nonpaged", "nonpaged", "pagefile", "peak_pagefile", "private")]


def system():
    require(sys.platform == "win32", "Private Windows native authoring only")
    info = Status()
    info.size = ct.sizeof(info)
    require(ct.windll.kernel32.GlobalMemoryStatusEx(ct.byref(info)), "No physical/commit counters")
    return info


def process(proc):
    # CPython holds an open process handle from CreateProcess. Never enumerate,
    # terminate by name, or act on a PID that could have been recycled.
    c = Counters()
    c.cb = ct.sizeof(c)
    handle = wt.HANDLE(int(proc._handle))
    require(ct.windll.kernel32.K32GetProcessMemoryInfo(handle, ct.byref(c), c.cb),
            "Cannot read the specific commandlet's memory")
    return c


def room(info):
    return (info.physical > LIMITS["stop_physical_mib"] * MIB and
            info.commit > LIMITS["stop_commit_mib"] * MIB)


def launch(command, cwd, env, trace):
    state = system()
    require(state.physical > LIMITS["start_physical_mib"]*MIB and
            state.commit > LIMITS["start_commit_mib"]*MIB, "Insufficient initial headroom")
    record = dict(free_physical=state.physical, free_commit=state.commit, peak_ws=0, peak_private=0,
                  samples=0, stop=None)
    start = time.monotonic()
    with trace.open("x", encoding="ascii", newline="") as out:
        out.write("elapsed_ms,physical_free,commit_free,working_set,peak_working_set,private\n")
        proc = subprocess.Popen(command, cwd=cwd, env=env)
        try:
            print("PB_PID", proc.pid, trace, flush=True)
            while proc.poll() is None:
                elapsed = int((time.monotonic()-start)*1000)
                s = system()
                counters = process(proc)
                record["free_physical"] = min(record["free_physical"], s.physical)
                record["free_commit"] = min(record["free_commit"], s.commit)
                record["peak_ws"] = max(record["peak_ws"], counters.peak_ws)
                record["peak_private"] = max(record["peak_private"], counters.private)
                record["samples"] += 1
                out.write("%d,%d,%d,%d,%d,%d\n" % (elapsed, s.physical, s.commit, counters.working,
                                                     counters.peak_ws, counters.private))
                out.flush()
                if not room(s):
                    record["stop"] = "reserve"
                elif (counters.private >= LIMITS["stop_private_mib"]*MIB or
                      counters.peak_ws >= LIMITS["stop_working_mib"]*MIB):
                    record["stop"] = "process"
                elif elapsed >= LIMITS["stop_seconds"]*1000:
                    record["stop"] = "timeout"
                if record["stop"]:
                    break
                try:
                    proc.wait(timeout=LIMITS["watchdog_ms"]/1000.)
                except subprocess.TimeoutExpired:
                    pass
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=30)
        record.update(exit=proc.returncode, elapsed_ms=int((time.monotonic()-start)*1000))
    return record


def proof(b, name):
    success = b.take("runs/"+name)
    check = "attempts/"+name
    verify_file(b.path(check), success["attempt"])
    attempt = b.take(check)
    verify_file(b.path("started/"+name), attempt["start"])
    started = b.take("started/"+name)
    require(started["job"] == name and started["log"] == name.replace("/", "_")+".log" and
            started["trace"] == name.replace("/", "_")+".csv", "Bad job name or evidence")
    logs = b.out/"logs"
    verify_file(logs/started["log"], attempt["log"])
    verify_file(logs/started["trace"], attempt["trace"])
    verify_file(b.path("results/"+name), success["result"])
    summary = attempt["summary"]
    require(not summary["stop"] and summary["exit"] == 0 and summary["samples"] and
            summary["elapsed_ms"] <= LIMITS["stop_seconds"]*1000 and
            summary["free_physical"] > LIMITS["stop_physical_mib"]*MIB and
            summary["free_commit"] > LIMITS["stop_commit_mib"]*MIB and
            summary["peak_ws"] < LIMITS["stop_working_mib"]*MIB and
            summary["peak_private"] < LIMITS["stop_private_mib"]*MIB, "Guard or exit failure")
    result = b.take("results/"+name)
    require(result["job"] == name and result["engine"] == b.take("results/index")["engine"],
            "Wrong engine or job")
    for key, value in result.get("outputs", {}).items():
        require(fingerprint(b.content, key, ".umap" in value) == value, "Output drift " + key)
    return result


def invoke(b, editor, name, ix, schedule=""):
    require(not b.path("sealed").exists(), "Completed preparation")
    action = name.split("/")[0]
    if b.path("runs/"+name).exists():
        return proof(b, name)
    require(not any(b.path(prefix+name).exists() for prefix in ("started/", "attempts/", "results/")),
            "Partial commandlet, preserve it and use a fresh private output")
    editor = editor.resolve()
    require(editor.is_file() and editor.name.lower() == "unrealeditor-cmd.exe",
            "Select the installed UE 5.9 Editor-Cmd")
    b.validate_project(action, deep=action == "index")
    project = b.project(action)
    logs = b.out/"logs"
    logs.mkdir(exist_ok=True)
    log, trace = (logs/(name.replace("/", "_")+ext) for ext in (".log", ".csv"))
    require(not log.exists() and not trace.exists(), "Existing job log")
    command = [str(editor), str(project/PROJECT), "-run=pythonscript", "-script="+str(HERE/"pb_editor.py"),
               "-nullrhi", "-unattended", "-nop4", "-nosound", "-nosplash", "-abslog="+str(log)]
    env = dict(os.environ, PB_STAGE=str(b.out), PB_TICKET=b.token, PB_JOB=name, PB_INDEX=str(ix),
               PB_SCHEDULE=schedule, PYTHONDONTWRITEBYTECODE="1")
    for key in ("PYTHONPATH", "PYTHONHOME", "UE_PYTHONPATH"):
        env.pop(key, None)
    s = system()
    require(s.physical > LIMITS["start_physical_mib"]*MIB and s.commit > LIMITS["start_commit_mib"]*MIB,
            "Wait for sufficient headroom before beginning a job")
    b.put("started/"+name, job=name, log=log.name, trace=trace.name, schedule=schedule,
          editor=digest(editor))
    print("PB_BEGIN", name, log, flush=True)
    summary = launch(command, project, env, trace)
    b.put("attempts/"+name, start=digest(b.path("started/"+name)), summary=summary,
          log=digest(log) if log.is_file() else None, trace=digest(trace))
    print("PB_EXIT", name, summary, flush=True)
    require(not summary["stop"] and summary["exit"] == 0 and summary["samples"] and
            summary["elapsed_ms"] <= LIMITS["stop_seconds"]*1000 and log.is_file(),
            "Stopped, unconfirmed or failed commandlet. Preserve stage and telemetry.")
    value = digest(b.path("results/"+name))
    marker = "PB_COMPLETE " + b.token + " " + name + " " + value
    found = False
    bad = re.compile(r"(?i)\b(?:fatal|error)\s*:|assertion failed|traceback \(most recent call last\)|"
                     r"out of (?:video )?memory|ensure condition failed|unhandled exception")
    with log.open("r", encoding="utf-8-sig", errors="replace") as lines:
        for line in lines:
            require(not bad.search(line), "Editor failure. Review the retained log.")
            found = found or marker in line
    require(found, "Missing receipt marker")
    b.validate_project(action)
    b.put("runs/"+name, result=value, attempt=digest(b.path("attempts/"+name)))
    return proof(b, name)
