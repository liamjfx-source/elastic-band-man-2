"""Build an Unreal Landscape heightfield from real Swiss and border elevation data.

Grid samples are LV95 metres at landscape vertices. Row 0 is north, columns
increase east. No actor coordinates are guessed, and no map is opened.
"""
import argparse
import hashlib
import json
from pathlib import Path

from osgeo import gdal
import numpy as np
from scipy.ndimage import distance_transform_edt
from PIL import Image

gdal.UseExceptions()
ROOT = Path(__file__).resolve().parents[2]
MANIFEST = ROOT/"Art"/"Alpine"/"Data"/"swissalti3d.json"
N = 4033
STEP = 5.
WEST = 2614000.
NORTH = 1104500.
BASE = 2800.
Z_SCALE = 920.   # 1 code = 920 / 128 cm (UE Landscape convention)
MAX_DELTA = 0.5*Z_SCALE/12800.
# Summit window is a region to search, not a replacement elevation.
SUMMIT = (2617048., 1091663.)
NOTICE = ("Federal Office of Topography swisstopo. Contains modified Copernicus "
          "DEM data. See Design/Alpine/SOURCES.md for full attribution.")


def digest(path):
    h = hashlib.sha256()
    with path.open("rb") as stream:
        for data in iter(lambda: stream.read(1048576), b""):
            h.update(data)
    return h.hexdigest()


def encode(height):
    if not np.all(np.isfinite(height)):
        raise ValueError("Non-finite elevation")
    raw = np.rint((height.astype("float64")-BASE)*12800./Z_SCALE+32768.)
    if not (raw.min() > 0 and raw.max() < 65535):
        raise ValueError("Elevation outside UE height range")
    return raw.astype("<u2")


def decode(code):
    return (code.astype("float64")-32768.)*Z_SCALE/12800.+BASE


def sample(src, west=WEST, north=NORTH, count=N, spacing=STEP):
    eps = spacing/2
    extent = (west-eps, north-(count-1)*spacing-eps, west+(count-1)*spacing+eps, north+eps)
    result = gdal.Warp("", src, format="MEM", dstSRS="EPSG:2056",
                       outputBounds=extent, width=count, height=count, outputType=gdal.GDT_Float32,
                       resampleAlg="bilinear", dstNodata=-9999, errorThreshold=0.)
    return result.GetRasterBand(1).ReadAsArray()


def combine(swiss, extended):
    """Keep the Swiss survey in the core. Blend at holes in the international border."""
    valid = swiss > 0.
    if not (.75 < valid.mean() <= 1.) or extended.min() < 100.:
        raise ValueError("Unexpected elevation coverage")
    if valid.all():
        return swiss
    # Blend only in a 150 m band along missing tile edges. Ease the vertical
    # datum and resolution change where no neighbouring swissALTI3D is present.
    dist = distance_transform_edt(valid).astype(np.float32)
    weight = np.minimum(dist/30., 1.)
    weight *= weight*(3.-2.*weight)
    return swiss*weight + extended*(1.-weight)


def peak(heights, around=SUMMIT, radius=180.):
    x = round((around[0]-WEST)/STEP)
    y = round((NORTH-around[1])/STEP)
    h = round(radius/STEP)
    crop = heights[y-h:y+h+1, x-h:x+h+1]
    i, j = np.unravel_index(np.argmax(crop), crop.shape)
    return [WEST+float(j+x-h)*STEP, NORTH-float(i+y-h)*STEP, float(crop[i, j])]


def build(cache, out):
    out.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(MANIFEST.read_bytes())
    tiles = []
    for entry in manifest["tiles"]:
        source = cache/"tiles"/Path(entry["url"]).name
        if digest(source) != entry["sha256"]:
            raise ValueError("Bad swissALTI3D tile "+source.name)
        tiles.append(str(source))
    cop = [cache/"ref"/("cop"+str(lat)+".tif") for lat in (45, 46)]
    vrt = gdal.BuildVRT("", tiles)
    swiss = sample(vrt)
    print("Swiss coverage", round(100.*np.mean(swiss > 0.), 2), "%", flush=True)
    copvrt = gdal.BuildVRT("", [str(p) for p in cop], resolution="highest")
    far = sample(copvrt)
    field = combine(swiss, far)
    # Preserve the true surveyed summit as a sample at its nearest vertex.
    # Five-metre interpolation alone softens the sharp crest by several metres.
    x, y = SUMMIT
    cell = sample(vrt, x-125., y+125., 126, 2.)
    i, j = np.unravel_index(np.argmax(cell), cell.shape)
    location = (x-125.+2*j, y+125.-2*i)
    if not 4460 <= cell[i, j] <= 4480:
        raise ValueError("Unexpected Matterhorn survey height")
    py, px = round((NORTH-location[1])/STEP), round((location[0]-WEST)/STEP)
    field[py, px] = cell[i, j]
    raw = encode(field)
    height_file = out/"HighRidge_4033.png"
    Image.fromarray(raw).save(height_file, compress_level=6)
    reread = np.array(Image.open(height_file))
    err = float(np.max(np.abs(decode(reread)-field)))
    if not np.array_equal(reread, raw) or err > MAX_DELTA+.0001:
        raise ValueError("Height quantisation or round-trip failed")
    info = dict(credits=NOTICE, crs="EPSG:2056", north_m=NORTH, west_m=WEST, base_m=BASE,
                spacing_m=STEP, resolution=[N, N], scale_cm=[100.*STEP, 100.*STEP, Z_SCALE],
                x_axis="east", y_axis="south", elevation_m=[float(field.min()), float(field.max())],
                maximum_round_trip_error_m=err, matterhorn=peak(decode(raw)),
                swiss_samples=int(np.count_nonzero(swiss>0.)), total_samples=int(swiss.size),
                digest=digest(height_file), sources=dict(swiss=digest(MANIFEST),
                **{p.name:digest(p) for p in cop}))
    (out/"terrain.json").write_text(json.dumps(info, indent=2)+"\n", encoding="utf-8")
    print(info)
    return field


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("cache", type=Path)
    cli.add_argument("output", type=Path)
    args = cli.parse_args()
    build(args.cache, args.output)
