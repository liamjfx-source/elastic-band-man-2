"""Retrieve only the selected CC0 model files or audit a local source cache."""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
from urllib.parse import urlsplit

HERE = Path(__file__).resolve().parent
BUDGET = 16 * 1024**2


def validated_files(data):
    total = 0
    for name, model in data.items():
        if (not re.fullmatch(r"[a-z0-9_]+", name) or model["licence"] != "CC0-1.0"
                or model["source"] != "https://polyhaven.com/a/" + name):
            raise ValueError("Expected CC0 model from Poly Haven")
        for rel, desc in model["files"].items():
            url = urlsplit(desc["url"])
            filename = rel.split("/")[-1]
            if (not re.fullmatch(r"(?:textures/)?[a-z0-9_]+\.(?:jpg|bin|gltf)", rel)
                    or not filename.startswith(name) or url.scheme != "https"
                    or url.netloc != "dl.polyhaven.org" or url.query or url.fragment
                    or not re.fullmatch("/file/ph-assets/Models/(?:gltf|jpg)/[1248]k/" +
                                        name + "/" + re.escape(filename), url.path)):
                raise ValueError("Unexpected URL or local path " + rel)
            if type(desc["size"]) is not int or not (0 < desc["size"] <= BUDGET):
                raise ValueError("Missing download size")
            total += desc["size"]
            if total > BUDGET:
                raise ValueError("Store art reference budget exceeded")
            yield name, rel, desc


def stage(root, manifest, download=False):
    root = root.resolve()
    if root.is_relative_to(HERE.parents[1]):
        raise ValueError("Use a source cache outside the checkout")
    entries = list(validated_files(manifest))
    for name, rel, desc in entries:
        dst = root / name / rel
        if not dst.resolve().is_relative_to(root):
            raise ValueError("Unexpected cache location")
        if not dst.exists() and download:
            dst.parent.mkdir(parents=True, exist_ok=True)
            with dst.with_suffix(dst.suffix + ".part").open("wb") as stream:
                subprocess.run(["curl", "--proto", "=https", "--fail", "--silent",
                                "--show-error", "--max-time", "45", "--retry", "2",
                                "--max-filesize", str(desc["size"]), "--user-agent",
                                "ElasticBandManV2-StoreArt/1.0", desc["url"]],
                               stdout=stream, check=True)
            src = Path(stream.name)
        else:
            src = dst
        if src.stat().st_size != desc["size"]:
            raise ValueError("Size mismatch " + rel)
        buf = src.read_bytes()
        sha = hashlib.sha256(buf).hexdigest()
        if (hashlib.md5(buf, usedforsecurity=False).hexdigest() != desc["md5"]
                or sha != desc["sha256"]):
            raise ValueError("Checksum mismatch " + rel)
        if dst != src:
            src.replace(dst)
        if rel.endswith(".gltf"):
            g = json.loads(buf)
            refs = {p["uri"] for p in g["buffers"] + g["images"]}
            if refs != set(manifest[name]["files"]) - {rel}:
                raise ValueError("Unexpected glTF references " + name)
        print("Verified", name + "/" + rel, flush=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--download", action="store_true")
    args = parser.parse_args()
    stage(args.cache, json.loads((HERE / "sources.json").read_text()), args.download)
