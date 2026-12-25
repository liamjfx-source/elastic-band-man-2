"""UE 5.9. Record fitted E1 or install one small layer on its H01 copy."""
from pathlib import Path
import gzip
import hashlib
import json
import math
import os
import re
import unreal as u

HERE=Path(__file__).resolve().parent
PACK=Path(os.environ['EBM_HORIZON_PACK']).resolve()
ACTION=os.environ.get('EBM_HORIZON_ACTION','record')
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
V=u.Vector
MAKERS={'M0053','M0628','M0446','M0823','M1011','M1204'}


def need(ok,why):
    if not ok:
        raise RuntimeError('Meridian Horizon | '+why)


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



def world(at):
    x,y,z=at
    x0,y0,z0=meta['origin_cm']
    a=math.radians(meta['yaw'])
    return V(x0+100*(math.cos(a)*x-math.sin(a)*y),
             y0+100*(math.sin(a)*x+math.cos(a)*y),z0+100*z)


def same_transform(actor,at):
    p,q=actor.get_actor_location(),world(at)
    s,r=actor.get_actor_scale3d(),actor.get_actor_rotation()
    return (math.dist([p.x,p.y,p.z],[q.x,q.y,q.z])<.55 and
            abs((r.yaw-meta['yaw']+180.)%360.-180.)<.005 and abs(r.pitch)+abs(r.roll)<.005 and
            max(abs(v-1) for v in (s.x,s.y,s.z))<.0001)


LANTERN='/Game/Generated/MeridianMarquee/E1/Materials/M_Marquee_Lantern'
ART={'DawnLoom','CloudKoi','PearlCascade'}


def history():
    need(level_hash(source)==source_sha and level_hash(pin['f2'])==pin['f2_sha256'],
         'original E1 or F2 has changed')


def positioned(actor,key,origin,root,solid):
    part=actor.get_component_by_class(u.StaticMeshComponent)
    sm=part.get_editor_property('static_mesh') if part else None
    need(sm and sm.get_path_name()==root+'/SM_'+key+'.SM_'+key and same_transform(actor,origin)
         and actor.get_actor_enable_collision()==solid and
         str(part.get_collision_profile_name())==('BlockAll' if solid else 'NoCollision'),
         'changed support or exterior mesh '+key)
    if not solid:
        need(part.get_material(0) and part.get_material(0).get_path_name()==LANTERN+'.M_Marquee_Lantern'
             and 'ebm_night=public.meridianfuture' in {str(t) for t in part.get_editor_property('component_tags')},
             'changed street material '+key)


def inventory(added=False):
    actors=A.get_all_level_actors()
    sources=set()
    cells=set()
    shops=set()
    new=set()
    roads={'Road':0,'Cycle':0}
    assets={'Road':'M_MeridianSmartAsphalt','Cycle':'M_MeridianCycleAsphalt'}
    owners=lamps=fixtures=rooms=retired=0
    support_prefix='Sky Meridian | '
    marquee_prefix='Meridian Marquee | '
    horizon_prefix='Meridian Horizon | '
    for actor in actors:
        tags={str(t) for t in actor.get_editor_property('tags')}
        name=actor.get_actor_label()
        if 'EBM_MERIDIAN_FUTURE' in tags:
            owners+=1
            key=name.removeprefix(support_prefix)
            if key in meta['owners']:
                need(key not in sources and 'EBM_FUTURE_STRUCTURE' in tags,'repeated mounting group')
                positioned(actor,key,meta['owners'][key],'/Game/Generated/MeridianFuture/P02/Structure',True)
                sources.add(key)
        if 'EBM_FUTURE_BEAMS' in tags:
            need(len(actor.get_editor_property('mounts_cm'))==8082,'changed light mount set')
            lamps+=1
        if 'EBM_MERIDIAN_2526' in tags:
            if name.startswith('Meridian | Block_'):
                need(not actor.get_actor_enable_collision(),'old block enabled')
                retired+=1
            for kind,mat in assets.items():
                if 'EBM_MERIDIAN_'+kind.upper() not in tags:continue
                comp=actor.get_component_by_class(u.StaticMeshComponent)
                assigned=comp.get_material(0) if comp else None
                need(assigned and assigned.get_path_name()=='/Game/Generated/Meridian/ExteriorRoadE01/'+mat+'.'+mat
                     and str(comp.get_collision_profile_name())=='BlockAll','changed E1 road '+name)
                roads[kind]+=1
        if 'EBM_MARQUEE' in tags:
            key=name.removeprefix(marquee_prefix)
            need(key in meta['art_origins'] and key not in cells and
                 {'EBM_MARQUEE_E1','EBM_MARQUEE_CELL_'+key}<=tags,'original E1 cell '+name)
            positioned(actor,key,meta['art_origins'][key],'/Game/Generated/MeridianMarquee/E1/Detail',False)
            cells.add(key)
        if 'EBM_INTERIOR_MAKER' in tags:
            ids=[x for x in MAKERS if 'EBM_MAKER_'+x in tags]
            need(len(ids)==1 and ids[0] not in shops,'shop owner')
            shops.add(ids[0])
        if 'EBM_INTERIOR_STREET' in tags:rooms+=1
        if 'EBM_INTERIOR_FURNITURE' in tags:
            need(actor.count_blocker_instances()==1736,'fixture count')
            fixtures+=1
        if any(t.startswith('EBM_HORIZON_') for t in tags):
            key=name.removeprefix(horizon_prefix)
            need(added and key in ART and key not in new and
                 {'EBM_HORIZON_H01','EBM_HORIZON_'+key}<=tags,'Horizon identity')
            positioned(actor,key,groups[key]['origin'],asset_root+'/Detail',False)
            new.add(key)
        need(actor.get_class().get_path_name() not in
             ('/Script/ElasticBandManV2.EBMMeridianCity','/Script/ElasticBandManV2.EBMPulseStops'),
             'visual-only E1 required')
    need((owners,lamps,fixtures,rooms,retired)==(964,1,1,138,112) and shops==MAKERS
         and roads=={'Road':24,'Cycle':1} and sources==set(meta['owners']) and len(sources)==4
         and cells==set(meta['art_origins']) and len(cells)==23 and new==(ART if added else set())
         and len(actors)==10884+len(new),'incomplete fitted city')
    return dict(actors=len(actors)-len(new),owners=owners,lights=lamps,rooms=rooms,fixtures=fixtures,
                makers=sorted(shops),roads=roads,sources=sorted(sources),marquee=sorted(cells))


