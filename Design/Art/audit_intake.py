"""Offline V2 asset gate. Reads data only; no extraction, import, or uploads."""
import argparse
import hashlib
import json
import re
import stat
import sys
from pathlib import Path, PurePosixPath
from zipfile import BadZipFile, ZipFile

HERE = Path(__file__).resolve().parent
HASH = re.compile(r"[a-f0-9]{64}")
LIMIT_ENTRIES = 20_000
LIMIT_UNPACKED = 8 * 1024**3


def read(path):
    return json.loads(Path(path).read_text(encoding="utf-8"))


def verify_archive(path, pin):
    with Path(path).open("rb") as stream:
        if stream.seek(0, 2) != pin["bytes"]:
            raise ValueError("archive byte count differs from the release pin")
        stream.seek(0)
        actual = hashlib.file_digest(stream, "sha256").hexdigest()
        if actual != pin["sha256"]:
            raise ValueError("archive SHA-256 differs from the release pin")
        stream.seek(0)
        with ZipFile(stream) as archive:
            infos = archive.infolist()
            if len(infos) > LIMIT_ENTRIES or sum(i.file_size for i in infos) > LIMIT_UNPACKED:
                raise ValueError("archive exceeds inventory limits")
            members, seen = [], set()
            for i in infos:
                path = i.orig_filename.rstrip("/")
                parts = path.split("/")
                key = path.casefold()
                kind = stat.S_IFMT(i.external_attr >> 16)
                if (not path or any(not p or p in (".","..") or p.rstrip(" .") != p
                                    for p in parts) or
                    re.search(r'[\\:\x00-\x1f<>|?*"\x7f]', path) or
                    key in seen or kind not in (0, stat.S_IFREG, stat.S_IFDIR)
                    or i.flag_bits & 1):
                    raise ValueError("unsafe, duplicate, special, or encrypted archive entry")
                seen.add(key)
                if not i.is_dir():
                    members.append(PurePosixPath(path).name.casefold())
            return sorted(members)


def inventory(archive, pin, slots):
    names = verify_archive(archive, pin) if archive else None
    status = {}
    for slot in slots:
        matches = sum(any(n.endswith(s) for s in slot["suffixes"]) for n in names or [])
        status[slot["id"]] = ("not_checked" if names is None else "missing" if matches == 0
                              else "candidate" if matches == 1 else "ambiguous")
    return {"archive_pin_verified": names is not None, "filename_checks": status,
            "required_fbx_names_unique": all(status[s["id"]] == "candidate"
                                            for s in slots if s["build_required"]),
            "native_import_verified": False}


def audit_records(records, contract):
    """Validate a private, manually observed export of Unreal asset properties."""
    if not isinstance(records, dict) or not isinstance(records.get("assets"), dict):
        raise ValueError("expected a private JSON object with an assets object")
    assets = records["assets"]
    slots = {s["id"]: s for s in contract["character_slots"]}
    targets = {k: s["target"] for k,s in slots.items()} | contract["scenery_slots"]
    if set(assets) - targets.keys() or any(not isinstance(v, dict) for v in assets.values()):
        raise ValueError("unknown asset ID or invalid asset record")
    result = {}
    hero_skeleton = assets.get("character", {}).get("skeleton")

    def posint(v):
        return type(v) is int and v > 0

    for key,target in targets.items():
        if key not in assets:
            result[key] = ["not_checked"]
            continue
        row, issues = assets[key], []
        if not isinstance(row.get("sha256"), str) or not HASH.fullmatch(row["sha256"]):
            issues.append("source_hash_missing_or_invalid")
        if row.get("approved_for_private_build") is not True or not all(
                isinstance(row.get(k), str) and row[k].strip() for k in ("creator", "licence_ref")):
            issues.append("private_build_provenance_not_recorded")
        if row.get("public_redistribution") not in ("withhold", "approved"):
            issues.append("public_redistribution_decision_missing")
        if row.get("asset_path") != target:
            issues.append("unexpected_target")
        if key in slots and (not isinstance(hero_skeleton, str)
                             or not hero_skeleton.startswith("/Game/")
                             or row.get("skeleton") != hero_skeleton):
            issues.append("skeleton_does_not_match_character")
        mesh = ("character" if key=="character" else "tree" if key in ("oak","pine")
                else "tent" if key=="tent" else None)
        if mesh:
            budget=contract["limits"][mesh]
            counts=row.get("lod_triangles")
            if (not isinstance(counts, list) or len(counts)<3 or
                not all(posint(x) for x in counts) or
                not all(a>b for a,b in zip(counts,counts[1:])) or
                any(a>b for a,b in zip(counts,budget["triangles"]))):
                issues.append("lods_missing_or_over_budget")
            n=row.get("material_slots")
            if not posint(n) or n>budget["slots"]:
                issues.append("material_slots_missing_or_over_budget")
            pbr=row.get("pbr")
            if not isinstance(pbr, dict):
                pbr={}
            roles=contract["pbr"]
            if set(pbr)!=set(roles) or any(
                not isinstance(pbr.get(k),dict) or pbr[k].get("srgb") is not expected or
                not posint(pbr[k].get("max_side_px")) or pbr[k]["max_side_px"]>budget["texture_px"]
                for k,expected in roles.items()):
                issues.append("pbr_roles_color_space_or_size_invalid")
        elif key in slots:
            if not posint(row.get("sampled_frames")) or row["sampled_frames"]<2:
                issues.append("animation_has_no_confirmed_motion_samples")
            if row.get("preview_reviewed") is not True:
                issues.append("native_pose_review_not_recorded")
        elif row.get("srgb") is not True or not posint(row.get("max_side_px")) or row["max_side_px"]>1024:
            issues.append("base_color_texture_invalid")
        result[key]=issues
    return result


def main(argv=None):
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--archive",type=Path,help="private copy of the pinned character ZIP")
    cli.add_argument("--records",type=Path,help="private native-observation JSON (never commit)")
    args=cli.parse_args(argv)
    contract=read(HERE/"intake_contract.json")
    pin=read(HERE.parent/"release-assets.json")["animationArchive"]
    try:
        result=inventory(args.archive,pin,contract["character_slots"])
        if args.records:
            result["record_checks"]=audit_records(read(args.records),contract)
    except (OSError,ValueError,BadZipFile,NotImplementedError) as e:
        # Input paths and member names may themselves be private.
        message = str(e) if type(e) is ValueError else "cannot read or decode private input"
        print(message,file=sys.stderr)
        return 2
    print(json.dumps(result,indent=2,sort_keys=True))
    if args.archive and not result["required_fbx_names_unique"]:
        return 1
    if args.records and any(result["record_checks"].values()):
        return 1
    return 0


if __name__=="__main__":
    sys.exit(main())
