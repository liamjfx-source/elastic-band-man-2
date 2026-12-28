"""Launch one bounded UE5.9 commandlet in the newly prepared FS01 project.
The guard uses the project's V2-210C Windows process-counter code. No PowerShell
execution policy changes, external packages, project discovery or live game path.
"""

from __future__ import annotations
import argparse
import ctypes as ct
from ctypes import wintypes as wt
import os
from pathlib import Path
import subprocess
import sys
import time
from contract import Stage, PROJECT, MIB, hash_file, write, read, check as require, secure

ROOT = Path(__file__).resolve().parents[2]
LIMITS = dict(
    start_physical_mib=4096,
    start_commit_mib=6144,
    stop_physical_mib=1280,
    stop_commit_mib=2048,
    stop_private_mib=6656,
    stop_working_mib=6144,
    watchdog_ms=200,
    stop_seconds=360,
)


def exclusive():
    # Refuse other editors or packaged games. Never terminate any existing process.
    command = r"""$ErrorActionPreference='Stop'
$p=@(Get-Process | Where-Object { $_.Name -match '^(UnrealEditor|UE4Editor|UnrealGame|ElasticBandMan|FourShores|ShaderCompileWorker)' })
if($p.Count -gt 0){exit 8}
exit 0"""
    ps = Path(os.environ["SystemRoot"]) / "System32" / "WindowsPowerShell" / "v1.0" / "powershell.exe"
    result = subprocess.run(
        [str(ps), "-NoLogo", "-NoProfile", "-NonInteractive", "-Command", command], timeout=20
    )
    require(
        result.returncode == 0,
        "need an idle Windows authoring machine with no game, editor or shader workers",
    )


class Status(ct.Structure):
    _fields_ = [("size", wt.DWORD), ("used", wt.DWORD)] + [
        (name, ct.c_ulonglong)
        for name in ("total", "physical", "commit_limit", "commit", "address", "address_free", "extended")
    ]


class Counters(ct.Structure):
    _fields_ = [("cb", wt.DWORD), ("faults", wt.DWORD)] + [
        (name, ct.c_size_t)
        for name in (
            "peak_ws",
            "working",
            "peak_paged",
            "paged",
            "peak_nonpaged",
            "nonpaged",
            "pagefile",
            "peak_pagefile",
            "private",
        )
    ]


def system():
    require(sys.platform == "win32", "Private Windows native authoring only")
    info = Status()
    info.size = ct.sizeof(info)
    require(ct.windll.kernel32.GlobalMemoryStatusEx(ct.byref(info)), "No physical/commit counters")
    return info


def process(proc):
    # CPython holds an open process handle from CreateProcess. Never terminate
    # by name, or act on a PID that could have been recycled.
    c = Counters()
    c.cb = ct.sizeof(c)
    handle = wt.HANDLE(int(proc._handle))
    require(
        ct.windll.kernel32.K32GetProcessMemoryInfo(handle, ct.byref(c), c.cb),
        "Cannot read the specific commandlet's memory",
    )
    return c


def room(info):
    return (
        info.physical > LIMITS["stop_physical_mib"] * MIB
        and info.commit > LIMITS["stop_commit_mib"] * MIB
    )


def launch(command, cwd, env, trace):
    state = system()
    require(
        state.physical > LIMITS["start_physical_mib"] * MIB
        and state.commit > LIMITS["start_commit_mib"] * MIB,
        "Insufficient initial headroom",
    )
    record = dict(
        free_physical=state.physical,
        free_commit=state.commit,
        peak_ws=0,
        peak_private=0,
        samples=0,
        stop=None,
    )
    start = time.monotonic()
    with trace.open("x", encoding="ascii", newline="") as out:
        out.write("elapsed_ms,physical_free,commit_free,working_set,peak_working_set,private\n")
        proc = subprocess.Popen(command, cwd=cwd, env=env)
        try:
            print("FS01_PID", proc.pid, trace, flush=True)
            while proc.poll() is None:
                elapsed = int((time.monotonic() - start) * 1000)
                s = system()
                counters = process(proc)
                record["free_physical"] = min(record["free_physical"], s.physical)
                record["free_commit"] = min(record["free_commit"], s.commit)
                record["peak_ws"] = max(record["peak_ws"], counters.peak_ws)
                record["peak_private"] = max(record["peak_private"], counters.private)
                record["samples"] += 1
                out.write(
                    "%d,%d,%d,%d,%d,%d\n"
                    % (
                        elapsed,
                        s.physical,
                        s.commit,
                        counters.working,
                        counters.peak_ws,
                        counters.private,
                    )
                )
                out.flush()
                if not room(s):
                    record["stop"] = "reserve"
                elif (
                    counters.private >= LIMITS["stop_private_mib"] * MIB
                    or counters.peak_ws >= LIMITS["stop_working_mib"] * MIB
                ):
                    record["stop"] = "process"
                elif elapsed >= LIMITS["stop_seconds"] * 1000:
                    record["stop"] = "timeout"
                if record["stop"]:
                    break
                try:
                    proc.wait(timeout=LIMITS["watchdog_ms"] / 1000.0)
                except subprocess.TimeoutExpired:
                    pass
        finally:
            if proc.poll() is None:
                proc.kill()
                proc.wait(timeout=30)
        record.update(exit=proc.returncode, elapsed_ms=int((time.monotonic() - start) * 1000))
    return record


