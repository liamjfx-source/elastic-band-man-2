"""Private staging pipeline for Dot. No editor import or map edits here.

request -> read-only Unreal survey -> measured alignment -> bake
The public repository contains the local city, never a made-up terrain level.
"""
from pathlib import Path
from math import cos, sin, radians, isfinite, hypot
import argparse, gzip, hashlib, json, re
from plan import TARGET, ROOT, offset, rect
from streets import JOIN
from civil import approach_rows, approach, city_cells
from architecture import cells, public_rooms
from forms import PAINT,GLOW
from fleet import models
from wayfinding import guidance

MATERIAL={
    'Structure':('Opaque',True),'Detail':('Opaque',False),'Glass':('Glass',True),
    'Facade':('Facade',True),'Brick':('Brick',True),'Landing':('Opaque',True),
    'Road':('Asphalt',True),'Cycle':('Asphalt',True),'Paving':('Paving',True),
    'Ground':('Lawn',True),'Garden':('Opaque',False),'Lines':('Opaque',False),
    'Vehicle':('Metal',False),
}

def read(path):return json.loads(path.read_text(encoding='utf-8-sig'))
def write(path,obj):
    path.write_text(json.dumps(obj,ensure_ascii=False,indent=2,allow_nan=False)+'\n',encoding='utf8')
def digest(path):return hashlib.sha256(path.read_bytes()).hexdigest()

def request(data,work):
    dst=work/'request.json'
    if dst.exists():raise FileExistsError(dst)
    work.mkdir(parents=True,exist_ok=True)
    # The Z value specifies only the probe datum. Review the road profile
    # and set the intended platform datum before surveying.
    write(dst,dict(schema=1,layout_sha256=digest(TARGET),origin_cm=[JOIN[0]*100,JOIN[1]*100,0],
                   yaw=-90,outline=data['outline'],approach=approach_rows(data),
                   note='Local X follows the road, local Y is right. Heights in local metres.'))

def aligned(data,work):
    proposal=read(work/'request.json')
    survey=read(work/'survey.json')
    site=read(work/'site.json')
    if (survey['request_sha256']!=digest(work/'request.json') or
        proposal['layout_sha256']!=digest(TARGET) or site['survey_sha256']!=digest(work/'survey.json')):
        raise ValueError('Site receipt does not describe the current local plan')
    if (site.get('corridor_reviewed') is not True or site.get('resort_clear') is not True or
        site.get('footprint_clear') is not True or not site.get('reviewed_by')):
        raise ValueError('Surveyed terrain and current-world clearance are outstanding')
    if not re.fullmatch(r'[A-Za-z0-9_]{2,22}',site['revision']):
        raise ValueError('Use a new short package suffix')
    if not re.fullmatch(r'/Game/[A-Za-z0-9_/]+',survey['source']):
        raise ValueError('Invalid editor package name')
    if len(proposal['origin_cm'])!=3 or not all(isfinite(a) for a in (*proposal['origin_cm'],proposal['yaw'])):
        raise ValueError('Missing site transform')
    if len(site['approach'])!=len(proposal['approach']):raise ValueError('Missing cross-section')
    for i,(s,r) in enumerate(zip(site['approach'],proposal['approach'])):
        if s['at']!=r['at'] or s['heading']!=r['heading']:
            raise ValueError(f'Row {i} moved after survey. Update request and remeasure.')
        if any(not isinstance(s[k],(float,int)) or not isfinite(s[k]) for k in ('road_z','left_z','right_z')):
            raise ValueError('Fill measured road and verge Z values')
    first=survey['samples'][0]['centre']
    if first is None or abs(first['z']-site['approach'][0]['road_z'])>.035:
        raise ValueError('Unresolved native turn-in or road seam height')
    return proposal,survey,site

