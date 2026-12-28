"""Package a single Landscape, route guides and a temporary Unreal survey overlay."""
import argparse
from hashlib import sha256
import json
import math
from pathlib import Path
import shutil
from zipfile import ZipFile, ZipInfo, ZIP_DEFLATED

from landscape import ROOT, TILES, assemble, load_height
from route_guides import DATA, GUIDES, SOURCE, build, write

SPAN = 1008000
STEP = 500
Z_SCALE = 920/128
PROBES = {'Matterhorn':(-703000,274500),'Central ground':(0,0),
          'Riffelberg':(44500,89000),'Zermatt':(-3000,-254000),
          'Gornergrat':(254500,194000)}


def ground(raw, x, y):
    """Reference surface only. Interpolate the same diagonal as UE Landscape."""
    if not (-SPAN<=x<=SPAN and -SPAN<=y<=SPAN):
        raise ValueError("Point outside landscape")
    u,v=(x+SPAN)/STEP,(y+SPAN)/STEP
    i,j=min(int(u),4031),min(int(v),4031)
    a,b=u-i,v-j
    z00,z10,z01,z11=map(int,(raw[j,i],raw[j,i+1],raw[j+1,i],raw[j+1,i+1]))
    # Use a fixed diagonal for the guide. Native traces are authoritative.
    if a>b: h=z00*(1-a)+z10*(a-b)+z11*b
    else: h=z00*(1-b)+z01*(b-a)+z11*a
    return round((h-32768)*Z_SCALE)


def xyz(raw, pt):
    return [*pt,ground(raw,*pt)]


def drape(raw,points,interval=2000):
    """Keep every source turn. Additional ground samples are for plan review only."""
    result=[xyz(raw,points[0])]
    for p,q in zip(points,points[1:]):
        parts=max(1,math.ceil(math.dist(p,q)/interval))
        for n in range(1,parts+1):
            result.append(xyz(raw,[round(p[k]+(q[k]-p[k])*n/parts) for k in (0,1)]))
    return result


def assemble_bundle(out, draw_map=False):
    if out.resolve().is_relative_to(ROOT):
        raise ValueError('Use an output folder outside the working tree')
    out.mkdir(parents=True,exist_ok=True)
    name='Zermatt_4033.png'
    image=out/name
    assemble(image)
    raw=load_height(image,4033)
    source=json.loads(SOURCE.read_bytes())
    guides=build(source)
    if guides!=json.loads(GUIDES.read_bytes()):
        raise ValueError('Check guides. Mismatch with extracted data.')
    projected=dict(schema=1,source=guides['source'],use="Preview on ground only. Never use as engineered track, cable or tunnel elevation.",
                   probes={k:xyz(raw,p) for k,p in PROBES.items()},
                   stops=[dict(name=s['station'],p=xyz(raw,s['xy_cm'])) for s in guides['rack_stops']],
                   traces=[dict(id=r['id'],kind=r['kind'],grade=r.get('difficulty',''),
                                cm=drape(raw,r['xy_cm'])) for r in guides['features']])
    write(out/'overlay.json',projected)
    doc=ROOT/'Design'/'Alpine'
    files=[image,out/'overlay.json']
    for p in [TILES/'terrain.json',GUIDES,SOURCE,doc/'SOURCES.md',doc/'IMPORT.md',
              Path(__file__).with_name('preview_ue.py')]:
        files.append(Path(shutil.copy(p,out/p.name)))
    if draw_map:
        import numpy as np
        from overhead import render
        top=out/'Zermatt-plan'
        render((raw.astype(np.float32)-32768)*920./12800.+2800,source,top)
        files.extend([top.with_suffix('.png'),top.with_suffix('.pdf')])
    checksum=out/'SHA256SUMS.txt'
    checksum.write_text(''.join(sha256(f.read_bytes()).hexdigest()+'  '+f.name+'\n' for f in files),
                        encoding='utf8',newline='\n')
    target=out.parent/'Zermatt-Survey-01.zip'
    with ZipFile(target,'w') as z:
        for p in files+[checksum]:
            info=ZipInfo('Zermatt-Survey-01/'+p.name,(2026,12,24,0,0,0))
            info.compress_type=ZIP_DEFLATED
            z.writestr(info,p.read_bytes())
    with ZipFile(target) as z:
        if z.testzip() is not None:raise ValueError('Broken archive')
    print(projected['probes'])
    print('Guide vertices',sum(len(f['cm']) for f in projected['traces']))
    print(target,sha256(target.read_bytes()).hexdigest())


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('destination',type=Path)
    cli.add_argument('--with-map',action='store_true')
    args=cli.parse_args()
    assemble_bundle(args.destination,args.with_map)
