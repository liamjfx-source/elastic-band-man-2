"""Read one native capture. Never launches, instruments or terminates a process."""
from __future__ import annotations

import argparse
from collections import Counter
import csv
import math
from pathlib import Path
import re

from basis import MIB, POLICY, code, digest, private, read, require, verify_file, write
from overlay import verified
from residency_report import percentile

TARGET = POLICY["targets"]


def assess(samples,platform,rhi,policy,flags):
    windows=platform=="Windows"
    fields=["elapsed_ms","available_physical_bytes"]
    if windows:
        fields+=["working_set_bytes","private_bytes","available_commit_bytes"]
    else:
        fields+=["app_footprint_bytes","app_budget_bytes"]
    if rhi!="NullRHI":
        fields+=["gpu_resident_bytes","gpu_budget_bytes","texture_pool_used_bytes"]
    minimum,maximum={},{}
    n=0
    last=-1
    issues=set()
    worst_gpu=worst_app=0.
    max_gap=0
    with samples.open(encoding="utf-8-sig",newline="") as f:
        reader=csv.DictReader(f)
        require(set(fields)<=set(reader.fieldnames or []),"Missing normalized columns "+str(fields))
        for line in reader:
            row={key:int(line[key]) for key in fields}
            require(min(row.values())>=0 and row["elapsed_ms"]>last,"Invalid time or resource field")
            max_gap=max(max_gap,row["elapsed_ms"]-max(0,last))
            last=row["elapsed_ms"]
            n+=1
            for key,num in row.items():
                minimum[key]=min(minimum.get(key,num),num)
                maximum[key]=max(maximum.get(key,num),num)
            if not windows:
                if min(row["app_footprint_bytes"],row["app_budget_bytes"])<=0:
                    issues.add("missing actual device footprint or budget")
                worst_app=max(worst_app,row["app_footprint_bytes"]/max(1,row["app_budget_bytes"]))
            if rhi!="NullRHI":
                if row["gpu_resident_bytes"] and row["gpu_budget_bytes"]<=0:
                    issues.add("unknown GPU budget")
                worst_gpu=max(worst_gpu,row["gpu_resident_bytes"]/max(1,row["gpu_budget_bytes"]))
    if n<2 or max_gap>TARGET["render"]["max_sample_gap_ms"]:
        issues.add("incomplete telemetry")
    margin=1.-TARGET["device"]["min_budget_margin"]
    if n:
        if windows:
            budget=TARGET["windows"]
            if minimum["available_commit_bytes"]<budget["min_commit_mib"]*MIB:
                issues.add("Windows commit reserve")
            for field in ("working_set","private"):
                peak=maximum[field+"_bytes"]
                if not 0<peak<=budget["peak_"+field+"_mib"]*MIB:
                    issues.add("Windows "+field+" ceiling or missing peak")
            if rhi=="NullRHI" and maximum["private_bytes"]>=POLICY["headless_comparison"]["sampled_peak_private"]:
                issues.add("no reduction vs prior D01 headless sampled private peak")
        elif worst_app>margin:
            issues.add("device app memory margin")
        ram=TARGET["windows"]["min_physical_mib"] if windows else policy["min_available_mib"]
        if minimum["available_physical_bytes"]<ram*MIB:
            issues.add("physical reserve")
        if rhi!="NullRHI":
            if not 0<worst_gpu<=margin:
                issues.add("GPU budget margin or absent measurement")
            if not 0<maximum["texture_pool_used_bytes"]<=policy["texture_pool_mib"]*MIB:
                issues.add("texture residency or absent measurement")
    flags.extend(sorted(issues))
    return dict(samples=n,minimum=minimum,maximum=maximum,max_gap_ms=max_gap,
                worst_device_ratio=worst_app or None,worst_gpu_ratio=worst_gpu or None)


