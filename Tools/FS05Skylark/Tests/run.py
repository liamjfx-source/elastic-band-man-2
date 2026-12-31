"""Run the shared simulation and input checks. No Unreal game, player or site needed."""

import argparse
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--sanitize", action="store_true", help="GCC/Clang ASan and UBSan")
    parser.add_argument("--compiler", default=os.environ.get("CXX", "g++"))
    args = parser.parse_args()
    root = Path(__file__).resolve().parents[1]
    manifest = json.loads((root / "MANIFEST.json").read_text(encoding="utf-8"))
    if manifest["level"] != "/Game/Quays/Maps/FS05" or manifest["content_changes"]:
        raise SystemExit("Unexpected target or non-empty asset changes")
    compiler = shutil.which(args.compiler)
    if not compiler:
        raise SystemExit("Select a C++20 compiler with --compiler or CXX")
    with tempfile.TemporaryDirectory(prefix="fs05-skylark-") as tmp:
        output = Path(tmp) / ("check.exe" if os.name == "nt" else "check")
        source = root / "Source" / "Skylark"
        options = ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-Wpedantic",
                   "-Wconversion", "-Wshadow", "-D_GLIBCXX_ASSERTIONS", "-I", str(source)]
        if args.sanitize:
            options += ["-O1", "-g1", "-fsanitize=address,undefined",
                        "-fno-sanitize-recover=all", "-fno-omit-frame-pointer"]
            if os.name != "nt":
                options += ["-no-pie"]
        else:
            options.append("-O2")
        units = ["SkylarkFlight.cpp", "SkylarkControls.cpp", "SkylarkSite.cpp", "SkylarkCorridor.cpp"]
        inputs = [str(source / f) for f in units] + [str(root / "Tests" / "FlightChecks.cpp")]
        subprocess.run([compiler, *options, *inputs, "-o", str(output)], check=True, cwd=tmp)
        subprocess.run([str(output)], check=True, cwd=tmp)
        print("Portable tests only. UE, current FS05 geometry, real input and saves remain untested.")


if __name__ == "__main__":
    main()
