"""Prepare CC0 shop fittings, correct real size, and remap both board faces."""
import argparse
import json
from pathlib import Path

import numpy as np
from PIL import Image

from catalog import Catalogue, ROOT, combine, read_source
from signs import blackboard
from sources import stage

SIDE = 2048
# x, y, width, height including an eight texel gutter around every patch.
RECTS = {
    "wooden_display_shelves_01": (0, 0, 1024, 1024),
    "steel_frame_shelves_01": (1024, 0, 1024, 1024),
    "carrot_cake": (0, 1024, 704, 704),
    "standing_chalkboard_01_frame": (704, 1024, 512, 512),
    "standing_chalkboard_01_board": (704, 1536, 512, 512),
    "Bake": (1216, 1024, 416, 616),
    "Market": (1632, 1024, 416, 616)
}


def paste(pages, ims, rect, margin=8):
    x, y, width, height = rect
    target = (width - margin*2, height - margin*2)
    for dst, src in zip(pages, ims, strict=True):
        im = src.convert("RGB").resize(target, Image.Resampling.LANCZOS)
        padded = np.pad(np.asarray(im), [(margin, margin), (margin, margin), (0, 0)], mode="edge")
        dst.paste(Image.fromarray(padded), (x, y))


def tile_uv(uv, rect, size=SIDE, margin=8):
    x, y, w, h = rect
    lo = margin + .5
    return (np.asarray([x+lo, y+lo]) + np.clip(uv, 0., 1.) * [w-2*lo, h-2*lo]) / size


def pages(root):
    atlas = [Image.new("RGB", (SIDE, SIDE), c)
             for c in ("#706354", "#ffad00", "#8080ff")]
    for tile, rect in RECTS.items():
        if tile in ("Market", "Bake"):
            image = blackboard(tile == "Market")
            patches = [image, Image.new("RGB", image.size, "#ffcd00"),
                       Image.new("RGB", image.size, "#8080ff")]
        else:
            name = "standing_chalkboard_01" if tile.startswith("standing") else tile
            folder = root / name / "textures"
            patches = [Image.open(folder / f"{tile}_{role}_1k.jpg")
                       for role in ("diff", "arm", "nor_gl")]
        paste(atlas, patches, rect)
    return atlas


def panel(v, n, uv, f, artwork):
    # Fit the two front-facing panels in their own planes. Leave the inside
    # faces in their original finish. Avoid a floating, coplanar decal.
    output = []
    for front in (False, True):
        outside = n[f, 2].mean(axis=1) > .1
        inds = f[outside == front]
        used, inverse = np.unique(inds.ravel(), return_inverse=True)
        if front:
            x = v[used, 0]
            z = v[used, 2]
            u = (x - x.min()) / np.ptp(x)
            u = np.where(n[used, 1] < 0, u, 1. - u)
            data = np.column_stack([u, (z.max() - z) / np.ptp(z)])
            dst = tile_uv(data, RECTS[artwork])
        else:
            dst = tile_uv(uv[used], RECTS["standing_chalkboard_01_board"])
        output.append((v[used], n[used], dst, inverse.reshape(-1, 3)))
    return output


def make(cache, output):
    stage(cache, json.loads((ROOT / "sources.json").read_bytes()))
    book = Catalogue("Fittings", output)
    for asset, key, scale, role in [
            ("PineCubby", "wooden_display_shelves_01", 1., "rack"),
            ("MarketRack", "steel_frame_shelves_01", .1, "rack"),
            ("CarrotCake", "carrot_cake", 1., "food"),
            ("BakeBoard", "standing_chalkboard_01", .70, "board"),
            ("MarketBoard", "standing_chalkboard_01", .70, "board")]:
        parts = []
        for v, n, uv, f, mat in read_source(cache, key):
            v *= scale
            if asset == "PineCubby":
                v = v[:, [1, 0, 2]] * [1., -1., 1.]
                n = n[:, [1, 0, 2]] * [1., -1., 1.]
            if mat == "standing_chalkboard_01_board":
                parts.extend(panel(v, n, uv, f, asset.removesuffix("Board")))
            else:
                parts.append((v, n, tile_uv(uv, RECTS[mat]), f))
        book.add(asset, combine(parts), role, key)
    book.save(pages(cache), jpeg=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("cache", type=Path)
    parser.add_argument("--out", type=Path, default=ROOT / "Ready")
    args = parser.parse_args()
    make(args.cache, args.out)
