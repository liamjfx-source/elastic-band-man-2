"""Author a private, exterior-only pack from the accepted F2 street plan."""
import difflib
import argparse
from collections import Counter,defaultdict
import gzip
import hashlib
import json
from math import cos, sin, radians, dist
from pathlib import Path
import re
import sys

HERE=Path(__file__).resolve().parent
sys.dont_write_bytecode=True


def require(condition,msg):
    if not condition:
        raise ValueError(msg)


def read(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))


def write(p,d):
    with p.open('x',encoding='utf-8',newline='\n') as f:
        json.dump(d,f,ensure_ascii=False,allow_nan=False,separators=(',',':'))
        f.write('\n')


def digest(p):
    return hashlib.sha256(p.read_bytes()).hexdigest()


def use_donor(root,pin):
    for key,expected in pin['sha256'].items():
        raw=(root/key).read_text(encoding='utf-8-sig').encode('utf8')
        require(hashlib.sha256(raw).hexdigest()==expected,'Use exact #196 input '+key)
    sys.path[0:0]=[str(root/'Tools/Meridian'),str(root/'Tools/MeridianFuture')]
    # The layer never invokes P02's bake.py, plugin or original installer.
    from lamp_street import BOUTIQUES
    from finish import PALETTE,MASK
    for module in ('forms','streets','plan','finish','lamp_street','wards'):
        rel=Path(sys.modules[module].__file__).resolve().relative_to(root)
        require(rel.as_posix() in pin['sha256'],'Unexpected authoring module '+module)
    return BOUTIQUES,PALETTE,MASK


def load_base(root,base,pin):
    require(digest(base/'manifest.json')==pin['pack_sha256'],'Expected original private P02 pack')
    meta=read(base/'manifest.json')
    receipt=read(base/'installed.json')
    require(meta['revision']=='P02' and meta['services_released'] is False and
            receipt['services_changed'] is False and receipt['pack_sha256']==pin['pack_sha256'] and
            receipt['new_map']==pin['base_package'] and receipt['new_map_sha256']==pin['base_sha256'] and
            receipt['root']=='/Game/Generated/MeridianFuture/P02' and
            len(meta['meshes'])==len(receipt['new_assets'])==963 and
            len(receipt['retained_blocks'])==112,'Preserve the original P02 install receipt')
    require(digest(base/'guide.json')==receipt['guide_sha256']==meta['guide_sha256'],
            'Changed P02 guide')
    guide=read(base/'guide.json')
    require(guide['yaw']==meta['yaw'] and guide['origin_cm']==meta['origin_cm'],'Datum mismatch')
    buildings=read(root/'Art/Meridian/Meridian.json')['buildings']
    keyed={b['id']:b for b in buildings}
    require(len(buildings)==len(keyed)==len(guide['markets'])==1271 and
            set(keyed)=={b['id'] for b in guide['markets']},'Missing street floors')
    for row in guide['markets']:
        b=keyed[row['id']]
        require(all(row[k]==b[k] for k in ('door','yaw','width','depth','ward','variant')),
                'Changed street room '+b['id'])
    return meta,guide,keyed


def emit(dst,meta,name,mesh,at,ids):
    payload=mesh.pack(at)
    require(set(payload['palette'])<=meta['palette'].keys(),'Unknown pigment in '+name)
    path=dst/(name+'.json.gz')
    with path.open('xb') as f,gzip.GzipFile(filename='',mode='wb',fileobj=f,mtime=0,compresslevel=3) as gz:
        gz.write(json.dumps(payload,separators=(',',':'),allow_nan=False).encode('utf-8'))
    meta['meshes'].append(dict(id=name,origin=at,solid=False,layer='Detail',
                               faces=len(mesh.faces),sha256=digest(path),frontages=ids))
    print(name,len(mesh.faces),'triangles',len(ids),'addresses')



