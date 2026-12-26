"""Check one Windows candidate and print the minimal pilot argument additions.

This utility never starts UE, grants service flags, samples a live process or
replaces the native operator's independent continuous safety monitor.
"""
from __future__ import annotations
import argparse
from pathlib import Path
import re
import sys

from basis import POLICY, digest, require
from bake_native import room
from overlay import verified


def preflight(args):
    require(sys.platform=="win32","Private Windows monitor required")
    ctx,seal=verified(args.stage)
    exe=args.binary.resolve()
    require(exe.is_file() and exe.suffix.lower()==".exe" and
            exe.is_relative_to((ctx.project/"Binaries"/"Win64").resolve()),"Expected the private Game binary")
    signature=digest(exe)
    if args.render:
        require(args.headless and re.fullmatch("[a-f0-9]{24}",args.headless),
                "Use the matching private headless proxy result first")
        report=ctx.take("reports/"+args.headless)
        require(report["seal"]==seal["seal"] and report["hashes"]["binary"]==signature and
                report["platform"]=="Windows" and report["rhi"]=="NullRHI" and report["mode"]=="baseline" and
                report["status"]=="HEADLESS COUNTERS ONLY" and not report["issues"],
                "Do not repeat the D01 rendered launch. Review headless holds first.")
    # Fit the entire screening envelope in currently available memory.
    limits=POLICY["targets"]["windows"]
    room(dict(min_available_mib=limits["peak_working_set_mib"]+limits["min_physical_mib"],
              commit_headroom_mib=limits["peak_private_mib"]+limits["min_commit_mib"]))
    additions=[ctx.map,"-EBMWorldResidency","-EBMDynamicDayNight",
               "-EBMZermattStaticRuntime","-EBMZermattTownPreview","-EBMDistrictStream="+seal["seal"],
               "-EBMStreamStats","-d3d12" if args.render else "-nullrhi"]
    if not args.stream:
        additions.append("-EBMStreamProxiesOnly")
    print("WR_CANDIDATE",signature)
    print("WR_ADDITIONS_ONLY"," ".join(additions))
    print("Preserve the matching non-service #208 gameplay flags and isolated saves. "
          "Use the independent OS reserve guard from process start.")


if __name__=="__main__":
    parser=argparse.ArgumentParser()
    parser.add_argument("stage",type=Path)
    parser.add_argument("binary",type=Path)
    parser.add_argument("--render",action="store_true")
    parser.add_argument("--headless",help="Matching clean NullRHI proxy report ID")
    parser.add_argument("--stream",action="store_true",help="Allow detail requests in the proposed flags")
    preflight(parser.parse_args())
