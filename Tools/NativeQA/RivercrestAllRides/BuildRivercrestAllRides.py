"""UE 5.9 dry ride motion/art overlay. Standalone commandlet; never edits source map."""
import json, math, os, sys
from pathlib import Path
import unreal as u

stage=Path(__file__).resolve().parent
sys.path.insert(0,str(stage))
from rivercrest_movable_layout import (_DryAssembly,_dry_tea,_dry_bump,_dry_swings,_dry_express,_dry_viking,
 _dry_drop,_dry_scramble,_dry_rocket,_dry_spiral,_dry_kites,_dry_airship,_dry_ghost)
from PrepareRivercrestMovingGLB import prepare
V=u.Vector
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
S=R/'Saved'
A=u.get_editor_subsystem(u.EditorActorSubsystem)
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
source_path=Path(os.environ.get('EBM_DRY_RIDES_RECEIPT',str(S/'RivercrestGroundedBReceipt.json')))
rec=json.loads(source_path.read_text(encoding='utf-8-sig'))
src=rec['map']
dst=os.environ.get('EBM_DRY_RIDES_DST',src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeAllRidesA')
assert src!=dst and all(k in dst for k in ('AlpineSkiTrade','RivercrestResort'))
assert E.does_asset_exist(src) and not E.does_asset_exist(dst)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
suffix=os.environ.get('EBM_DRY_RIDES_SUFFIX','AnimatedDryRidesA')
assert suffix.isascii() and suffix.isalnum()
asset_root='/Game/Generated/ValleyPark/'+suffix
E.make_directory(asset_root)
r=A.get_all_level_actors()
c=E.duplicate_asset(src,dst)
assert c and E.save_loaded_asset(c,False) and L.load_level(dst)
world=W.get_editor_world()
assert world.get_path_name().split('.')[0]==dst
actors=A.get_all_level_actors()
byname={a.get_actor_label():a for a in actors}
RIDE=u.Name('EBM_RIVERCREST_DRY_RIDE')
MOVING=u.Name('EBM_RIVERCREST_DRY_MOVING')
ART=u.Name('EBM_RIVERCREST_DRY_RIDE_ART')
PARK=u.Name('EBM_VALLEYPARK')
assert not any(a.actor_has_tag(RIDE) for a in actors)
assert sum(a.actor_has_tag(u.Name('EBM_RIVERCREST_COASTER')) for a in actors)==1
assert sum(a.actor_has_tag(u.Name('EBM_RIVERCREST_SLIDE')) for a in actors)>=20
ROOT_FOLDER='Northern Reach/Valley Theme Park/Playable Dry Rides'
M={}
def actor(cls,name,p,key,yaw=0.,moving=False,upright=False,tags=()):
 a=A.spawn_actor_from_class(cls,V(*p),u.Rotator(yaw=yaw));assert a,name
 a.set_actor_label(name);a.set_folder_path(ROOT_FOLDER+'/'+key)
 basic=[PARK,ART,u.Name('RideId='+key)]
 if moving:basic.append(MOVING)
 if upright:basic.append(u.Name('RideUpright'))
 a.set_editor_property('tags',basic+list(tags));return a
def bind(a,mesh,mat,moving):
 x=a.get_component_by_class(u.StaticMeshComponent);assert x
 x.set_static_mesh(mesh)
 if mat:x.set_material(0,mat)
 x.set_editor_property('use_default_collision',False)
 x.set_collision_profile_name(u.Name('NoCollision'))
 if moving:x.set_mobility(u.ComponentMobility.MOVABLE)
 a.set_actor_enable_collision(False)
 return x
def mat(k):
 if k not in M:
  for p in ('/Game/Generated/RivercrestResortB/M_','/Game/Generated/RivercrestResort/M_'):
   a=E.load_asset(p+k)
   if a:M[k]=a;break
  assert k in M,k
 return M[k]
def mesh_batch(key,name,b,moving):
 made=[]
 for i,(k,(vs,ts)) in enumerate(b.parts.items()):
  if not ts:continue
  org=vs[0]
  buffer=u.GeometryScriptSimpleMeshBuffers();d=u.DynamicMesh()
  buffer.set_editor_property('vertices',[V(x-org[0],y-org[1],z-org[2]) for x,y,z in vs])
  buffer.set_editor_property('uv0',[u.Vector2D(x/350.,y/350.) for x,y,z in vs])
  buffer.set_editor_property('triangles',[u.IntVector(*t) for t in ts])
  u.GeometryScript_MeshEdits.append_buffers_to_mesh(d,buffer)
  assert d.get_triangle_count()==len(ts),(key,k,len(ts),d.get_triangle_count())
  p=asset_root+'/SM_'+key+'_'+('Motion' if moving else 'Station')+str(i)
  assert not E.does_asset_exist(p),('Use a fresh EBM_DRY_RIDES_SUFFIX after a failed run',p)
  o=u.GeometryScriptCreateNewStaticMeshAssetOptions()
  o.set_editor_property('enable_collision',False)
  o.set_editor_property('enable_recompute_normals',True);o.set_editor_property('enable_recompute_tangents',True)
  m,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d,p,o)
  assert m and E.save_loaded_asset(m,False),(key,name)
  a=actor(u.StaticMeshActor,name+' '+k,org,key,moving=moving)
  bind(a,m,mat(k),moving);made.append(a)
 return made

