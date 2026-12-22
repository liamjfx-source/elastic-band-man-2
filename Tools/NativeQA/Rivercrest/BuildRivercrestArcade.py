"""Add Rivercrest's free-play arcade to a new sibling map. UE 5.9 editor Python."""
import json
import math
import os
from pathlib import Path
import sys
import unreal as u

V=u.Vector
P=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
S=P/'Saved'
sys.path.insert(0,str(S))
import northern_reach_plan as nr
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
receipt_path=Path(os.environ.get('EBM_ARCADE_BASE_RECEIPT',str(S/'RivercrestResortReceipt.json')))
rec=json.loads(receipt_path.read_text(encoding='utf-8-sig'))
src=rec['map']
assert E.does_asset_exist(src) and not W.get_game_world(),src
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),'Save unrelated editor work before generation'
dst=os.environ.get('EBM_ARCADE_DST',src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeA')
assert not E.does_asset_exist(dst),'Safety: use fresh destination filename'
loaded=E.duplicate_asset(src,dst)
assert loaded and E.save_loaded_asset(loaded,False) and L.load_level(dst)
world=W.get_editor_world()
assert world.get_path_name().split('.')[0]==dst
root='/Game/Generated/ValleyPark/Arcade'
E.make_directory(root)
T=u.AssetToolsHelpers.get_asset_tools()
ML=u.MaterialEditingLibrary
CUBE=E.load_asset('/Engine/BasicShapes/Cube')
CYL=E.load_asset('/Engine/BasicShapes/Cylinder')
assert CUBE and CYL
R=u.Name('EBM_RIVERCREST_ARCADE_GEOMETRY')
PARK=u.Name('EBM_VALLEYPARK')
cabtag=u.Name('EBM_RIV_ARCADE_CABINET')
stationtag=u.Name('EBM_RIVERCREST_ARCADE')
M={}
for key,(rgb,rough,glow) in {
 'Brick':((.35,.16,.094),.94,0),'Foot':((.281,.249,.205),.91,0),
 'Stone':((.30,.32,.33),.89,0),'Slate':((.041,.056,.072),.52,0),
 'Roof':((.079,.136,.117),.58,0),'Metal':((.095,.142,.17),.43,0),
 'Trim':((.73,.62,.42),.62,0),'Cream':((.88,.86,.77),.62,0),
 'Mural':((.087,.113,.22),.74,0),'Carpet':((.075,.036,.109),.93,0),
 'Tile':((.227,.23,.31),.69,0),'Black':((.012,.02,.029),.44,0),
 'Glass':((.075,.22,.23),.27,0), 'Cyan':((.039,.76,.74),.31,2.),
 'Amber':((.85,.39,.054),.32,2.),'Pink':((.79,.112,.46),.29,1.6),
 'Ceiling':((.70,.82,.91),.59,4.),'Blue':((.041,.18,.56),.48,0),
 'Red':((.56,.055,.09),.49,0),'Upholstery':((.37,.028,.15),.69,0),
 'Purple':((.25,.079,.36),.54,0),'Orange':((.83,.29,.042),.47,0),
 'Timber':((.22,.112,.059),.72,0),
}.items():
 k='M_RivercrestArcade_'+key
 asset=root+'/'+k
 mat=E.load_asset(asset) if E.does_asset_exist(asset) else None
 if not mat:
  mat=T.create_asset(k,root,u.Material,u.MaterialFactoryNew());assert mat,key
  for pin,value,y in ((u.MaterialProperty.MP_BASE_COLOR,rgb,0),
                       (u.MaterialProperty.MP_EMISSIVE_COLOR,tuple(k*glow for k in rgb),110)):
   if y and not glow:continue
   c=ML.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-350,y)
   c.set_editor_property('constant',u.LinearColor(*value,1.))
   ML.connect_material_property(c,'',pin)
  c=ML.create_material_expression(mat,u.MaterialExpressionConstant,-350,180)
  c.set_editor_property('r',rough);ML.connect_material_property(c,'',u.MaterialProperty.MP_ROUGHNESS)
  if key in ('Foot','Tile'):mat.set_editor_property('two_sided',True)
  assert E.save_loaded_asset(mat,False)
 M[key]=mat

def spawn(cls,n,p,yaw=0,f='Building',tags=()):
 a=A.spawn_actor_from_class(cls,V(*p),u.Rotator(yaw=yaw));assert a,n
 a.set_actor_label(n);a.set_folder_path('Northern Reach/Valley Theme Park/Rivercrest Arcade/'+f)
 a.set_editor_property('tags',[R,PARK,*tags]);return a
