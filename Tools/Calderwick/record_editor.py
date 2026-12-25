"""Read the final saved candidate after Dot's placement and activation.

Only writes private evidence beside the import receipt. No level editing.
Use EBM_CALDERWICK_PACK and optionally EBM_CALDERWICK_RECORD (default R01).
"""
from collections import Counter
from pathlib import Path
import hashlib
import json
import math
import os
import re

import unreal as u

def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))

def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1048576),b''):h.update(block)
    return h.hexdigest()

def write(path,obj):
    with path.open('x',encoding='utf8') as f:
        json.dump(obj,f,indent=2,ensure_ascii=False,allow_nan=False)
        f.write('\n')

def record():
    pack=Path(os.environ['EBM_CALDERWICK_PACK']).resolve()
    run=os.environ.get('EBM_CALDERWICK_RECORD','R01')
    work=pack.parent
    manifest=read(pack/'manifest.json')
    rev=manifest['revision']
    if not all(re.fullmatch('[A-Za-z0-9_]{2,22}',x) for x in (rev,run)):
        raise ValueError('Invalid record name')
    dest=work/('placed_'+rev+'_'+run+'.json')
    review=work/('review_'+rev+'_'+run+'.json')
    if dest.exists() or review.exists():raise FileExistsError('Use a fresh EBM_CALDERWICK_RECORD value')
    origin=manifest['origin_cm']
    yaw=manifest['yaw']
    c,s=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
    editor=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    actors=u.get_editor_subsystem(u.EditorActorSubsystem)
    if editor.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError('Open the saved final copy outside PIE')
    current=editor.get_editor_world().get_path_name().split('.')[0]
    base=work/('import_'+rev+'.json')
    initial=read(base)
    source='/Game/Maps/WoodlandScenery/Calderwick/AssetShowroomHostileCity_Calderwick_'+rev
    if initial['new_map']!=source or digest(pack/'manifest.json')!=initial['manifest_sha256']:
        raise ValueError('Staging receipt does not match the authoring manifest')
    if initial['source_sha256']!=manifest['source_sha256'] or digest(root/(manifest['source'][6:]+'.umap'))!=initial['source_sha256']:
        raise ValueError('Donor mismatch')
    lineage={base.name:digest(base)}
    if initial['geometry_only']:
        file=work/('services_'+rev+'.json')
        services=read(file)
        if (services['geometry']!=source or services['new_map']!=source+'_Services' or
            digest(root/(source[6:]+'.umap'))!=initial['new_map_sha256']):
            raise ValueError('Unresolved geometry-only lineage')
        lineage[file.name]=digest(file)
        source=services['new_map']
    if current!=source:raise ValueError('Load the exact final package for this import')
    def confirm(a,pos):
        x,y,z=pos
        target=[origin[0]+100*(x*c-y*s),origin[1]+100*(x*s+y*c),origin[2]+z*100]
        p=a.get_actor_location();r=a.get_actor_rotation();size=a.get_actor_scale3d()
        if (math.dist(target,[p.x,p.y,p.z])>.25 or abs((r.yaw-yaw+180)%360-180)>.01 or
            abs(r.pitch)+abs(r.roll)>.01 or math.dist([size.x,size.y,size.z],[1,1,1])>.0002):
            raise ValueError('Placement changed at '+a.get_actor_label())
    mesh_root='/Game/Generated/Calderwick/'+rev+'/'
    def object_path(m):
        name='SM_'+m['name']
        return mesh_root+m['kind']+'/'+name+'.'+name
    expected={object_path(m):m for m in manifest['meshes'] if m['kind']!='Part'}
    actual=Counter()
    hosts=[]
    pin_labels=[]
    for a in actors.get_all_level_actors():
        tags={str(t) for t in a.get_editor_property('tags')}
        if 'EBM_CALDERWICK_WORLD' not in tags:continue
        if a.get_class().get_name()=='EBMCalderwick':
            hosts.append(a)
            continue
        if 'EBM_MAP_LANDMARK' in tags:
            for label,point,kind in manifest['landmarks']:
                if 'EBM_MAP_LABEL='+label in tags and 'EBM_MAP_CATEGORY='+kind in tags:
                    confirm(a,point)
                    pin_labels.append(label)
            continue
        if not isinstance(a,u.StaticMeshActor):continue
        sm=a.get_component_by_class(u.StaticMeshComponent).get_editor_property('static_mesh')
        item=expected.pop(sm.get_path_name(),None) if sm else None
        if not item or 'EBM_CALDERWICK_'+item['kind'].upper() not in tags:
            raise ValueError('Missing, duplicate or unexpected district geometry')
        confirm(a,item['origin'])
        actual[item['kind']]+=1
    if expected or dict(actual)!=initial['mesh_groups'] or len(hosts)!=1:
        raise ValueError('Missing mesh groups or host')
    if sorted(pin_labels)!=sorted(p[0] for p in manifest['landmarks']):
        raise ValueError('Unexpected landmark set')
    host=hosts[0]
    confirm(host,[0,0,0])
    if json.loads(host.get_editor_property('district_data'))!=manifest['service']:
        raise ValueError('Service data differs from the staged world')
    rigs={m['name']:object_path(m) for m in manifest['meshes'] if m['kind']=='Part'}
    names=host.get_editor_property('part_names')
    parts=host.get_editor_property('parts')
    if len(names)!=len(parts) or len(names)!=len(rigs) or dict(zip(names,[m.get_path_name() for m in parts]))!=rigs:
        raise ValueError('Different service rig')
    receipt=dict(schema=1,new_map=current,new_map_sha256=digest(root/(current[6:]+'.umap')),
        manifest_sha256=digest(pack/'manifest.json'),atlas_sha256=digest(pack/'atlas_cm.json'),
        source_sha256=manifest['source_sha256'],mesh_groups=dict(actual),pins=len(pin_labels),
        host_enabled=bool(host.get_editor_property('district_enabled')),lineage=lineage)
    write(dest,receipt)
    write(review,dict(schema=1,receipt_sha256=digest(dest),new_map=current,new_map_sha256=receipt['new_map_sha256'],
                      reviewer='',persistent_world_checked=False,geometry_verified=False,
                      runtime_zermatt_clear=False,meridian_retained=False,services_verified=False))
    u.log('Recorded the current Calderwick placement. Native sign-off remains separate.')

if __name__=='__main__':record()