def bake(data,work,compact,preview):
    proposal,survey,site=aligned(data,work)
    dst=work/('pack_'+site['revision'])
    dst.mkdir(exist_ok=False)
    manifest=dict(schema=1,layout_sha256=digest(TARGET),survey_sha256=digest(work/'survey.json'),
                  fit_sha256=digest(work/'site.json'),source=survey['source'],
                  source_sha256=survey['source_sha256'],origin_cm=proposal['origin_cm'],
                  yaw=proposal['yaw'],revision=site['revision'],compact=compact,preview=preview,
                  palette=PAINT,light=GLOW,meshes=[],service={k:data[k] for k in ('schema','hubs','air')},
                  labels=[],lights=[],landmarks=[],roads=[],districts=[])
    manifest['service']['navigation']=guidance(data)['nodes']
    def emit(name,layer,centre,mesh):
        if not mesh.faces:return
        surface,collision=MATERIAL[layer]
        tag=name+'_'+layer if layer!='Vehicle' else name
        # Compress each local chunk independently. A build does not hold the
        # full district triangle set in memory.
        payload=mesh.pack(centre)
        path=dst/(tag+'.json.gz')
        raw=json.dumps(payload,separators=(',',':'),allow_nan=False).encode('utf8')
        with path.open('xb') as out:
            with gzip.GzipFile(filename='',mode='wb',fileobj=out,mtime=0,compresslevel=3) as zipfile:
                zipfile.write(raw)
        manifest['meshes'].append(dict(name=tag,kind=layer,material=surface,solid=collision,
            origin=centre,faces=len(mesh.faces),sha256=digest(path)))
    def group(name,centre,parts):
        for layer,mesh in parts.items():
            if compact and layer=='Garden' and not name.startswith('Hub'):continue
            emit(name,layer,centre,mesh)
    for name,m in models().items():emit(name,'Vehicle',(0,0,0),m)
    group('Approach',(-240,0,0),approach(data,site))
    for chunks in (city_cells(data,preview),cells(data,preview),public_rooms(data)):
        for name,centre,parts in chunks:
            group(name,centre,parts)
    for h in data['hubs']:
        a,p,z=h['yaw'],h['centre'],h['roof']
        def local(x,y,height):return [*offset(p,a,x,y),height]
        manifest['labels'].append([h['name'],local(-16.132,0,4.968),a+180,.43])
        manifest['landmarks'].append([h['name'],local(-17,0,1.2),'City'])
        for t in (-1,1):
            manifest['labels'].append(['E  /  DELIVERY',local(-24.56,t*9,1.33),a+180,.096])
        if h['id']=='crown':
            for y in (-4.32,4.32):
                manifest['lights'].append(['helios_gallery',local(-12.18,y,z+3.55),3400,1500,610])
        if h['id']=='works':
            for name,side in [('SWIFT   /   ROAD',-1),('SKYLARK   /   ROAD + AIR',1)]:
                manifest['labels'].append([name,local(-16.84,side*8.6,4.62),a+180,.175])
        if z:
            manifest['labels'].append(['F  /  LIFT',local(-9,-16.73,4.14),a+90,.36])
            manifest['labels'].append(['F  /  STREET',local(-4,-16.527,z+.61),a+90,.26])
        for x in (-10.5,4.4):
            for y in (-4.3,4.3):
                # Directly beneath visible ceiling discs.
                manifest['lights'].append([h['id'],local(x,y,4.93),
                    3900 if h['id']=='clinic' else 3250,1750,950])
    # Real atlas integration uses placed pins and the same spline data.
    for _,label,x,y,_ in data['quarters']:
        manifest['districts'].append([label,[x,y,0]])
    manifest['roads']=[dict(name=r['name'],half=r['half'],path=r['path']) for r in data['roads']]
    manifest['roads'].append(dict(name='Meridian approach',half=3.4,path=[s['at'] for s in site['approach']]))
    write(dst/'manifest.json',manifest)
    print('Meridian asset staging folder',dst)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action',choices=['request','bake'])
    parser.add_argument('work',type=Path)
    parser.add_argument('--compact',action='store_true',help='omit tree clusters and reduce ambient traffic for device profiling')
    parser.add_argument('--preview',action='store_true',
                        help='first load with sealed secondary buildings, all streets, six full hubs and vehicles')
    cli=parser.parse_args()
    location=cli.work.resolve()
    if location.is_relative_to(ROOT):raise SystemExit('Choose a private staging folder outside Git')
    if cli.action=='request':request(read(TARGET),location)
    else:bake(read(TARGET),location,cli.compact,cli.preview)
