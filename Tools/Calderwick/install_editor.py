"""Add Calderwick to a new map package in a reviewed, isolated UE5.9 project.

The loaded source, profile fit and request must still match the private pack.
The newly placed service actor is inert until released on the candidate.
"""
import collections, gzip, hashlib, json, math, os, re, sys
from pathlib import Path
import unreal as u

sys.path.insert(0,str(Path(__file__).resolve().parent))
from calder_materials import make_material
from calder_services import bind,native_class

pack=Path(os.environ['EBM_CALDERWICK_PACK']).resolve()
work=pack.parent
manifest=json.loads((pack/'manifest.json').read_text(encoding='utf-8-sig'))
rev=manifest['revision']
if not re.fullmatch(r'[A-Za-z0-9_]{2,22}',rev):raise ValueError('Unexpected package revision')
src=manifest['source']
asset_root='/Game/Generated/Calderwick/'+rev
map_name='/Game/Maps/WoodlandScenery/Calderwick/AssetShowroomHostileCity_Calderwick_'+rev
if not re.fullmatch('/Game/[A-Za-z0-9_/]+',src):raise ValueError('Unexpected source level')
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
project=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
if (project/'Content').resolve()!=root.resolve():raise ValueError('Project must own its Content folder')
def digest(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for block in iter(lambda:f.read(1048576),b''):h.update(block)
    return h.hexdigest()
source_file=root/(src[6:]+'.umap')
V=u.Vector
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
def level():return W.get_editor_world().get_path_name().split('.')[0]
def fail(reason):raise RuntimeError('Calderwick '+reason)

if W.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():
    fail('requires the saved private candidate open with no PIE')
if level()!=src or digest(source_file)!=manifest['source_sha256']:fail('source changed since survey')
if digest(pack/'atlas_cm.json')!=manifest['atlas_sha256']:fail('atlas mismatch')
for name in ('probe','runtime','live_profile','request'):
    if digest(work/(name+'.json'))!=manifest[name+'_sha256']:fail(name+' changed since staging')
if digest(work/'survey.json')!=manifest['survey_sha256'] or digest(work/'site.json')!=manifest['fit_sha256']:
    fail('fit or survey changed since staging')
if E.does_directory_exist(asset_root) or E.does_asset_exist(map_name):fail('choose a fresh candidate revision')
if not hasattr(u,'GeometryScriptSimpleMeshBuffers') or not hasattr(u,'GeometryScript_NewAssetUtils'):
    fail('requires the Geometry Script editor plugin')
geometry_only=os.environ.get('EBM_CALDERWICK_STATIC')=='1'
actor_class=None if geometry_only else native_class()
for model in manifest['meshes']:
    tag=model['name']
    if not re.fullmatch(r'[A-Za-z0-9_]+',tag) or digest(pack/(tag+'.json.gz'))!=model['sha256']:
        fail('mesh receipt mismatch at '+tag)

# No save of the donor. The loader refuses to reuse either output package.
copy=E.duplicate_asset(src,map_name)
if not copy or not E.save_loaded_asset(copy,False) or not L.load_level(map_name) or level()!=map_name:
    fail('unable to open the independent duplicate')
old=list(A.get_all_level_actors())
def transform(actor):
    x=actor.get_actor_location();r=actor.get_actor_rotation();s=actor.get_actor_scale3d()
    return (x.x,x.y,x.z,r.pitch,r.yaw,r.roll,s.x,s.y,s.z)
inherited=[(a,transform(a)) for a in old]
if any(str(t)=='EBM_CALDERWICK_WORLD' for a in old for t in a.get_editor_property('tags')):
    fail('there is already a Calderwick city in the donor')
origin=manifest['origin_cm']
yaw=manifest['yaw']
si=math.sin(math.radians(yaw));co=math.cos(math.radians(yaw))
def world(local):
    x,y,z=local
    return V(origin[0]+100*(x*co-y*si),origin[1]+100*(x*si+y*co),origin[2]+100*z)

def spawn(cls,label,local,rot=0,folder='Built form',tags=()):
    pos=world(local)
    actor=A.spawn_actor_from_class(cls,pos,u.Rotator(yaw=yaw+rot))
    if not actor:fail('could not place '+label)
    actor.set_actor_label('Calderwick | '+label)
    actor.set_folder_path('Calderwick/'+folder)
    actor.set_editor_property('tags',[u.Name(t) for t in ('EBM_CALDERWICK_WORLD',*tags)])
    return actor

mats={k:make_material(k,asset_root+'/Materials') for k in sorted({m['material'] for m in manifest['meshes']})}
def rgb(key):
    colour=bytes.fromhex(manifest['palette'][key])
    vals=[n/255 for n in colour]
    return u.LinearColor(*[a/12.92 if a<=.04045 else ((a+.055)/1.055)**2.4 for a in vals],
                         float(manifest['light'].get(key,0)))
def mesh(model):
    tag=model['name']
    with gzip.open(pack/(tag+'.json.gz'),'rt',encoding='utf8') as f:raw=json.load(f)
    palette=[rgb(key) for key in raw['palette']]
    vertices=raw['vertices']
    buffers=u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property('vertices',[V(p[0]*100,p[1]*100,p[2]*100) for p in vertices])
    buffers.set_editor_property('uv0',[u.Vector2D(p[4],p[5]) for p in vertices])
    buffers.set_editor_property('colors',[palette[p[3]] for p in vertices])
    buffers.set_editor_property('triangles',[u.IntVector(a,c,b) for a,b,c in raw['triangles']])
    dynamic=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic,buffers)
    if dynamic.get_triangle_count()!=model['faces']:fail('incomplete mesh '+tag)
    op=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    op.set_editor_property('enable_recompute_normals',True)
    op.set_editor_property('enable_recompute_tangents',True)
    op.set_editor_property('enable_collision',model['solid'])
    if model['solid']:op.set_editor_property('collision_mode',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if (not manifest['compact'] and model['material']!='Glass' and model['faces']>=12000 and
        model['kind'] in ('Detail','Garden','Brick','Rock')):
        # Full-resolution geometry remains available for the fallback and collision.
        if hasattr(op,'enable_nanite'):op.set_editor_property('enable_nanite',True)
    dst=asset_root+'/'+model['kind']+'/SM_'+tag
    obj,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic,dst,op)
    if not obj:fail('mesh creation '+tag)
    obj.set_material(0,mats[model['material']])
    if not E.save_loaded_asset(obj,False):fail('mesh save '+tag)
    return obj

