"""Acquire only the surveyed Matterhorn sector from swisstopo.

Federal Office of Topography swisstopo, swissALTI3D 2 m, LV95 / LN02.
Run outside Unreal. Keep the source cache outside the checkout. The small
lockfile identifies the original tiles used for a given terrain release.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import hashlib
import json
from pathlib import Path
import re
import time
from urllib.request import Request, urlopen
from urllib.parse import urlparse

STAC = ("https://data.geo.admin.ch/api/stac/v0.9/collections/"
        "ch.swisstopo.swissalti3d/items?bbox=7.60,45.915,7.90,46.082&limit=100")
NOTICE = "Federal Office of Topography swisstopo"
ROOT = Path(__file__).resolve().parents[2]


def get(url, limit=3_000_000):
    for attempt in range(4):
        try:
            if not (url.startswith("https://") and urlparse(url).hostname == "data.geo.admin.ch"):
                raise ValueError("Unexpected STAC host")
            req = Request(url, headers={"User-Agent": "EBM2-HighRidge-elevation/1.0"})
            with urlopen(req, timeout=42.) as reply:
                data = reply.read(limit+1)
            if not 0 < len(data) <= limit:
                raise ValueError("Unexpected response size")
            return data
        except OSError:
            if attempt == 3:
                raise
            time.sleep(1+attempt*2)


def index():
    url, seen, latest = STAC, set(), {}
    while url:
        if url in seen or len(seen) > 30:
            raise ValueError("No end to STAC results")
        seen.add(url)
        page = json.loads(get(url))
        for item in page["features"]:
            match = re.fullmatch(r"swissalti3d_(\d{4})_(\d{4})-(\d{4})", item["id"])
            if not match:
                raise ValueError("Unrecognised tile "+item["id"])
            year, x, y = map(int, match.groups())
            if not (2613 <= x <= 2634 and 1083 <= y <= 1104):
                continue
            name = item["id"]+"_2_2056_5728.tif"
            media = item["assets"][name]
            digest = media["checksum:multihash"].lower()
            if (not re.fullmatch(r"1220[a-f0-9]{64}", digest) or media["proj:epsg"] != 2056
                    or media["eo:gsd"] != 2. or not media["href"].endswith("/"+name)):
                raise ValueError("Unexpected data format or checksum")
            if (x, y) not in latest or year > latest[x, y]["year"]:
                latest[x, y] = dict(x=x, y=y, year=year, sha256=digest[4:], url=media["href"])
        url = next((link["href"] for link in page["links"] if link["rel"] == "next"), None)
        print(len(seen), "pages", len(latest), "local tiles", flush=True)
    if not all(k in latest for k in [(2617, 1091), (2623, 1096), (2626, 1092)]):
        raise ValueError("Missing summit, town or railway")
    return dict(source=NOTICE, dataset="swissALTI3D 2 m", stac=STAC,
                tiles=[latest[key] for key in sorted(latest)])


def fetch(record, cache):
    url = record["url"]
    name = Path(urlparse(url).path).name
    if not re.fullmatch(r"swissalti3d_\d{4}_\d{4}-\d{4}_2_2056_5728\.tif", name):
        raise ValueError("Unexpected tile filename")
    target = cache/name
    data = target.read_bytes() if target.is_file() else get(url)
    if hashlib.sha256(data).hexdigest() != record["sha256"]:
        raise ValueError("Wrong elevation tile hash for "+name)
    if not target.exists():
        target.write_bytes(data)
    return target.stat().st_size


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("cache", type=Path)
    cli.add_argument("manifest", type=Path)
    cli.add_argument("--survey", action="store_true", help="Select latest editions into a NEW manifest")
    cli.add_argument("--jobs", type=int, default=4, choices=range(1, 7))
    args = cli.parse_args()
    if args.cache.resolve().is_relative_to(ROOT):
        raise ValueError("Use a separate source cache outside Git")
    args.cache.mkdir(parents=True, exist_ok=True)
    if args.survey:
        report = index()
        with args.manifest.open("x", encoding="utf8") as out:
            json.dump(report, out, indent=2)
            out.write("\n")
    tiles = json.loads(args.manifest.read_bytes())["tiles"]
    total = 0
    with ThreadPoolExecutor(max_workers=args.jobs) as pool:
        for k, size in enumerate(pool.map(lambda t: fetch(t, args.cache), tiles), 1):
            total += size
            if k % 25 == 0 or k == len(tiles):
                print(k, "of", len(tiles), total, "bytes verified", flush=True)


if __name__ == "__main__":
    main()
