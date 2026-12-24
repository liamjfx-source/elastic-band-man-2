"""Compare an unpacked EB2 project to a pinned Git tree. Never stage or upload.

Outputs are private review material. Run from a separate checkout outside the
native project. Works even when the native copy has no .git directory.
"""
from __future__ import annotations

import argparse
import collections
import hashlib
import json
import os
from pathlib import Path, PurePosixPath
import re
import stat
import subprocess
import sys

BASE = "a2d925da8b33662b528b8771c3397b3530a1fad9"
DESCRIPTOR = "ElasticBandManV2.uproject"
RECEIPT = "Saved/RivercrestResortReceipt.json"
SKIP = {".git", ".vs", ".idea", "binaries", "intermediate", "saved",
        "deriveddatacache", "__pycache__", "packaged", "node_modules"}
CODE_EXT = {".cpp", ".h", ".cs", ".inl", ".py", ".ps1", ".usf", ".ush"}
TEXT_EXT = CODE_EXT | {".ini", ".json", ".uproject", ".uplugin", ".md", ".csv"}
PACKAGE_EXT = {".uasset", ".umap", ".uexp", ".ubulk", ".uptnl"}
MAX_TEXT = 8 * 1024 * 1024
MAP = re.compile(r"/Game/[A-Za-z0-9_]+(?:/[A-Za-z0-9_]+)*")
PRIVATE = re.compile(
    rb"(?:[a-z]:[\\/]+users[\\/]|/(?:users|home)/|-----BEGIN [^\n]*PRIVATE KEY|"
    rb"(?:github_pat_|gh[pousr]_|AKIA)[a-zA-Z0-9_]{12,}|"
    rb"(?:password|api[_-]?key|access[_-]?token|secret|authorization)\s*['\"]?\s*[:=]\s*\S|"
    rb"https?://[^\s/]+@|(?:drive|docs)\.google\.com/|[?&](?:token|signature|key)=)",
    re.I,
)


class Refused(ValueError):
    """Refuse incomplete or unsafe snapshots."""


def category(name: str) -> str:
    path = PurePosixPath(name)
    suffix = path.suffix.lower()
    if suffix == ".umap":
        return "map"
    if suffix in PACKAGE_EXT:
        return "package"
    if name == RECEIPT:
        return "receipt"
    if path.parts[0].casefold() in {"plugins", "thirdparty", "sourceassets", "releaseassets"}:
        return "dependency"
    if name == DESCRIPTOR or name.startswith("Config/"):
        return "configuration"
    if "thirdparty" not in name.casefold() and suffix in CODE_EXT and (
        name.startswith(("Source/", "Content/Python/", "Tools/", "Tests/", "Scripts/", "Shaders/"))
        or len(path.parts) == 1
    ):
        return "code-review"
    return "other"


