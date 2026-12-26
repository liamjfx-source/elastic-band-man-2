"""Shared, editor-independent contract. No map paths from a payload are trusted."""
from __future__ import annotations

import gzip
import os
from pathlib import Path
import re
import shutil
import stat

from basis import (MIB, POLICY, asset, code, digest, read, require, tile_table,
                   verify_file)

PARENT = "f8fe93b55c2a2045b95da81fd8a88e1b43c374ee"
PARENT_MANIFEST = "aa6305bf10a3a405241d2526b8076e25c319ae11dd8588f442af369228dd0258"
FIRST_INTAKE = "88b8359f5771ae6029ea2ad82d64cd700c9c45e56587dcb427d986067888eccd"
ROOT = "/Game/WorldResidency/Q01"
LOCAL = "WorldResidency/Q01"
FORMAT = "EBM-PB-Q01-1"
SIDECARS = (".uexp", ".ubulk", ".uptnl", ".m.ubulk", ".upayload")
# Authoring ceilings, never claims about RAM, frame time or phone residency.
LIMITS = dict(index_assets=12000, index_disk_mib=16384,
              game_hard_files=512, game_hard_mib=192, all_inputs_mib=1024,
              max_source_faces=220000, max_far_groups=4, max_far_faces=12000,
              max_far_decoded_mib=16, max_archive_mib=512,
              start_physical_mib=4096, start_commit_mib=6144,
              stop_physical_mib=1280, stop_commit_mib=2048, stop_seconds=360,
              stop_private_mib=6656, stop_working_mib=6144, watchdog_ms=200)


def sha(value):
    require(isinstance(value, str) and re.fullmatch("[a-f0-9]{64}", value), "Need an exact SHA-256")
    return value


def separate(*locations):
    paths = [Path(p).resolve() for p in locations]
    for i, a in enumerate(paths):
        for b in paths[i+1:]:
            require(not (a.is_relative_to(b) or b.is_relative_to(a)), "Overlapping private roots")


def extended(path):
    # The sealed long H01/D01 filenames can exceed MAX_PATH even when the
    # project root is short. Do not resolve symlinks before inspecting them.
    if os.name != "nt" or str(path).startswith("\\\\?\\"):
        return path
    full = str(path.absolute())
    return Path("\\\\?\\UNC\\" + full[2:] if full.startswith("\\\\") else "\\\\?\\" + full)


def regular(path, directory=False):
    """Disallow symlinks, junctions, placeholders and shared output inodes."""
    s = extended(path).lstat()
    require(not getattr(s, "st_file_attributes", 0) & stat.FILE_ATTRIBUTE_REPARSE_POINT and
            (stat.S_ISDIR(s.st_mode) if directory else stat.S_ISREG(s.st_mode) and s.st_nlink == 1),
            "Expected independent local file or folder " + str(path))


def walk(root):
    regular(root, True)
    def failed(exc):
        raise exc
    scan = extended(root)
    for folder, children, files in os.walk(scan, onerror=failed, followlinks=False):
        base = root/Path(folder).relative_to(scan)
        for d in children:
            regular(base/d, True)
        for name in files:
            path = base/name
            regular(path)
            yield path


def independent(source, dest, expected):
    source, dest = extended(source), extended(dest)
    regular(source)
    verify_file(source, sha(expected))
    dest.parent.mkdir(parents=True, exist_ok=True)
    with source.open("rb") as src, dest.open("xb") as dst:
        shutil.copyfileobj(src, dst, MIB)
    regular(dest)
    verify_file(dest, expected)


def parts(content, key, world=False):
    main = asset(content, key, world)
    regular(main)
    parts = {".umap" if world else ".uasset": main}
    require(not asset(content, key, not world).exists(), "Ambiguous package " + key)
    for suffix in SIDECARS:
        part = main.with_suffix(suffix)
        if part.exists():
            regular(part)
            parts[suffix] = part
    return parts


def fingerprint(content, key, world=False):
    return {ext: [p.stat().st_size, digest(p)] for ext, p in parts(content, key, world).items()}


def relative_files(records):
    for key, stamps in sorted(records.items()):
        require(re.fullmatch(r"/Game/(?:[A-Za-z0-9_]+/)*[A-Za-z0-9_]+", key) and len(key) < 260, "Invalid package name")
        require(set(stamps) <= {".uasset", ".umap", *SIDECARS} and
                len({".umap", ".uasset"} & set(stamps)) == 1, "Bad package extensions")
        for ext, (size, value) in sorted(stamps.items()):
            require(isinstance(size, int) and size >= 0, "Bad package byte length")
            yield key[6:] + ext, size, sha(value)


def copy_files(source, dest, records):
    for path, size, value in relative_files(records):
        require(extended(source/path).stat().st_size == size, "Missing package bytes")
        independent(source/path, dest/path, value)


def only_files(content, records, subtree=""):
    expect = {name for name, _, _ in relative_files(records)}
    actual = {p.relative_to(content).as_posix() for p in walk(content/subtree)}
    require(actual == expect, "Extra or missing package, sidecar or payload file")
    for key, stamp in records.items():
        require(fingerprint(content, key, ".umap" in stamp) == stamp, "Changed package " + key)


def identity(ctx, full):
    # Locations and tool recipe change on the recipient. Everything else,
    # including the protected camera, source inventory and cook choice, must agree.
    r = ctx.req
    require(ctx.rev == "Q01" and ctx.tier == "Desktop" and r["phase"] == "alpine" and
            ctx.root == ROOT and r["approval"] is None and
            r["parent_plan"] == POLICY["desktop"]["plan"] and
            tile_table(ctx.module) == r["table"] and set(r["tiles"]) == {t["mesh"] for t in r["table"]} and
            len(ctx.items) == 547 and len(ctx.base["cells"]) == 161, "Expected intact D01 and Q01 only")
    if full:
        for key, value in r["tiles"].items():
            verify_file(asset(ctx.content, key), value)
    return code({k: v for k, v in r.items() if k not in ("project", "parent", "recipe")})


