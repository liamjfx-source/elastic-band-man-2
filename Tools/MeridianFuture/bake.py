"""Generate original geometry for a private M02 duplicate. No Editor needed.
The upstream folder is a separate read-only checkout of #104. Never bake
over it. Generated private artifacts live beside, not inside, your project.
"""
from collections import defaultdict
from pathlib import Path
from math import floor, isfinite
import argparse
import gzip
import hashlib
import json
import re
import sys

HERE=Path(__file__).resolve().parent
ROOT=HERE.parents[1]
BASE='3843b8a736fe376f4d3a74446e413ceb8fd020ef'
INPUTS={
    'Art/Meridian/Meridian.json':'6c4daddeff236f68274ccf90cf2f358dad2f5bfc',
    'Tools/Meridian/architecture.py':'a55d0818183e07d29e02a5cb3d703869fb53a7bd',
    'Tools/Meridian/civil.py':'e9a87187584f6e3ce3f09ce5ed6c5a28299aba2b',
    'Tools/Meridian/forms.py':'db9b41e0551ab549a147d9e6b7942a281bca6a7a',
    'Tools/Meridian/helios.py':'bfc9becc6e6c21629e9c8a8346b82c2ec228cba7',
    'Tools/Meridian/plan.py':'6eeb7c609341e4ca9e7781beeab718e345292789',
    'Tools/Meridian/streets.py':'a5a4f26e6672ce553781c900f7f1c24ec38c8e2e',
    'Tools/Meridian/Native/Atlas/native_preview_review.json':'db07ff55de182988057965ee23f81f5787da8397'
}
SOLID={'Structure','Facade','Glass','Spiral','SkyLanding'}
OBJECTS=SOLID|{'Detail','Marking','Water','LightArt'}
M02='9f264e0f8ea13e0ef8f98c82768b0a9e5a1bf2532d605835ece1d968e999f93b'


