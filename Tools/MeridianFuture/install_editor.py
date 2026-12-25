"""Unreal 5.9 editor only. Inventory first, then write a fresh duplicate.

EBM_FUTURE_PACK points at bake.py output. EBM_FUTURE_ACTION=record only
writes a private survey beside the new pack. Explicit install requires the
same reviewed level, local source, geometry, material and actor identities.
"""
from pathlib import Path
from importlib.util import spec_from_file_location, module_from_spec
import gzip
import hashlib
import json
import math
import os
import re
import unreal as u

PACK=Path(os.environ['EBM_FUTURE_PACK']).resolve()
ACTION=os.environ.get('EBM_FUTURE_ACTION','record')
HERE=Path(__file__).resolve().parent
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
V=u.Vector


def need(condition,reason):
    if not condition: raise RuntimeError('Meridian Future | '+reason)


def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))


def save(path,data):
    with path.open('x',encoding='utf8') as f:
        json.dump(data,f,indent=2,ensure_ascii=False,allow_nan=False)


def sha(path):
    name=str(path.resolve())
    prefix=chr(92)*2+'?'+chr(92)
    if os.name=='nt' and len(name)>=240 and not name.startswith(prefix): name=prefix+name
    h=hashlib.sha256()
    with open(name,'rb') as f:
        for block in iter(lambda:f.read(1048576),b''):h.update(block)
    return h.hexdigest()


def package():
    return W.get_editor_world().get_path_name().split('.')[0]


def map_hash(name):
    need(re.fullmatch('/Game/[A-Za-z0-9_/]+',name),'unrecognised package name')
    return sha(ROOT/(name[6:]+'.umap'))


def world(p):
    x,y,z=p
    return V(origin[0]+100*(x*co-y*si),origin[1]+100*(x*si+y*co),origin[2]+100*z)


def components(actor):
    return {str(t) for t in actor.get_editor_property('tags')}


def collect():
    # Discover only verified #101 preview Block_* owners. Never match a
    # substring in an artist's label, a service actor, a road or a hub.
    found={}
    for actor in A.get_all_level_actors():
        tags=components(actor)
        need('EBM_MERIDIAN_FUTURE' not in tags,'this level already contains the skyline')
        if 'EBM_MERIDIAN_2526' not in tags:continue
        label=actor.get_actor_label()
        if not label.startswith('Meridian | Block_'):continue
        key=label[len('Meridian | '):]
        need(key in targets and key not in found,'unreviewed or duplicate block '+key)
        m=targets[key]
        need(isinstance(actor,u.StaticMeshActor) and 'EBM_MERIDIAN_'+m['kind'].upper() in tags,
             'block ownership '+key)
        comp=actor.get_component_by_class(u.StaticMeshComponent)
        mesh=comp.get_editor_property('static_mesh') if comp else None
        path=f"/Game/Generated/Meridian/{meta['old_revision']}/{m['kind']}/SM_{key}"
        need(mesh and mesh.get_path_name()==path+'.SM_'+key,'changed mesh '+key)
        p,q=actor.get_actor_location(),world(m['origin'])
        scale=actor.get_actor_scale3d()
        rot=actor.get_actor_rotation()
        need(math.dist([p.x,p.y,p.z],[q.x,q.y,q.z])<.55 and
             abs((rot.yaw-yaw+180)%360-180)<.005 and abs(rot.pitch)+abs(rot.roll)<.005 and
             max(abs(v-1) for v in (scale.x,scale.y,scale.z))<.0001,
             'changed transform '+key)
        found[key]=(actor,comp)
    need(set(found)==set(targets),'M02 preview block set changed or partly unloaded')
    return found


def identity():
    return dict(schema=1,source=package(),source_sha256=map_hash(package()),
                pack_sha256=sha(PACK/'manifest.json'),blocks=sorted(collect()),
                actors=len(A.get_all_level_actors()),original_m02=meta['source_sha256'])


def linear(key):
    rgb=bytes.fromhex(meta['palette'][key])
    def convert(v):
        q=v/255
        return q/12.92 if q<=.04045 else ((q+.055)/1.055)**2.4
    return tuple(convert(c) for c in rgb)