def setup(a,mesh,mat,solid):
 c=a.get_component_by_class(u.StaticMeshComponent)
 c.set_static_mesh(mesh);c.set_material(0,M[mat]);c.set_editor_property('use_default_collision',False)
 c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'))
 return c
def box(n,p,sz,k,solid=False,yaw=0,f='Building',tags=(),shape=CUBE):
 assert min(sz)>0,(n,sz)
 a=spawn(u.StaticMeshActor,n,p,yaw,f,tags)
 setup(a,shape,k,solid);a.set_actor_scale3d(V(*(d/100. for d in sz)));return a
def text(n,s,loc,yaw=90,size=50,k=(247,239,222),f='Signs'):
 a=spawn(u.TextRenderActor,n,loc,yaw,f)
 c=a.get_component_by_class(u.TextRenderComponent)
 c.set_text(s);c.set_world_size(size);c.set_text_render_color(u.Color(*k,255))
 c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
 return a
def ground0(x,y):
 xx=math.floor((x+120000)/600)*600-120000
 yy=math.floor((y-6600)/600)*600+6600
 s=(x-xx)/600;t=(y-yy)/600
 a=nr.height(xx,yy);b=nr.height(xx+600,yy);c=nr.height(xx,yy+600);d=nr.height(xx+600,yy+600)
 return a+(b-a)*s+(c-a)*t if s+t<=1 else d+(c-d)*(1-s)+(b-d)*(1-t)
def hit(x,y,z0,z1):
 r=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z0),V(x,y,z1),
     u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 return r.to_tuple() if r else None
def ground(x,y):
 z=ground0(x,y);h=hit(x,y,z+74,z-160)
 return h[5].z if h and abs(h[5].z-z)<65 else z
def static_mesh(n,vs,faces,mat,solid=False):
 base=vs[0];path=root+'/SM_'+n
 mesh=E.load_asset(path) if E.does_asset_exist(path) else None
 if not mesh:
  b=u.GeometryScriptSimpleMeshBuffers();d=u.DynamicMesh()
  b.set_editor_property('vertices',[V(x-base[0],y-base[1],z-base[2]) for x,y,z in vs])
  b.set_editor_property('uv0',[u.Vector2D(x/240.,y/240.) for x,y,z in vs])
  b.set_editor_property('triangles',[u.IntVector(*p) for p in faces])
  u.GeometryScript_MeshEdits.append_buffers_to_mesh(d,b);assert d.get_triangle_count()==len(faces),(n,len(faces))
  o=u.GeometryScriptCreateNewStaticMeshAssetOptions()
  o.set_editor_property('enable_collision',solid)
  if solid:o.set_editor_property('collision_mode',u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
  o.set_editor_property('enable_recompute_normals',True);o.set_editor_property('enable_recompute_tangents',True)
  mesh,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d,path,o)
  assert mesh and E.save_loaded_asset(mesh,False),n
 a=spawn(u.StaticMeshActor,n,base,0,'Paths');setup(a,mesh,mat,solid)
 return a
# Low meadow southwest of the old midway, below Granite Lightning but well out of
# its overhead envelope. Entrance faces north toward the existing public midway.
cx,cy=22500.,50650.
rx,ry=2800.,1900.
left,right=cx-rx,cx+rx
south,north=cy-ry,cy+ry
grid=[ground(cx+rx*i/5.,cy+ry*j/4.) for i in range(-5,6) for j in range(-4,5)]
deck=max(grid)+29.
assert max(grid)-min(grid)<900.,(min(grid),max(grid))
existing_coaster=[a for a in A.get_all_level_actors() if a.actor_has_tag(u.Name('EBM_RIVERCREST_COASTER'))]
inside_overhead=[]
for a in existing_coaster:
 for tag in a.get_editor_property('tags'):
  t=str(tag)
  if not t.startswith('CoasterPoint='):continue
  x,y,z=map(float,t.split(':',1)[1].split(','))
  if left-500<x<right+500 and south-500<y<north+500:inside_overhead.append(z)
