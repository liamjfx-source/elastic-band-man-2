"""UE 5.9. Append new display art only on a fresh private P02 child.

EBM_INTERIOR_PACK = new art pack. EBM_INTERIOR_ACTION = record (default)
or install. For the streets pass point EBM_INTERIOR_SHOPS at the accepted
six-shop pack. Never edits the original P02 assets or a furniture pack.
"""
from pathlib import Path
import gzip
import hashlib
import json
import math
import os
import re
import unreal as u

HERE=Path(__file__).resolve().parent
PACK=Path(os.environ['EBM_INTERIOR_PACK']).resolve()
ACTION=os.environ.get('EBM_INTERIOR_ACTION','record')
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
V=u.Vector
PARENT='/Game/Generated/MeridianFuture/P02/Materials/M_Future_Detail'
MAKERS={'M0053','M0628','M0446','M0823','M1011','M1204'}


def need(ok,why):
    if not ok:
        raise RuntimeError('Meridian interiors | '+why)


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def save(path,d):
    with path.open('x',encoding='utf8') as f:
        json.dump(d,f,ensure_ascii=False,allow_nan=False,indent=2)


def sha(path):
    file=str(path.resolve())
    prefix=chr(92)*2+'?'+chr(92)
    if os.name=='nt' and len(file)>=240 and not file.startswith(prefix):
        file=prefix+file
    h=hashlib.sha256()
    with open(file,'rb') as f:
        for block in iter(lambda:f.read(1<<20),b''):
            h.update(block)
    return h.hexdigest()


def package():
    return W.get_editor_world().get_path_name().split('.')[0]


def level_hash(name):
    need(re.fullmatch('/Game/[A-Za-z0-9_/]+',name),'bad map path')
    return sha(ROOT/(name[6:]+'.umap'))


def record_inventory():
    original=lights=retired=0
    shops=set()
    actors=A.get_all_level_actors()
    for actor in actors:
        tags={str(t) for t in actor.get_editor_property('tags')}
        if 'EBM_MERIDIAN_FUTURE' in tags:
            original+=1
            lights+=int('EBM_FUTURE_BEAMS' in tags)
        if 'EBM_MERIDIAN_2526' in tags and actor.get_actor_label().startswith('Meridian | Block_'):
            need(not actor.get_actor_enable_collision(),'active old block')
            retired+=1
        need('EBM_INTERIOR_STREET' not in tags,'street layer already exists')
        if 'EBM_INTERIOR_MAKER' in tags:
            labels=[k for k in MAKERS if 'EBM_MAKER_'+k in tags]
            need(len(labels)==1 and labels[0] not in shops,'unexpected shop owner')
            shops.add(labels[0])
        need(actor.get_class().get_path_name() not in
             ('/Script/ElasticBandManV2.EBMMeridianCity','/Script/ElasticBandManV2.EBMPulseStops'),
             'requires the original visual preview')
    need((original,lights,retired)==(964,1,112),'P02 or sky lighting inventory changed')
    need(shops==(MAKERS if streets else set()),'wrong stage or duplicate shops')
    return dict(original=original,light_owners=lights,retired=retired,
                shops=sorted(shops),actors=len(actors))


def inventory():
    need(package()==source and level_hash(source)==source_sha,'wrong or changed source level')
    return dict(source=source,source_sha256=source_sha,pack_sha256=sha(PACK/'manifest.json'),
                new_map=dest,scope=meta['scope'],revision=rev,inventory=record_inventory())


def validate_pack():
    need(meta.get('services_released') is False and meta['base']==pin['base_package'] and
         meta['base_sha256']==pin['base_sha256'] and meta['base_pack_sha256']==pin['pack_sha256'] and
         sha(HERE/'P02.json')==meta['authoring_sha256'] and
         sha(HERE/'install_editor.py')==meta['installer_sha256'] and
         sha(PACK/'roles.json')==meta['role_sha256'],'use the original matching source and output')
    keys=set()
    doors=set()
    for g in meta['meshes']:
        key=g['id']
        pattern=r'Rooms_[0-9]{2}_[0-9]{2}_Detail' if streets else r'Maker_M[0-9]{4}_Detail'
        need(re.fullmatch(pattern,key) and key not in keys and g['solid'] is False and
             g['layer']=='Detail' and g['faces']>0 and len(g['origin'])==3 and
             all(math.isfinite(v) for v in g['origin']) and
             sha(PACK/(key+'.json.gz'))==g['sha256'],'unexpected art group '+key)
        keys.add(key)
        if not streets:
            need(g['rooms']==[key.split('_')[1]],'wrong shop group')
        need(g['rooms'],'empty street group')
        for k in g['rooms']:
            need(re.fullmatch(r'M\d{4}',k) and k not in doors,'duplicate address')
            doors.add(k)
    if streets:
        need(len(keys)==138 and len(doors)==1265 and not MAKERS.intersection(doors),'street coverage')
    else:
        need(len(keys)==6 and doors==MAKERS,'shop coverage')
    need(E.does_asset_exist(PARENT) and hasattr(u,'GeometryScriptSimpleMeshBuffers') and
         hasattr(u,'GeometryScript_NewAssetUtils'),'requires the P02 Detail material and Geometry Script')