def create_mesh(m,material):
    tag=m['id']
    with gzip.open(PACK/(tag+'.json.gz'),'rt',encoding='utf8') as src:
        raw=json.load(src)
    palette=[u.LinearColor(*linear(k),meta['glow'].get(k,0.)) for k in raw['palette']]
    points=raw['vertices']
    buffers=u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property('vertices',[V(100*p[0],100*p[1],100*p[2]) for p in points])
    buffers.set_editor_property('uv0',[u.Vector2D(p[4],p[5]) for p in points])
    buffers.set_editor_property('vertex_colors',[palette[p[3]] for p in points])
    buffers.set_editor_property('triangles',[u.IntVector(a,c,b) for a,b,c in raw['triangles']])
    dynamic=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic,buffers)
    need(dynamic.get_triangle_count()==m['faces'],'missing faces '+tag)
    op=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    for key,val in [('enable_recompute_normals',True),('enable_recompute_tangents',True),
                    ('enable_collision',m['solid'])]:
        op.set_editor_property(key,val)
    if m['solid']:op.set_editor_property('collision_mode',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if m['layer']=='Detail' and m['faces']>=12000 and not meta['reduced'] and hasattr(op,'enable_nanite'):
        op.set_editor_property('enable_nanite',True)
    path=asset_root+'/'+m['layer']+'/SM_'+tag
    mesh,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic,path,op)
    need(mesh,'cannot create '+tag)
    mesh.set_material(0,material)
    need(E.save_loaded_asset(mesh,False),'cannot save '+tag)
    return mesh


def spawn(cls,title,p,tags):
    obj=A.spawn_actor_from_class(cls,world(p),u.Rotator(yaw=yaw))
    need(obj,'cannot create '+title)
    obj.set_actor_label('Sky Meridian | '+title)
    obj.set_folder_path('Meridian 2526/Future/'+revision)
    obj.set_editor_property('tags',[u.Name(t) for t in ['EBM_MERIDIAN_FUTURE',*tags]])
    return obj