def events(ctx,stamp,log,mode,rendered,platform,issues):
    plan=ctx.plan()
    expected_graph=ctx.receipt("graph")
    policy=plan["policy"]
    cells={c["key"]:c for c in plan["cells"]}
    tags={r["uid"]:r["region"] for r in plan["items"]}
    districts={k:tags[c["items"][0]] for k,c in cells.items()}
    active,visible,returned,completed=set(),set(),set(),set()
    peaks,stats=Counter(),Counter()
    latency,released,wall,worst=[],[],[],[]
    elapsed=0.
    current_bytes=current_faces=0
    clock=False
    last_clock_loss=False
    warnings=[]
    with log.open(encoding="utf-8-sig",errors="replace") as f:
        for n,line in enumerate(f,1):
            if re.search(r"(?i)\b(fatal error|out of (video )?memory|assertion failed|unhandled exception|"
                         r"ensure condition failed|GPU crashed|device removed|Log[^: ]+: Error:)",line):
                warnings.append(n)
            if "WR " in line and ("LogEBMDistrict:" in line or "LogTemp:" in line):
                body=line.split("WR ",1)[1].strip()
                action=body.split(" ",1)[0]
                fields=dict(re.findall(r"(\w+)=([^\s]+)",body))
                if action=="native":
                    stats["native"]+=1
                    if (fields.get("platform")!=platform or fields.get("headless")!=str(int(not rendered)) or
                        (platform!="Windows" and fields.get("cooked")!="1")):
                        issues.append("runtime platform, RHI class or cook mismatch")
                if action=="installed":
                    stats["installed"]+=1
                    if not (fields.get("seal")==stamp["seal"] and fields.get("ground")=="55" and
                            fields.get("solid")=="67" and fields.get("windows")=="37"):
                        issues.append("wrong installation or seal")
                if action=="startup":
                    if "watched" in fields:
                        stats["startup"]+=1
                        if (int(fields["watched"])!=len(expected_graph["monitored_objects"]) or
                            fields.get("pins")!="0"):
                            issues.append("startup pins or wrong private export list")
                if action=="clock":
                    clock=fields.get("single")=="1"
                    last_clock_loss |= not clock
                if action=="forest":
                    if fields["coarse"]!=fields["trunks"] or int(fields["trunks"])<1:
                        issues.append("coarse tree and trunk counts differ")
                    if (mode=="baseline" or ctx.tier=="Phone") and fields.get("local")!="0":
                        issues.append("unexpected fine canopy")
                    stats["forest"]+=1
                if action=="canopy":
                    peaks["canopy"]=max(peaks["canopy"],int(fields["rows"]))
                if action in ("retained","hold"):
                    issues.append("native hold at line "+str(n))
            if "LogEBMDistrict:" not in line or "DS " not in line:
                continue
            body=line.split("DS ",1)[1].strip()
            action=body.split(" ",1)[0]
            fields=dict(re.findall(r"(\w+)=([^\s]+)",body))
            stats[action]+=1
            if action=="bound":
                if (fields.get("tier")!=ctx.tier.lower() or fields.get("mode")!=mode or
                    fields.get("plan")!="EBM_DS_PLAN_"+stamp["plan"] or fields.get("map")!=ctx.map or
                    int(fields["cells"])!=len(cells) or int(fields["proxies"])!=len(tags)):
                    issues.append("different native map, mode, tier or ledger")
                continue
            if action in {"missing","invalid","preloaded","quarantined","still","resource_warning"}:
                issues.append("native "+action+" at "+str(n))
            if action in {"request","shown","released"}:
                key=fields["key"]
                require(key in cells,"Unrecognized detail key")
                c=cells[key]
                if action=="request":
                    if (key in active or int(fields["estimated_bytes"])!=c["cost"] or
                            not clock or stats["bound"]!=1 or stats["installed"]!=1):
                        issues.append("request without safe admission at "+str(n))
                    active.add(key)
                    current_bytes+=c["cost"]
                    current_faces+=c["faces"]
                    peaks["bytes"]=max(peaks["bytes"],current_bytes)
                    peaks["faces"]=max(peaks["faces"],current_faces)
                    peaks["levels"]=max(peaks["levels"],len(active))
                elif action=="shown":
                    if key not in active or key in visible or int(fields["instances"])!=len(c["items"]):
                        issues.append("incomplete swap "+key)
                    if key in completed:
                        returned.add(key)
                    visible.add(key)
                    latency.append(float(fields["load_ms"]))
                else:
                    if key not in active:
                        issues.append("release without reservation "+key)
                    if key in visible:
                        completed.add(key)
                    active.discard(key)
                    visible.discard(key)
                    current_bytes-=c["cost"]
                    current_faces-=c["faces"]
                    released.append(float(fields["after_ms"]))
            if action=="budget":
                peaks["pending"]=max(peaks["pending"],int(fields["pending"]))
                peaks["errors"]=max(peaks["errors"],int(fields["errors"]))
                peaks["process_peak_mib"]=max(peaks["process_peak_mib"],int(fields["process_peak_ram_mib"]))
                if (int(fields["charged"])!=len(active) or int(fields["estimate"])!=current_bytes or
                        int(fields["triangles"])!=current_faces):
                    issues.append("charge disagreement at "+str(n))
                stats["pressure_samples"]+=int(fields["pressure"])
            if action=="frames":
                elapsed+=float(fields["window_ms"])
                stats["sampled_frames"]+=int(fields["count"])
                wall.append(float(fields["wall_p95"]))
                worst.append(float(fields["wall_max"]))
    if warnings:
        issues.append("inspect engine errors at the recorded line numbers")
    if not (stats["bound"]==stats["native"]==stats["startup"]==stats["installed"]==1 and clock and not last_clock_loss):
        issues.append("missing or repeated cold bind, installed world, startup proof or single clock")
    if not stats["budget"] or not wall or elapsed<=0:
        issues.append("missing budget or frame intervals")
    if mode=="baseline" and (stats["request"] or peaks["canopy"]):
        issues.append("proxy baseline admitted detail")
    if mode=="stream" and set(districts.values())!={districts[k] for k in returned}:
        issues.append("need a shown, released, shown cycle in each selected region")
    if stats["pressure_samples"] or peaks["errors"]:
        issues.append("resource pressure or invalid cell")
    for k,v in (("bytes",policy["detail_mib"]*MIB),("faces",policy["detail_faces"]),
                ("levels",policy["active_levels"]),("pending",policy["concurrent_loads"]),
                ("canopy",ctx.budget["forest_rows"])):
        if peaks[k]>v:
            issues.append("exceeded "+k)
    p95=percentile(latency,.95)
    gc=percentile(released,.95)
    if p95 and p95>TARGET["render"]["max_stream_latency_ms_p95"]:
        issues.append("load latency target")
    if gc and gc>TARGET["render"]["max_reclaim_ms_p95"]:
        issues.append("collection latency target")
    if rendered and wall and max(wall)>TARGET["render"]["max_rolling_p95_ms"]:
        issues.append("rendered wall frame target")
    return dict(stats=stats, peaks=peaks, shown_then_released=sorted(completed),reentered=sorted(returned),
                reentered_by_region=Counter(districts[k] for k in returned),reservations=sorted(active),
                load_p95_ms=p95,release_p95_ms=gc,elapsed_frame_ms=elapsed,
                wall_fps=1000.*stats["sampled_frames"]/elapsed if elapsed>0 else None,
                worst_interval_p95_ms=max(wall,default=None),longest_frame_ms=max(worst,default=None),
                engine_error_lines=warnings)


