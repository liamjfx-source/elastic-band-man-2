"""Art-only successor F: real lab surfaces, equipment, shutter fascias and junkyard dressing."""
import unreal as u,json,hashlib,math,re
from pathlib import Path
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve();assert R.name=='AssetShowroomCandidate-20261223'
S=R/'Saved';lab=json.loads((S/'HostileLabReceipt.json').read_text(encoding='utf-8-sig'));city=json.loads((S/'HostileCityExpansionReceipt.json').read_text(encoding='utf-8-sig'))
src=lab['map'];dst=src[:-1]+'F';assert src.endswith('HostileCityE')
def digest(path):
 return hashlib.sha256(Path(chr(92)*2+'?'+chr(92)+str(R/'Content'/(path[6:]+'.umap'))).read_bytes()).hexdigest().upper()
assert digest(src)==lab['sha256']
E=u.get_editor_subsystem(u.EditorAssetSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert not E.does_asset_exist(dst)
m=E.duplicate_asset(src,dst);assert m and E.save_loaded_asset(m,False) and L.load_level(dst)
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==dst
V=u.Vector;made=[];placements=[];changed=[];removed=[];checks=[]
before=list(A.get_all_level_actors())
def tx(a):
 p=a.get_actor_location();q=a.get_actor_rotation();s=a.get_actor_scale3d()
 return [p.x,p.y,p.z,q.pitch,q.yaw,q.roll,s.x,s.y,s.z]
original={a.get_path_name():tx(a) for a in before}
cat=json.loads((S/'AssetShowroomCatalog.json').read_text(encoding='utf-8-sig'))
paths={a['name']:a['path'] for r in cat['rooms'] for a in r['items']}
meshes={}
def asset(name):
 if name not in meshes:
  meshes[name]=E.load_asset(paths[name]);assert isinstance(meshes[name],u.StaticMesh),name
  b=meshes[name].get_bounding_box();u.log('EBM_HOSTILE_ART_MESH '+name+' '+str(b))
 return meshes[name]
def spawn(name,label,p,rot=u.Rotator(),solid=False):
 a=A.spawn_actor_from_class(u.StaticMeshActor,V(*p),rot);assert a
 a.set_actor_label('Hostile Art | '+label)
 a.set_folder_path('Hostile City Art Pass')
 a.set_editor_property('tags',[u.Name('EBM_HOSTILE_ART'),u.Name('EBM_TREE_TRUNK_EXCLUDE')])
 c=a.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(asset(name));c.set_editor_property('use_default_collision',False);c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'));a.set_actor_enable_collision(solid)
 made.append(a);return a
def orient(name,axis):
 # For planar imported assets, choose a right-angle rotation so the thin axis is aligned to target.
 b=asset(name).get_bounding_box();dim=[b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z];thin=min(range(3),key=lambda k:dim[k])
 if axis==2:return (u.Rotator(pitch=90),[2,1,0]) if thin==0 else (u.Rotator(roll=90),[0,2,1]) if thin==1 else (u.Rotator(),[0,1,2])
 if axis==1:return (u.Rotator(yaw=90),[1,0,2]) if thin==0 else (u.Rotator(roll=90),[0,2,1]) if thin==2 else (u.Rotator(),[0,1,2])
 return (u.Rotator(),[0,1,2]) if thin==0 else (u.Rotator(yaw=90),[1,0,2]) if thin==1 else (u.Rotator(pitch=90),[2,1,0])
def fit(name,label,center,size,axis):
 rot,mapping=orient(name,axis);a=spawn(name,label,center,rot);b=asset(name).get_bounding_box()
 local=[b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z]
 a.set_actor_scale3d(V(*(size[mapping[i]]/max(local[i],.01) for i in range(3))))
 c,e=a.get_actor_bounds(False);p=a.get_actor_location();a.set_actor_location(V(p.x+center[0]-c.x,p.y+center[1]-c.y,p.z+center[2]-c.z),False,False)
 c,e=a.get_actor_bounds(False)
 assert all(abs(v-w)<max(5,w*.08) for v,w in zip([e.x*2,e.y*2,e.z*2],size)),(name,str(e),size)
 placements.append(dict(asset=name,kind='fitted art',label=label,center=center,size=size));return a
def prop(name,label,p,scale=1.,yaw=0.,solid=True,maxxy=450):
 a=spawn(name,label,p,u.Rotator(yaw=yaw),solid);a.set_actor_scale3d(V(scale,scale,scale))
 c,e=a.get_actor_bounds(False);ratio=min(1,maxxy/max(1,e.x*2,e.y*2))
 if ratio<1:
  scale*=ratio;a.set_actor_scale3d(V(scale,scale,scale));c,e=a.get_actor_bounds(False)
 a.set_actor_location(V(p[0]-(c.x-p[0]),p[1]-(c.y-p[1]),p[2]-(c.z-e.z-p[2])),False,False)
 placements.append(dict(asset=name,kind='prop',label=label,position=p,scale=scale));return a
def check(label,x,y,z):
 h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z+45),V(x,y,z-120),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True);assert h,(label,'missing floor')
 t=h.to_tuple();cap=u.SystemLibrary.capsule_trace_single_by_profile(world,V(x,y,z+100),V(x,y,z+101),38,90,u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 clear=bool(t[0] and t[9] and abs(t[5].z-z)<5 and t[7].z>.8 and not cap);checks.append(dict(label=label,x=x,y=y,z=z,clear=clear,hit=t[9].get_actor_label() if t[9] else None))
 assert clear,checks[-1]
# The collision-backed shell remains underneath the real retro lab material surfaces.
X=184200;Y=22810;Z=-2000;floor='CR_Lab_2_Floor_01';wall='CR_Lab_2_Wall_1U'
# Near bathroom-size repeating panels, not one large stretched texture. Top of actual floor stays within 1.5cm of walkable foundation.
for i in range(12):
 for j in range(5):
  fit(floor,'B1 textured floor %02d-%02d'%(i,j),(X-2280+(i+.5)*380,Y-940+(j+.5)*376,Z-2.5),(380,376,7),2)
for side in (-1,1):
 for i in range(12):
  fit(wall,'B1 ribbed wall %d-%02d'%(side,i),(X-2280+(i+.5)*380,Y+side*896,Z+236),(380,32,472),1)
 for j in range(5):
  fit(wall,'B1 end cladding %d-%02d'%(side,j),(X+side*2237,Y-940+(j+.5)*376,Z+236),(32,376,472),0)
# Partition portals are visibly framed using matching panels, with actual 4.2m opening.
for dx in (-760,760):
 for face in (-1,1):
  for sy in (-1,1):
   fit(wall,'B1 portal wall '+str((dx,face,sy)),(X+dx+face*34,Y+sy*573,Z+236),(22,704,472),0)
# Ceiling is a segmented visual surface, shell stays collision backed above.
for dx in (-1500,0,1500):
 for sy in (-1,1):
  fit(floor,'B1 ceiling panel '+str((dx,sy)),(X+dx,Y+sy*478,Z+481),(1450,890,12),2)
# Security: move the two existing floor-placed computers onto newly fitted desks.
for a in before:
 if a.get_actor_label()!='Hostile Lab B1 | CR_Lab2_Computer_01':continue
 p=a.get_actor_location();c,e=a.get_actor_bounds(False)
 if not (X-1900<c.x<X-950 and Y+400<c.y<Y+800 and -2050<c.z<-1700):continue
 desk=prop('CR_Lab2_Desk_01','Security console desk',(c.x,c.y,Z),1.,90,True,225)
 dc,de=desk.get_actor_bounds(False)
 a.set_actor_location(V(p.x,p.y,p.z+dc.z+de.z-(c.z-e.z)),False,False)
 changed.append(a.get_path_name())
 prop('CR_Lab2_Notebook','Security logbook',(dc.x-35,dc.y,dc.z+de.z),.7,0,False,38)
# Additional legible research stations with tabletop terminals, logbooks and stool seats.
for dx,sy in [(-1840,-1),(-1320,-1),(-470,1),(470,-1),(1250,1),(1730,-1)]:
 xx=X+dx;yy=Y+sy*785
 desk=prop('CR_Lab2_Desk_01','Side workstation',(xx,yy,Z),.84,0,True,210)
 dc,de=desk.get_actor_bounds(False)
 prop('CR_Lab2_Computer_01_1','Terminal on workstation',(dc.x,dc.y,dc.z+de.z),.85,180 if sy>0 else 0,False,85)
 prop('CR_Lab2_Notebook','Research notes',(dc.x+55,dc.y,dc.z+de.z),.8,0,False,35)
# Add high-visibility warning signage from installed safety packs; no claim of functionality.
for dx in (-1850,-400,1150):
 fit('SM_Fire_Exit_Picto_Wall','Emergency direction '+str(dx),(X+dx,Y-870,Z+335),(45,8,20),1)
# Actual lab assets on upper research and containment walls, with new desk stations.
for p in [city['site'][0],city['site'][2]]:
 x,y,z,w,d,h=p['x'],p['y'],p['z'],p['w'],p['d'],p['h']
 for sx in (-1,1):
  for j in range(5):
   fit(wall,p['name']+' upper panel '+str((sx,j)),(x+sx*(w/2-46),y-d/2+(j+.5)*d/5,z+226),(22,d/5-5,446),0)
  # Desk offset from central aisle and existing equipment, no obstruction of protected floor checks.
  yy=y+40;xx=x+sx*(w/2-265)
  desk=prop('CR_Lab2_Desk_01',p['name']+' instrument bench',(xx,yy,z),.92,90,True,225)
  dc,de=desk.get_actor_bounds(False)
  prop('CR_Lab2_Computer_01_1',p['name']+' instrument terminal',(dc.x,dc.y,dc.z+de.z),.9,90,False,90)
  prop('CR_Lab2_Notebook',p['name']+' record',(dc.x,dc.y+35,dc.z+de.z),.8,0,False,40)
# Rusted corrugated real imported sheets on the high exterior facade; preserve entries and original signs.
for p in city['site']:
 x,y,z,w,d,h,s,front=[p[k] for k in ('x','y','z','w','d','h','side','front')]
 if p['kind'] not in ('research','containment'):
  for side in (-1,1):
   for j in range(4):
    fit('SM_Ind_War_Sheet_Metal_Corrugated_01',p['name']+' flank '+str((side,j)),(x+side*(w/2+58),y-d/2+(j+.5)*d/4,z+h*.51),(14,d/4-8,h*.81),0)
 # Actual shutter barrel and side guides: visibly open entry, no collision or barriers.
 if p['kind'] in ('depot','scrap','power','pump'):
  door=480 if p['kind'] in ('depot','scrap','power') else 320
  fit('SM_Shutter_Barrel_360',p['name']+' rolled barrel',(x,front-s*90,z+315),(door,72,75),1)
  for k in (-1,1):
   fit('SM_Shutter_BottomRail_360',p['name']+' jamb '+str(k),(x+k*(door/2+15),front-s*57,z+145),(25,22,290),0)
 # Street-side clutter beyond door lane inside grounded footprint edges.
 for signside in (-1,1):
  xx=x+signside*w*.40;yy=y+s*d*.37
  if p['kind'] in ('research','containment'):continue
  choices=['SM_Ind_Jun_Storage_Pallet_Wood_Trap_01','SM_Ind_Jun_Storage_Crate_Metal_Rusty_01','SM_Ind_Fac_Chain_Pile_Metal_Rusty_01','SM_Ind_Jun_Gear_Metal_Rusty_02']
  prop(choices[(city['site'].index(p)+int(signside>0))%len(choices)],p['name']+' stored equipment',(xx,yy,z),1.,90,True,215)
# Native foliage instance removal ONLY within building footprints or the boulevard; no whole actor or outside vegetation edits.
for a in before:
 for c in a.get_components_by_class(u.InstancedStaticMeshComponent):
  mesh=c.get_editor_property('static_mesh')
  if not mesh or not re.search(r'tree|pine|birch|spruce|oak|conifer|fir|poplar|maple|beech|bush|shrub|foliage|grass',mesh.get_name(),re.I):continue
  indices=[]
  for i in range(c.get_instance_count()):
   t=c.get_instance_transform(i,True)
   if not t:continue
   q=t.translation
   inside=any(abs(q.x-p['x'])<p['w']/2+90 and abs(q.y-p['y'])<p['d']/2+90 for p in city['site'])
   road=179680<q.x<201700 and abs(q.y-19510)<550
   if inside or road:indices.append(i)
  for i in reversed(indices):assert c.remove_instance(i)
  if indices:removed.append(dict(mesh=mesh.get_name(),count=len(indices)))
# Prior 24 surface and 13 B1 clearance checks re-run, floor unchanged.
for q in city['room_checks']:check(q['name'],q['x'],q['y'],q['z'])
for q in lab['checks']:check(q['label'],q['x'],q['y'],q['z'])
for q in city['road_checks']:
 h=u.SystemLibrary.line_trace_single_by_profile(world,V(q['x'],q['y'],q['hit'][0]+65),V(q['x'],q['y'],q['hit'][0]-70),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 t=h.to_tuple() if h else None
 assert t and t[0] and t[9] and t[9].get_actor_label()=='Hostile City | Hostile Boulevard road',q
 checks.append(dict(label='exact boulevard',x=q['x'],y=q['y'],z=q['hit'][0],clear=True,hit=t[9].get_actor_label()))
assert len(changed)==2,('expected two computer moves',changed)
for a in before:
 if a.get_path_name() not in changed:assert max(abs(v-w) for v,w in zip(tx(a),original[a.get_path_name()]))<.02,a.get_actor_label()
assert L.save_current_level();assert digest(src)==lab['sha256']
out=dict(source=src,source_sha256=lab['sha256'],map=dst,sha256=digest(dst),actors=len(made),previous_actors=len(before),deliberate_transforms=len(changed),checks=checks,placements=placements,distinct_assets=len(meshes),foliage_removed=removed,rooms=3,enemy_count=26)
(S/'HostileArtReceipt.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
u.log('EBM_HOSTILE_ART_PASS '+json.dumps({k:out[k] for k in ('actors','distinct_assets','deliberate_transforms','foliage_removed','sha256')}))