assert not inside_overhead or min(inside_overhead)>deck+1300.,inside_overhead
# Environmental skirt follows local turf on all faces; no enormous visible slab.
box('Arcade internal foundation',(cx,cy,deck-43),(5600,3800,86),'Foot',True)
verts=[];tris=[]
for p,q in zip([(left,south),(right,south),(right,north),(left,north)],
             [(right,south),(right,north),(left,north),(left,south)]):
 k=math.ceil(math.dist(p,q)/220)
 for i in range(k+1):
  f=i/k;x=p[0]*(1-f)+q[0]*f;y=p[1]*(1-f)+q[1]*f
  ix=len(verts);verts.extend([(x,y,deck-11.),(x,y,ground(x,y)-40.)])
  if i:tris.extend([(ix-2,ix-1,ix),(ix,ix-1,ix+1)])
static_mesh('Arcade_Precast_Retaining_Wall',verts,tris,'Foot')
box('Arcade woven cosmic carpet',(cx,cy,deck+.7),(5520,3710,1.4),'Carpet')
box('Arcade glass entry lobby tiles',(cx,north-300,deck+1.1),(1110,595,2.2),'Tile')
def wall(n,x,y,dx,dy,h=610.):
 box(n,(x,y,deck+h*.5),(dx,dy,h),'Brick',True)
wall('Arcade south rear brickwork',cx,south,5600,52)
wall('Arcade west brickwork',left,cy,52,3800)
wall('Arcade east brickwork',right,cy,52,3800)
# Open 7m portal, not a prop door. Bronze-framed entry glazing bays are set into brick mullions.
for side in (-1,1):
 for i in range(3):
  xx=cx+side*(575+i*880)
  box('Brick north window sill',(xx,north,deck+33),(760,54,66),'Brick',True)
  box('Parapet and shop window header',(xx,north,deck+497),(760,54,226),'Brick',True)
  box('Nordic shopfront glazing',(xx,north,deck+196),(752,23,265),'Glass',True)
  for dx in (-398,398):
   box('Stone window jamb',(xx+dx,north,deck+300),(55,74,602),'Stone',True)
 for x in (cx+side*385,cx+side*2755):
  box('Arcade sandstone portal pier',(x,north,deck+302),(82,143,605),'Trim',True)
box('Arcade over-door lintel',(cx,north,deck+495),(778,148,185),'Stone',True)
for off in (-268,268):
 box('Glass vestibule backslash',(cx+off,north+78,deck+146),(50,151,292),'Metal',True)
box('Arcade ceiling',(cx,cy,deck+622),(5600,3800,54),'Slate',True)
for off in (-1,1):
 a=box('Standing seam pitched arcade roof',(cx,cy+off*969,deck+770),(5710,2040,47),'Roof')
 a.set_actor_rotation(u.Rotator(roll=-off*6.),False)
 for x in range(int(left)+110,int(right),320):
  b=box('Arcade roof seam',(x,cy+off*970,deck+795),(5,2030,13),'Metal')
  b.set_actor_rotation(u.Rotator(roll=-off*6.),False)
box('Arcade roof ridge',(cx,cy,deck+910),(5680,104,43),'Trim')
for side in (-1,1):
 for i in range(12):
  x=cx+side*(i*211+119)
  box('Art-deco north façade rib',(x,north+42,deck+615),(12,90,114),'Trim')
box('Arcade canopy',(cx,north+194,deck+363),(1340,482,49),'Metal')
box('Arcade canopy cyan edge',(cx,north+427,deck+363),(1330,23,35),'Cyan')
box('Arcade marquee lightbox',(cx,north+52,deck+495),(1420,94,147),'Mural')
box('Arcade marquee amber trim',(cx,north+102,deck+567),(1455,31,16),'Amber')
text('Rivercrest Arcade marquee','RIVERCREST  ARCADE',(cx,north+109,deck+505),90,88)
text('Rivercrest Arcade subline','FREE PLAY  /  THREE CHALLENGES',(cx,north+109,deck+444),90,26)
for i in range(5):
 for j in range(3):
  x=cx+(i-2)*1000;y=cy+(j-1)*1050
  box('Acoustic ceiling crossbar',(x,y,deck+595),(880,84,23),'Black',False,f='Lighting')
  box('Arcade ceiling diffuser',(x,y,deck+579),(800,64,18),'Ceiling',False,f='Lighting')
  if (i+j)%2==0:
   a=spawn(u.PointLight,'Arcade low glare diffuse wash',(x,y,deck+548),0,'Lighting')
   c=a.get_component_by_class(u.PointLightComponent)
   c.set_intensity(6550.);c.set_attenuation_radius(1550.);c.set_cast_shadows(False)
   c.set_light_color(u.LinearColor(.86,.93,1.,1.))