def load(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def save(path,value):
    with path.open('x',encoding='utf8',newline='\n') as f:
        json.dump(value,f,allow_nan=False,separators=(',',':'),ensure_ascii=False)
        f.write('\n')


def sha(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()


def pin(root):
    for rel,value in INPUTS.items():
        raw=(root/rel).read_bytes()
        # Accept a Windows checkout of the exact Git text blob.
        alternatives=(raw,raw.replace(b'\r\n',b'\n'),raw.replace(b'\r\n',b'\n').replace(b'\n',b'\r\n'))
        def blob(b):
            return hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()
        if value not in map(blob,alternatives):
            raise ValueError(f'Expected {rel} from {BASE}')
    sys.path.insert(0,str(root/'Tools'/'Meridian'))


class Lamps:
    def __init__(self):
        self.rows=[]
        self.counts=defaultdict(int)

    def add(self,p,kind,key,channel):
        if not all(isfinite(v) for v in p):
            raise ValueError('Non-finite mount '+key)
        self.counts[kind]+=1
        self.rows.append([*[round(v,4) for v in p],kind,key,channel])


def emit(dst,manifest,name,origin,parts):
    for layer,mesh in parts.items():
        if not mesh.faces:
            continue
        if layer not in OBJECTS:
            raise ValueError(layer)
        tag=name+'_'+layer
        payload=mesh.pack(origin)
        if any(key not in manifest['palette'] for key in payload['palette']):
            raise ValueError('Missing palette at '+tag)
        path=dst/(tag+'.json.gz')
        with path.open('xb') as f, gzip.GzipFile(fileobj=f,mode='wb',filename='',mtime=0,compresslevel=3) as z:
            z.write(json.dumps(payload,allow_nan=False,separators=(',',':')).encode('utf8'))
        manifest['meshes'].append(dict(id=tag,layer=layer,origin=origin,solid=layer in SOLID,
                                      faces=len(mesh.faces),sha256=sha(path)))


def bake(upstream,source,dst,revision,reduced,cloud=False,night_glass=None,pulse_stops=False):
    pin(upstream)
    from finish import PALETTE,MASK,place,WARDS
    from wards import legend
    from forms import Parts
    from skyline import building,hub_trim
    from clock_garden import generate,SKY_DISC,CENTRE,TAXI_CRUISE
    from avenues import dress
    if dst.is_relative_to(ROOT) or dst.is_relative_to(upstream) or dst.is_relative_to(source.parent):
        raise ValueError('Choose a fresh private output beside the work folder')
    if not re.fullmatch('[A-Za-z][A-Za-z0-9]{1,7}',revision):
        raise ValueError('Use a fresh short revision such as U01')
    if sha(source)!=M02:
        raise ValueError('Expected the untouched M02 private pack manifest from #104')
    original=load(source)
    receipt=load(upstream/'Tools/Meridian/Native/Atlas/native_preview_review.json')
    data=load(upstream/'Art/Meridian/Meridian.json')
    if (receipt['manifest_sha256']!=M02 or not original.get('preview') or
            not original.get('compact') or not original.get('provisional_geometry_only') or
            len(data['buildings'])!=1271 or len(data['hubs'])!=6):
        raise ValueError('Incompatible city. Do not apply to a detailed or unrelated map.')
    if original['service']['hubs']!=data['hubs'] or original['service']['air']!=data['air']:
        raise ValueError('Services have moved. Reconcile before generating.')
    targets=[]
    for m in original['meshes']:
        if not m['name'].startswith('Block_'):
            continue
        if not re.fullmatch(r'Block_[0-9]{2}_[0-9]{2}_(Structure|Brick|Detail|Facade)',m['name']):
            raise ValueError('Unknown preview layer '+m['name'])
        targets.append({k:m[k] for k in ('name','kind','origin')})
    if not targets:
        raise ValueError('No original secondary buildings found')
    dst.mkdir(parents=True,exist_ok=False)
    lights=Lamps()
    manifest=dict(schema=1,source=receipt['new_map'],source_sha256=receipt['new_map_sha256'],
                  upstream=BASE,base_manifest=M02,old_revision=original['revision'],replace=targets,
                  origin_cm=original['origin_cm'],yaw=original['yaw'],revision=revision,
                  reduced=reduced,palette=PALETTE,glow=MASK,meshes=[],services_released=False,
                  authoring={p.name:sha(p) for p in sorted(HERE.glob('*.py'))})
    exhibit=None
    if night_glass is not None:
        if night_glass not in ('glide','still'):raise ValueError('Unknown light mode')
        import lamp_street as exhibit
        if Path(exhibit.__file__).resolve()!=HERE/'lamp_street.py' or not (HERE/'optics.py').is_file():
            raise ValueError('Keep the accompanying optics and lettering files with bake.py')
        signs=exhibit.labels(data)
        manifest['night_glass']=night_glass
    addresses=defaultdict(list)
    for b in data['buildings']:
        i,j=(floor(v/180) for v in b['at'])
        addresses[(i,j)].append(b)
    # Keep RAM proportional to a single import cell rather than all 1,271 rooms.
    for (i,j),rows in sorted(addresses.items()):
        parts=Parts()
        for b in rows:
            art=building(b,lights,reduced,exhibit)
            if exhibit:
                exhibit.entrance(b,art,signs[b['id']],reduced)
            place(parts,art,(*b['at'],0),b['yaw'])
        emit(dst,manifest,f'Tower_{i:02}_{j+8:02}',(180*i+90,180*j+90,0.),parts)
    for h in data['hubs']:
        parts=Parts()
        place(parts,hub_trim(h,lights),(*h['centre'],0),h['yaw'])
        emit(dst,manifest,'Portal_'+h['id'],(*h['centre'],0),parts)
    walk=None
    route=None
    if cloud:
        import cloud_walk as walk
        if Path(walk.__file__).resolve()!=HERE/'cloud_walk.py':
            raise ValueError('Expected local Cloud Walk source')
        parts,route=walk.build(data,lights,reduced)
        emit(dst,manifest,'CloudWalk',(*CENTRE,300.),parts)
        del parts
    spire,guide,protect=generate(data,lights,reduced,walk)
    emit(dst,manifest,'ClockGarden',(*CENTRE,0.),spire)
    del spire
    pulse=None
    columns=[]
    if pulse_stops:
        import pulse_columns as pulse
        if Path(pulse.__file__).resolve()!=HERE/'pulse_columns.py':
            raise ValueError('Use the supplied local pulse_columns.py')
    neighbourhoods,counts=dress(data,lights,protect,reduced,pulse,columns)
    for name,origin,parts in neighbourhoods:
        emit(dst,manifest,name,origin,parts)
    # Separate guide and footprint. Never feed overlapping helix laps into
    # a 2-D nearest-road router, and do not authorize taxi service here.
    atlas=dict(schema=1,units='local metres',base_manifest=M02,origin_cm=original['origin_cm'],
               yaw=original['yaw'],clock_tower=CENTRE,sky_disc=SKY_DISC,
               taxi_cruise_z=TAXI_CRUISE,helix_width=10.,helix=guide,
               ward_signs=legend(PALETTE,WARDS),
               markets=[{'id':b['id'],'door':b['door'],'yaw':b['yaw'],'width':b['width'],
                         'depth':b['depth'],'ward':b['ward'],'variant':b['variant']} for b in data['buildings']])
    if route:
        atlas['cloud_walk']=route
        manifest['cloud_walk']=True
    if exhibit:
        atlas['lettering']=signs
    if pulse_stops:
        if not 1<=len(columns)<=4096:raise ValueError('No usable Pulse inventory')
        manifest['pulse_visual_count']=len(columns)
        atlas['pulse']=columns
    save(dst/'guide.json',atlas)
    save(dst/'lamps.json',lights.rows)
    manifest['guide_sha256']=sha(dst/'guide.json')
    manifest['lamps_sha256']=sha(dst/'lamps.json')
    manifest['lamp_count']=dict(lights.counts)
    manifest['furniture']=counts
    save(dst/'manifest.json',manifest)
    print('Finished geometry source pack',revision,sha(dst/'manifest.json'))
    print('Private staging only. Retain both donor and new receipts.')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('upstream',type=Path,help='read-only #104 checkout')
    cli.add_argument('original',type=Path,help='private M02 pack manifest.json')
    cli.add_argument('out',type=Path)
    cli.add_argument('revision')
    cli.add_argument('--reduced',action='store_true',help='lower street and foliage density')
    cli.add_argument('--cloud-walk',action='store_true',help='Join the pedestrian climb and garden crossing')
    cli.add_argument('--night-glass',choices=('glide','still'),
                     help='Add street lettering and light art, moving or still')
    cli.add_argument('--pulse-stops',action='store_true',
                     help='Bake illuminated cabinets into paving cells, no game service or directory')
    p=cli.parse_args()
    bake(p.upstream.resolve(),p.original.resolve(),p.out.resolve(),p.revision,p.reduced,p.cloud_walk,p.night_glass,p.pulse_stops)