def capture(args):
    ctx,stamp=verified(args.stage)
    win=args.platform=="Windows"
    require((win and args.rhi in ("NullRHI","D3D12")) or
            (ctx.tier=="Phone" and (args.platform,args.rhi) in (("Android","Vulkan"),("IOS","Metal"))),
            "Tier and platform mismatch")
    log=private(args.log)
    metrics=private(args.csv)
    require(re.fullmatch(r"[0-9a-f]{64}",args.binary),"Record the actual native executable digest")
    hashes=dict(log=digest(log),telemetry=digest(metrics),binary=args.binary)
    issues=[]
    if not win:
        cook=read(private(args.cook)) if args.cook else {}
        if not (cook.get("packages_match") and cook.get("seal")==stamp["seal"] and
                cook.get("platform")==args.platform and args.device and args.device.strip()):
            issues.append("missing matching cook and physical device identity")
    resource=assess(metrics,args.platform,args.rhi,ctx.plan()["policy"],issues)
    stream=events(ctx,stamp,log,args.mode,args.rhi!="NullRHI",args.platform,issues)
    if resource["maximum"].get("elapsed_ms",0)+1500<stream["elapsed_frame_ms"]:
        issues.append("telemetry shorter than frame intervals")
    if win and stream["peaks"]["process_peak_mib"]>TARGET["windows"]["peak_working_set_mib"]:
        issues.append("native high-water mark exceeded")
    verify_file(log,hashes["log"])
    verify_file(metrics,hashes["telemetry"])
    state="HOLD" if issues else ("HEADLESS COUNTERS ONLY" if args.rhi=="NullRHI" else "COUNTERS ONLY")
    label=code([hashes,args.platform,args.rhi,args.mode,args.device])[:24]
    ctx.put("reports/"+label,seal=stamp["seal"],platform=args.platform,rhi=args.rhi,mode=args.mode,
            device=args.device,hashes=hashes,resource=resource,stream=stream,issues=issues,status=state)
    print("WR_EVIDENCE",state,label,issues[:6])
    require(not issues,"Review the private report before escalation")


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("stage",type=Path)
    p.add_argument("log",type=Path)
    p.add_argument("csv",type=Path)
    p.add_argument("--mode",choices=["stream","baseline"],required=True)
    p.add_argument("--platform",choices=["Windows","Android","IOS"],required=True)
    p.add_argument("--rhi",choices=["NullRHI","D3D12","Vulkan","Metal"],required=True)
    p.add_argument("--binary",required=True,help="SHA-256 of the exact native binary")
    p.add_argument("--cook",type=Path,help="Matched cook comparison for a physical device")
    p.add_argument("--device",help="Local device model and memory class, no hardware serial")
    capture(p.parse_args())