for edge in (-1,1):
 for i in range(19):
  y=cy+(i-9)*184
  box('Backlit perforated skirting',(cx+edge*2715,y,deck+56),(17,130,39),
      ('Amber','Pink','Cyan')[(i+5*edge)%3],False,f='Lighting')
for offs in (-1040,1040):
 box('Arcade aisle accent',(cx+offs,cy,deck+1.5),(28,3175,2.2),'Purple',False,f='Furnishing')
for i in range(10):
 for off in (-2030,2030):
  box('Carpet sparkle motif',(cx+off,cy+(i-4.5)*315,deck+1.45),(52,52,1.6),
      ('Pink','Purple','Blue','Orange')[i%4],False,45,'Furnishing')

cabinet_count=0
stations=[]
def cabinet(i,x,y,yaw,kind,kc,form='upright'):
 global cabinet_count
 cabinet_count+=1
 cn={'Timing':'STOPLIGHT','Memory':'SIGNAL SEQUENCE','Targets':'BAND BLASTER'}[kind]
 key=u.Name('ArcadeId=Cabinet%02d'%i)
 ang=math.radians(yaw);co=math.cos(ang);si=math.sin(ang)
 def off(q,r,h):return (x+q*co-r*si,y+q*si+r*co,deck+h)
 base=off(0,0,65)
 body=box('%s upright %02d'%(cn,i),base,(80,98,129),kc,True,yaw,'Cabinets',(key,cabtag))
 box(cn+' pedestal',off(0,0,7),(101,111,14),'Black',False,yaw,'Cabinets')
 box(cn+' back shell',off(-20,0,165),(55,98,89),'Black',True,yaw,'Cabinets',(key,cabtag))
 for r in (-45,45):
  box(cn+' tinted cabinet side',off(-7,r,157),(83,9,116),kc,False,yaw,'Cabinets')
 box(cn+' translucent screen',off(14,0,157),(14,76,59),'Glass',False,yaw,'Cabinets',(key,cabtag))
 box(cn+' lit marquee',off(38,0,206),(43,97,27),('Amber' if kind=='Timing' else 'Cyan' if kind=='Memory' else 'Pink'),False,yaw,'Cabinets',(key,cabtag))
 box(cn+' controller deck',off(36,0,111),(83,93,13),'Metal',False,yaw,'Cabinets',(key,cabtag))
 for j in range(3):
  box(cn+' control cap',off(54,-24+j*23,119),(12,12,8),('Pink','Cyan','Amber')[j],False,yaw,'Cabinets',shape=CYL)
 for j in range(3):
  # Physical CRT screens show attract graphics, distinct from playable overlay.
  box(cn+' attract display pixel',off(23,-21+j*22,154+j*(-4 if kind=='Timing' else 7)),(5,12,16),'Cyan' if j%2 else 'Amber',False,yaw,'Cabinets',(key,cabtag))
 text(cn+' cabinet number',('%s  %02d'%(cn,i)),off(62,0,212),yaw,9,(15,15,29),'Cabinets')
 if form in ('racing','seat'):
  box(cn+' cockpit footrest',off(139,0,9),(149,91,18),'Metal',False,yaw,'Cabinets')
  box(cn+' cockpit seat base',off(151,0,32),(62,82,32),'Upholstery',True,yaw,'Cabinets')
  box(cn+' cockpit back',off(177,0,61),(13,78,70),'Upholstery',True,yaw,'Cabinets')
  p=off(70,0,126)
  a=box(cn+' driving wheel',p,(29,34,34),'Black',False,yaw,'Cabinets',shape=CYL)
  a.set_actor_rotation(u.Rotator(pitch=79.,yaw=yaw),False)
  marker=off(139,118,3)
 else:marker=off(131,0,3)
 a=spawn(u.TargetPoint,'%s play station %02d'%(cn,i),marker,yaw,'Play Stations',
         (stationtag,key,u.Name('ArcadeGame='+kind)))
 stations.append((str(key),kind,marker))

for i in range(8):
 y=cy+(i-3.5)*357
 cabinet(i+1,left+430,y,0,'Timing','Red' if i%2==0 else 'Orange','racing' if i%3==0 else 'upright')
 cabinet(i+9,right-420,y,180,'Memory','Blue' if i%2==0 else 'Purple')
for i in range(6):
 cabinet(i+17,cx+(i-2.5)*320,south+333,90,'Targets','Blue' if i%2 else 'Red')
