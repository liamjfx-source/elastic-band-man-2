"""Write only the additive shop art and furnishing plans. Never opens Unreal."""
import argparse
from collections import Counter,defaultdict
import gzip
import hashlib
import json
from math import floor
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
        require(hashlib.sha256(raw).hexdigest()==expected,'Use exact #191 input '+key)
    sys.path[0:0]=[str(root/'Tools/Meridian'),str(root/'Tools/MeridianFuture')]
    # The layer never invokes P02's bake.py, plugin or original installer.
    from forms import Mesh
    from lamp_street import BOUTIQUES
    from finish import PALETTE,MASK
    for module in ('forms','streets','plan','finish','lamp_street','wards'):
        rel=Path(sys.modules[module].__file__).resolve().relative_to(root)
        require(rel.as_posix() in pin['sha256'],'Unexpected authoring module '+module)
    return Mesh,BOUTIQUES,PALETTE,MASK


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


def envelope(b,mesh):
    """Keep art off the door reveal. The floor finish is <=9 mm high."""
    d,w=b['depth']/2,b['width']/2
    if not mesh.faces:
        raise ValueError('Empty room '+b['id'])
    for x,y,z in mesh.points:
        if not (-d+.88<=x<=d-.25 and abs(y)<=w-.23 and .05<=z<=3.961):
            raise ValueError('Outside finished room '+b['id']+' '+str((x,y,z)))
        if x<-d+5.8 and abs(y)<1.60 and .061<z<2.38:
            raise ValueError('Doorway reserve '+b['id'])


def emit(dst,meta,name,mesh,at,ids):
    payload=mesh.pack(at)
    require(set(payload['palette'])<=meta['palette'].keys(),'Unknown pigment in '+name)
    path=dst/(name+'.json.gz')
    with path.open('xb') as f,gzip.GzipFile(filename='',mode='wb',fileobj=f,mtime=0,compresslevel=3) as gz:
        gz.write(json.dumps(payload,separators=(',',':'),allow_nan=False).encode('utf-8'))
    meta['meshes'].append(dict(id=name,origin=at,solid=False,layer='Detail',
                               faces=len(mesh.faces),sha256=digest(path),rooms=ids))
    print(name,len(mesh.faces),'triangles',len(ids),'addresses')


def bake(root,base,dst,revision,streets):
    require(re.fullmatch(r'[A-Z][0-9]',revision),'Two-character revision such as S1')
    require(not dst.exists() and not dst.is_symlink() and
            not any(dst.is_relative_to(folder) for folder in (root,base,HERE)),
            'Choose a fresh private output folder outside the packs and both source trees')
    require(not any((p/'.git').exists() or any(p.glob('*.uproject')) for p in dst.parents),
            'Keep private meshes outside Unreal and Git')
    pin=read(HERE/'P02.json')
    Mesh,boutiques,palette,glow=use_donor(root,pin)
    original,guide,buildings=load_base(root,base,pin)
    from starling import MAKERS,PIGMENTS,BOUNCE
    from zones import ROLES,SCENES,schedule
    from shops import room
    require(original['palette']==palette and original['glow']==glow and
            set(MAKERS)==set(boutiques)==set(SCENES),'Reconcile changed P02 identity')
    for key,p in MAKERS.items():
        require(guide['lettering'][key]['boutique']==p.name==boutiques[key][0] and
                tuple(buildings[key]['at'])==tuple(boutiques[key][1:]),'Changed identity '+key)
    bins=defaultdict(list)
    if streets:
        require((HERE/'neighbourhood.py').is_file(),'Optional neighbourhood layer required')
        from neighbourhood import choose,interior,USE
    for b in buildings.values():
        if (b['id'] in MAKERS)==streets:
            continue
        i,j=(floor(t/180) for t in b['at'])
        bins[(i,j) if streets else b['id']].append(b)
    require(len(bins)==(138 if streets else 6),'Reconcile the original cell layout')
    meta=dict(schema=1,base=pin['base_package'],base_sha256=pin['base_sha256'],
              base_pack_sha256=pin['pack_sha256'],authoring_sha256=digest(HERE/'P02.json'),
              installer_sha256=digest(HERE/'install_editor.py'),services_released=False,
              revision=revision,scope='streets' if streets else 'shops',meshes=[],
              origin_cm=original['origin_cm'],yaw=original['yaw'],
              palette=dict(palette,**PIGMENTS),glow=dict(glow,**BOUNCE))
    plan=dict(scope=meta['scope'],base=meta['base'],revision=revision,
              role_notes=USE if streets else ROLES,rooms=[])
    dst.mkdir(parents=True,exist_ok=False)
    for k,rows in sorted(bins.items()):
        batch=Mesh()
        if streets:
            i,j=k
            name=f'Rooms_{i:02}_{j+8:02}_Detail'
            centre=(i*180+90,j*180+90,0.)
        else:
            name='Maker_'+k+'_Detail'
            centre=(*rows[0]['at'],0.)
        for b in rows:
            addr=b['id']
            if streets:
                theme,roles=choose(b)
                art=interior(b,theme)
            else:
                theme,roles=MAKERS[addr].name,SCENES[addr]
                art=room(b)
            envelope(b,art)
            batch.paste(art,(*b['at'],0),b['yaw'])
            plan['rooms'].append(dict(address=addr,theme=theme,group=name,
                                      slots=schedule(b,meta,roles,case=not streets)))
        emit(dst,meta,name,batch,centre,[b['id'] for b in rows])
    plan['theme_counts']=dict(Counter(row['theme'] for row in plan['rooms']))
    write(dst/'roles.json',plan)
    meta['role_sha256']=digest(dst/'roles.json')
    meta['total_faces']=sum(m['faces'] for m in meta['meshes'])
    write(dst/'manifest.json',meta)
    print('Original display art only',len(meta['meshes']),'meshes',meta['total_faces'],'triangles')
    print('Private placement requests',sum(len(r['slots']) for r in plan['rooms']))
    print('New manifest',digest(dst/'manifest.json'))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source',type=Path,help='Read-only #191 repository root')
    cli.add_argument('base',type=Path,help='Private P02 pack with installed.json')
    cli.add_argument('out',type=Path)
    cli.add_argument('revision',help='Short, fresh, letter plus digit')
    cli.add_argument('--streets',action='store_true',help='Only the 1265 other addresses, after shops')
    args=cli.parse_args()
    bake(args.source.resolve(),args.base.resolve(),args.out.resolve(),args.revision,args.streets)

