"""Add a fully enclosed underground laboratory to the verified Hostile City D map."""
import unreal as u, json, hashlib, math
from pathlib import Path
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AssetShowroomCandidate-20261223'
S=R/'Saved'
rec=json.loads((S/'HostileCityExpansionReceipt.json').read_text(encoding='utf-8-sig'))
src=rec['map']; dst=src[:-1]+'E'
assert src.endswith('HostileCityD')
def digest(path):
 return hashlib.sha256(Path(chr(92)*2+'?'+chr(92)+str(R/'Content'/(path[6:]+'.umap'))).read_bytes()).hexdigest().upper()
assert digest(src)==rec['sha256']
E=u.get_editor_subsystem(u.EditorAssetSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert not E.does_asset_exist(dst)
m=E.duplicate_asset(src,dst);assert m and E.save_loaded_asset(m,False) and L.load_level(dst)
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==dst
V=u.Vector; made=[]; props=[]; checks=[]; markers=[]
before=list(A.get_all_level_actors())
def tx(a):
 p=a.get_actor_location();q=a.get_actor_rotation();s=a.get_actor_scale3d()
 return [p.x,p.y,p.z,q.pitch,q.yaw,q.roll,s.x,s.y,s.z]
original={a.get_path_name():tx(a) for a in before}
cat=json.loads((S/'AssetShowroomCatalog.json').read_text(encoding='utf-8-sig'))
paths={a['name']:a['path'] for r in cat['rooms'] for a in r['items']}
materialpaths={'steel':'/Game/Generated/HostileReach/M_Graphite_Steel','red':'/Game/Generated/HostileReach/M_Oxidised_Red','concrete':'/Game/Generated/HostileReach/M_Quay_Concrete','yellow':'/Game/Generated/HostileReach/M_Amber_Hazard_Paint','emergency':'/Game/Generated/HostileReach/M_Red_Warning_Fixture','lamp':'/Game/Generated/HostileReach/M_Sodium_Fixture','white':'/Game/Generated/RivercrestResortB/M_DryWhite'}
mats={k:E.load_asset(v) for k,v in materialpaths.items()};assert all(mats.values())
cube=E.load_asset('/Engine/BasicShapes/Cube.Cube');assert cube
def actor(cls,label,p,yaw=0,tags=()):
 a=A.spawn_actor_from_class(cls,V(*p),u.Rotator(yaw=yaw));assert a
 a.set_actor_label('Hostile Lab B1 | '+label)
 a.set_folder_path('Hostile City Underground Lab')
 a.set_editor_property('tags',[u.Name(x) for x in ('EBM_HOSTILE_UNDERGROUND','EBM_TREE_TRUNK_EXCLUDE',*tags)])
 made.append(a);return a
def box(label,p,size,mat,solid=True,tags=()):
 a=actor(u.StaticMeshActor,label,p,tags=tags);c=a.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(cube);c.set_material(0,mats[mat]);c.set_editor_property('use_default_collision',False);c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'));a.set_actor_enable_collision(solid);a.set_actor_scale3d(V(*(v/100 for v in size)));return a
def sign(label,caption,p,yaw,size=34):
 a=actor(u.TextRenderActor,label,p,yaw);c=a.get_component_by_class(u.TextRenderComponent);c.set_text(caption);c.set_world_size(size);c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER);c.set_text_render_color(u.Color(255,220,145,255));a.set_actor_enable_collision(False)
def light(label,p,c):
 a=actor(u.PointLight,label,p);l=a.get_component_by_class(u.PointLightComponent);l.set_editor_property('mobility',u.ComponentMobility.MOVABLE);l.set_editor_property('intensity_units',u.LightUnits.LUMENS);l.set_editor_property('intensity',65000.0);l.set_editor_property('attenuation_radius',850.0);l.set_editor_property('cast_shadows',False);l.set_editor_property('light_color',u.Color(*c,255));return a
def prop(name,p,scale=1.,yaw=0,solid=True):
 sm=E.load_asset(paths[name]);assert isinstance(sm,u.StaticMesh),name
 a=actor(u.StaticMeshActor,name,p,yaw);c=a.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(sm);c.set_editor_property('use_default_collision',False);c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'));a.set_actor_enable_collision(solid);a.set_actor_scale3d(V(scale,scale,scale))
 origin,ext=a.get_actor_bounds(False);a.set_actor_location(V(p[0]-(origin.x-p[0]),p[1]-(origin.y-p[1]),p[2]-(origin.z-ext.z-p[2])),False,False)
 props.append(dict(name=name,position=p,scale=scale));return a
def point(label,p,yaw,tags):
 a=actor(u.TargetPoint,label,p,yaw,tags);a.set_actor_enable_collision(False);return a
