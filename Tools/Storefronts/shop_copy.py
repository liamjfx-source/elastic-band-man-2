"""Windows command-line entry for the private shop art candidate. Never closes a process."""
import argparse
import csv
import json
import os
from pathlib import Path
import subprocess
import sys

from geometry import require
from native_assets import sha
from ue_stage import HERE, check_map, check_paths, inputs, map_hash

VIEWS = {
    "bakery": "1120 56525 2365 0 180 0",
    "coffee": "24700 8050 165.49 0 -130 0",
}
PREVIEW = ("-game", "-windowed", "-ResX=1600", "-ResY=900", "-d3d12", "-sm6", "-NoP4",
           "-NoLiveCoding", "-NoSplash", "-EBMRoofPilot", "-EBMBuildingInteractions",
           "-EBMSkiPreviewCash", "-EBMAimedStretch", "-EBMStreetCar", "-EBMDevTravel",
           "-EBMOption1Hero")


def exclusive():
    raw = subprocess.check_output(["tasklist.exe", "/FO", "CSV", "/NH"])
    tasks = {row[0].casefold() for row in csv.reader(raw.decode("mbcs", errors="replace").splitlines()) if row}
    require(tasks.isdisjoint({"unrealeditor.exe", "unrealeditor-cmd.exe"}),
            "Editor or game active. Keep the existing session intact")


def arguments(project, engine, action, target):
    cmd = action not in VIEWS
    exe = engine/"Engine"/"Binaries"/"Win64"/("UnrealEditor-Cmd.exe" if cmd else "UnrealEditor.exe")
    base = [str(exe), str(project/"ElasticBandManV2.uproject")]
    if cmd:
        return base + ["-run=pythonscript", "-script="+str(HERE/"ue_stage.py"),
                       "-NoP4", "-NoSplash", "-NoLiveCoding", "-unattended", "-NullRHI"]
    return base + [target, *PREVIEW, "-ExecCmds=t.MaxFPS 42,BugItGo "+VIEWS[action]+",Walk"]


def verified(project, folder, target, lower, windows, finishes=False):
    proof = json.loads((folder/"verify.json").read_bytes())
    build = json.loads((folder/"build.json").read_bytes())
    require(proof["build_sha256"] == sha(folder/"build.json") and proof["spec"] == build["spec"]
            and proof["spec"]["destination"] == target and proof["spec"]["inputs"] == inputs()
            and proof["spec"]["reduced"] == lower and proof["spec"]["windows"] == windows
            and proof["spec"].get("finishes", False) == finishes
            and proof["readback"] is True and proof["checks"] == build["pre"] == build["post"]
            and proof["checks"] >= 10 and proof["pieces"] == len(build["items"]) > 0
            and map_hash(project, target) == proof["map_sha256"] == build["map_sha256"],
            "Use only a hash-matching, independently reloaded candidate")
    return proof


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("action", choices=["survey", "build", "verify", *VIEWS])
    cli.add_argument("--copy", type=Path, required=True, help="Isolated copy of the private UE project")
    cli.add_argument("--engine", type=Path, required=True, help="UE 5.9 install root")
    cli.add_argument("--run", required=True, help="Unique name for this candidate")
    cli.add_argument("--reduced", action="store_true")
    cli.add_argument("--windows", action="store_true", help="Opt in to the original opaque shopfront treatment")
    cli.add_argument("--finishes", action="store_true", help="Opt in to measured Old Terrace brick and floor")
    args = cli.parse_args()
    require(os.name == "nt", "Only for the private Windows UE 5.9 host")
    project, engine = args.copy.resolve(), args.engine.resolve()
    action = args.action
    _, target, folder = check_paths(args.run, action if action not in VIEWS else "verify", project, project)
    version = json.loads((engine/"Engine"/"Build"/"Build.version").read_text(encoding="utf-8-sig"))
    require((version["MajorVersion"], version["MinorVersion"]) == (5, 9), "UE 5.9 required")
    check_map(project)
    cmd = arguments(project, engine, action, target)
    require(Path(cmd[0]).is_file(), "Editor executable missing")
    exclusive()
    if action in VIEWS:
        verified(project, folder, target, args.reduced, args.windows, args.finishes)
        subprocess.Popen(cmd, cwd=project)
        print("Preview requested. Wait for the level, then use the Unreal Shot console command.")
        return 0
    env = dict(os.environ, EBM_SHOP_RUN=args.run, EBM_SHOP_ACTION=action,
               EBM_SHOP_COPY=str(project), EBM_SHOP_REDUCED=str(int(args.reduced)),
               EBM_SHOP_WINDOWS=str(int(args.windows)), EBM_SHOP_FINISHES=str(int(args.finishes)))
    receipt = folder/(action+".json")
    require(not receipt.exists(), "Existing receipt, use a fresh run name")
    if action != "survey":
        previous = "survey" if action == "build" else "build"
        require((folder/(previous+".json")).is_file(), "Missing prior "+previous+" receipt")
    result = subprocess.run(cmd, cwd=project, env=env)
    check_map(project)
    if not receipt.is_file():
        raise RuntimeError("No completed "+action+" receipt. Preserve the logs and inspect the candidate")
    data = json.loads(receipt.read_bytes())
    print(action, "receipt", receipt.name, "engine exit", result.returncode)
    if action == "survey":
        for k, v, reason in data["proposal"]["issues"]:
            print(k, v, reason)
        print("New pieces proposed", len(data["items"]), "clear points", data["pre"])
    if result.returncode:
        print("The editor reported errors. Compare with unchanged-source logs before continuing.", file=sys.stderr)
    return result.returncode


if __name__ == "__main__":
    raise SystemExit(main())
