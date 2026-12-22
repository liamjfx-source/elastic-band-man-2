"""Compare private bake and verification receipts with this checkout. No UE required."""
import argparse
from datetime import datetime
import hashlib
import json
import math
from pathlib import Path
import re


HERE = Path(__file__).resolve().parent
CONTRACT = json.loads((HERE/"manifest.json").read_text(encoding="utf-8"))
SOURCE = (HERE.parents[2] / CONTRACT["generator"]).parent
CLIPS = CONTRACT["sequences"]


def require(value, message):
    if not value:
        raise ValueError(message)


def check_packages(packages, expected):
    require(set(packages) == expected, "Unexpected or missing packages")
    for files in packages.values():
        require(".uasset" in files and set(files) <= {".uasset", ".uexp", ".ubulk"},
                "Expected saved Unreal packages")
        for item in files.values():
            require(type(item["bytes"]) is int and item["bytes"] > 0
                    and re.fullmatch("[a-f0-9]{64}", item["sha256"]), "Invalid package identity")


def check_source(sources):
    expected = {"__init__.py", "pose.py", "choreography.py", "generate.py"}
    require(set(sources) == expected, "Unexpected generator file list")
    for key in expected:
        text = (SOURCE/key).read_bytes().replace(b"\r\n", b"\n")
        hashes = {hashlib.sha256(data).hexdigest()
                  for data in (text, text.replace(b"\n", b"\r\n"))}
        require(sources[key] in hashes, f"Generator version differs for {key}")


def validate(report, mode):
    require(report["status"] == "passed" and report["stage"] == "complete"
            and report["mode"] == mode, f"Expected a successful {mode} receipt")
    require(report["version"] == CONTRACT["version"]
            and report["engine"].startswith(CONTRACT["engine"] + "."), "Wrong engine or motion version")
    skeleton = report["skeleton"]
    require(skeleton.startswith("/Game/") and skeleton not in CONTRACT["inputs"].values(),
            "Missing original skeleton package")
    check_packages(report["input_packages"], {*CONTRACT["inputs"].values(), skeleton})
    check_packages(report["saved"], {s["package"] for s in CLIPS.values()})
    check_source(report["source_sha256"])
    payload = [report["source_sha256"], report["input_packages"]]
    fingerprint = hashlib.sha256(json.dumps(payload, sort_keys=True).encode()).hexdigest()
    require(report["fingerprint"] == fingerprint, "Source and input fingerprint differs")
    require(set(report["evaluated"]) == set(CLIPS), "Incomplete evaluation")
    for clip, spec in CLIPS.items():
        result = report["evaluated"][clip]
        require(result["mode"] == ("raw" if mode == "bake" else "compressed"),
                f"Wrong evaluation mode for {clip}")
        require(result["samples"] == report["samples"][clip] == spec["last_frame"] + 1,
                f"Wrong sample count for {clip}")
        error = result["max_error_in_leg_lengths"]
        require(math.isfinite(error) and 0 <= error <= 0.015, f"Pose drift in {clip}")
    ratio = report["evaluated"]["Stretch"]["reach_ratio"]
    require(abs(ratio - CONTRACT["stretch"]["reach_ratio"]) <= 0.035, "Stretch reach differs")
    return datetime.strptime(report["started_utc"], "%Y%m%dT%H%M%S%fZ")


def compare(bake, verify):
    require(validate(bake, "bake") < validate(verify, "verify"), "Verify after baking")
    for field in ("engine", "fingerprint", "saved", "track_names"):
        require(bake[field] == verify[field], f"Receipts disagree on {field}")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("bake", type=Path)
    parser.add_argument("verify", type=Path)
    args = parser.parse_args()
    try:
        compare(*(json.loads(path.read_text(encoding="utf-8")) for path in (args.bake, args.verify)))
    except (KeyError, ValueError, TypeError, AttributeError, OSError) as exc:
        parser.error(f"Receipts rejected. {exc}")
    print(f"Matching raw and compressed receipts for {len(CLIPS)} sequences. Gameplay review pending.")
