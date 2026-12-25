"""Author H01 privately. Python 3.12 standard library and the pinned forms.py."""
from pathlib import Path
from math import cos, sin, radians, dist, floor
import argparse
import gzip
import hashlib
import json
import sys

HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True


def need(ok,message):
    if not ok:raise ValueError(message)


def read(path):return json.loads(path.read_text(encoding='utf-8-sig'))
def sha(path):return hashlib.sha256(path.read_bytes()).hexdigest()


def save(path,data):
    with path.open('x',encoding='utf-8',newline='\n') as f:
        json.dump(data,f,allow_nan=False,ensure_ascii=False,indent=2)
        f.write('\n')


def seat(group,raw,point,building,paint):
    """Resolve the contact against the actual private solid face.

    Independently project the triangle into a YZ frame at the proposed shoe.
    All three corners must be on its plane. Test the centre and four corners
    across the width of the metal foot, including the split between triangles.
    """
    theta=radians(building['yaw'])
    c,s=cos(theta),sin(theta)
    x0,y0,z0=[v-o for v,o in zip(point,group['origin'])]
    idx=raw['palette'].index(paint)
    plane={}
    for i,(x,y,z,col,_,_) in enumerate(raw['vertices']):
        if col!=idx:continue
        dx,dy=x-x0,y-y0
        if abs(dx*c+dy*s)<.00035:plane[i]=(-dx*s+dy*c,z-z0)
    pending=[(0.,0.)]+[(u,v) for u in (-.465,.465) for v in (-.0385,.0385)]
    seen=[]
    for tid,(i,j,k) in enumerate(raw['triangles']):
        if not all(n in plane for n in (i,j,k)):continue
        (u,v),(r,s1),(p,q)=plane[i],plane[j],plane[k]
        du,dv,eu,ev=r-u,s1-v,p-u,q-v
        det=du*ev-eu*dv
        if abs(det)<1.e-9:continue
        for y,z in pending[:]:
            a=((y-u)*ev-(z-v)*eu)/det
            b=((z-v)*du-(y-u)*dv)/det
            if min(a,b,1.-a-b)>=-1.e-6:
                pending.remove((y,z))
                seen.append(tid)
        if not pending:break
    need(not pending,'No matching structural plate at '+str(point)+' on '+building['id'])
    return sorted(set(seen))


def seats(p02,base,pin,buildings,guide):
    groups={g['id']:g for g in base['meshes']}
    wanted={}
    for site in pin['sites']:
        for frame in site['supports']:
            key=frame['address']
            b=buildings[key]
            need(guide['lettering'][key]['street']==site['road'],'wrong frontage '+key)
            owner='Tower_%02d_%02d_Structure'%(floor(b['at'][0]/180),floor(b['at'][1]/180)+8)
            need(owner==frame['owner'],'changed support cell '+owner)
            wanted.setdefault(owner,[]).append(frame)
    contacts=[]
    origins={}
    for key,frames in wanted.items():
        group=groups[key]
        path=p02/(key+'.json.gz')
        need(group['solid'] and group['layer']=='Structure' and group['sha256']==sha(path),
             'expected P02 structure '+key)
        origins[key]=group['origin']
        with gzip.open(path,'rt',encoding='utf-8') as f:raw=json.load(f)
        for frame in frames:
            b=buildings[frame['address']]
            for row in frame['contacts']:
                pt=row['face_m']
                triangles=seat(group,raw,pt,b,frame['pigment'])
                contacts.append(dict(address=b['id'],tier=frame['tier'],owner=key,
                                     point_m=pt,ue_cm=row['ue_cm'],triangles=triangles,
                                     structure_sha256=group['sha256']))
        del raw
    need(len(contacts)==12 and len(origins)==4,'incomplete anchor schedule')
    return contacts,origins


def reserve(site,mesh,city,streets):
    """Limit art to the three approved envelopes without new ground hardware."""
    name=site['id']
    pts=mesh.points
    need(pts and mesh.faces,'empty '+name)
    bounds=[[round(min(xs),5),round(max(xs),5)] for xs in zip(*pts)]
    zmin=bounds[2][0]
    if name=='DawnLoom':
        # On this portion of Meridian Way the measured axis is Y=0 and
        # both outer sidewalk edges are at 3.70+5.85 m. The supports
        # rise behind the pavement. No edge slopes into the road opening.
        need(zmin>3.96 and bounds[0][0]>41 and bounds[0][1]<80 and
             all(z>8.0 or abs(y)>10.45 for x,y,z in pts),'west join or gateway opening')
    elif name=='CloudKoi':
        need(zmin>8. and bounds[2][1]<21.,'Viaduct crossing clearance')
    else:
        need(zmin>12.6 and bounds[2][1]<61.,'tower gallery envelope')
    # Keep all art well below the lowest original city air lane. Protect
    # the existing roof service areas independently in plan as well.
    need(bounds[2][1]+24<min(a['height'] for a in city['air']),'air lane')
    for h in city['hubs']:
        if h['roof']:
            need(all(dist(h['berth'][:2],p[:2])>26 for p in pts),'landing reserve '+h['id'])
    need(all(dist(p[:2],(1943.,90.))>49 for p in pts),'Clock Garden')
    if name=='DawnLoom':
        # Only the two bare gables can receive the low brackets.
        need('M0002' not in streets and 'M0049' not in streets,'new entry frontage')
    else:
        key='M0628' if name=='CloudKoi' else 'M0823'
        front=streets[key]
        need(front['mount']=='portal' and front['studio']==key and
             max(piece['bounds'][2][1] for piece in front['fittings'])+.18<zmin,
             'preserve Marquee displays at '+key)
    return bounds