def atlas_patch(root,meta,path):
    """One additive atlas guard based on the installed F2 host hunk.

    Keep the rest of the private C++ file intact, including its previous map
    identities, Zermatt, roads, pins, owner checks and other area indices.
    """
    donor=root/'Tools/MeridianInteriors/F1_native_fixture_host.patch'
    section=donor.read_text(encoding='utf-8-sig').split('\n--- a/',1)[0]
    rel='Source/ElasticBandManV2/EBMMeridianMapIndexOptimized.inl'
    lines=section.splitlines()
    before=[l[1:] for l in lines[3:] if l.startswith(('+',' '))]
    require(lines[1]=='+++ b/'+rel and len(before)==10 and
            meta['source'] in before[2] and 'FixtureActors!=1' in before[6],
            'Review the actual F2 atlas hunk')
    guard='const bool FixtureChild='
    require(before[2].count(guard)==1,'F2 atlas signature')
    names=[m['id'] for m in meta['meshes']]
    rev=meta['revision']
    after=before.copy()
    after[2]=after[2].replace(guard,'const bool MarqueeChild=Package==TEXT("'+
                              meta['new_map']+'"); '+guard+'MarqueeChild||')
    after[7:7]=[
        'if (MarqueeChild)',
        '{',
        '    TSet<FName> ExpectedMarqueeCells;',
        *['    ExpectedMarqueeCells.Add(FName(TEXT("EBM_MARQUEE_CELL_'+key+'")));' for key in names],
        '    for (TActorIterator<AActor> Sign(&World); Sign; ++Sign)',
        '    {',
        '        if (!Sign->ActorHasTag(TEXT("EBM_MARQUEE"))) continue;',
        '        if (!Sign->ActorHasTag(TEXT("EBM_MARQUEE_'+rev+'"))) return;',
        '        int32 Matches=0;',
        '        for (const FName& Tag : Sign->Tags) Matches+=ExpectedMarqueeCells.Remove(Tag);',
        '        if (Matches!=1) return;',
        '    }',
        '    if (ExpectedMarqueeCells.Num()!=0) return;',
        '}']
    patch=difflib.unified_diff(before,after,fromfile='a/'+rel,tofile='b/'+rel,n=2,lineterm='')
    with path.open('x',encoding='utf-8',newline='\n') as f:
        f.write('\n'.join(patch)+'\n')