def issue(stage, editor, job):
    prior = stage.previous(job)
    for model in stage.job_models(job) if job.startswith("mesh_") else []:
        stage.payload(model)
    for ext in (".ok", ".json", ".run.json", ".csv", ".attempt", ".log"):
        p = secure(ROOT, stage.logs / (job + ext))
        require(not p.exists(), "partial task " + job + " must be inspected and rebuilt in a fresh copy")
    exclusive()
    env = os.environ.copy()
    env.update(FS01_JOB=job, FS01_TICKET=stage.token, PYTHONDONTWRITEBYTECODE="1")
    command = [
        str(editor),
        str(ROOT / PROJECT),
        "-run=pythonscript",
        "-script=" + str(ROOT / "Kit/Bake/worker.py"),
        "-nullrhi",
        "-unattended",
        "-nop4",
        "-nosound",
        "-nosplash",
        "-NoAutoSave",
        "-abslog=" + str(stage.logs / (job + ".log")),
    ]
    s = system()
    require(
        s.physical > LIMITS["start_physical_mib"] * MIB and s.commit > LIMITS["start_commit_mib"] * MIB,
        "wait for headroom before starting this stage",
    )
    write(stage.logs / (job + ".attempt"), dict(ticket=stage.token, job=job, limits=LIMITS))
    print("FS01 starting", job, flush=True)
    stats = launch(command, ROOT, env, stage.logs / (job + ".csv"))
    write(stage.logs / (job + ".run.json"), stats)
    require(
        stats["exit"] == 0 and not stats["stop"] and stats["samples"] > 0,
        "editor interrupted or failed " + str(stats),
    )
    fresh = Stage(ROOT, stage.token)
    receipt = fresh.receipt(job)
    fresh.check_content(prior | receipt["outputs"])
    write(
        stage.logs / (job + ".ok"),
        dict(
            ticket=stage.token,
            exit=0,
            receipt=hash_file(stage.logs / (job + ".json")),
            stats=hash_file(stage.logs / (job + ".run.json")),
        ),
    )
    print("FS01 clean", job, stats, flush=True)


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument(
        "--editor", type=Path, required=True, help="full path to UnrealEditor-Cmd.exe in UE 5.9"
    )
    parser.add_argument("--until", default="cold", help="palette, mesh_000, ..., map, cold")
    opts = parser.parse_args()
    require(
        sys.platform == "win32" and sys.version_info >= (3, 10) and ct.sizeof(ct.c_void_p) == 8,
        "Windows x64 Python 3.10+ required",
    )
    require(opts.editor.is_absolute(), "provide the full absolute editor path")
    editor = opts.editor.resolve(strict=True)
    require(
        editor.name.lower() == "unrealeditor-cmd.exe" and editor.parent.name.lower() == "win64",
        "expected UE editor commandlet",
    )
    version = read(editor.parents[2] / "Build" / "Build.version")
    require((version["MajorVersion"], version["MinorVersion"]) == (5, 9), "requires Unreal 5.9")
    require(len(str(ROOT)) <= 112 and " " not in str(ROOT), "extract to a short path without spaces")
    stage = Stage(ROOT)
    stage.logs.mkdir(exist_ok=True)
    require(opts.until in stage.jobs, "unknown endpoint " + opts.until)
    for model in stage.models:
        stage.payload(model)
    # Windows closes this exclusive byte lock if the calling process is interrupted.
    import msvcrt

    with secure(ROOT, stage.logs / "lock").open("a+b") as lock:
        lock.seek(0)
        msvcrt.locking(lock.fileno(), msvcrt.LK_NBLCK, 1)
        try:
            for job in stage.jobs[: stage.jobs.index(opts.until) + 1]:
                if not (stage.logs / (job + ".ok")).exists():
                    issue(stage, editor, job)
                else:
                    stage.proven(job)
            stage.confirm(opts.until)
        finally:
            lock.seek(0)
            msvcrt.locking(lock.fileno(), msvcrt.LK_UNLCK, 1)
    print("FS01 endpoint", opts.until, stage.token, flush=True)


if __name__ == "__main__":
    main()