def bake(src,p02,e1,out):
    need(not out.exists() and not out.is_symlink() and
         not any(out.is_relative_to(d) for d in (src,p02,e1,HERE)) and
         not any((d/'.git').exists() or any(d.glob('*.uproject')) for d in out.parents),
         'use a fresh private output folder outside Git, the packs and Unreal')
    pin=read(HERE/'Sites.json')
    for rel,h in pin['sha256'].items():
        need(hashlib.sha256((src/rel).read_text(encoding='utf-8-sig').encode()).hexdigest()==h,
             'changed #196 donor '+rel)
    need(sha(p02/'manifest.json')==pin['p02_manifest'] and sha(e1/'manifest.json')==pin['e1_manifest'],
         'use original P02 and the 168-address fitted E1 pack')
    base,city_art=read(p02/'manifest.json'),read(e1/'manifest.json')
    need(base['guide_sha256']==sha(p02/'guide.json') and city_art['anchors_sha256']==sha(e1/'anchors.json')
         and base['reduced'] and base['revision']=='P02' and city_art['revision']=='E1'
         and city_art['source']==pin['f2'] and city_art['source_sha256']==pin['f2_sha256']
         and city_art['new_map']==pin['source'] and len(city_art['meshes'])==23
         and city_art['base_pack_sha256']==pin['p02_manifest'] and not city_art['services_released']
         and all(dist(g['origin_cm'],pin['origin_cm'])<.01 and abs((g['yaw']+90)%360)<.0001
                 for g in (base,city_art)),'E1 and P02 identities do not agree')
    city=read(src/'Art/Meridian/Meridian.json')
    buildings={b['id']:b for b in city['buildings']}
    guide=read(p02/'guide.json')
    art=read(e1/'anchors.json')
    fronts={r['id']:r for r in art['frontages']}
    need(len(fronts)==168 and len(art['fixtures'])==1457 and len(guide['markets'])==1271,
         'changed street fittings')
    contacts,owners=seats(p02,base,pin,buildings,guide)
    sys.path.insert(0,str(src/'Tools/Meridian'))
    import forms
    from horizon import sculpt, FINISH
    need(Path(forms.__file__).resolve()==src/'Tools/Meridian/forms.py' and
         Path(sys.modules['horizon'].__file__).resolve()==HERE/'horizon.py','artist module path')
    names=('Sites.json','horizon.py','bake.py','install_editor.py','H01_native.patch','H01_exposure.patch')
    meta=dict(schema=1,revision='H01',source=pin['source'],source_sha256=pin['source_sha256'],
              new_map=pin['new_map'],origin_cm=pin['origin_cm'],yaw=pin['yaw'],owners=owners,
              authoring={n:sha(HERE/n) for n in names},palette={k:p[0] for k,p in FINISH.items()},
              glow={k:p[1] for k,p in FINISH.items()},art_origins={g['id']:g['origin'] for g in city_art['meshes']},
              meshes=[],services_changed=False,collision_changed=False)
    out.mkdir(parents=True)
    save(out/'contacts.json',contacts)
    meta['contacts_sha256']=sha(out/'contacts.json')
    for site in pin['sites']:
        m=sculpt(site,buildings)
        bounds=reserve(site,m,city,fronts)
        obj=m.pack(site['origin'])
        need(set(obj['palette'])<=set(FINISH),'unknown finish')
        path=out/(site['id']+'.json.gz')
        with path.open('xb') as f,gzip.GzipFile(filename='',mode='wb',fileobj=f,mtime=0) as stream:
            stream.write(json.dumps(obj,allow_nan=False,separators=(',',':')).encode())
        meta['meshes'].append(dict(id=site['id'],origin=site['origin'],bounds_m=bounds,
                                   solid=False,faces=len(m.faces),sha256=sha(path)))
    save(out/'manifest.json',meta)
    print('Private Horizon source',sha(out/'manifest.json'),len(contacts),'structural contacts')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for arg in ('source','p02_pack','e1_pack','output'):cli.add_argument(arg,type=Path)
    args=cli.parse_args()
    bake(args.source.resolve(),args.p02_pack.resolve(),args.e1_pack.resolve(),args.output.resolve())