def windows(ctx):
    rows = [dict(key=t["mesh"], region="alpine", origin=t["at"], actors=[])
            for t in ctx.req["table"] if t["window"]]
    require(len(rows) == len({t["key"] for t in rows}) == 37, "No partial Alpine set")
    return rows


def pilot(ctx):
    cells = ctx.base["cells"]
    rows = []
    for cell in cells:
        for i, uid in enumerate(cell["items"]):
            old = ctx.items[uid]
            rows.append(dict(uid=uid, region="meridian", at=old["at"], rotation=[0., -90., 0.],
                             scale=[1., 1., 1.], low=ROOT + "/Far/SM_" + cell["key"],
                             high=old["high"], lead=(i == 0)))
    require(len(rows) == len({r["uid"] for r in rows}) == 547, "Broken Meridian ownership")
    return rows


def far_jobs(ctx):
    """Seal gzip contents and bound *decoded* geometry too. Never split one owner."""
    jobs, batch, faces, used, total = [], [], 0, 0, 0
    limit = LIMITS["max_far_decoded_mib"] * MIB
    for cell in ctx.base["cells"]:
        n = decoded = 0
        for uid in cell["items"]:
            meta = ctx.items[uid]["proxy"]
            require(meta["file"] == uid + "_Far.json.gz" and Path(meta["file"]).name == meta["file"],
                    "Bad D01 source shape")
            path = ctx.parent / "geometry" / meta["file"]
            verify_file(path, meta["sha256"])
            with gzip.open(path, "rb") as fh:
                decoded += len(fh.read(limit + 1 - decoded))
            n += meta["faces"]
            require(decoded <= limit and n <= LIMITS["max_far_faces"], "Oversized single D01 group")
        require(n > 0, "No D01 geometry")
        if batch and (len(batch) == LIMITS["max_far_groups"] or faces+n > LIMITS["max_far_faces"]
                      or used+decoded > limit):
            jobs.append(batch)
            batch, faces, used = [], 0, 0
        batch.append(cell["key"])
        faces, used, total = faces+n, used+decoded, total+n
    if batch:
        jobs.append(batch)
    require(total == ctx.base["stats"]["proxy_faces"] <= ctx.base["policy"]["proxy_faces"],
            "D01 face totals changed")
    return jobs


def low_key(cell):
    return ROOT + "/Far/SM_" + cell["key"]


def expected(cells):
    require(len(cells) == 198 and len({c["key"] for c in cells}) == 198, "Missing Q01 cells")
    keys = {low_key(c): False for c in cells}
    for i, cell in enumerate(cells[161:]):
        name = "Q01_V%04d" % i
        require(cell["key"] == name and cell["package"] == ROOT + "/Cells/" + name and
                len(cell["items"]) == 1, "Invalid Alpine detail map")
        keys[cell["package"]] = True
    require(len(keys) == 235, "235 output packages required")
    return keys


def pending(schedule):
    return "EBM_PB_PENDING_" + sha(schedule)


def validate_files(cells, records):
    expected_keys = expected(cells)
    require(set(expected_keys) == set(records) and
            all((".umap" if world else ".uasset") in records[k] for k, world in expected_keys.items()),
            "Only 198 grouped meshes and 37 detail worlds allowed")
    require(sum(size for _, size, _ in relative_files(records)) <= LIMITS["max_archive_mib"]*MIB,
            "Private pack too large")


def view(plan, owners):
    """Strip only late-bound Meridian actor names, after checking all of them."""
    items = []
    for raw in plan["items"]:
        row = dict(raw)
        if row["region"] == "meridian":
            require(row.pop("actor") == owners[row["uid"]], "Wrong surveyed Meridian actor")
        items.append(row)
    return dict(cells=plan["cells"], items=items, arrival=plan["arrival"], policy=plan["policy"],
                source_assets=plan["source_assets"], shared=plan["shared"],
                removed=plan["expected_removed"], stats={k: v for k,v in plan["stats"].items()
                                                        if k != "estimated_removed_asset_bytes"})


def portable(folder, approved, recipes, deep=True):
    """Read only the explicitly approved private payload in a separate location."""
    import hashlib
    from basis import encode
    regular(folder, True)
    file = folder/"bundle.json"
    regular(file)
    verify_file(file, sha(approved))
    require({p.name for p in folder.iterdir()} == {"bundle.json", "Content"},
            "Unexpected sibling of private payload")
    data = read(file)
    require(data["format"] == FORMAT and data["parent"] == PARENT and data["source"] == recipes and
            data["limits"] == LIMITS and data["provisional"] is True, "Different adapter or recipe")
    for key in ("identity", "preparation", "measurements", "intake", "schedule"):
        sha(data[key])
    record = dict(preparation=data["preparation"], projection=data["projection"],
                  measurements=data["measurements"])
    require(hashlib.sha256(encode(record)+b"\n").hexdigest() == data["schedule"],
            "Portable schedule digest changed")
    cells = data["projection"]["cells"]
    require([c["key"] for c in cells[:161]] == ["D01_S%04d" % i for i in range(161)],
            "Wrong D01 identity or order")
    validate_files(cells, data["outputs"])
    require(set(data["cold"]) == set(data["outputs"]) and
            set(data["inputs"]) == {k for group in data["deps"].values() for k in group} and
            len(data["deps"]) == 38, "Incomplete private dependency inventory")
    if deep:
        only_files(folder/"Content", data["outputs"])
    return data
