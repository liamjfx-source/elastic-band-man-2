"""Native, additive Hostile City district: existing freight road to eight enterable blocks."""
import json, math, hashlib, sys, re
from pathlib import Path
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AssetShowroomCandidate-20261223'
S=R/'Saved'
sys.path.insert(0,str(S))
import east_reaches_plan as plan
rec=json.loads((S/'AssetShowroomReceipt.json').read_text(encoding='utf-8-sig'))
catalog=json.loads((S/'AssetShowroomCatalog.json').read_text(encoding='utf-8-sig'))
src=rec['map']; dst=src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomHostileCityD'
root='/Game/Generated/HostileCityExpansionD'
def digest(name):
 return hashlib.sha256(Path(chr(92)*2+'?'+chr(92)+str(R/'Content'/(name[6:]+'.umap'))).read_bytes()).hexdigest().upper()
assert digest(src)==rec['sha256']
E=u.get_editor_subsystem(u.EditorAssetSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert E.does_asset_exist(src) and not E.does_asset_exist(dst)
m=E.duplicate_asset(src,dst);assert m and E.save_loaded_asset(m,False) and L.load_level(dst)
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==dst
V=u.Vector
def trace(x,y,z,above=170,below=170,ignore=()):
 for cx in (False,True):
  h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z+above),V(x,y,z-below),u.Name('Pawn'),cx,list(ignore),u.DrawDebugTrace.NONE,True)
  if h:
   t=h.to_tuple()
   if t[0] and not t[1] and t[9]:return (float(t[5].z),float(t[7].z),t[9].get_actor_label())
 return None
assert trace(4838,59047,2050,450,450), 'native collision scene absent'
before=list(A.get_all_level_actors())
def transform(a):
 p=a.get_actor_location();q=a.get_actor_rotation();s=a.get_actor_scale3d()
 return (p.x,p.y,p.z,q.pitch,q.yaw,q.roll,s.x,s.y,s.z)
original={a.get_path_name():transform(a) for a in before}
checks=[]; ground_cache={}
def ground(x,y):
 k=(round(x,3),round(y,3))
 if k in ground_cache:return ground_cache[k]
 expected=plan.sampled(x,y)
 h=trace(x,y,expected,220,240,globals().get("made",[]))
 assert h and h[1]>.62 and abs(h[0]-expected)<190,('native terrain mismatch',x,y,expected,h)
 ground_cache[k]=h[0]
 return h[0]
# First verify the existing freight seam and the footprint envelopes.
Y=19510
X0=179680; X1=201700
plots=[
 ('Central Research Lab',184200,1,3000,2500,720,'research','steel'),
 ('Government Records & Security',188700,1,2900,2350,1050,'security','red'),
 ('Containment Annex',193200,1,3100,2500,800,'containment','steel'),
 ('Abandoned Tenements',197700,1,2800,2400,960,'ruins','brick'),
 ('Flooded Works Pump Station',184200,-1,2900,2500,740,'pump','red'),
 ('Derelict Transit Depot',188700,-1,3100,2450,640,'depot','brick'),
 ('Industrial Power Hall',193200,-1,3200,2600,900,'power','steel'),
 ('Scrap Exchange Warehouse',197700,-1,3100,2500,680,'scrap','red'),
]
geo=[]
for name,x,side,w,d,h,kind,pal in plots:
 y=Y+side*3300
 vals=[ground(x+i*w/2,y+j*d/2) for i in (-1,0,1) for j in (-1,0,1)]
 z=max(vals)+22
 front=y-side*d/2
 road_y=Y+side*550
 road_z=ground(x,road_y)+18
 rise=z-road_z
 assert abs(rise)/abs(front-road_y)<.48,('entrance grade',name,rise)
 geo.append(dict(name=name,x=x,y=y,side=side,w=w,d=d,h=h,kind=kind,pal=pal,z=z,low=min(vals),front=front,road_y=road_y,road_z=road_z,rise=rise))
for x in range(180000,201701,600):ground(x,Y)
# Existing non-terrain solid geometry cannot occupy the footprint.
for p in geo:
 for a in before:
  c,e=a.get_actor_bounds(False)
  if e.x>9000 or e.y>9000 or e.z<15:continue
  if abs(c.x-p['x'])<p['w']/2+e.x+35 and abs(c.y-p['y'])<p['d']/2+e.y+35 and c.z+e.z>p['low']+40:
   raise AssertionError(('occupied plot',p['name'],a.get_actor_label(),str(c)))
