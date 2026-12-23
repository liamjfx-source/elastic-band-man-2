"""Fit Kuutti Siitonen's open-cage high street lamp to indoor headroom."""
from argparse import ArgumentParser
import json
from pathlib import Path

from catalog import Catalogue, ROOT, READY, read_source
from sources import stage

MODEL = "hanging_industrial_lamp"


def build(cache, output=READY, download=False):
    manifest = json.loads((ROOT / "pendant.json").read_bytes())
    stage(cache, manifest, download)
    shell, glass = read_source(cache, MODEL)
    pos, normal, uv, faces, name = shell
    if (name != MODEL or glass[-1] != MODEL+"_glass" or len(faces) != 8812
            or len(glass[3]) != 718):
        raise ValueError("Review the new lamp or glass geometry")
    # Preserve the suspension, painted enamel, protective metal cage and
    # emissive bulb. Omit the enclosing transmission mesh for an opaque pass.
    book = Catalogue("Lamps", output)
    book.add("ShopPendant", (pos*.62, normal, uv, faces), "pendant", MODEL)
    maps = [cache / MODEL / "textures" / f"{MODEL}_{key}_1k.jpg"
            for key in ("diff", "arm", "nor_gl", "emissive")]
    book.save(maps, jpeg=True, emission_strength=25.)


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("cache", type=Path)
    cli.add_argument("--out", type=Path, default=READY)
    cli.add_argument("--download", action="store_true")
    args = cli.parse_args()
    build(args.cache, args.out, args.download)