rig={}
totals=collections.Counter()
for m in manifest['meshes']:
    sm=mesh(m)
    k=m['kind']
    totals[k]+=1
    if k=='Part':
        rig[m['name']]=sm
        continue
    tags=['EBM_CALDERWICK_'+k.upper()]
    if k in ('Road','Landing'):tags.append('Calderwick_Landable')
    house=spawn(u.StaticMeshActor,m['name'],m['origin'],folder='Geometry/'+k,tags=tags)
    part=house.get_component_by_class(u.StaticMeshComponent)
    part.set_static_mesh(sm)
    part.set_editor_property('use_default_collision',False)
    part.set_collision_profile_name(u.Name('BlockAll' if m['solid'] else 'NoCollision'))
    house.set_actor_enable_collision(m['solid'])
    if k=='Facade':
        # Bind to the current native clock's existing EBM_Night parameter.
        schedule='public' if m['name'].startswith('Civic_') else 'home'
        part.set_editor_property('component_tags',[u.Name('ebm_night='+schedule+'.calderwick.'+m['name'].lower())])
    if k in ('Lines','Glass','Water'):part.set_editor_property('cast_shadow',False)

for i,(caption,pos,angle,height) in enumerate(manifest['labels']):
    actor=spawn(u.TextRenderActor,'Sign %03d'%i,pos,angle,'Signs')
    text=actor.get_component_by_class(u.TextRenderComponent)
    text.set_text(caption)
    text.set_world_size(height*100)
    text.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    text.set_vertical_alignment(u.VerticalTextAligment.EVRTA_TEXT_CENTER)
    text.set_text_render_color(u.Color(242,227,176,255))
    actor.set_actor_enable_collision(False)
for name,pos,kind in manifest['landmarks']:
    spawn(u.TargetPoint,name,pos,folder='Atlas',
          tags=['EBM_MAP_LANDMARK','EBM_MAP_LABEL='+name,'EBM_MAP_CATEGORY='+kind])
for i,(key,pos,temp,lm,radius) in enumerate(manifest['lights']):
    if manifest['compact'] and (key.startswith('C0') or '_link_' in key) and i%2:continue
    street=key.startswith('street.')
    if street and manifest['compact']:continue
    light=spawn(u.PointLight,key+' '+str(i),pos,folder='Street lights' if street else 'Ceiling fixtures')
    component=light.get_component_by_class(u.PointLightComponent)
    for name,value in [('mobility',u.ComponentMobility.MOVABLE),('intensity_units',u.LightUnits.LUMENS),
                       ('intensity',float(lm)),('use_temperature',True),('temperature',float(temp)),
                       ('attenuation_radius',float(radius)),('cast_shadows',False),
                       ('max_draw_distance',3000. if manifest['compact'] else 4700.),('max_distance_fade_range',740.)]:
        component.set_editor_property(name,value)
    if street:
        component.set_editor_property('component_tags',[u.Name('ebm_night=public.calderwick.'+key)])

# Guard against an accidental move of an inherited actor when spawning
# an Unreal class with collision. Save only the new package.
for actor,signature in inherited:
    if not actor or transform(actor)!=signature:
        fail('an inherited transform changed')
if not geometry_only:
    hub=spawn(actor_class,'Civic systems and Crown Fell',(0,0,0),folder='Operations')
    bind(hub,rig,manifest)
if level()!=map_name or not L.save_current_level():fail('new map save failed')
if digest(source_file)!=manifest['source_sha256']:fail('source hash changed during installation')
result=dict(schema=1,new_map=map_name,new_map_sha256=digest(root/(map_name[6:]+'.umap')),
            source_sha256=manifest['source_sha256'],manifest_sha256=digest(pack/'manifest.json'),
            mesh_groups=dict(totals),existing_actors=len(old),service_released=False,geometry_only=geometry_only,
            new_actor_count=len(A.get_all_level_actors())-len(old),
            source_meshes={k:m.get_path_name() for k,m in rig.items()})
(work/('import_'+rev+'.json')).write_text(json.dumps(result,indent=2),encoding='utf8')
if geometry_only:
    u.log('Geometry-only city saved. Use calder_services.py once the native classes are built.')
else:
    u.log('Calderwick candidate saved. Inspect collision, roofs, access and materials before enabling the district in this copy.')