u.log('EBM_HOSTILE_CITY_SITE_PASS '+json.dumps(geo))
# Retain existing material and actual asset packages, with distinct industrial art.
matpaths={
 'steel':'/Game/Generated/HostileReach/M_Graphite_Steel',
 'red':'/Game/Generated/HostileReach/M_Oxidised_Red',
 'roof':'/Game/Generated/HostileReach/M_Oxidised_Roof',
 'concrete':'/Game/Generated/HostileReach/M_Quay_Concrete',
 'hazard':'/Game/Generated/HostileReach/M_Amber_Hazard_Paint',
 'warning':'/Game/Generated/HostileReach/M_Red_Warning_Fixture',
 'sodium':'/Game/Generated/HostileReach/M_Sodium_Fixture',
 'brick':'/Game/Generated/WoodlandStreetAndRiver/M_OldTerrace_02_SootedBrick',
 'asphalt':'/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_Asphalt',
 'glass':'/Game/Generated/WoodlandGlass/M_ClearWindow',
 'white':'/Game/Generated/RivercrestResortB/M_DryWhite'}
mats={k:E.load_asset(v) for k,v in matpaths.items()}
assert all(mats.values()),[k for k,v in mats.items() if not v]
cube=E.load_asset('/Engine/BasicShapes/Cube.Cube')
cyl=E.load_asset('/Engine/BasicShapes/Cylinder.Cylinder')
assert cube and cyl
assetpaths={a['name']:a['path'] for r in catalog['rooms'] for a in r['items']}
meshcache={}
def asset(name):
 if name not in meshcache:
  meshcache[name]=E.load_asset(assetpaths[name])
  assert isinstance(meshcache[name],u.StaticMesh),name
 return meshcache[name]
made=[]; enemies=[]; roomchecks=[];roadchecks=[];props=[]
def obj(cls,label,pos,rot=u.Rotator(),tags=(),part='Architecture'):
 a=A.spawn_actor_from_class(cls,V(*pos),rot);assert a,label
 a.set_actor_label('Hostile City | '+label);a.set_folder_path('Hostile City Expansion/'+part)
 a.set_editor_property('tags',[u.Name(t) for t in ('EBM_HOSTILE_CITY_EXPANSION','EBM_TREE_TRUNK_EXCLUDE',*tags)])
 made.append(a);return a
def mesh(obj,sm,mat,solid):
 c=obj.get_component_by_class(u.StaticMeshComponent);assert c
 c.set_static_mesh(sm)
 if mat:c.set_material(0,mats[mat])
 c.set_editor_property('use_default_collision',False)
 c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'))
 obj.set_actor_enable_collision(solid)
 return c
def box(label,pos,size,mat,solid=True,tags=(),rot=u.Rotator(),sm=None,part='Architecture'):
 a=obj(u.StaticMeshActor,label,pos,rot,tags,part)
 mesh(a,sm or cube,mat,solid);a.set_actor_scale3d(V(*(v/100 for v in size)));return a
def light(label,pos,rgb,intensity,radius):
 a=obj(u.PointLight,label,pos,part='Lighting');c=a.get_component_by_class(u.PointLightComponent)
 c.set_editor_property('mobility',u.ComponentMobility.MOVABLE);c.set_editor_property('intensity_units',u.LightUnits.LUMENS);c.set_editor_property('intensity',float(intensity));c.set_editor_property('attenuation_radius',float(radius))
 c.set_editor_property('light_color',u.Color(*rgb,255));c.set_editor_property('cast_shadows',False)
 return a
def sign(label,text,pos,yaw,size=46):
 a=obj(u.TextRenderActor,label,pos,u.Rotator(yaw=yaw),part='Wayfinding')
 c=a.get_component_by_class(u.TextRenderComponent);c.set_text(text);c.set_world_size(size)
 c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER);c.set_text_render_color(u.Color(255,222,133,255))
 a.set_actor_enable_collision(False);return a
def pin(name,x,y,z,category):
 return obj(u.TargetPoint,name+' map pin',(x,y,z),tags=('EBM_MAP_LANDMARK','EBM_MAP_LABEL='+name,'EBM_MAP_CATEGORY='+category),part='Wayfinding')