for i in range(3):
 cabinet(i+23,cx+(i-1)*562,cy-380,90,('Timing','Memory','Targets')[i],('Orange','Purple','Blue')[i])
# Lounge/air-hockey tables are scenery. Explicitly do not add cabinet interaction tags.
for off in (-1520,1520):
 for iy in (-780,-210,370):
  xx=cx+off;yy=cy+iy
  box('Air hockey deco table base',(xx,yy,deck+49),(145,242,98),'Metal',True,f='Furnishing')
  box('Air hockey deco illuminated rim',(xx,yy,deck+107),(154,245,18),'Cyan',False,f='Furnishing')
  box('Air hockey deco playing surface',(xx,yy,deck+118),(140,235,12),'Cream',False,f='Furnishing')
  box('Air hockey deco centre line',(xx,yy,deck+126),(137,4,2),'Red',False,f='Furnishing')
  for o in (-66,77):box('Air hockey deco striker',(xx+15,yy+o,deck+129),(26,26,15),'Orange',False,f='Furnishing',shape=CYL)
for i in range(3):
 for side in (-1,1):
  xx=cx+side*(820+i*460);y=north-462
  box('Arcade booth banquette base',(xx,y,deck+27),(320,106,53),'Upholstery',True,f='Furnishing')
  box('Arcade booth padded back',(xx,y+51,deck+74),(320,19,122),'Upholstery',True,f='Furnishing')
  box('Arcade booth brass plinth',(xx,y,deck+8),(323,112,15),'Trim',False,f='Furnishing')
  box('Cafe pedestal table',(xx,y-161,deck+52),(45,45,100),'Metal',False,f='Furnishing',shape=CYL)
  box('Cafe tabletop',(xx,y-161,deck+104),(151,95,15),'Timber',True,f='Furnishing')
for i in range(3):
 xx=cx-1100+i*350
 box('Prize wall shell',(xx,south+128,deck+141),(226,155,280),'Mural',True,f='Furnishing')
 for j in range(3):
  box('Prize shelf',(xx,south+216,deck+86+j*71),(218,116,15),'Trim',False,f='Furnishing')
  for k in range(3):
   box('Display-only souvenir',(xx-71+k*68,south+217,deck+105+j*71),(44,42,35),('Pink','Orange','Purple')[k],False,f='Furnishing',shape=CYL)
for k,xx,yy,d,z0 in (
 ('TIMING',left+400,cy,0,340),('MEMORY',right-400,cy,180,340),
 ('REACTION TARGETS',cx,south+260,90,371),('FREE PLAY  /  LOUNGE',cx,north-230,-90,330)):
 text('Arcade zone '+k,k,(xx,yy,deck+z0),d,46)
marker=spawn(u.TargetPoint,'Rivercrest Arcade | Free Play',(cx,north+195,deck+6),90,'Signs',(u.Name('EBM_MAP_LANDMARK'),))

# Cross-park public approach from the existing entry plaza southern edge, not through the coaster station.
# Endpoints lie inside the door and on an existing apron rather than over grass.
plaza=(23000.,55800.)
q=hit(*plaza,ground(*plaza)+650,ground(*plaza)-85)
assert q,('No main midway ground',plaza)
plaza_z=q[5].z
way=[(cx,north-75,deck+.9),(cx,north+405,deck+.9),(cx-155,north+1200,None),(cx+120,54805,None),(*plaza,plaza_z+3)]
samples=[];pts=[];indices=[]
for a,b in zip(way,way[1:]):
 d=math.dist(a[:2],b[:2]);N=max(3,math.ceil(d/92.))
 for i in range(N):
  f=i/N;x=a[0]+(b[0]-a[0])*f;y=a[1]+(b[1]-a[1])*f
  Z0=ground(a[0],a[1])+20. if a[2] is None else a[2]
  Z1=ground(b[0],b[1])+20. if b[2] is None else b[2]
  z=max(ground(x,y)+11.,Z0+(Z1-Z0)*f)
  samples.append((x,y,z))
samples.append(way[-1])
# Smooth up to a safely walkable grade without moving the portals.
for direction in (1,-1):
 for i in (range(1,len(samples)) if direction==1 else reversed(range(len(samples)-1))):
  a=samples[i];b=samples[i-direction];dist=math.dist(a[:2],b[:2])
  samples[i]=(a[0],a[1],max(a[2],b[2]-.26*dist))
