"""Build and independently verify landscape tiles. No Unreal session required."""
import argparse
from hashlib import sha256
import json
from pathlib import Path
import numpy as np
from PIL import Image

ROOT = Path(__file__).resolve().parents[2]
TILES = ROOT/"Art"/"Alpine"/"Heightmaps"
TILE = 1009
QUADS = TILE-1
GRID = 4
N = GRID*QUADS+1
ORDER = [(x,y) for y in range(GRID) for x in range(GRID)]


def sha(path):
    return sha256(path.read_bytes()).hexdigest()


def load_height(path, width):
    header = path.open("rb")
    with header:
        intro = header.read(26)
    if intro[:8] != b"\x89PNG\r\n\x1a\n" or intro[24:26] != b'\x10\x00':
        raise ValueError(f"{path} is not a 16-bit grayscale PNG")
    with Image.open(path) as f:
        if f.size != (width,width):
            raise ValueError(f"Unexpected raster size {f.size}")
        return np.asarray(f, dtype='<u2')


def tile_name(x,y):
    return f'Zermatt_x{x}_y{y}.png'


def split(source, directory=TILES):
    manifest = json.loads((source/'terrain.json').read_bytes())
    height = source/'HighRidge_4033.png'
    if sha(height)!=manifest["digest"]:
        raise ValueError("Source height hash mismatch")
    raw = load_height(height, N)
    manifest.update(schema=1,tile_size=TILE,grid=GRID,shared_edge=1,
                    height_sha256=sha256(raw.tobytes()).hexdigest(),tiles={})
    directory.mkdir(parents=True,exist_ok=True)
    for x,y in ORDER:
        path=directory/tile_name(x,y)
        sub = raw[y*QUADS:y*QUADS+TILE,x*QUADS:x*QUADS+TILE]
        Image.fromarray(sub).save(path)
        manifest["tiles"][path.name]=sha(path)
    (directory/"terrain.json").write_text(json.dumps(manifest,indent=2)+'\n',encoding='utf8')
    return manifest


def verify(directory=TILES):
    report = json.loads((directory/"terrain.json").read_bytes())
    if any(report.get(k)!=v for k,v in dict(schema=1,crs="EPSG:2056",tile_size=TILE,grid=GRID,
           shared_edge=1,resolution=[N,N],west_m=2614000,north_m=1104500,base_m=2800,
           spacing_m=5,x_axis="east",y_axis="south",scale_cm=[500,500,920]).items()):
        raise ValueError("Unknown landscape origin, scale or layout")
    names = {tile_name(x,y) for x,y in ORDER}
    if names != set(report["tiles"]) or set(p.name for p in directory.glob('Zermatt_*.png'))!=names:
        raise ValueError("Missing or extra tile")
    full=np.zeros((N,N),dtype='<u2')
    checks=0
    for x,y in ORDER:
        path=directory/tile_name(x,y)
        if sha(path)!=report['tiles'][path.name]:
            raise ValueError(f"File digest mismatch {path.name}")
        tile=load_height(path,TILE)
        view=full[y*QUADS:y*QUADS+TILE,x*QUADS:x*QUADS+TILE]
        if x:
            if not np.array_equal(view[:,0],tile[:,0]): raise ValueError("Broken west seam "+path.name)
            checks+=1
        if y:
            if not np.array_equal(view[0,:],tile[0,:]): raise ValueError("Broken north seam "+path.name)
            checks+=1
        view[:,:]=tile
    if sha256(full.tobytes()).hexdigest()!=report["height_sha256"] or full.min()==0 or full.max()==65535:
        raise ValueError("Reconstructed heights changed or saturated")
    print(f"{len(ORDER)} tiles | {checks} exact shared edges | {N*N:,} heights | {report['height_sha256']}")
    return full


def assemble(output, directory=TILES):
    raw=verify(directory)
    output.parent.mkdir(exist_ok=True,parents=True)
    Image.fromarray(raw).save(output)
    if not np.array_equal(load_height(output,N),raw):
        raise ValueError("Landscape export failed")
    return sha(output)


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('--split',type=Path,help="Regenerate all tiles from the terrain.py output directory")
    p.add_argument('--output',type=Path,help="Build a combined 4033 x 4033 import PNG outside the tile directory")
    args=p.parse_args()
    if args.split: split(args.split)
    if args.output: print('PNG',assemble(args.output))
    else: verify()