def validate():
    need(meta['schema']==1 and meta['revision']=='H01' and source.endswith('_P02_S1_E1')
         and dest==source[:-6]+'_H01' and len(dest)<260 and source!=dest
         and all(meta[k]==pin[k] for k in ('new_map','source','source_sha256','origin_cm','yaw'))
         and meta['services_changed'] is False and meta['collision_changed'] is False,
         'unexpected map or scope')
    need(set(meta['authoring'])=={'Sites.json','horizon.py','bake.py','install_editor.py',
                                  'H01_native.patch','H01_exposure.patch'}
         and all(sha(HERE/f)==h for f,h in meta['authoring'].items())
         and sha(PACK/'contacts.json')==meta['contacts_sha256'] and len(read(PACK/'contacts.json'))==12,
         'use the matching authoring files and supports')
    need(set(groups)==ART and len(meta['meshes'])==3 and E.does_asset_exist(LANTERN)
         and hasattr(u,'GeometryScriptSimpleMeshBuffers') and hasattr(u,'GeometryScript_NewAssetUtils'),
         'expected E1 Lantern material and Geometry Script')
    for row in pin['sites']:
        g=groups[row['id']]
        need(g['solid'] is False and g['faces']>0 and g['origin']==row['origin']
             and sha(PACK/(g['id']+'.json.gz'))==g['sha256'],'unexpected artwork '+row['id'])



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
         os.environ.get('EBM_HORIZON_REVIEWED_SHA256','').lower()==source_sha,
         'record and review the fitted E1 first')
    need(not E.does_asset_exist(dest) and not E.does_directory_exist(asset_root)
         and not (PACK/'installed.json').exists(),'H01 already exists, preserve the candidate')
    mat=E.load_asset(LANTERN)
    need(mat,'Lantern unavailable')
    clone=E.duplicate_asset(source,dest)
    need(clone and E.save_loaded_asset(clone,False) and L.load_level(dest) and package()==dest,
         'failed to open H01 duplicate')
    need(inventory()==survey['inventory'],'copied inventory changed')
    additions={}
    for g in meta['meshes']:
        key=g['id']
        sm=create(g,mat)
        pos=world(g['origin'])
        actor=A.spawn_actor_from_class(u.StaticMeshActor,pos,u.Rotator(yaw=meta['yaw']))
        need(actor and actor.get_outer().get_outer()==W.get_editor_world(),'unexpected sublevel '+key)
        actor.set_actor_label('Meridian Horizon | '+key)
        actor.set_folder_path('Meridian 2526/Horizon/H01')
        tags=['EBM_HORIZON_H01','EBM_HORIZON_'+key]
        actor.set_editor_property('tags',[u.Name(t) for t in tags])
        part=actor.get_component_by_class(u.StaticMeshComponent)
        part.set_static_mesh(sm)
        part.set_editor_property('use_default_collision',False)
        part.set_collision_profile_name(u.Name('NoCollision'))
        actor.set_actor_enable_collision(False)
        part.set_editor_property('cast_shadow',False)
        part.set_editor_property('component_tags',[u.Name('ebm_night=public.meridianfuture')])
        additions[key]=sm.get_path_name()
    need(package()==dest and inventory(True)==survey['inventory'],'H01 inventory')
    need(L.save_current_level(),'H01 save')
    history()
    save(PACK/'installed.json',dict(survey,new_map_sha256=level_hash(dest),new_assets=additions,
                                    services_changed=False,collision_changed=False))
    u.log('MERIDIAN_HORIZON '+dest+' groups=3')


need(not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
     'close PIE and open clean E1')
pin=read(HERE/'Sites.json')
meta=read(PACK/'manifest.json')
groups={g['id']:g for g in meta['meshes']}
source,source_sha,dest=pin['source'],pin['source_sha256'],pin['new_map']
asset_root='/Game/Generated/MeridianHorizon/H01'
need(package()==source,'open the fitted E1 source')
validate()
history()
current=dict(source=source,source_sha256=source_sha,new_map=dest,
             pack_sha256=sha(PACK/'manifest.json'),inventory=inventory())
if ACTION=='record':
    save(PACK/'survey.json',current)
    u.log('MERIDIAN_HORIZON_RECORD '+source_sha+' -> '+dest)
elif ACTION=='install':
    install(current)
else:
    raise ValueError('Use record or install')