def place_imported(key,name,stage_origin,scale,yaw,row,moving):
 filename,offset,upright=row
 folder=asset_root+'/'+key+'/'+filename
 parts=E.list_assets(folder,recursive=True,include_folder=False) if E.does_directory_exist(folder) else []
 if not parts:
  task=u.AssetImportTask()
  for attr,value in dict(filename=str(cache/(filename+'.glb')),destination_path=folder,
      automated=True,save=True,replace_existing=False).items():task.set_editor_property(attr,value)
  u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
  parts=E.list_assets(folder,recursive=True,include_folder=False)
 ms=[E.load_asset(s) for s in parts]
 found=[m for m in ms if isinstance(m,u.StaticMesh)]
 assert len(found)==1,(name,filename,[m.get_name() for m in found])
 pos=art_xyz(stage_origin,scale,yaw,offset)
 a=actor(u.StaticMeshActor,name+' '+filename,pos,key,yaw,moving,upright)
 bind(a,found[0],None,moving);a.set_actor_scale3d(V(scale,scale,scale));return a

def art_xyz(origin,scale,yaw,glb):
    # Unreal 5.9 GLTFCore ConversionUtilities.h ConvertVec3={x,z,y}.
    x,y,z=(glb[0]*scale*100.,glb[2]*scale*100.,glb[1]*scale*100.)
    c=math.cos(math.radians(yaw));s=math.sin(math.radians(yaw))
    return origin[0]+x*c-y*s,origin[1]+x*s+y*c,origin[2]+z

