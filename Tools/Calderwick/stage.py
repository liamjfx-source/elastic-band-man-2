"""Private staging pipeline for Dot. No editor import or map edits here.

request -> read-only Unreal survey -> measured alignment -> bake
The public repository contains the local city, never a made-up terrain level.
"""
from pathlib import Path
from math import cos, sin, radians, isfinite, hypot
import argparse, gzip, hashlib, json, re
from plan import TARGET, ROOT, offset, rect
from wards import ORIGIN
from civil import approach_rows, approach, city_cells, entrance, squares, platform
from frontages import blocks,fascia,ground_open
from landmarks import public_rooms,hall_width
from dungeons import underground
from depths import SOURCE, at
from fell import geometry, lava, crater, rim
from forms import PAINT,GLOW
from watch import models
import life
from perimeter import edge
from runtime_fit import native

MATERIAL={
    'Structure':('Opaque',True),'Detail':('Opaque',False),'Glass':('Glass',True),
    'Facade':('Facade',True),'Brick':('Brick',True),'Landing':('Opaque',True),
    'Road':('Asphalt',True),'Cycle':('Asphalt',True),'Paving':('Paving',True),
    'Ground':('Lawn',True),'Garden':('Opaque',False),'Lines':('Opaque',False),
    'Part':('Metal',False),'Lava':('Lava',True),'Rock':('Basalt',True),'Water':('Water',True),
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
    book=read(SOURCE)
    anchors=[(h['name'],[*h['centre'],h['roof']]) for h in data['hubs']]
    anchors.extend((h['name'],[*h['centre'],h['z']]) for h in book['levels'])
    anchors.extend([('Crater',crater()),('Airspace',[2150,-160,640])])
    write(dst,dict(schema=1,layout_sha256=digest(TARGET),route_sha256=digest(SOURCE),
                   origin_cm=[ORIGIN[0]*100,ORIGIN[1]*100,0],yaw=0,anchors=anchors,
                   outline=data['outline'],approach=approach_rows(data),
                   note='Local X follows the road, local Y is right. Heights in local metres.'))

def aligned(data,work):
    proposal=read(work/'request.json')
    survey=read(work/'survey.json')
    site=read(work/'site.json')
    if (survey['request_sha256']!=digest(work/'request.json') or
        proposal['layout_sha256']!=digest(TARGET) or proposal['route_sha256']!=digest(SOURCE) or
        site['survey_sha256']!=digest(work/'survey.json')):
        raise ValueError('Site receipt does not describe the current local plan')
    if any(site.get(k) is not True for k in ('meridian_clear','underground_clear','airspace_clear','freight_retained')):
        raise ValueError('Review #37, Meridian, buried labs and aerial clearance with the native team')
    live=native(work)
    if (site.get('runtime_reviewed') is not True or site.get('live_profile_sha256')!=digest(work/'live_profile.json')
        or read(work/'live_profile.json')!=live or
        any(site.get(k)!=live[k] for k in ('runtime_sha256','probe_sha256'))):
        raise ValueError('Inspect runtime actor bounds and differences. Fit the current captured profile.')
    # Editor Pawn queries can miss native collision. Preserve survey.json
    # intact and use the measured runtime rows for matching the actual seam.
    survey={**survey,'samples':live['samples']}
    if proposal['approach']!=approach_rows(data) or proposal['outline']!=data['outline']:
        raise ValueError('Author any road change in wards.py, regenerate the layout and survey it')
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
    seam=site['approach'][0].get('seam_z',[])
    if len(seam)!=11 or any(not isinstance(z,(int,float)) or not isfinite(z) for z in seam):
        raise ValueError('Missing a surveyed asphalt or shoulder station on the #37 seam')
    for i,z in enumerate(seam):
        measured=survey['samples'][0].get('seam'+str(i))
        if measured is None or abs(measured['z']-z)>.035:
            raise ValueError('Resurvey all eleven cross-section levels at the old boulevard')
    first=survey['samples'][0]['centre']
    if first is None or abs(first['z']-site['approach'][0]['road_z'])>.035:
        raise ValueError('Unresolved native turn-in or road seam height')
    if first['normal']<.84 or first['label']!=site.get('verified_surface'):
        raise ValueError('Record the matched Hostile Boulevard actor label from the installed map')
    base=site.get('support_base_m')
    if (not isinstance(base,(float,int)) or not isfinite(base) or not -23.5<=base<=-1.5 or
        min(min(r[k] for k in ('road_z','left_z','right_z')) for r in site['approach'])-base<.6 or
        min(seam)-base<.6 or site.get('support_reviewed') is not True):
        raise ValueError('Review a continuous engineered base with room above the vaults and below the road')
    if any(abs(site['approach'][-1][k]+.03)>.005 for k in ('left_z','right_z')):
        raise ValueError('Final verge must match the ground surrounding the new avenue')
    return proposal,survey,site

def bake(data,work,compact,preview):
    proposal,survey,site=aligned(data,work)
    book=read(SOURCE)
    dst=work/('pack_'+site['revision'])
    dst.mkdir(exist_ok=False)
    manifest=dict(schema=1,layout_sha256=digest(TARGET),survey_sha256=digest(work/'survey.json'),
                  fit_sha256=digest(work/'site.json'),source=survey['source'],
                  probe_sha256=site['probe_sha256'],runtime_sha256=site['runtime_sha256'],
                  live_profile_sha256=site['live_profile_sha256'],request_sha256=digest(work/'request.json'),
                  source_sha256=survey['source_sha256'],origin_cm=proposal['origin_cm'],
                  yaw=proposal['yaw'],revision=site['revision'],compact=compact,preview=preview,
                  palette=PAINT,light=GLOW,meshes=[],service={k:book[k] for k in ('schema','ports','tools','units','danger','areas')},
                  labels=[],lights=[],landmarks=[],transport=[],roads=[],districts=[])
    clock=next(h for h in data['hubs'] if h['id']=='clock')
    manifest['route_sha256']=digest(SOURCE)
    manifest['support_base_m']=site['support_base_m']
    service=manifest['service']
    service['boards']=[]
    civic_names={h['id']:h['name'] for h in data['hubs']}
    service['files']={hall['id']:civic_names[hall['id'][:-1]]+' / '+hall['name'] for hall in book['levels']}
    interior=service['rooms']=[]
    for h in data['hubs']:
        interior.append(dict(at=at(h,0,0,.12),yaw=h['yaw'],size=[38.,hall_width(h),7.1],deep=False))
        if h['id']=='tower':
            for y in (-23.,23.):
                interior.append(dict(at=at(h,0,y,158.),yaw=h['yaw'],size=[34.,34.,6.26],deep=False))
            interior.append(dict(at=at(h,0,0,158.),yaw=h['yaw'],size=[10.,12.,6.26],deep=False))
    for b in data['buildings']:
        if ground_open(b,preview):
            interior.append(dict(at=[*b['at'],.056],yaw=b['yaw'],size=[b['depth'],b['width'],3.96],deep=False))
    service['files']['bridge']='Directorate skybridge'
    for unit in service['units']:
        unit['street']=unit['name'].endswith(' patrol')
    for action in service['tools']:
        if action['action']=='record' and action['key']=='press':
            action.update(caption='Evening Press   /   Leak the evidence',
                          detail='Story released. Street patrols have lost their tracking feed.')
    manifest['service'].update(crater=crater(),lava=lava(),impact=[dict(at=p) for p in book['targets']],
             clock=at(clock,-18.18,0,96),clockYaw=clock['yaw'])
    manifest['service']['tools'].append(dict(action='record',key='rim',at=rim(),
          caption='Inspect the crater gauge',detail='The band signature returns from 124 metres below Crown Fell.'))
    manifest['labels'].append(['CALDERWICK',[37.487,0,7.235],180,.484])
    def emit(name,layer,centre,mesh):
        if not mesh.faces:return
        surface,collision=MATERIAL[layer]
        tag=name+'_'+layer if layer!='Part' else name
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
            if compact and layer=='Garden' and not name.startswith('Civic'):continue
            emit(name,layer,centre,mesh)
    movement=life.service(data)
    life.append_life(data,manifest,movement)
    for name,m in {**models(),**life.models()}.items():emit(name,'Part',(0,0,0),m)
    labels=manifest['labels'];lights=manifest['lights']
    group('Approach',(-240,0,0),approach(data,site,lights))
    for chunks in (platform(data,site['support_base_m']),city_cells(data,preview,lights,movement['stops']),
                   entrance(data),squares(data,manifest),edge(data),life.street_props(data,movement),
                   blocks(data,preview,labels,lights),public_rooms(data,lights,labels),
                   underground(book,lights,labels,interior),geometry()):
        for name,centre,parts in chunks:group(name,centre,parts)
    for h in data['hubs']:
        manifest['landmarks'].append([h['name'],at(h,-20,0,1.2),'City'])
    manifest['landmarks'].append(['Crown Fell',rim(),'Landmark'])
    for _,label,x,y,_ in data['quarters']:
        manifest['districts'].append([label,[x,y,0]])
    manifest['roads']=[dict(name=r['name'],half=r['half'],path=r['path']) for r in data['roads']]
    manifest['roads'].append(dict(name='Hostile Boulevard extension',half=4.25,path=[s['at'] for s in site['approach']]))
    # Export actual points in the adopted world frame rather than improvised map art.
    c,s=cos(radians(proposal['yaw'])),sin(radians(proposal['yaw']))
    ox,oy,oz=proposal['origin_cm']
    def xyz(p):return [round(ox+100*(c*p[0]-s*p[1]),2),round(oy+100*(s*p[0]+c*p[1]),2),round(oz+100*p[2],2)]
    def contour(points,z=0):return [xyz([x,y,z]) for x,y in points]
    def footprint(p,a,depth,width,z):
        return contour(list(rect(p,a,depth,width).exterior.coords)[:4],z)
    plots=[]
    for p in data['buildings']:
        label=fascia(p) or p['style'].title()
        plots.append(dict(id=p['id'],label=label,style=p['style'],
            road=data['roads'][p['road']]['name'],public=ground_open(p,preview),
            door=xyz([*p['door'],.056]),points=footprint(p['at'],p['yaw'],p['depth'],p['width'],.056)))
    for h in data['hubs']:
        plots.append(dict(id=h['id'],label=h['name'],style='civic',road=h['road'],public=True,
            door=xyz([*h['door'],.12]),points=footprint(h['centre'],h['yaw'],38,hall_width(h),.12)))
    streets=[dict(label=r['name'],points=contour(r['path']),half_cm=[100*r['half']]*len(r['path']))
             for r in data['roads']]
    approach_profile=site['approach']
    swept=[]
    for j,row in enumerate(approach_profile):
        half=4.25-.55*j/(len(approach_profile)-1)
        margin=half+3.75+5.85*min(1.,j/5.)
        swept.append([xyz([*offset(row['at'],row['heading'],0,side*margin),row[name]])
                      for side,name in ((-1,'left_z'),(1,'right_z'))])
    streets.append(dict(label='Hostile Boulevard extension',
        points=[xyz([*r['at'],r['road_z']]) for r in approach_profile],
        half_cm=[425.-55.*i/(len(approach_profile)-1) for i in range(len(approach_profile))]))
    write(dst/'atlas_cm.json',dict(schema=2,units='UE cm',outline=contour(data['outline']),
        approach_sides=swept,parks=[dict(label=g['name'],points=contour(g['outline'])) for g in data['parks']],
        basins=[dict(label=g['name'],points=contour(g['outline'],-.18)) for g in data['basins']],
        districts=[(label,xyz(pt)) for label,pt in manifest['districts']],
        pins=[(label,xyz(pt),kind) for label,pt,kind in manifest['landmarks']],
        transport=[(label,xyz(pt),kind) for label,pt,kind in manifest['transport']],
        roads=streets,buildings=plots))
    manifest['atlas_sha256']=digest(dst/'atlas_cm.json')
    write(dst/'manifest.json',manifest)
    print('Calderwick staging folder',dst)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action',choices=['request','bake'])
    parser.add_argument('work',type=Path)
    parser.add_argument('--compact',action='store_true',help='omit tree clusters and reduce distant effects for device profiling')
    parser.add_argument('--preview',action='store_true',
                        help='all landmarks, combat decks and dungeons with secondary street shells outside the approach')
    cli=parser.parse_args()
    location=cli.work.resolve()
    if location.is_relative_to(ROOT):raise SystemExit('Choose a private staging folder outside Git')
    if cli.action=='request':request(read(TARGET),location)
    else:bake(read(TARGET),location,cli.compact,cli.preview)