def check(label,x,y,z):
 h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z+45),V(x,y,z-100),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 assert h,(label,'missing floor')
 t=h.to_tuple()
 cap=u.SystemLibrary.capsule_trace_single_by_profile(world,V(x,y,z+100),V(x,y,z+101),38,90,u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 clear=bool(t[0] and t[9] and abs(t[5].z-z)<5 and t[7].z>.9 and not cap)
 checks.append(dict(label=label,x=x,y=y,z=z,clear=clear,hit=t[9].get_actor_label() if t[9] else None))
 assert clear,checks[-1]
# Actual below-terrain floor, sealed independent three-room complex, no holes in the overworld.
X=184200;Y=22810;Z=-2000;WID=4560;DEP=1880;HEIGHT=490
box('foundation',(X,Y,Z-40),(WID,DEP,80),'concrete')
box('ceiling',(X,Y,Z+HEIGHT+35),(WID,DEP,70),'steel')
for side in (-1,1):
 box('long wall '+str(side),(X,Y+side*DEP/2,Z+HEIGHT/2),(WID,44,HEIGHT),'steel')
 box('end wall '+str(side),(X+side*WID/2,Y,Z+HEIGHT/2),(44,DEP,HEIGHT),'steel')
 box('wall lining '+str(side),(X,Y+side*(DEP/2-27),Z+125),(WID-80,12,165),'white',False)
for dx in (-760,760):
 for s in (-1,1):
  length=(DEP-420)/2
  box('partition '+str((dx,s)),(X+dx,Y+s*(210+length/2),Z+HEIGHT/2),(45,length,HEIGHT),'steel')
 box('open doorway header '+str(dx),(X+dx,Y,Z+HEIGHT-70),(80,430,140),'red')
 for s in (-1,1):
  box('hazard threshold '+str((dx,s)),(X+dx,Y+s*175,Z+1),(90,70,2),'yellow',False)
# Readable aisle markings and practical lights. Each hall has its own furnishing palette.
for dx,title in [(-1500,'01  SECURITY'),(0,'02  RESEARCH'),(1500,'03  CONTAINMENT')]:
 sign(title,title,(X+dx,Y-DEP/2+40,Z+350),90,46)
 for y in (-490,490):
  box(title+' ceiling light',(X+dx,Y+y,Z+HEIGHT-12),(370,70,18),'lamp',False)
  light(title+' fill',(X+dx,Y+y,Z+320),(219,235,255) if dx<=0 else (255,156,101))
 for sy in (-1,1):
  box(title+' aisle stripe',(X+dx,Y+sy*247,Z+2),(1370,12,3),'yellow',False)
# Genuine installed research assets and distinct lab stations. Keep the 4.2m central corridor open.
for dx in (-1700,-1200, -270,270,1200,1700):
 if abs(dx)<500:
  for sy in (-1,1):
   desk=prop('CR_Lab2_Desk_01',(X+dx,Y+sy*630,Z),.86,90 if sy<0 else -90)
   c,e=desk.get_actor_bounds(False)
   prop('CR_Lab2_Microscope',(c.x,c.y,c.z+e.z),.85,0,False)
 else:
  prop('CR_Lab2_Computer_01' if dx<0 else 'CR_Lab2_Capsule_01',(X+dx,Y+610,Z),.95,180)
  prop('CR_Lab2_Stool' if dx<0 else 'CR_Lab2_Capsule_01',(X+dx,Y-610,Z),.95,0)
# Non-interactive specimen and research records; no unsupported monster animation claim.
prop('CR_Lab2_Alien_01',(X+1980,Y+690,Z),.8,180,False)
# Lift consoles: two-way travel through a safe, tagged arrival, not a decoration.
surface_z=rec['site'][0]['z']
upper=(183840,23780,surface_z);lower=(X-2010,Y-510,Z)
for tag,p,yaw in [('DOWN',upper,0),('UP',lower,90)]:
 x,y,z=p
 box(tag+' lift console',(x,y,z+90),(100,60,180),'red',True,('EBM_HOSTILE_LAB_LIFT','EBM_HOSTILE_LAB_'+tag))
 box(tag+' illuminated call panel',(x,y-36,z+120),(60,9,49),'lamp',False)
 sign(tag+' lift sign','B1  RESTRICTED LAB' if tag=='DOWN' else 'G  RETURN TO SURFACE',(x,y-42,z+230),-90,32)
point('surface arrival',(183840,23490,surface_z+100),-90,('EBM_HOSTILE_LAB_ARRIVAL_UP',))
point('underground arrival',(X-1900,Y-220,Z+100),0,('EBM_HOSTILE_LAB_ARRIVAL_DOWN',))
point('underground research map marker',(X,Y,Z+100),0,('EBM_MAP_LANDMARK','EBM_MAP_LABEL=Restricted B1 Laboratory','EBM_MAP_CATEGORY=Lab'))
# New live encounter markers use existing actual combat, not decorative enemies.
for label,dx,dy,lvl,kind in [('Security Sentinel',-1050,90,3,'patrol'),('Containment Runner',1170,-80,5,'runner'),('Prototype Overseer',1830,30,10,'warden')]:
 point(label,(X+dx,Y+dy,Z+3),180,('EBM_HOSTILE_FREIGHT_ENEMY','EnemyName='+label,'EnemyLevel='+str(lvl),'EnemyKind='+kind,'EnemyLeash=500'))
 markers.append(label)
# Preserve old map + check safe traversable aisle and both arrival zones before committing.
for dx in (-1900,-1500,-950,-760,-500,0,500,760,950,1500,2050):check('B1 aisle',X+dx,Y,Z)
check('B1 arrival',X-1900,Y-220,Z);check('surface arrival',183840,23490,surface_z)
assert all(max(abs(a-b) for a,b in zip(tx(old),original[old.get_path_name()]))<.02 for old in before)
assert L.save_current_level()
assert digest(src)==rec['sha256']
out=dict(source=src,source_sha256=rec['sha256'],map=dst,sha256=digest(dst),spawn=rec['spawn'],actors=len(made),rooms=3,checks=checks,props=props,enemies=markers,previous_actors=len(before),surface_z=surface_z,underground_z=Z)
(S/'HostileLabReceipt.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
u.log('EBM_HOSTILE_LAB_PASS '+json.dumps({k:out[k] for k in ('actors','rooms','enemies','sha256')}))
