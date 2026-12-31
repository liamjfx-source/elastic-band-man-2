"""Run only the sealed Remap01 portable crate regression in a temporary directory."""
import argparse
import os
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import zipfile

from intake import Hold, detached, ordinary_path, require, verify, ROOT, REVISION
from journal import compare
from cold import trials

SUITES = Path(__file__).resolve().parent / "tests"
SOURCE = "Source/BornToEscape/"
BORROWED = {"Source/ElasticBandManV2/CoilStretch/CoilStretchPose.h",
            "Source/ElasticBandManV2/StretchTargeting/EBMStretchTargetRules.h"}


def materialize(files, folder, pair_only):
    """Input paths and contents already validated by intake.verify()."""
    chapter = folder / ROOT
    code = chapter / SOURCE
    for name, data in files.items():
        header = name in BORROWED or (name.startswith(ROOT + SOURCE + "Core/") and name.endswith(".h"))
        codec = name == ROOT + SOURCE + "Core/BTEArchive.cpp"
        suite = name.startswith(ROOT + "Tests/") and name.endswith(".h")
        portable = name.startswith((ROOT + SOURCE + "Core/", ROOT + SOURCE + "Stage/"))
        if not (header or codec or (not pair_only and (suite or (portable and name.endswith((".h", ".cpp")))))):
            continue
        target = folder / name
        target.parent.mkdir(parents=True, exist_ok=True)
        with target.open("xb") as out:
            out.write(data)
    require((code / "Core/BTEArchive.cpp").is_file() and (code / "Core/BTEArchive.h").is_file(),
            "incomplete codec inputs")
    if not pair_only:
        require((chapter / "Tests/Finish.h").is_file() and (code / "Stage/BTEMount.cpp").is_file(),
                "incomplete source inputs")
    return code, chapter / "Tests"


def build(folder, compiler, code, tests, sanitize, pair_only, cold=False):
    output = folder / ("probe.exe" if os.name == "nt" else "probe")
    if pair_only:
        sources = [code / "Core/BTEArchive.cpp", SUITES / "check_pair.cpp"]
    else:
        sources = [*sorted((code / "Core").glob("*.cpp")), *sorted((code / "Stage").glob("*.cpp")),
                   SUITES / ("storage_cold.cpp" if cold else "storage_flow.cpp")]
    if Path(compiler).name.lower() in ("cl.exe", "cl"):
        require(not sanitize, "use GCC or Clang for this sanitizer configuration")
        flags = ["/nologo", "/std:c++20", "/EHsc", "/utf-8", "/permissive-", "/Zc:__cplusplus",
                 "/I" + str(code), "/I" + str(tests), "/Fe:" + str(output)]
    else:
        flags = ["-std=c++20", "-Wall", "-Wextra", "-Werror", "-O1", "-D_GLIBCXX_ASSERTIONS",
                 "-I", code, "-I", tests, "-o", output]
        if sanitize:
            flags += ["-fsanitize=address,undefined", "-fno-sanitize-recover=all",
                      "-fno-omit-frame-pointer", "-g1"]
            if sys.platform.startswith("linux"):
                flags += ["-no-pie"]
    subprocess.run([compiler, *flags, *sources], cwd=folder, check=True, timeout=600)
    return output


def run(packet, guide, sanitize=False, copies=None, cold=False):
    require(not (cold and copies is not None), "never run interrupted trials with copies")
    contents = verify(packet, guide)
    pipe = None
    if copies is not None:
        pair = [detached(copies / name, 4096) for name in ("First.bte", "Next.bte")]
        _, latest, event = compare(*pair)
        require(latest.schema == 3, "pair check requires v3 copies")
        print(f"Checking compiled codec against generation {latest.generation}, delta {event}", flush=True)
        pipe = "".join(data.hex() + "\n" for data in pair).encode("ascii")
    compiler = shutil.which("cl" if os.name == "nt" else "c++")
    require(compiler is not None, "start a C++20 developer shell")
    print(f"Verified {REVISION}. Portable C++ only. Sanitizers={sanitize}", flush=True)
    scratch, _ = ordinary_path(tempfile.gettempdir())
    with tempfile.TemporaryDirectory(prefix="bte-crate-", dir=scratch) as workspace:
        directory = Path(workspace)
        code, tests = materialize(contents, directory, copies is not None)
        exe = build(directory, compiler, code, tests, sanitize, copies is not None, cold)
        if cold:
            trials(exe, directory)
        else:
            subprocess.run([exe], input=pipe, cwd=directory, check=True, timeout=300)


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("packet", type=Path)
    cli.add_argument("guide", type=Path)
    cli.add_argument("--sanitize", action="store_true", help="GCC or Clang ASan and UBSan")
    mode = cli.add_mutually_exclusive_group()
    mode.add_argument("--copies", type=Path, help="only check the two detached v3 pages with the sealed codec")
    mode.add_argument("--cold", action="store_true", help="interrupt fresh disposable journeys and restart twice")
    args = cli.parse_args()
    try:
        run(args.packet, args.guide, args.sanitize, args.copies, args.cold)
    except Hold as exc:
        raise SystemExit(f"HOLD - {exc}")
    except subprocess.CalledProcessError as exc:
        raise SystemExit(f"HOLD - compilation or probe failed ({exc.returncode})")
    except subprocess.TimeoutExpired:
        raise SystemExit("HOLD - compilation or probe exceeded its time limit")
    except (OSError, KeyError, ValueError, zipfile.BadZipFile):
        raise SystemExit("HOLD - could not verify inputs or start isolated probe")
