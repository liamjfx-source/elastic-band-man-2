"""Summarise one private -EBMStreamStats run. No uploads, no test execution."""
from __future__ import annotations

import argparse
from collections import Counter
import math
from pathlib import Path
import re

from streamkit import MIB, contract, digest, private, read, require, write


def percentile(samples, q):
    return sorted(samples)[max(0, math.ceil(len(samples)*q)-1)] if samples else None


def report(stage, log):
    plan = contract(stage)
    rec = read(stage / "freeze.json")
    require(rec["plan"] == digest(stage / "plan.json"), "Stale stage")
    policy = plan["policy"]
    cells = {c["key"]:c for c in plan["cells"]}
    current, shown, complete = set(), set(), set()
    reentered, peaks, stats = set(), Counter(), Counter()
    latency, reclaim, p95s, stalls, issues = [], [], [], [], []
    room_min = {}
    bound = False
    elapsed_ms = 0.
    mode = None
    with log.open(encoding="utf-8-sig", errors="replace") as source:
        for number, line in enumerate(source, 1):
            if "LogEBMDistrict:" not in line or "DS " not in line:
                continue
            body = line.split("DS ", 1)[1].strip()
            action = body.split(" ", 1)[0]
            d = dict(re.findall(r"(\w+)=([^\s]+)", body))
            if action == "bound":
                require(not bound, "Use one cold session per report")
                require(d["plan"] == "EBM_DS_PLAN_" + rec["plan"] and d["map"] == rec["map"] and
                        d["tier"] == rec["tier"].lower() and int(d["cells"]) == len(cells) and
                        int(d["proxies"]) == len(plan["items"]), "Log belongs to a different build")
                mode = d["mode"]
                require(mode in ("stream", "baseline"), "Unknown comparison mode")
                bound = True
                continue
            if not bound:
                continue
            stats[action] += 1
            if action in ("request", "shown", "released"):
                k = d["key"]
                require(k in cells, "Unknown package")
                if action == "request":
                    if k in current or int(d["estimated_bytes"]) != cells[k]["cost"]:
                        issues.append([number, "re-request before reclamation or different budget", k])
                    current.add(k)
                    peaks["estimated_bytes"] = max(peaks["estimated_bytes"], sum(cells[t]["cost"] for t in current))
                    peaks["triangles"] = max(peaks["triangles"], sum(cells[t]["faces"] for t in current))
                    peaks["reserved"] = max(peaks["reserved"], len(current))
                elif action == "shown":
                    if k not in current or k in shown or int(d["instances"]) != len(cells[k]["items"]):
                        issues.append([number, "incomplete swap", k])
                    if k in complete:
                        reentered.add(k)
                    shown.add(k)
                    latency.append(float(d["load_ms"]))
                else:
                    if k not in current:
                        issues.append([number, "unmatched release", k])
                    if k in shown:
                        complete.add(k)
                    current.discard(k)
                    shown.discard(k)
                    reclaim.append(float(d["after_ms"]))
            elif action == "budget":
                for key in ("pending", "draining", "charged", "resident_mib", "used_virtual_mib",
                            "process_peak_ram_mib", "process_peak_virtual_mib", "errors"):
                    peaks[key] = max(peaks[key], int(d[key]))
                for key in ("available_ram_mib", "available_commit_mib"):
                    if int(d[key]) >= 0:
                        room_min[key] = min(room_min.get(key, int(d[key])), int(d[key]))
                stats["pressure_windows"] += int(d["pressure"])
                if int(d["charged"]) != len(current):
                    issues.append([number, "reservation counter mismatch"])
            elif action == "frames":
                stats["sampled_frames"] += int(d["count"])
                elapsed_ms += float(d["window_ms"])
                p95s.append(float(d["wall_p95"]))
                stalls.append(float(d["wall_max"]))
            elif action in ("still", "quarantined", "missing", "invalid"):
                issues.append([number, action, d.get("key", "host")])
    require(bound and stats["budget"], "Incomplete runtime receipt")
    for k, cap in (("reserved", policy["active_levels"]), ("pending", policy["concurrent_loads"]),
                   ("estimated_bytes", policy["detail_mib"] * MIB), ("triangles", policy["detail_faces"])):
        if peaks[k] > cap:
            issues.append([0, "observed policy overrun", k])
    if mode == "baseline" and (stats["request"] or peaks["charged"]):
        issues.append([0, "the proxy baseline requested detail"])
    if mode == "stream" and not reentered:
        issues.append([0, "no visible -> GC release -> visible sequence for the same key"])
    if not stats["frames"]:
        issues.append([0, "no frame windows"])
    return {"schema":1, "plan":rec["plan"], "tier":plan["tier"], "mode":mode, "log_sha256":digest(log),
            "status":"investigate" if issues or peaks["errors"] else "counters only",
            "wall_frames_per_second":1000. * stats["sampled_frames"] / elapsed_ms if elapsed_ms else None,
            "observations":stats, "peaks":peaks, "minimum_sampled_headroom":room_min,
            "load_ms_p50":percentile(latency,.5), "load_ms_p95":percentile(latency,.95),
            "load_ms_max":percentile(latency,1), "release_ms_p95":percentile(reclaim,.95),
            "worst_two_second_wall_p95_ms":percentile(p95s,1), "longest_wall_frame_ms":percentile(stalls,1),
            "shown_then_released":len(complete), "reentered_after_release":sorted(reentered),
            "remaining_reservations":sorted(current), "issues":issues,
            "limits":"Weak release checks UObject lifetime only. Verify allocators, texture/RHI, residency, "
                     "process commit, input safety, collision and real-device frame times independently."}


if __name__ == "__main__":
    cli = argparse.ArgumentParser()
    cli.add_argument("stage", type=Path)
    cli.add_argument("log", type=Path)
    cli.add_argument("name", help="Private evidence name without extension")
    args = cli.parse_args()
    require(re.fullmatch(r"[A-Za-z0-9_-]+", args.name), "Invalid session name")
    directory = private(args.stage)
    result = report(directory, args.log)
    write(directory / "evidence" / (args.name + ".json"), result)
    print("EBM_DS_REPORT", result["status"], len(result["issues"]))