def install(receipt):
    need(read(PACK/'survey.json')==receipt,'source or survey changed')
    need(os.environ.get('EBM_FUTURE_REVIEWED_SHA256')==receipt['source_sha256'],
         'review the exact current isolated M02 or subsequent duplicate first')
    need(receipt['source']==meta['source'] or os.environ.get('EBM_FUTURE_DESCENDANT')==receipt['source'],
         'review and specify the descendant package explicitly')
    if receipt['source']==meta['source']:
        need(receipt['source_sha256']==meta['source_sha256'],'the original M02 has changed')
    need('/TerrainTie/' in receipt['source'],'expected exact M02 parent folder')
    dst=receipt['source'].replace('/TerrainTie/','/',1)+'_'+revision
    need(len(dst)<260 and '/WoodlandScenery/' in dst and dst!=receipt['source'],'unusable child path')
    need(not E.does_asset_exist(dst) and not E.does_directory_exist(asset_root) and
         not (PACK/'installed.json').exists(),'use a fresh revision')
    lighting=u.load_class(None,'/Script/ElasticBandManV2.EBMMeridianLighting')
    need(lighting and hasattr(u,'GeometryScriptSimpleMeshBuffers'),'build lighting source and enable Geometry Script')
    need(sha(PACK/'lamps.json')==meta['lamps_sha256'] and
         sha(PACK/'guide.json')==meta['guide_sha256'],'light or route data changed')
    lamps=read(PACK/'lamps.json')
    need(0<len(lamps)<=30000,'light inventory out of bounds')
    keys=set()
    for m in meta['meshes']:
        key=m['id']
        need(re.fullmatch('[A-Za-z0-9_]+',key) and key not in keys and
             m['layer'] in ('Structure','Glass','Facade','Spiral','SkyLanding','Detail','Water','Marking','LightArt') and
             (m['layer']!='LightArt' or meta.get('night_glass') in ('glide','still')) and
             m['solid']==(m['layer'] in ('Structure','Glass','Facade','Spiral','SkyLanding')) and
             sha(PACK/(key+'.json.gz'))==m['sha256'],'bad mesh record '+key)
        keys.add(key)
    walk_keys={k for k in keys if k.startswith('CloudWalk_')}
    if meta.get('cloud_walk'):
        need(walk_keys=={'CloudWalk_'+k for k in ('Glass','Structure','Detail','Marking')}
             and 'cloud_walk' in read(PACK/'guide.json'),'incomplete Cloud Walk surfaces')
    else:
        need(not walk_keys,'unexpected pedestrian geometry')
    spec=spec_from_file_location('ebm_meridian_future_materials',HERE/'materials.py')
    materials=module_from_spec(spec)
    spec.loader.exec_module(materials)
    optics=None
    style=meta.get('night_glass')
    if style is not None:
        need(style in ('glide','still'),'unknown Night Glass motion')
        for path in ('lamp_street.py','optics.py'):
            need(sha(HERE/path)==meta['authoring'][path],'changed Night Glass source '+path)
        code=spec_from_file_location('ebm_meridian_night_glass',HERE/'optics.py')
        optics=module_from_spec(code)
        code.loader.exec_module(optics)
    child=E.duplicate_asset(receipt['source'],dst)
    need(child and E.save_loaded_asset(child,False) and L.load_level(dst) and package()==dst,
         'failed to create separate map')
    prior=collect()
    parents={k:materials.create(k,asset_root+'/Materials',optics,style,meta['reduced']) for k in sorted({m['layer'] for m in meta['meshes']})}
    installed={}
    for i,m in enumerate(meta['meshes']):
        k=m['layer']
        mesh=create_mesh(m,parents[k])
        tags=['EBM_FUTURE_'+k.upper()]
        if k=='Structure':tags.append('EBM_MERIDIAN_STRUCTURE')
        if m['id'].startswith('CloudWalk_'):tags.append('EBM_CLOUD_WALK')
        if k=='Spiral':tags.append('EBM_HELIX_ROAD')
        if k=='SkyLanding':tags.append('Meridian_Landable')
        actor=spawn(u.StaticMeshActor,m['id'],m['origin'],tags)
        part=actor.get_component_by_class(u.StaticMeshComponent)
        part.set_static_mesh(mesh)
        part.set_editor_property('use_default_collision',False)
        part.set_collision_profile_name(u.Name('BlockAll' if m['solid'] else 'NoCollision'))
        actor.set_actor_enable_collision(m['solid'])
        if k not in ('Water','Glass','Spiral'):
            part.set_editor_property('component_tags',[u.Name('ebm_night=public.meridianfuture')])
        if k in ('Marking','Water','Glass','Detail','LightArt'): part.set_editor_property('cast_shadow',False)
        installed[m['id']]=mesh.get_path_name()
        if i%16==0:u.log(f"MERIDIAN_FUTURE {i}/{len(meta['meshes'])} {m['id']}")
    beams=spawn(lighting,'Atmosphere',(0.,0.,0.),['EBM_FUTURE_BEAMS'])
    beams.set_editor_property('mounts_cm',[V(x*100,y*100,z*100) for x,y,z,*_ in lamps])
    modes={'street':0.,'door':1.,'room':2.}
    beams.set_editor_property('channels',[u.LinearColor(*linear(colour),modes[kind])
                                          for x,y,z,kind,key,colour in lamps])
    beams.set_editor_property('reduced',meta['reduced'])
    beams.set_editor_property('beam_budget',4 if meta['reduced'] else 12)
    beams.set_editor_property('enable_beams',True)
    # Retain the old actors, meshes, references and tags for reversible
    # recovery. Retire only their visibility and collision on this child.
    for key,(actor,part) in prior.items():
        part.set_visibility(False)
        part.set_hidden_in_game(True)
        actor.set_actor_hidden_in_game(True)
        actor.set_actor_enable_collision(False)
        part.set_collision_profile_name(u.Name('NoCollision'))
        actor.set_folder_path('Meridian 2526/Preserved preview/'+revision)
    need(package()==dst and L.save_current_level(),'child save failed')
    need(map_hash(receipt['source'])==receipt['source_sha256'],'parent no longer matches recorded hash')
    groups={}
    for m in meta['meshes']:
        groups[m['layer']]=groups.get(m['layer'],0)+1
    save(PACK/'installed.json',dict(receipt,new_map=dst,new_map_sha256=map_hash(dst),
        manifest_sha256=meta['base_manifest'],mesh_groups=groups,
        new_actor_count=len(A.get_all_level_actors())-receipt['actors'],
        new_assets=installed,root=asset_root,services_changed=False,guide_sha256=meta['guide_sha256'],
        lamps_sha256=meta['lamps_sha256'],retained_blocks=sorted(prior)))
    u.log('MERIDIAN_FUTURE_SAVED '+dst+' | review collision, atlas, lighting and traffic separately')


need(not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
     'close PIE and use a clean isolated map')
meta=read(PACK/'manifest.json')
need(meta['schema']==1 and meta['base_manifest']=='9f264e0f8ea13e0ef8f98c82768b0a9e5a1bf2532d605835ece1d968e999f93b',
     'expected pinned #104 M02')
revision=meta['revision']
need(re.fullmatch('[A-Za-z][A-Za-z0-9]{1,7}',revision),'invalid revision')
for name in ('install_editor.py','materials.py'):
    need(sha(HERE/name)==meta['authoring'][name],'changed installer '+name)
asset_root='/Game/Generated/MeridianFuture/'+revision
targets={m['name']:m for m in meta['replace']}
need(len(targets)>0 and len(targets)==len(meta['replace']) and
     all(re.fullmatch(r'Block_\d\d_\d\d_(Structure|Brick|Detail|Facade)',key) for key in targets),
     'invalid replace list')
origin,yaw=meta['origin_cm'],meta['yaw']
co,si=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
current=identity()
if ACTION=='record':
    save(PACK/'survey.json',current)
    u.log('MERIDIAN_FUTURE_RECORDED '+current['source']+' '+current['source_sha256'])
elif ACTION=='install':
    install(current)
else:
    raise ValueError('Use record or install')