def bake(root,base,dst,revision,extent,surface,still):
    require(not dst.exists() and not dst.is_symlink() and
            not any(dst.is_relative_to(folder) for folder in (root,base,HERE)),
            'Choose a fresh private output folder outside all source trees and packs')
    require(not any((p/'.git').exists() or any(p.glob('*.uproject')) for p in dst.parents),
            'Keep private meshes outside Unreal and Git')
    pin=read(HERE/'F2.json')
    schedule=read(HERE/'Frontages.json')
    boutiques,palette,glow=use_donor(root,pin)
    original,guide,buildings=load_base(root,base,pin)
    require(original['base_manifest']==guide['base_manifest']==pin['m02'] and
            original['reduced'] is True and original['cloud_walk'] is True and
            original['night_glass']=='glide' and original['pulse_visual_count']==len(guide['pulse']) and
            original['palette']==palette and original['glow']==glow and
            digest(base/'lamps.json')==original['lamps_sha256'],'Expected reduced P02 with its own lights')
    lamps=read(base/'lamps.json')
    require(len(lamps)==8082 and dict(Counter(p[3] for p in lamps))==original['lamp_count'],
            'Changed P02 lamp set')
    city=read(root/'Art/Meridian/Meridian.json')
    from prism import Art,COLOUR,GAIN
    from festival import BOUTIQUE,STUDIOS
    from frontages import build
    from streetscape import survey,mount,paint,origin,cell
    from clock_garden import ACCESS_KNOT
    for module in ('clock_garden','civil','architecture','helios','skyline'):
        rel=Path(sys.modules[module].__file__).resolve().relative_to(root)
        require(rel.as_posix() in pin['sha256'],'Unexpected authoring module '+module)
    for module in ('prism','festival','frontages','streetscape'):
        require(Path(sys.modules[module].__file__).resolve()==HERE/(module+'.py'),
                'Use local artist '+module)
    require(set(boutiques)==set(BOUTIQUE) and schedule['source']==pin['source'],
            'Reconcile shop identities')
    targets=schedule['targets']
    hubs={h['id']:h for h in city['hubs']}
    wards={q[0]:q[1] for q in city['quarters']}
    for key,s in BOUTIQUE.items():
        require(guide['lettering'][key]['boutique']==boutiques[key][0] and
                s.name==boutiques[key][0].upper() and targets[key]==buildings[key]['door'],
                'Changed maker '+key)
    require(all(targets[k]==h['door'] for k,h in hubs.items()) and
            targets['plaza']==hubs['exchange']['stop'] and dist(ACCESS_KNOT,targets['tower'])<.005,
            'Check station or tower approach')
    selected=schedule['boulevard']+(schedule['extension'] if extent=='city' else [])
    require(len(selected)==len({e['id'] for e in selected})==(310 if extent=='city' else 168) and
            {e['road'] for e in selected}=={r['name'] for r in city['roads']} and
            {e['ward'] for e in selected}==set(wards) and
            {e['target'] for e in selected if 'target' in e}==set(targets) and
            {e['studio'] for e in selected if 'studio' in e}==set(BOUTIQUE)|{s.name for s in STUDIOS},
            'Changed signage schedule')
    facades=defaultdict(list)
    for row in selected:
        key=row['id']
        b=buildings[key]
        require(row['road']==guide['lettering'][key]['street'] and
                row['ward']==b['ward'] and row['wing'] in (-1,1),'Review address '+key)
        facades[cell(b['at'])].append(row)
    fixtures,markings,roads,crossings=survey(city,lamps)
    inventory=[p for sites in fixtures.values() for p in sites]
    heads=sum(p['model']=='head' for p in inventory)
    require(0<heads<len(inventory) and len(crossings)==12 and roads,'Empty street scope')
    names=('F2.json','Frontages.json','bake.py','install_editor.py','marquee_materials.py',
           'festival.py','frontages.py','prism.py','streetscape.py')
    meta=dict(schema=1,revision=revision,extent=extent,scope='exterior',surface=surface,
              old_revision=original['old_revision'],still=still,services_released=False,
              authoring={f:digest(HERE/f) for f in names},base_pack_sha256=pin['pack_sha256'],
              source=pin['base_package']+'_S1_F2',source_sha256=pin['history']['_S1_F2'],
              new_map=pin['base_package']+'_S1_'+revision,origin_cm=guide['origin_cm'],yaw=guide['yaw'],
              palette=COLOUR,glow=GAIN,meshes=[],public_roads=roads,lamps_sha256=original['lamps_sha256'])
    require(len(meta['new_map'])<260,'Review native path')
    anchors=dict(units='city metres, building-relative fittings, UE degrees',origin_cm=meta['origin_cm'],
                 yaw=meta['yaw'],source=meta['source'],targets=targets,crossings=crossings,
                 frontages=[],fixtures=inventory,public_roads=roads)
    x0,y0,z0=meta['origin_cm']
    theta=radians(meta['yaw'])
    def world(x,y,z):
        return [round(x0+100*(cos(theta)*x-sin(theta)*y),2),
                round(y0+100*(sin(theta)*x+cos(theta)*y),2),round(z0+100*z,2)]
    for item in inventory:item['lens_cm']=world(*item['lens'])
    # At most one StaticMeshActor per original 480 m cell. Release the
    # raw triangles between cells, not after constructing the whole city.
    dst.mkdir(parents=True)
    for ij in sorted(set(facades)|set(fixtures)|set(markings)):
        batch=Art()
        name='Marquee_%02d_%02d'%ij
        ids=[]
        for row in facades[ij]:
            b=buildings[row['id']]
            art,entry=build(b,row,targets,hubs,wards)
            batch.paste(art,(*b['at'],0.),b['yaw'])
            entry['group']=name
            a=radians(b['yaw'])
            for piece in entry['fittings']:
                x,y,z=piece['centre']
                piece['centre_cm']=world(b['at'][0]+x*cos(a)-y*sin(a),
                                         b['at'][1]+x*sin(a)+y*cos(a),z)
                piece['yaw_world']=meta['yaw']+b['yaw']+piece['yaw']
            anchors['frontages'].append(entry)
            ids.append(row['id'])
        for site in fixtures[ij]:
            mount(batch,site)
            site['group']=name
        paint(batch,markings[ij])
        if batch.faces:emit(dst,meta,name,batch,origin(ij),ids)
        del batch
    require(0<len(meta['meshes'])<=36,'Unexpected cell count')
    meta['counts']=dict(frontages=len(selected),studios=len(STUDIOS),makers=len(boutiques),
                        roofs=sum(r.get('mount')=='roof' for r in selected),
                        portals=sum(r.get('mount')=='portal' for r in selected),
                        bearings=sum('target' in r for r in selected),blades=sum('blade' in r for r in selected),
                        crossings=len(crossings),heads=heads,galleries=len(inventory)-heads,
                        cornices=sum(len(r['cornice_z']) for r in anchors['frontages']),
                        triangles=sum(g['faces'] for g in meta['meshes']))
    write(dst/'anchors.json',anchors)
    atlas_patch(root,meta,dst/'native_atlas.patch')
    meta['anchors_sha256']=digest(dst/'anchors.json')
    meta['atlas_sha256']=digest(dst/'native_atlas.patch')
    write(dst/'manifest.json',meta)
    print('Exterior ready for private review',digest(dst/'manifest.json'),meta['counts'])


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('root',type=Path,help='Full public source at #196 or this PR')
    cli.add_argument('base',type=Path,help='Original private P02 pack with its installed receipt')
    cli.add_argument('dst',type=Path,help='New private output folder')
    cli.add_argument('--revision',choices=('E1','E2'),default='E1')
    cli.add_argument('--extent',choices=('boulevard','city'),default='boulevard')
    cli.add_argument('--surface',choices=('preserve','mineral'),default='preserve',
                     help='Keep original slots for Dot #197, or use a texture-free city-only fallback')
    cli.add_argument('--still',action='store_true',help='Freeze the new sign highlights and instruments')
    p=cli.parse_args()
    bake(p.root.resolve(),p.base.resolve(),p.dst.resolve(),p.revision,p.extent,p.surface,p.still)