def ground(x,y,expected):
 h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,expected+65.),V(x,y,expected-175.),
        u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 if not h:return None
 t=h.to_tuple()
 if not t[0] or t[1] or abs(t[5].z-expected)>40. or t[7].z<.72:return None
 p=V(x,y,t[5].z+104.)
 b=u.SystemLibrary.capsule_trace_single_by_profile(world,p,V(x,y,p.z+.5),38.,90.,
       u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 if b:return None
 return x,y,t[5].z+3.
def locate(x,y,z):
 for dx,dy in ((0,0),(-100,0),(100,0),(0,80),(0,-80),(-190,0),(190,0)):
  p=ground(x+dx,y+dy,z)
  if p:return p
 raise RuntimeError('Board/exit capsule blocked near '+str((x,y,z)))

def spline(xy,step=116.):
 pts=[]
 for i,a in enumerate(xy):
  p=xy[(i-1)%len(xy)];b=xy[(i+1)%len(xy)];q=xy[(i+2)%len(xy)]
  n=max(3,math.ceil(math.dist(a,b)/step))
  for j in range(n):
   t=j/n
   pts.append(tuple(.5*(2*k0+(k1-k_)*t+(2*k_-5*k0+4*k1-k2)*t*t+
            (-k_+3*k0-3*k1+k2)*t*t*t) for k_,k0,k1,k2 in zip(p,a,b,q)))
 return pts
def polar(x,y,z,r,a):
 return (x+r*math.cos(a),y+r*math.sin(a),z)
def configuration(id,x,y,z,fixed):
 p=(x,y,z);path=[];closed=True;axis=(0.,0.,1.);height=None
 if id=='TeaCupDerby':
  at=(x+600,y,z+80)
 elif id=='BumperGarage':
  at=(x-755,y-475,z+109)
  path=spline([(x+a,y+b,z+80) for a,b in ((-755,-475),(-410,-558),(220,-540),(795,-494),(948,-171),
       (900,282),(694,505),(192,550),(-390,515),(-845,466),(-972,185),(-927,-235))])
 elif id=='CloudSwings':
  at=polar(x,y,z+306,830,.17)
 elif id=='AlpineExpress':
  t=-math.acos(-430./1300.)
  path=[(x+1300*math.cos(t+i*math.tau/110),y+760*math.sin(t+i*math.tau/110),z+27) for i in range(110)]
  at=(x-430,y-746,z+102)
 elif id=='TimberViking':
  p=(x,y,z+1350);at=(x-56,y+63,z+237);axis=(0.,1.,0.)
 elif id=='SkylineDrop':
  p=(x,y,z+543);at=(x+410,y,z+567);height=2120.
 elif id=='TurbineScrambler':
  at=(x+877,y,z+257)
 elif id=='RocketOrbit':
  at=(x+750,y,z+350)
 elif id=='SpiralHelterSkelter':
  closed=False
  path=[polar(x,y,z+1275.-1238.*i/78.,300.+185.*i/78.,(-.25+2.74*i/78.)*math.tau) for i in range(79)]
  at=(x,y-300,z+1293)
 elif id=='KiteFlyer':
  p=(x,y,z+1880);at=(x+285,y,z+677);axis=(0.,1.,0.)
 elif id=='PanoramaAirships':
  at=(x+682,y,z+851)
 elif id=='GhostStation':
  path=spline([(x+a,y+b,z+42) for a,b in ((-562,-1005),(-562,-681),(-562,-310),(-572,255),(-400,458),
           (0,507),(475,448),(562,191),(562,-300),(562,-697),(562,-1025),(291,-1240),
           (0,-1246),(-315,-1210))],83)
  at=(x-562,y-1005,z+96)
  # Complete the visible circuit using fixed rails with short jobs. Existing
  # entrance rails remain as the first visual rail beds.
  for i,q in enumerate(path):
   n=path[(i+1)%len(path)];a=math.atan2(n[1]-q[1],n[0]-q[0])
   for side in (-1,1):
    dx=-38*side*math.sin(a);dy=38*side*math.cos(a)
    fixed.tube('DrySteel',[(q[0]+dx,q[1]+dy,q[2]),(n[0]+dx,n[1]+dy,n[2])][0],
               [(q[0]+dx,q[1]+dy,q[2]),(n[0]+dx,n[1]+dy,n[2])][1],8,8,7)
   if i%2==0:fixed.prism('DryDeck',(q[0],q[1],z+20),(29,106,15),a)
 else:raise KeyError(id)
 return p,at,path,closed,axis,height
def fmt(v):
 return ','.join('%.1f'%x for x in v)
evidence=[]
def register(key,name,mode,board,exit,pivot,seat,path,loop,axis,height,statics,moving):
 assert mode in ('spin','swing','tower','train','drive','slide','darkride','wheel')
 assert statics and moving and len(set(r.get_actor_label() for r in moving))==len(moving)
 if mode in ('train','drive','slide','darkride'):
  assert len(path)>=15 and 1.<max(math.dist(a,b) for a,b in zip(path,path[1:]))<420.
 tags=[RIDE,u.Name('RideName='+name),u.Name('RideProfile='+mode),
       u.Name('RideCenter='+fmt(pivot)),u.Name('RideExit='+fmt(exit)),u.Name('RideSeat='+fmt(seat)),u.Name('RideAxis='+fmt(axis))]
 # Runtime treats slide as open and all other path types as closed.
 if path and loop:path=path+[path[0]]
 if height:tags.append(u.Name('RideHeight=%.1f'%height))
 for idx,q in enumerate(path):
  tags.append(u.Name('RidePoint=%04d:%s'%(idx,fmt(q))))
 b=actor(u.TargetPoint,'Board '+name,board,key,tags=tags);b.set_actor_enable_collision(False)
 evidence.append(dict(id=key,name=name,profile=mode,board=list(board),exit=list(exit),pivot=list(pivot),
      seat=list(seat),axes=list(axis),closed=bool(loop and path),path_samples=len(path),
      fixed_meshes=len(statics),moving_meshes=len(moving),native_board_exit_capsule_clear=True,
      wheel_upright_cabins=sum(t.actor_has_tag(u.Name('RideUpright')) for t in moving)))

rows=[
 ('TeaCupDerby','Tea_Cup_Derby','Tea Cup Derby','spin',40000,49200,1320,1,_dry_tea),
 ('BumperGarage','Bumper_Garage','Bumper Garage','drive',47200,49200,1180,1,_dry_bump),
 ('CloudSwings','Cloud_Swings','Cloud Swings','spin',54350,49200,1450,1,_dry_swings),
 ('AlpineExpress','Alpine_Express','Alpine Express','train',62250,49200,1480,1,_dry_express),
 ('TimberViking','Timber_Viking','Timber Viking','swing',40000,56500,1280,-1,_dry_viking),
 ('SkylineDrop','Skyline_Drop','Skyline Drop','tower',47200,56500,1340,-1,_dry_drop),
 ('TurbineScrambler','Turbine_Scrambler','Turbine Scrambler','spin',54350,56500,1450,-1,_dry_scramble),
 ('RocketOrbit','Rocket_Orbit','Rocket Orbit','spin',62250,56500,1450,-1,_dry_rocket),
 ('SpiralHelterSkelter','Spiral_Helter_Skelter','Spiral Helter Skelter','slide',40000,64400,1430,-1,_dry_spiral),
 ('KiteFlyer','Kite_Flyer','Kite Flyer','swing',47200,64400,1400,-1,_dry_kites),
 ('PanoramaAirships','Panorama_Airships','Panorama Airships','spin',54350,64400,1400,-1,_dry_airship),
 ('GhostStation','Ghost_Station','Ghost Station','darkride',62250,64400,1580,-1,_dry_ghost),
]
for key,legacy,name,mode,x,y,hy,side,design in rows:
 prefix='Rivercrest_East_'+legacy
 base=byname.get(prefix+'_Terrace');assert base,prefix
 z=base.get_actor_location().z
 q=y+side*(hy-244.)
 board=locate(x,q,z);exit=locate(x+188.,q-side*89.,z)
 retained=[a for n,a in byname.items() if n.startswith(prefix+'_Part_')]
 assert 3<=len(retained)<=14,(name,[a.get_actor_label() for a in retained])
 fixed=_DryAssembly(key+'Fixed');moving=_DryAssembly(key+'Moving')
 design(fixed,moving,x,y,z)
 pivot,seat,path,loop,axis,height=configuration(key,x,y,z,fixed)
 f=mesh_batch(key,name+' fixed',fixed,False);m=mesh_batch(key,name+' moving',moving,True)
 for a in retained:assert A.destroy_actor(a)
 register(key,name,mode,board,exit,pivot,seat,path,loop,axis,height,f,m)

source_art=os.environ.get('EBM_RIVERCREST_RIDE_SOURCE_GLB_DIR')
cache=Path(os.environ.get('EBM_RIVERCREST_RIDE_ART_CACHE',str(stage/'PrivateArticulationCache')))
if not (cache/'ArticulationManifest.json').is_file():
 assert source_art,'Set EBM_RIVERCREST_RIDE_SOURCE_GLB_DIR to the local original CC0 GLB cache'
 prepare(Path(source_art),cache)
manifest=json.loads((cache/'ArticulationManifest.json').read_text(encoding='utf-8-sig'))
for key,name,mode,b0,board_xy in (
    ('SummitWheel','Summit Wheel','wheel','Summit_Wheel_Terrace',(22180.,65000.)),
    ('CloudCarousel','Cloud Carousel','spin','Cloud_Carousel_Terrace',(28785.,61750.))):
 orig=byname.get(name);base=byname.get(b0)
 assert orig and base,name
 z=base.get_actor_location().z
 o=orig.get_actor_location();origin=(o.x,o.y,o.z)
 yaw=orig.get_actor_rotation().yaw
 sc=orig.get_actor_scale3d();scale=sc.x
 assert .45<scale<4. and abs(sc.y-scale)<.005 and abs(sc.z-scale)<.005
 board=locate(board_xy[0],board_xy[1],z);exit=locate(board_xy[0]-147.,board_xy[1]+122.,z)
 f=[];m=[]
 for i,row in enumerate(manifest[key]['parts']):
  a=place_imported(key,name,origin,scale,yaw,row,i>0)
  (m if i else f).append(a)
 if mode=='wheel':
  pivot=art_xyz(origin,scale,yaw,(0.,7.,-.27))
  seat=art_xyz(origin,scale,yaw,(0.,.70,-.27))
  theta=math.radians(yaw)
  axis=(-math.sin(theta),math.cos(theta),0.)
 else:
  pivot=origin
  seat=art_xyz(origin,scale,yaw,(2.18,.66,.3))
  axis=(0.,0.,1.)
 assert A.destroy_actor(orig),name
 register(key,name,mode,board,exit,pivot,seat,[],False,axis,None,f,m)
assert len(evidence)==14 and len({n['id'] for n in evidence})==14 and sum(p['moving_meshes'] for p in evidence)>35
assert L.save_current_level()
spec=dict(map=dst,source_unchanged=src,native_board_exit_capsule_checks=28,dry_rides=evidence,
    imported_asset_hashes={k:v['sha256'] for k,v in manifest.items()},
    coaster_and_slides_preserved=True,
    camera=[*evidence[-2]['board'][:2],evidence[-2]['board'][2]+98.,-11.,0.,0.],
    all_ride_runtime_cycles_still_require_separate_smoke=True)
(S/'RivercrestAllRidesReceipt.json').write_text(json.dumps(spec,indent=2),encoding='utf-8')
u.log('RIVERCREST_DRY_ART_NATIVE_PASS '+str([(p['name'],p['profile'],p['moving_meshes']) for p in evidence]))
