"""Read only the original, independently pinned Remap01 source and handoff."""
import argparse
import hashlib
import io
import json
import os
from pathlib import Path, PurePosixPath
import stat
import zipfile

BASE = "d9c05423107ecd788f1c29ef9ad9746e66d75e17"
REVISION = "e27cda02224482d47a2b6186343add4eaf8281cb"
TREE = "b53349351f42c9e4e3ea4b0b6274402f7c9ad21b"
PACKET = (501196, "fb83c5f3a7eb0d214670df7ccb48730d24ea48141f4cbdd74579439de437c9fb")
GUIDE = (29207, "41a7efd6e8a6cd608d09294ca0ce9e1bae690bf501604be7eba61176fd44ae3f")
STAMP = "700280107b359cf43a605237755640076964569d02c04ac8e8b010e59494f763"
RECIPIENT = "296803da3b0748a70b8e9a1517ea79b9249ca16ef3b90ce2820873bc0a8877df"
META = "BornToEscape-Source.json"
ROOT = "Chapters/BornToEscape/"
# No folder discovery. Use a neutral directory of detached evidence only.
EXCLUDED = {"saved", "localv2", "controls01", "fs05savenative01",
            "fourshoresplayerdata", ".git"}


class Hold(ValueError):
    """A safe, fixed reason which may be included in a report."""


def require(ok, reason):
    if not ok:
        raise Hold(reason)


def ordinary_path(path):
    path = Path(path).absolute()
    for part in (*reversed(path.parents), path):
        require(part.name.casefold().rstrip(" .") not in EXCLUDED, "use detached copies outside game folders")
        info = part.lstat()
        require(not stat.S_ISLNK(info.st_mode) and not getattr(info, "st_file_attributes", 0) & 0x400,
                "use regular copies without links or junctions")
    return path, info


def detached(path, maximum):
    path, info = ordinary_path(path)
    require(stat.S_ISREG(info.st_mode) and info.st_nlink == 1, "use a regular standalone file")
    require(0 < info.st_size <= maximum, "unexpected file length")
    with path.open("rb") as stream:
        current = os.fstat(stream.fileno())
        require(os.path.samestat(info, current), "input changed while opening")
        data = stream.read(maximum + 1)
        end = os.fstat(stream.fileno())
    require(len(data) == end.st_size == info.st_size and end.st_mtime_ns == info.st_mtime_ns,
            "input changed during read")
    return data


def digest(data):
    return hashlib.sha256(data).hexdigest()


def pinned(path, pin, kind):
    data = detached(path, pin[0])
    require((len(data), digest(data)) == pin, kind + " differs from the original R05 receipt")
    return data


def verify(packet, guide):
    # Verify bytes *before* even opening the archive. Do not import packet code.
    payload = pinned(packet, PACKET, "source ZIP")
    pinned(guide, GUIDE, "handoff guide")
    with zipfile.ZipFile(io.BytesIO(payload)) as bundle:
        manifest = bundle.read(META)
        require(digest(manifest) == STAMP, "source manifest mismatch")
        stamp = json.loads(manifest)
        require((stamp["format"], stamp["base"], stamp["commit"], stamp["tree"]) ==
                (1, BASE, REVISION, TREE), "wrong source revision")
        table = stamp["members"]
        names = bundle.namelist()
        require(set(names) == {*table, META} and len(names) == len(set(n.casefold() for n in names)),
                "extra, missing or ambiguous source member")
        contents = {}
        for name, record in table.items():
            key = PurePosixPath(name)
            require(key.parts and not key.is_absolute() and key.as_posix() == name and ".." not in key.parts
                    and "\\" not in name and ":" not in name and all(p == p.rstrip(" .") for p in key.parts),
                    "unexpected member path")
            data = bundle.read(name)
            require(record == [len(data), digest(data)], "source member mismatch")
            contents[name] = data
        require(digest(contents[ROOT + "Assets/Recipient.v1.json"]) == RECIPIENT, "recipient mismatch")
    return contents


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("packet", type=Path)
    parser.add_argument("guide", type=Path)
    args = parser.parse_args()
    files = verify(args.packet, args.guide)
    print(json.dumps({"scope": "source and guide identity only", "revision": REVISION,
                      "tree": TREE, "members": len(files), "recipient_sha256": RECIPIENT}, indent=2))


if __name__ == "__main__":
    try:
        main()
    except Hold as exc:
        raise SystemExit(f"HOLD - {exc}")
    except (OSError, KeyError, ValueError, zipfile.BadZipFile):
        raise SystemExit("HOLD - cannot read both original detached inputs")