def enumerate_project(root: Path) -> dict[str, os.stat_result]:
    files = {}
    seen = set()

    def visit(folder: Path) -> None:
        for path in sorted(folder.iterdir()):
            name = path.relative_to(root).as_posix()
            if path.name.casefold() in SKIP and name != "Saved":
                continue
            if folder == root / "Saved" and name != RECEIPT:
                continue
            info = path.lstat()
            if name.casefold() in seen or "\\" in name:
                raise Refused("Ambiguous case or path separator in project")
            seen.add(name.casefold())
            if stat.S_ISLNK(info.st_mode) or getattr(info, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT:
                raise Refused("Symlinks and junctions are unsupported. Use a regular snapshot.")
            if stat.S_ISDIR(info.st_mode):
                visit(path)
            elif stat.S_ISREG(info.st_mode):
                files[name] = info
            else:
                raise Refused("Non-regular file in project")

    visit(root)
    if DESCRIPTOR not in files:
        raise Refused("Select the V2 project root, including its descriptor")
    return files


def git(reference: Path, *args: str) -> bytes:
    return subprocess.run(["git", "-C", str(reference), *args], check=True,
                          capture_output=True).stdout


def baseline(reference: Path, commit: str) -> dict[str, str]:
    if not re.fullmatch("[0-9a-f]{40}", commit):
        raise Refused("Use the full 40-character baseline commit")
    if git(reference, "rev-parse", "--verify", commit + "^{commit}").decode().strip() != commit:
        raise Refused("Baseline must identify a commit")
    entries = git(reference, "ls-tree", "-r", "-z", commit).split(b"\0")
    result = {}
    for entry in filter(None, entries):
        header, name = entry.split(b"\t", 1)
        mode, kind, oid = header.decode().split()
        if kind != "blob" or mode not in ("100644", "100755"):
            raise Refused("Unsupported baseline submodule or link")
        result[name.decode("utf-8")] = oid
    if DESCRIPTOR not in result:
        raise Refused("Baseline is not the V2 project")
    return result


def fingerprint(path: Path, info: os.stat_result) -> tuple[dict, bytes | None]:
    data = None
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        opened = os.fstat(stream.fileno())
        if info.st_size <= MAX_TEXT and path.suffix.lower() in TEXT_EXT:
            data = stream.read(MAX_TEXT + 1)
            digest.update(data)
        else:
            for chunk in iter(lambda: stream.read(1024 * 1024), b""):
                digest.update(chunk)
        final = os.fstat(stream.fileno())
    # Python on Windows may report different ctime values for a pathname and
    # an open file handle, even for unchanged NTFS files. Compare identity,
    # length and mtime across APIs; compare full signatures within each API.
    cross_api = lambda value: signature(value)[:-1] if os.name == "nt" else signature(value)
    if (cross_api(opened) != cross_api(info) or signature(final) != signature(opened)
            or signature(path.lstat()) != signature(info)):
        raise Refused("File changed during inventory. Retry on a stable copy.")
    return {"bytes": info.st_size, "sha256": digest.hexdigest()}, data


def signature(info: os.stat_result) -> tuple:
    return info.st_dev, info.st_ino, info.st_size, info.st_mtime_ns, info.st_ctime_ns


def exportable_text(data: bytes | None) -> bool:
    if data is None or b"\0" in data or PRIVATE.search(data):
        return False
    try:
        data.decode("utf-8-sig")
    except UnicodeDecodeError:
        return False
    return True


def receipt_maps(raw: bytes | None) -> dict[str, set[str]]:
    """Recognise package references and co-located, explicitly named map pins.

    The receipt can also mention parent maps and assets. The caller must always
    supply the actual launcher package. Never guess which map is active.
    """
    found: dict[str, set[str]] = {}

    def inspect(value, pin=None) -> None:
        if isinstance(value, dict):
            by_key = {key.lower().replace("_", ""): entry for key, entry in value.items()}
            for key, entry in by_key.items():
                expected = by_key.get(key + "sha256") if key in (
                    "map", "level", "outputmap", "activemap", "targetmap", "package") else None
                inspect(entry, expected)
        elif isinstance(value, list):
            for entry in value:
                inspect(entry)
        elif isinstance(value, str):
            package, _, obj = value.partition(".")
            if MAP.fullmatch(package) and obj in ("", package.split("/")[-1], "umap"):
                pins = found.setdefault(package, set())
                if pin is not None:
                    if not isinstance(pin, str) or not re.fullmatch("[0-9a-fA-F]{64}", pin):
                        raise Refused("Invalid receipt map SHA-256")
                    pins.add(pin.lower())

    if not raw:
        raise Refused("Receipt missing content or exceeds the review size limit")
    inspect(json.loads(raw.decode("utf-8-sig")))
    return found


def audit(root: Path, reference: Path, output: Path, commit: str = BASE,
          level: str | None = None, snapshot_source: bool = False) -> dict:
    root = root.resolve(strict=True)
    reference = reference.resolve(strict=True)
    output = output.resolve()
    if any(output.is_relative_to(p) for p in (root, reference)) or output.exists():
        raise Refused("Choose a new private output directory outside both projects")
    if level is not None and not MAP.fullmatch(level):
        raise Refused("Level must be a long /Game package name without a suffix")
    base = baseline(reference, commit)
    # Unreal nested package paths can exceed MAX_PATH on Windows. Keep the
    # resolved path containment check above; use the extended form for I/O.
    if os.name == "nt":
        def extended(path: Path) -> Path:
            value = str(path)
            if value.startswith("\\\\?\\"):
                return path
            if value.startswith("\\\\"):
                return Path("\\\\?\\UNC\\" + value[2:])
            return Path("\\\\?\\" + value)
        root, output = extended(root), extended(output)
    paths = enumerate_project(root)
    module = json.loads((root / DESCRIPTOR).read_text(encoding="utf-8-sig"))
    if not any(m.get("Name") == "ElasticBandManV2" for m in module.get("Modules", [])):
        raise Refused("V2 runtime module not found")
    records = []
    maps = {}
    candidates = {}
    for name, info in paths.items():
        path = root / name
        entry, data = fingerprint(path, info)
        entry.update(path=name, group=category(name), change="added")
        if name == RECEIPT:
            candidates = receipt_maps(data)
        if entry["group"] in ("map", "package"):
            with path.open("rb") as stream:
                prefix = stream.read(48)
            if not prefix or prefix.startswith(b"version https://git-lfs"):
                raise Refused("Empty or unresolved LFS package in native copy")
            if name.startswith("Content/") and entry["group"] == "map":
                maps["/Game/" + name[8:-5]] = entry["sha256"]
        if name in base:
            # Compare bytes in the Git object database, regardless of checkout
            # filters, CRLF conversion, or uncommitted changes in the reference.
            old = git(reference, "cat-file", "blob", base[name])
            entry["base_sha256"] = hashlib.sha256(old).hexdigest()
            if entry["sha256"] == entry["base_sha256"]:
                entry["change"] = "same"
            elif data is not None and old.replace(b"\r\n", b"\n") == data.replace(b"\r\n", b"\n"):
                entry["change"] = "line-endings"
            else:
                entry["change"] = "modified"
        if entry["group"] == "code-review" and entry["change"] in ("modified", "added"):
            entry["review_copy"] = exportable_text(data)
        records.append(entry)

    if level and level not in maps:
        raise Refused("Selected level has no matching Content map")
    if level and level not in candidates:
        raise Refused("Selected level is not explicitly referenced by the resort receipt")
    if level and candidates[level] and candidates[level] != {maps[level]}:
        raise Refused("Selected package differs from its receipt SHA-256")
    report = {
        "schema": 1, "baseline_commit": commit, "classification": "private-review-only",
        "receipt_path": RECEIPT if RECEIPT in paths else None,
        "receipt_maps_on_disk": sorted(candidates.keys() & maps.keys()),
        "selected_map": level, "selected_map_sha256": maps.get(level),
        "receipt_pin_verified": bool(level and candidates[level]),
        "missing_from_copy": sorted(base.keys() - paths.keys()),
        "counts": dict(collections.Counter(r["change"] for r in records)),
        "files": records,
    }
    output.mkdir(mode=0o700)
    if snapshot_source:
        for row in records:
            if not row.get("review_copy"):
                continue
            name = row["path"]
            data = (root / name).read_bytes()
            if hashlib.sha256(data).hexdigest() != row["sha256"]:
                raise Refused("Source changed during snapshot")
            dest = output / "review" / name
            dest.parent.mkdir(mode=0o700, parents=True, exist_ok=True)
            with dest.open("xb") as target:
                target.write(data)
    after = enumerate_project(root)
    if paths.keys() != after.keys() or any(signature(v) != signature(after[k]) for k, v in paths.items()):
        raise Refused("The project changed. Discard this incomplete output and retry.")
    with (output / "inventory.private.json").open("x", encoding="utf-8", newline="\n") as stream:
        json.dump(report, stream, indent=2, sort_keys=True, ensure_ascii=False)
        stream.write("\n")
    return report


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--project", required=True, type=Path)
    parser.add_argument("--reference", type=Path, default=Path(__file__).resolve().parents[2])
    parser.add_argument("--base", default=BASE)
    parser.add_argument("--level", help="Exact /Game/... map identified in launcher and receipt")
    parser.add_argument("--output", required=True, type=Path)
    parser.add_argument("--snapshot-source", action="store_true",
                        help="Privately copy changed UTF-8 code candidates for manual inspection")
    options = parser.parse_args()
    try:
        report = audit(options.project, options.reference, options.output, options.base,
                       options.level, options.snapshot_source)
    except Refused as exc:
        print("Inventory refused:", exc, file=sys.stderr)
        return 2
    except (OSError, UnicodeError, ValueError, TypeError, AttributeError, subprocess.CalledProcessError) as exc:
        print("Inventory failed. Check the Git baseline, project, receipt and output permissions.",
              type(exc).__name__, file=sys.stderr)
        return 2
    print("Private inventory written.", report["counts"])
    print("Missing baseline paths:", len(report["missing_from_copy"]))
    print("Selected level matched to receipt:", bool(report["selected_map"]))
    print("Explicit map digest checked against receipt:", report["receipt_pin_verified"])
    print("Manual review required. No files were staged or uploaded.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