def prop(name,x,y,z,ratio=1.,yaw=0.,solid=True):
 sm=asset(name);a=obj(u.StaticMeshActor,name,(x,y,z),u.Rotator(yaw=yaw),part='Real asset dressing')
 mesh(a,sm,None,solid);a.set_actor_scale3d(V(ratio,ratio,ratio))
 c,e=a.get_actor_bounds(False)
 a.set_actor_location(V(x,y,z-(c.z-e.z-z)),False,False)
 props.append(dict(name=name,path=assetpaths[name],position=[x,y,z],scale=ratio))
 return a
def surface(label,rows,mat,tags=(),solid=True):
 # Rows of uniformly ordered cross-section vertices; both triangles wind upward.
 pts=[]; tris=[]
 origin=rows[0][0]
 for row in rows:
  pts.extend([(x-origin[0],y-origin[1],z-origin[2]) for x,y,z in row])
 n=len(rows[0])
 for i in range(len(rows)-1):
  for j in range(n-1):
   a=i*n+j;b=a+1;c=a+n;d=c+1
   for tri in ((a,b,c),(b,d,c)):
    x,y,z=[pts[v] for v in tri]
    cross=(y[0]-x[0])*(z[1]-x[1])-(y[1]-x[1])*(z[0]-x[0])
    assert abs(cross)>1
    tris.append(tri if cross<0 else (tri[0],tri[2],tri[1]))
 buf=u.GeometryScriptSimpleMeshBuffers();dm=u.DynamicMesh()
 buf.set_editor_property('vertices',[V(*p) for p in pts]);buf.set_editor_property('normals',[V(0,0,1)]*len(pts))
 buf.set_editor_property('triangles',[u.IntVector(*t) for t in tris]);buf.set_editor_property('uv0',[u.Vector2D((x+origin[0])/545,(y+origin[1])/545) for x,y,z in pts])
 u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buf);assert dm.get_triangle_count()==len(tris)
 opts=u.GeometryScriptCreateNewStaticMeshAssetOptions();opts.set_editor_property('enable_recompute_normals',True)
 opts.set_editor_property('enable_recompute_tangents',True);opts.set_editor_property('enable_collision',solid)
 if solid:opts.set_editor_property('collision_mode',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
 path=root+'/SM_'+re.sub('[^A-Za-z0-9]+','_',label)
 assert not E.does_asset_exist(path),path
 sm,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,path,opts)
 assert sm and E.save_loaded_asset(sm,False)
 a=obj(u.StaticMeshActor,label,origin,tags=tags,part='Roads and thresholds');mesh(a,sm,mat,solid);return a
# Follow real terrain at each strip vertex, not a horizontal floating road.
xs=[X0+i*(X1-X0)/math.ceil((X1-X0)/220) for i in range(math.ceil((X1-X0)/220)+1)]
def strip(label,offsets,mat,heights,tags):
 rows=[[(x,Y+d,heights(x,d)) for d in offsets] for x in xs]
 return surface(label,rows,mat,tags)
strip('Hostile Boulevard road',[-425,0,425],'asphalt',lambda x,d:ground(x,Y+d)+18,('EBM_HOSTILE_CITY_ROAD',))
for s in (-1,1):
 ds=sorted([s*425,s*550,s*680,s*800])
 strip('Boulevard shoulder '+('North' if s>0 else 'South'),ds,'concrete',lambda x,d:ground(x,Y+d)+(18 if abs(d)<560 else 2),('EBM_HOSTILE_CITY_WALK',))
# Every lane marking conforms to its underlying road surface.
for i in range(1,len(xs)-2,5):
 x=xs[i];xx=xs[i+1]
 surface('Lane marking '+str(i),[[(a,Y-8,ground(a,Y-8)+21),(a,Y+8,ground(a,Y+8)+21)] for a in (x,xx)],'hazard',solid=False)
