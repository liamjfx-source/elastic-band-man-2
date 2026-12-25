"""UE 5.9. Append the street layer to a copy of the approved F2 level.

Use EBM_MARQUEE_PACK and EBM_MARQUEE_ACTION=record, then install on
the same F2 source. An optional surface-receipt records a later #197 finish.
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
PACK=Path(os.environ['EBM_MARQUEE_PACK']).resolve()
ACTION=os.environ.get('EBM_MARQUEE_ACTION','record')
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
V=u.Vector
MAKERS={'M0053','M0628','M0446','M0823','M1011','M1204'}


def need(ok,why):
    if not ok:
        raise RuntimeError('Meridian Marquee | '+why)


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


def history():
    for suffix,expected in pin['history'].items():
        need(level_hash(pin['base_package']+suffix)==expected,'changed predecessor '+suffix)


def surfaces(actors,finish):
    """Resolve the accepted component slots without touching the mesh assets."""
    original='/Game/Generated/Meridian/'+meta['old_revision']
    old=original+'/Materials/M_Meridian_Asphalt.M_Meridian_Asphalt'
    expected_pbr={'Road':'M_MeridianSmartAsphalt','Cycle':'M_MeridianCycleAsphalt'}
    result={}
    public={}
    counts={'Road':0,'Cycle':0}
    for actor in actors:
        tags={str(t) for t in actor.get_editor_property('tags')}
        if 'EBM_MERIDIAN_2526' not in tags:continue
        for kind in counts:
            if 'EBM_MERIDIAN_'+kind.upper() not in tags:continue
            part=actor.get_component_by_class(u.StaticMeshComponent)
            mesh=part.get_editor_property('static_mesh') if part else None
            need(mesh and part.get_num_materials()==1 and isinstance(actor,u.StaticMeshActor),
                 'changed road component')
            name=actor.get_actor_label()
            need(name.startswith('Meridian | ') and name not in result,'unknown road label '+name)
            key=name[len('Meridian | '):]
            sm=original+'/'+kind+'/SM_'+key+'.SM_'+key
            need(mesh.get_path_name()==sm,'changed original road mesh '+key)
            is_public=kind=='Road' and key.startswith('Public_')
            if is_public:
                need(key in meta['public_roads'] and 'Meridian_Landable' in tags and
                     actor.get_actor_enable_collision() and same_transform(actor,meta['public_roads'][key])
                     and actor.get_outer().get_outer()==W.get_editor_world(),'changed city road '+key)
                public[key]=part
            want=old
            if finish=='mineral' and is_public:
                want=asset_root+'/Materials/M_Marquee_Surface.M_Marquee_Surface'
            elif finish=='pbr':
                label=expected_pbr[kind]
                want='/Game/Generated/Meridian/ExteriorRoadE01/'+label+'.'+label
            actual=part.get_material(0)
            need(actual and actual.get_path_name()==want,'unexpected road finish '+name)
            need(mesh.get_material(0) and mesh.get_material(0).get_path_name()==old,
                 'source asphalt asset was changed '+name)
            result[name]=dict(mesh=sm,profile=str(part.get_collision_profile_name()),
                              enabled=actor.get_actor_enable_collision(),tags=sorted(tags))
            counts[kind]+=1
    need(counts=={'Road':24,'Cycle':1} and set(public)==set(meta['public_roads']),
         'expected the exact M02 road and approach inventory')
    return result,public


def record_inventory(added=False,finish='preserve'):
    original=lights=retired=streets=furniture=0
    shops=set()
    actors=A.get_all_level_actors()
    groups={g['id']:g for g in meta['meshes']}
    found=set()
    for actor in actors:
        tags={str(t) for t in actor.get_editor_property('tags')}
        if 'EBM_MERIDIAN_FUTURE' in tags:
            original+=1
            lights+=int('EBM_FUTURE_BEAMS' in tags)
        if 'EBM_MERIDIAN_2526' in tags and actor.get_actor_label().startswith('Meridian | Block_'):
            need(not actor.get_actor_enable_collision(),'active old block')
            retired+=1
        if 'EBM_INTERIOR_STREET' in tags:streets+=1
        if 'EBM_INTERIOR_MAKER' in tags:
            labels=[k for k in MAKERS if 'EBM_MAKER_'+k in tags]
            need(len(labels)==1 and labels[0] not in shops,'unexpected shop owner')
            shops.add(labels[0])
        if 'EBM_INTERIOR_FURNITURE' in tags:
            furniture+=1
            need(actor.count_blocker_instances()==1736,'changed furniture instance inventory')
        need(actor.get_class().get_path_name() not in
             ('/Script/ElasticBandManV2.EBMMeridianCity','/Script/ElasticBandManV2.EBMPulseStops'),
             'requires the original visual preview')
        if any(t.startswith('EBM_MARQUEE') for t in tags):
            need(added and 'EBM_MARQUEE' in tags and 'EBM_MARQUEE_'+rev in tags,'existing street art')
            ids=[k for k in groups if 'EBM_MARQUEE_CELL_'+k in tags]
            need(len(ids)==1 and ids[0] not in found,'unexpected artwork owner')
            key=ids[0]
            part=actor.get_component_by_class(u.StaticMeshComponent)
            sm=part.get_editor_property('static_mesh') if part else None
            need(sm and sm.get_path_name()==asset_root+'/Detail/SM_'+key+'.SM_'+key
                 and same_transform(actor,groups[key]['origin']) and not actor.get_actor_enable_collision()
                 and str(part.get_collision_profile_name())=='NoCollision'
                 and 'ebm_night=public.meridianfuture' in {str(t) for t in part.get_editor_property('component_tags')},
                 'changed artwork '+key)
            found.add(key)
    need((original,lights,retired)==(964,1,112),'P02 or sky lighting inventory changed')
    need(shops==MAKERS and streets==138 and furniture==1,'unexpected F2 interior inventory')
    need(found==(set(groups) if added else set()) and len(actors)==10861+len(found),
         'partly loaded world or unexpected additions')
    roads,_=surfaces(actors,finish)
    return dict(original=original,light_owners=lights,retired=retired,shops=sorted(shops),
                streets=streets,furniture=furniture,actors=len(actors)-len(found),roads=roads)


def inventory():
    need(package()==source,'open the approved F2 source')
    history()
    return dict(source=source,source_sha256=source_sha,pack_sha256=sha(PACK/'manifest.json'),
                new_map=dest,scope=meta['scope'],revision=rev,surface=meta['surface'],
                inventory=record_inventory())


def validate_pack():
    need(meta['schema']==1 and meta['scope']=='exterior' and rev in ('E1','E2')
         and meta['extent'] in ('boulevard','city') and meta['surface'] in ('preserve','mineral')
         and meta['source']==source and meta['source_sha256']==source_sha and meta['new_map']==dest
         and meta['services_released'] is False and meta['base_pack_sha256']==pin['pack_sha256']
         and meta['old_revision']=='EastReachesM02' and len(dest)<260 and '/WoodlandScenery/' in dest,
         'unexpected exterior manifest')
    need(set(meta['authoring'])=={'F2.json','Frontages.json','bake.py','install_editor.py',
         'marquee_materials.py','festival.py','frontages.py','prism.py','streetscape.py'}
         and all(sha(HERE/f)==h for f,h in meta['authoring'].items())
         and sha(PACK/'anchors.json')==meta['anchors_sha256']
         and sha(PACK/'native_atlas.patch')==meta['atlas_sha256'],'changed source or output')
    keys=set()
    fronts=set()
    for g in meta['meshes']:
        key=g['id']
        need(re.fullmatch(r'Marquee_0[0-5]_0[2-7]',key) and key not in keys and g['solid'] is False
             and g['layer']=='Detail' and g['faces']>0 and len(g['origin'])==3 and
             all(math.isfinite(v) for v in g['origin']) and sha(PACK/(key+'.json.gz'))==g['sha256'],
             'unexpected art group '+key)
        keys.add(key)
        for address in g['frontages']:
            need(address not in fronts,'duplicate address '+address)
            fronts.add(address)
    schedule=read(HERE/'Frontages.json')
    sites=schedule['boulevard']+(schedule['extension'] if meta['extent']=='city' else [])
    need(0<len(keys)<=36 and fronts=={r['id'] for r in sites} and MAKERS<=fronts,
         'incomplete street art pack')
    need(hasattr(u,'GeometryScriptSimpleMeshBuffers') and hasattr(u,'GeometryScript_NewAssetUtils'),
         'requires Geometry Script')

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
         os.environ.get('EBM_MARQUEE_REVIEWED_SHA256','').lower()==survey['source_sha256'],
         'record and review this exact level and pack first')
    need(not E.does_asset_exist(dest) and not E.does_directory_exist(asset_root) and
         not (PACK/'installed.json').exists(),'choose a fresh revision and pack')
    clone=E.duplicate_asset(source,dest)
    need(clone and E.save_loaded_asset(clone,False) and L.load_level(dest) and package()==dest,
         'could not open a fresh child')
    need(record_inventory()==survey['inventory'],'duplicate inventory changed')
    # Only the new level is open. No in-place edits to any inherited asset.
    namespace={'__name__':'meridian_marquee_private_materials'}
    script=HERE/'marquee_materials.py'
    exec(compile(script.read_bytes(),str(script),'exec'),namespace)
    mat=namespace['create']('Lantern',asset_root+'/Materials',meta['still'])
    if meta['surface']=='mineral':
        # Texture-free fallback only. The normal E1 path leaves all 25
        # original slots available to the separate native #197 PBR finish.
        road=namespace['create']('Surface',asset_root+'/Materials')
        _,public=surfaces(A.get_all_level_actors(),'preserve')
        for part in public.values():
            part.set_material(0,road)
    additions={}
    for g in meta['meshes']:
        key=g['id']
        sm=create(g,mat)
        pos=world(g['origin'])
        actor=A.spawn_actor_from_class(u.StaticMeshActor,pos,u.Rotator(yaw=meta['yaw']))
        need(actor and actor.get_outer().get_outer()==W.get_editor_world(),'unexpected sublevel '+key)
        actor.set_actor_label('Meridian Marquee | '+key)
        actor.set_folder_path('Meridian 2526/Marquee/'+rev)
        tags=['EBM_MARQUEE','EBM_MARQUEE_'+rev,'EBM_MARQUEE_CELL_'+key]
        actor.set_editor_property('tags',[u.Name(t) for t in tags])
        part=actor.get_component_by_class(u.StaticMeshComponent)
        part.set_static_mesh(sm)
        part.set_editor_property('use_default_collision',False)
        part.set_collision_profile_name(u.Name('NoCollision'))
        actor.set_actor_enable_collision(False)
        part.set_editor_property('cast_shadow',False)
        part.set_editor_property('component_tags',[u.Name('ebm_night=public.meridianfuture')])
        additions[key]=sm.get_path_name()
    need(package()==dest and record_inventory(True,meta['surface'])==survey['inventory'],
         'unexpected changes to the copied level')
    need(L.save_current_level(),'child save refused')
    history()
    save(PACK/'installed.json',dict(survey,new_map_sha256=level_hash(dest),new_assets=additions,
                                    counts=meta['counts'],services_changed=False,collision_changed=False))
    u.log('MERIDIAN_MARQUEE '+dest+' groups='+str(len(additions))+' surface='+meta['surface'])


def receipt():
    # A local, read-only follow-up for Dot's separate #197 component pass.
    # Keep the pre-surface inventory and hash rather than overwriting them.
    previous=read(PACK/'installed.json')
    need(package()==dest and rev=='E1' and meta['surface']=='preserve' and previous['new_map']==dest
         and previous['source_sha256']==source_sha and previous['pack_sha256']==sha(PACK/'manifest.json')
         and previous['surface']=='preserve','requires the installed E1 with original slots')
    history()
    need(previous['inventory']==record_inventory(True,'pbr'),'inventory or road state changed')
    current=level_hash(dest)
    need(current!=previous['new_map_sha256'],'save the finished E1 before recording')
    save(PACK/'surface.json',dict(new_map=dest,new_map_sha256=current,source_sha256=source_sha,
                                  before_surface_sha256=previous['new_map_sha256'],
                                  installed_sha256=sha(PACK/'installed.json'),finish='PBR E01',
                                  roads=24,cycle=1))
    u.log('MERIDIAN_MARQUEE_PBR '+dest+' '+current)


need(not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
     'close PIE and use only a clean level')
pin=read(HERE/'F2.json')
meta=read(PACK/'manifest.json')
rev=meta['revision']
source=pin['base_package']+'_S1_F2'
source_sha=pin['history']['_S1_F2']
dest=pin['base_package']+'_S1_'+rev
asset_root='/Game/Generated/MeridianMarquee/'+rev
validate_pack()
if ACTION=='record':
    save(PACK/'survey.json',inventory())
    u.log('MERIDIAN_MARQUEE_RECORD '+source+' '+source_sha+' -> '+dest)
elif ACTION=='install':
    install(inventory())
elif ACTION=='surface-receipt':
    receipt()
else:
    raise ValueError('Use record, install or surface-receipt')