for i,(x,y,z) in enumerate(samples):
 a=samples[max(i-1,0)];b=samples[min(i+1,len(samples)-1)]
 dx,dy=b[0]-a[0],b[1]-a[1];d=math.hypot(dx,dy)
 half=260.
 for sg in (-1,1):
  pts.append((x-dy/d*half*sg,y+dx/d*half*sg,z))
 if i:
  j=(i-1)*2
  indices.extend(((j,j+1,j+2),(j+1,j+3,j+2)))
static_mesh('Arcade_Midway_Approach',pts,indices,'Tile',True)
vv=[];ii=[]
for s in (0,1):
 for j,(x,y,z) in enumerate(pts[s::2]):
  i=len(vv);vv.extend(((x,y,z-.4),(x,y,min(z-32,ground(x,y)-27))))
  if j:ii.extend(((i-2,i-1,i),(i,i-1,i+1)))
static_mesh('Arcade_Midway_Apron_Stone_Edge',vv,ii,'Foot')
for i in range(0,len(samples),10):
 x,y,z=samples[i]
 box('Arcade approach lamp stand',(x+321,y,z+166),(15,15,325),'Metal',False,f='Lighting')
 box('Arcade approach lamp lens',(x+321,y,z+335),(36,36,33),'Amber',False,f='Lighting')

# Remove only foliage instances occupying the new enclosed building or narrow approach.
def distance(x,y,a,b):
 dx=b[0]-a[0];dy=b[1]-a[1];t=max(0.,min(1.,((x-a[0])*dx+(y-a[1])*dy)/(dx*dx+dy*dy)))
 return math.hypot(x-a[0]-dx*t,y-a[1]-dy*t)
removed=0
for a in A.get_all_level_actors():
 if not isinstance(a,u.InstancedFoliageActor):continue
 for c in a.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
  dead=[]
  for i in range(c.get_instance_count()):
   t=c.get_instance_transform(i,True)
   if isinstance(t,tuple):t=next((v for v in t if isinstance(v,u.Transform)),None)
   if not t:continue
   x=t.translation.x;y=t.translation.y
   if left-250<x<right+250 and south-230<y<north+250 or (52250<y<56200 and 21690<x<23650 and
        any(distance(x,y,p,q)<410 for p,q in zip(way,way[1:]))):dead.append(i)
  for i in reversed(dead):
   if c.remove_instance(i):removed+=1
# Local trace audit: exact walk-up cabinet floors, continuous northwest doorway
# and unobstructed path. Tagged interaction boxes are separate from collision.
valid=[]
for label,x,y,z in [(k,*xyz) for k,_,xyz in stations]+[
   ('Door outside',cx,north+130,deck+3.),('Door threshold',cx,north,deck+3.),
   ('Door inside',cx,north-155,deck+3.),('Arcade centre',cx,cy,deck+3.)]:
 q=hit(x,y,z+105,z-45)
 assert q and abs(q[5].z-z)<50.,(label,x,y,z,q)
 valid.append(label)
for xyz in samples[::4]+samples[-1:]:
 q=hit(xyz[0],xyz[1],xyz[2]+92,xyz[2]-60)
 assert q and abs(q[5].z-xyz[2])<60.,('Arcade access path',xyz,q)
assert len(stations)==25 and set(row[1] for row in stations)=={'Timing','Memory','Targets'}
assert L.save_current_level()
out=dict(rec)
out.update(map=dst,arcade_source=src,arcade=dict(name='Rivercrest Arcade',hall_m=[56,38],floor_cm=deck,
  entrance=[cx,north+115,deck+94.0,-12,-90,0],interior=[cx,north-285,deck+100,-8,-90,0],
  footprint=[left,south,right,north],arcade_cabinets=cabinet_count,
  games=['Stoplight','Signal Sequence','Band Blaster'],stations=[dict(id=k,type=kind,xyz=list(p)) for k,kind,p in stations],
  native_walk_floor_checks=valid,approach_trace_samples=len(samples[::4])+1,foliage_instances_cleared=removed,
  overhead_coaster_minimum_cm=(min(inside_overhead)-deck if inside_overhead else None),
  no_fees=True,publicly_redistributable_original_geometry=True))
(S/'RivercrestArcadeReceipt.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
u.log('RIVERCREST_ARCADE_NATIVE_GENERATION_PASS '+repr((cabinet_count,len(valid),len(samples),removed,round(deck,1))))