def create(g,mat):
    key=g['id']
    with gzip.open(PACK/(key+'.json.gz'),'rt',encoding='utf-8') as f:
        data=json.load(f)
    def channel(c):
        a=c/255.
        return a/12.92 if a<=.04045 else ((a+.055)/1.055)**2.4
    colours=[u.LinearColor(*[channel(c) for c in bytes.fromhex(meta['palette'][name])],
                           meta['glow'].get(name,0.)) for name in data['palette']]
    pts=data['vertices']
    b=u.GeometryScriptSimpleMeshBuffers()
    b.set_editor_property('vertices',[V(100*p[0],100*p[1],100*p[2]) for p in pts])
    b.set_editor_property('uv0',[u.Vector2D(p[4],p[5]) for p in pts])
    b.set_editor_property('vertex_colors',[colours[p[3]] for p in pts])
    b.set_editor_property('triangles',[u.IntVector(i,k,j) for i,j,k in data['triangles']])
    dm=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,b)
    need(dm.get_triangle_count()==g['faces'],'missing faces '+key)
    options=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    options.set_editor_property('enable_recompute_normals',True)
    options.set_editor_property('enable_recompute_tangents',True)
    options.set_editor_property('enable_collision',False)
    path=asset_root+'/Detail/SM_'+key
    sm,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,options)
    need(sm,'mesh '+key)
    sm.set_material(0,mat)
    need(E.save_loaded_asset(sm,False),'save '+key)
    return sm


def install(survey):
    need(read(PACK/'survey.json')==survey and
         os.environ.get('EBM_INTERIOR_REVIEWED_SHA256','').lower()==survey['source_sha256'],
         'record and review this exact level and pack first')
    need(not E.does_asset_exist(dest) and not E.does_directory_exist(asset_root) and
         not (PACK/'installed.json').exists(),'choose a fresh revision and pack')
    clone=E.duplicate_asset(source,dest)
    need(clone and E.save_loaded_asset(clone,False) and L.load_level(dest) and package()==dest,
         'could not open a fresh child')
    need(record_inventory()==survey['inventory'],'duplicate inventory changed')
    mat=E.load_asset(PARENT)
    need(mat,'missing original light material')
    angle=math.radians(meta['yaw'])
    co,si=math.cos(angle),math.sin(angle)
    x0,y0,z0=meta['origin_cm']
    additions={}
    for g in meta['meshes']:
        key=g['id']
        sm=create(g,mat)
        x,y,z=g['origin']
        pos=V(x0+100*(co*x-si*y),y0+100*(si*x+co*y),z0+100*z)
        actor=A.spawn_actor_from_class(u.StaticMeshActor,pos,u.Rotator(yaw=meta['yaw']))
        need(actor and actor.get_outer().get_outer()==W.get_editor_world(),'unexpected sublevel '+key)
        actor.set_actor_label('Meridian interiors | '+key)
        actor.set_folder_path('Meridian 2526/Interiors/'+rev)
        tags=['EBM_INTERIOR_STREET'] if streets else ['EBM_INTERIOR_MAKER','EBM_MAKER_'+g['rooms'][0]]
        actor.set_editor_property('tags',[u.Name(t) for t in tags])
        part=actor.get_component_by_class(u.StaticMeshComponent)
        part.set_static_mesh(sm)
        part.set_editor_property('use_default_collision',False)
        part.set_collision_profile_name(u.Name('NoCollision'))
        actor.set_actor_enable_collision(False)
        part.set_editor_property('cast_shadow',False)
        part.set_editor_property('component_tags',[u.Name('ebm_night=public.meridianfuture')])
        additions[key]=sm.get_path_name()
    need(package()==dest and len(A.get_all_level_actors())==survey['inventory']['actors']+len(additions),
         'child actor count')
    need(L.save_current_level() and level_hash(source)==source_sha and
         level_hash(pin['base_package'])==pin['base_sha256'],'map save or source hash')
    save(PACK/'installed.json',dict(survey,new_map_sha256=level_hash(dest),new_assets=additions,
                                    services_changed=False,collision_changed=False))
    u.log('MERIDIAN_INTERIORS '+dest+' new groups='+str(len(additions)))


need(not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
     'close PIE and open only the clean donor')
pin=read(HERE/'P02.json')
meta=read(PACK/'manifest.json')
rev=meta['revision']
need(meta['schema']==1 and meta['scope'] in ('shops','streets') and re.fullmatch('[A-Z][0-9]',rev),
     'unexpected interior manifest')
streets=meta['scope']=='streets'
source,source_sha=pin['base_package'],pin['base_sha256']
if streets:
    earlier=Path(os.environ['EBM_INTERIOR_SHOPS']).resolve()
    prev=read(earlier/'installed.json')
    need(prev['scope']=='shops' and prev['source']==source and prev['source_sha256']==source_sha and
         prev['services_changed'] is False and prev['collision_changed'] is False and
         re.fullmatch('[A-Z][0-9]',prev['revision']) and prev['new_map']==source+'_'+prev['revision'] and
         prev['pack_sha256']==sha(earlier/'manifest.json') and len(prev['new_assets'])==6 and
         level_hash(source)==source_sha,'expected the preserved shop child and base')
    source,source_sha=prev['new_map'],prev['new_map_sha256']
dest=source+'_'+rev
asset_root='/Game/Generated/MeridianInteriors/'+rev
need(len(dest)<260 and '/WoodlandScenery/' in dest,'child package length or connected-world identity')
validate_pack()
current=inventory()
if ACTION=='record':
    save(PACK/'survey.json',current)
    u.log('MERIDIAN_INTERIORS_RECORD '+source+' '+source_sha+' -> '+dest)
elif ACTION=='install':
    install(current)
else:
    raise ValueError('Use record or install')