# Entrance ramps, independent podiums, doors with full capsule width, and interiors.
junk=['SM_Ind_Aba_Storage_Barrel_Metal_Buckled_01','SM_Ind_Jun_Storage_Crate_Metal_Rusty_01','SM_Ind_Con_Supplies_Beam_Metal_Rusty_01','SM_Ind_Jun_Scrap_Cover_Metal_Weathered_01','SM_Ind_Jun_Tank_Metal_Rusty_01','SM_Ind_Fac_Chain_Pile_Metal_Rusty_01']
for p in geo:
 name,x,y,s,w,d,h,kind,pal,z,front,road_y,rz=[p[k] for k in ('name','x','y','side','w','d','h','kind','pal','z','front','road_y','road_z')]
 # Foundation is solid to below terrain, door threshold is level.
 bottom=p['low']-64;thick=z-bottom
 box(name+' grounded foundation',(x,y,bottom+thick/2),(w+30,d+30,thick),'concrete',tags=('EBM_MAP_BUILDING',))
 door=480 if kind in ('depot','scrap','power') else 320
 for side in (-1,1):
  box(name+' side '+str(side),(x+side*w/2,y,z+h/2),(42,d,h),pal)
  span=(w-door)/2
  box(name+' front pier '+str(side),(x+side*(door/2+span/2),front,z+h/2),(span,40,h),pal)
 box(name+' rear wall',(x,y+s*d/2,z+h/2),(w,42,h),pal)
 box(name+' doorway lintel',(x,front,z+(h+320)/2),(door,60,h-320),'steel')
 box(name+' roof',(x,y,z+h+38),(w+100,d+110,76),'roof')
 # Varied vertical rhythm, layered wall details and inset windows/vents.
 for k in range(-2,3):
  dx=k*(w/5)
  if k:
   box(name+' front recessed bay '+str(k),(x+dx,front-s*34,z+h*.56),(w/6,16,170),'glass' if kind in ('research','security','ruins') else 'steel',False)
   for q in (-1,1):
    box(name+' bay frame '+str((k,q)),(x+dx+q*w/12,front-s*47,z+h*.56),(16,24,205),'concrete',False)
  if kind in ('security','ruins'):
   box(name+' upper window '+str(k),(x+dx,front-s*38,z+h*.79),(w/7,19,135),'glass',False)
 for side in (-1,1):
  box(name+' corner upright '+str(side),(x+side*(w/2-26),front-s*35,z+h/2),(64,84,h),'steel')
  for k in (-1,0,1):
   box(name+' lateral buttress '+str((side,k)),(x+side*(w/2+20),y+k*d*.32,z+h/2),(58,73,h),'steel')
  box(name+' lower wall band '+str(side),(x+side*(w/2+26),y,z+110),(45,d,90),'concrete',False)
 box(name+' frontage fascia',(x,front-s*60,z+390),(min(2000,w-180),75,138),'steel')
 sign(name+' fascia',name.upper(),(x,front-s*103,z+378),-90 if s==1 else 90,53 if len(name)<21 else 40)
 for side in (-1,1):
  box(name+' doorway lamp '+str(side),(x+side*(door/2+45),front-s*62,z+272),(28,45,64),'sodium',False)
  light(name+' exterior lamp '+str(side),(x+side*(door/2+70),front-s*185,z+270),(255,173,83),18000,1000)
 # Ramp fits between native carriageway shoulder and solid entrance.
 n=math.ceil(abs(front-road_y)/160)
 ys=[road_y+(front-road_y)*i/n for i in range(n+1)]
 rows=[]
 for yy in ys:
  t=(yy-road_y)/(front-road_y)
  height=rz+(z-rz)*t
  row=[]
  for xx in (x-235,x,x+235):
   native=ground(xx,yy)
   # keep above terrain while settling to the level entrance.
   row.append((xx,yy,max(height,native+9) if t<.97 else z))
  rows.append(row)
 surface(name+' entry ramp',rows,'concrete',('EBM_HOSTILE_CITY_WALK',))
 # Outer foundation skirting at sides of project ramps, resolved against underlying terrain.
 for i in range(0,n,2):
  yy=(ys[i]+ys[min(i+2,n)])/2;t=(yy-road_y)/(front-road_y)
  top=rz+(z-rz)*t
  g=ground(x,yy)
  if top-g>12:box(name+' ramp footing '+str(i),(x,yy,(g+top)/2-5),(465,abs(ys[min(i+2,n)]-ys[i])+8,max(12,top-g-10)),'concrete',False,part='Roads and thresholds')
 # Central corridor is reserved, props and chambers are placed to either side.
 for dx in (-w*.31,w*.31):
  for dy in (-d*.29,d*.29):
   light(name+' interior',(x+dx,y+dy,z+350),(210,224,242) if kind=='research' else (255,181,112),180000,1600)
   box(name+' overhead fixture',(x+dx,y+dy,z+h-70),(300,58,22),'sodium',False)
 # Interior partition wings: open passage at centre, rear passage around each side.
 for side in (-1,1):
  wall_len=w*.29
  box(name+' interior partition '+str(side),(x+side*(w*.31),y+s*d*.11,z+150),(wall_len,34,300),'steel')
 if kind in ('research','containment'):
  for dx in (-w*.31,w*.31):
   for dy in (-d*.30,d*.31):
    prop('CR_Lab2_Capsule_01' if dy*s>0 else 'CR_Lab2_Computer_01',x+dx,y+dy,z,1.,90 if dx<0 else -90)
  for dx in (-w*.17,w*.17):
   prop('CR_Lab2_Desk_01',x+dx,y+s*d*.36,z,.95,0)
  sign(name+' interior sign','CONTAINMENT  /  RESEARCH',(x,y+s*d*.36,z+300),-90 if s==1 else 90,39)
  if kind=='containment':
   for i in range(5):
    box(name+' cell grille '+str(i),(x-w*.25+i*75,y+s*d*.24,z+145),(20,45,270),'steel')
 elif kind=='security':
  for dx in (-w*.30,w*.30):
   prop('CR_Lab2_Computer_01',x+dx,y+s*d*.27,z,1.,180)
   box(name+' security counter',(x+dx,y-s*d*.18,z+63),(220,85,126),'steel')
 elif kind in ('pump','power'):
  for dx in (-w*.31,w*.31):
   box(name+' process vessel',(x+dx,y+s*d*.23,z+225),(255,255,450),'steel',True,sm=cyl)
   box(name+' riser pipe',(x+dx,y+s*d*.23,z+485),(55,55,165),'red',True,sm=cyl)
   for i in range(3):box(name+' pipe riser '+str(i),(x+dx+i*70,y-s*d*.28,z+155),(32,32,310),'red',True,sm=cyl)
   prop(junk[0],x+dx,y-s*d*.11,z,1.2)
  if kind=='pump':
   # Sealed chemical sump as a visible environmental danger; no damage claim.
   box(name+' sump retaining floor',(x-w*.31,y+s*d*.33,z+10),(450,330,20),'red')
   box(name+' chemical surface',(x-w*.31,y+s*d*.33,z+21),(424,300,3),'warning',False)
 elif kind=='ruins':
  for side in (-1,1):
   box(name+' broken wall fragment',(x+side*w*.26,y+s*d*.29,z+75),(300,40,150),'brick')
   prop(junk[3],x+side*w*.25,y-s*d*.24,z,1.,side*24)
   prop(junk[5],x+side*w*.32,y+s*d*.19,z,.9,side*44)
 else:
  for i,dx in enumerate((-w*.32,w*.32)):
   for j,dy in enumerate((-d*.28,d*.30)):
    prop(junk[(i*2+j)%len(junk)],x+dx,y+dy,z,1.1,(i-j)*36)
  for side in (-1,1):
   box(name+' storage shelf upright',(x+side*w*.40,y+s*d*.22,z+155),(50,380,310),'red')
 # Actual imported assets outside at plot edge.
 prop(junk[1],x+w*.39,front-s*300,ground(x+w*.39,front-s*300),1.2,22)
 prop(junk[0],x-w*.38,front-s*280,ground(x-w*.38,front-s*280),1.15,0)
 pin(name,x,front-s*180,z,'City' if kind in ('security','ruins') else 'Lab' if kind in ('research','containment') else 'Industrial')
 # Native capsule + interior floor tests in the door, main aisle and rear.
 for yy in (front+s*115,y,y+s*d*.36):
  hit=trace(x,yy,z,38,65)
  cap=u.SystemLibrary.capsule_trace_single_by_profile(world,V(x,yy,z+98),V(x,yy,z+99),38,90,u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
  roomchecks.append(dict(name=name,x=x,y=yy,z=z,clear=bool(hit and abs(hit[0]-z)<5 and hit[1]>.9 and not cap),hit=hit))
 # Guards stay off the entrance center line. Bosses are in research and containment only.
 for j,dx in enumerate((-w*.23,w*.23)):
  xx=x+dx; yy=Y+s*1160
  zz=ground(xx,yy)
  level=2+(plots.index(next(k for k in plots if k[0]==name))//2)
  if kind in ('research','containment') and j==1:level=6 if kind=='research' else 8
  kindtag='warden' if level>=6 else 'runner' if j==1 else 'patrol'
  nam=('Research Warden' if kind=='research' else 'Containment Overseer') if level>=6 else name.split()[0]+' '+('Pursuer' if j else 'Sentinel')
  mark=obj(u.TargetPoint,nam,(xx,yy,zz+4),u.Rotator(yaw=-90 if s==1 else 90),('EBM_HOSTILE_FREIGHT_ENEMY','EnemyName='+nam,'EnemyLevel='+str(level),'EnemyKind='+kindtag,'EnemyLeash=1250'),part='Encounters')
  mark.set_actor_enable_collision(False);enemies.append(dict(name=nam,level=level,position=[xx,yy,zz+4]))
# Distinct street furniture and lamps, no friendly city props.
for x in range(181000,201000,2000):
 for s in (-1,1):
  yy=Y+s*930;z=ground(x,yy)
  box('Street lamp pole',(x,yy,z+235),(24,24,470),'steel',True,sm=cyl,part='Street dressing')
  box('Street lamp arm',(x,yy-s*120,z+462),(38,240,28),'steel',False,part='Street dressing')
  box('Street sodium fixture',(x,yy-s*240,z+440),(66,95,33),'sodium',False,part='Street dressing')
  light('Boulevard light',(x,yy-s*260,z+421),(255,170,82),16000,1050)
# Industrial gateway with open carriageway, no blocking bar.
gx=181450;gz=ground(gx,Y)
for side in (-1,1):
 yy=Y+side*720; g=ground(gx,yy)
 box('Hostile Boulevard gateway pillar',(gx,yy,g+360),(140,140,720),'steel')
 box('Gateway warning beacon',(gx,yy,g+755),(76,76,70),'warning',False)
 light('Gateway red beacon',(gx,yy,g+790),(255,65,50),18000,1000)
box('Hostile Boulevard gateway lintel',(gx,Y,gz+740),(95,1540,165),'red')
sign('Hostile city gateway','HOSTILE CITY   /   RESTRICTED ZONE',(gx-62,Y,gz+724),180,65)
pin('Hostile City Boulevard',gx,Y,gz,'City')
# Local color grade only; existing Friendly City mood remains unchanged.
mood_cls=getattr(u,'EBMHostileMoodVolume',None);assert mood_cls, 'missing existing hostile mood class'
mood=obj(mood_cls,'Hostile City colour grade',((X0+X1)/2,Y,1500),part='Mood')
mood.configure_bounds(V((X1-X0)/2+100,6600,3800))
for x in range(180000,201701,700):
 h=trace(x,Y,ground(x,Y)+18,60,70)
 roadchecks.append(dict(x=x,y=Y,clear=bool(h and h[1]>.8 and h[2]=='Hostile City | Hostile Boulevard road' and abs(h[0]-(ground(x,Y)+18))<12),hit=h))
assert all(r['clear'] for r in roomchecks),('interior check failed',[r for r in roomchecks if not r['clear']])
assert all(r['clear'] for r in roadchecks),('road check failed',[r for r in roadchecks if not r['clear']])
changed=[]
for a in before:
 old=original[a.get_path_name()];new=transform(a)
 if any(abs(v-w)>.02 for v,w in zip(old,new)):
  changed.append((a.get_actor_label(),old,new))
assert not changed,('prior transforms changed',changed[:20])
assert L.save_current_level()
assert digest(src)==rec['sha256'],'base map altered'
spawn=[180150,Y,ground(180150,Y)+110]
out=dict(source=src,map=dst,source_sha256=rec['sha256'],sha256=digest(dst),actors=len(made),prior_actors=len(before),site=geo,road_length_m=(X1-X0)/100,road_checks=roadchecks,room_checks=roomchecks,props=props,enemies=enemies,spawn=spawn,local_mood=True)
(S/'HostileCityExpansionReceipt.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
u.log('EBM_HOSTILE_CITY_PASS actors=%d plots=%d enemies=%d props=%d rooms=%d roads=%d'%(len(made),len(geo),len(enemies),len(props),len(roomchecks),len(roadchecks)))
