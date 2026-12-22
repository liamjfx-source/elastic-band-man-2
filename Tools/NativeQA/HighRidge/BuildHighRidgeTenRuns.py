"""UE5.9 editor-only: additive High Ridge terrain-fitted runs with walk links."""
import json,math,os,sys
from pathlib import Path
import unreal as u
V=u.Vector
ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
S=ROOT/'Saved'
sys.path.insert(0,str(Path(__file__).resolve().parent))
sys.path.insert(0,str(S))
import high_ridge_routes as layout
import northern_reach_plan as nr
A=u.get_editor_subsystem(u.EditorActorSubsystem)
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
run_tag=u.Name('EBM_ALPINE_LONG_PISTE')
asset_tag=u.Name('EBM_HIGH_RIDGE_TEN_RUNS')
pawn=u.Name('Pawn')
folder='Northern Reach/High Ridge/Numbered Ski Runs'
grade_colors={'GREEN':((.045,.45,.18),(182,255,199)),
             'BLUE':((.035,.28,.71),(184,228,255)),
             'RED':((.63,.047,.061),(255,202,196)),
             'BLACK':((.035,.031,.052),(255,239,164)),
             'TOW':((.39,.29,.122),(255,226,167))}
editor_tools=u.AssetToolsHelpers.get_asset_tools()
recipe=Path(os.environ.get('EBM_HIGH_RIDGE_BASE_RECEIPT',str(S/'RivercrestGrandFinalReceipt.json')))
rec=json.loads(recipe.read_text(encoding='utf-8-sig'))
src=os.environ.get('EBM_HIGH_RIDGE_SOURCE') or rec.get('map') or rec['world']
dst=os.environ.get('EBM_HIGH_RIDGE_DST',src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortHighRidge10A')
assert all(q in dst for q in ('AlpineSkiTrade','RivercrestResort','HighRidge'))
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert E.does_asset_exist(src) and not E.does_asset_exist(dst),(src,dst)
asset_suffix=os.environ.get('EBM_HIGH_RIDGE_ASSET_SUFFIX','RidgeRuns10A')
assert asset_suffix.isascii() and asset_suffix.isalnum()
g='/Game/Generated/BlackwaterSports/'+asset_suffix
E.make_directory(g)
snow=E.load_asset('/Game/Generated/EastReaches/AlpineWinter/M_AlpineWinterSnow')
assert snow,'Expected already installed Alpine Winter snow material'
model=E.load_asset('/Engine/BasicShapes/Cube')
post=E.load_asset('/Engine/BasicShapes/Cylinder')
assert model and post
M={}
ml=u.MaterialEditingLibrary
for key,rgb in [(k,v[0]) for k,v in grade_colors.items()]+[
    ('PANEL',(.034,.056,.081)),('STEEL',(.116,.159,.195)),('REFLECT',(.83,.88,.94))]:
 n='M_HighRidge_'+key;a=g+'/'+n
 mat=E.load_asset(a) if E.does_asset_exist(a) else None
 if not mat:
  mat=editor_tools.create_asset(n,g,u.Material,u.MaterialFactoryNew())
  e=ml.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-300,10)
  e.set_editor_property('constant',u.LinearColor(*rgb,1.));ml.connect_material_property(e,'',u.MaterialProperty.MP_BASE_COLOR)
  e=ml.create_material_expression(mat,u.MaterialExpressionConstant,-300,110)
  e.set_editor_property('r',.67);ml.connect_material_property(e,'',u.MaterialProperty.MP_ROUGHNESS)
  assert E.save_loaded_asset(mat,False),n
 M[key]=mat
out=E.duplicate_asset(src,dst);assert out and E.save_loaded_asset(out,False) and L.load_level(dst)
world=W.get_editor_world()
assert world.get_path_name().split('.')[0]==dst
actors=A.get_all_level_actors()
old=[a for a in actors if a.actor_has_tag(run_tag) and isinstance(a,u.StaticMeshActor)]
assert old,'Existing long piste not detected in donor map'
powder=[]
for a in actors:
    if not a.actor_has_tag(u.Name('EBM_POWDER_PRINT_SURFACE')):continue
    c=a.get_component_by_class(u.StaticMeshComponent)
    if c:powder.append(c)
terrain_hits=0;small_splices=0
memo={}
def clamp(x,a,b):return min(b,max(a,x))
def smooth(t):
 t=clamp(t,0.,1.);return t*t*(3.-2.*t)
def eval600(x,y):
 x0=math.floor((x+120000)/600)*600-120000
 y0=math.floor((y-6600)/600)*600+6600
 a=(x-x0)/600;b=(y-y0)/600
 h,hx,hy,hxy=nr.height(x0,y0),nr.height(x0+600,y0),nr.height(x0,y0+600),nr.height(x0+600,y0+600)
 return h+(hx-h)*a+(hy-h)*b if a+b<=1 else hxy+(hy-hxy)*(1-a)+(hx-hxy)*(1-b)
def hit(x,y,z0,z1):
 r=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z0),V(x,y,z1),pawn,
          False,[],u.DrawDebugTrace.NONE,True)
 if not r:return None
 t=r.to_tuple()
 return (t[5].z,t[7].z,t[9]) if t[0] and not t[1] and t[9] else None
def usable(x,y):
 z=eval600(x,y)
 h=hit(x,y,z+900.,z-1050.)
 if h and h[1]>.51:
  if abs(h[0]-z)<195.:return h[0]
  if abs(h[0]-z)<390. and h[2].actor_has_tag(run_tag):return h[0]
 return None
def native(x,y):
 global terrain_hits,small_splices
 k=(round(x,1),round(y,1))
 if k in memo:return memo[k]
 h=usable(x,y)
 if h is not None:terrain_hits+=1;memo[k]=h;return h
 # A local rock/tree can hide the actual ground, or a tile can have a microscopic
 # seam. Require two spatially separated native pairs; no unsupported height guesses.
 for rr in (46.,114.,208.):
  a=[usable(x+dx,y+dy) for dx,dy in ((rr,0.),(-rr,0.),(0.,rr),(0.,-rr))]
  if any(v is None for v in a):continue
  aa=(a[0]+a[1])*.5;bb=(a[2]+a[3])*.5
  if abs(aa-bb)>56. or max(a)-min(a)>rr*1.65:continue
  small_splices+=1;memo[k]=(aa+bb)*.5;return memo[k]
 info=hit(x,y,eval600(x,y)+5000.,eval600(x,y)-2500.)
 raise RuntimeError('Missing valid native ground at %.1f, %.1f (expected %.1f, first hit %s)'%(x,y,eval600(x,y),
         (round(info[0],1),round(info[1],3),info[2].get_actor_label()) if info else 'none'))
def powder_visual_z(x,y,h):
    # The old rendering-only powder can sit up to 45cm above collision. Probe its
    # mesh directly when the binding is available; a conservative +49cm allowance
    # in its known basin is the fallback, tapered into the existing joins.
    for c in powder:
        try:
            v=c.line_trace_component(V(x,y,h+125.),V(x,y,h-60.),True,False,False)
            if v and isinstance(v,tuple):
                for q in v:
                    if isinstance(q,u.HitResult) and abs(q.to_tuple()[5].z-h)<70.:
                        return q.to_tuple()[5].z
        except (AttributeError,TypeError):
            break
    if -56500.<x<15000. and 57500.<y<98600. and powder:
        return h+48.*smooth((y-57500.)/2000.)
    return h
def actor(cls,n,xyz,yaw=0.,tags=(),sub='Slopes'):
 a=A.spawn_actor_from_class(cls,V(*xyz),u.Rotator(yaw=yaw));assert a,n
 a.set_actor_label(n);a.set_folder_path(folder+'/'+sub)
 a.set_editor_property('tags',[asset_tag,*tags]);return a
def use(a,mesh,mat,solid):
 c=a.get_component_by_class(u.StaticMeshComponent)
 c.set_static_mesh(mesh);c.set_material(0,mat);c.set_editor_property('use_default_collision',False)
 c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'));return c
def box(n,xyz,sz,mat,yaw=0.0,shape=None):
 a=actor(u.StaticMeshActor,n,xyz,yaw,sub='Wayfinding')
 use(a,shape or model,M[mat],False)
 a.set_actor_scale3d(V(*(d/100 for d in sz)));return a
def text(n,s,xyz,yaw,sz,col):
 a=actor(u.TextRenderActor,n,xyz,yaw,sub='Wayfinding')
 c=a.get_component_by_class(u.TextRenderComponent)
 c.set_text(s);c.set_world_size(sz);c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
 c.set_text_render_color(u.Color(*col,255));return a
def track_geometry(code,name,rows,material,istour=False):
 # Source row winding matches original long-piste Geometry Script triangle convention.
 vertices=[n for row in rows for n in row]
 first=vertices[0];N=len(rows[0]);faces=[]
 for i in range(len(rows)-1):
  for j in range(N-1):
   p=i*N+j
   faces.extend(((p,p+N+1,p+N),(p,p+1,p+N+1)))
 b=u.GeometryScriptSimpleMeshBuffers();d=u.DynamicMesh()
 b.set_editor_property('vertices',[V(x-first[0],y-first[1],z-first[2]) for x,y,z in vertices])
 b.set_editor_property('uv0',[u.Vector2D(x/525.,y/525.) for x,y,z in vertices])
 b.set_editor_property('triangles',[u.IntVector(*f) for f in faces])
 u.GeometryScript_MeshEdits.append_buffers_to_mesh(d,b)
 assert d.get_triangle_count()==len(faces)
 p=g+'/SM_'+code
 assert not E.does_asset_exist(p),('Use fresh asset suffix after failed run',p)
 o=u.GeometryScriptCreateNewStaticMeshAssetOptions()
 for k,v in dict(enable_collision=True,enable_recompute_normals=True,enable_recompute_tangents=True,
                 collision_mode=u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE).items():o.set_editor_property(k,v)
 mesh,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(d,p,o)
 assert mesh and E.save_loaded_asset(mesh,False),p
 tags=(u.Name('EBM_HIGH_RIDGE_LINK'),) if istour else (run_tag,u.Name('HighRidgeRun='+code))
 a=actor(u.StaticMeshActor,name,first,tags=tags);use(a,mesh,material,True)
 return a,len(faces)

# Survey all new footprints before placing any collision, so a nearby new
# spline cannot become a second route's terrain substrate at shared joins.
bands=(-1.54,-1.26,-1.,-.60,-.28,0.,.28,.60,1.,1.26,1.54)
fits={};connectors={}
def survey(code,name,grade,half,controls):
    F=layout.frames(controls,150. if grade=='LINK' else 132.)
    t=F[-1][-1]
    table=[]
    for i,(x,y,nx,ny,d) in enumerate(F):
        taper=smooth(min(d,t-d)/(680. if grade=='LINK' else 1020.))
        # Narrow the lead and exit near a junction so its trim cannot blanket the old piste.
        Wd=half*((.62 if grade=='LINK' else .47)+(.38 if grade=='LINK' else .53)*taper)
        ds=[v*Wd for v in bands]
        ground=[native(x+nx*q,y+ny*q) for q in ds]
        cross=clamp((ground[8]-ground[2])/(2*Wd),-.34,.34)
        if grade=='LINK':cross=clamp(cross,-.26,.26)
        cap=43. if grade=='LINK' else 52.
        paint=max(6.,min(cap,powder_visual_z(x,y,ground[5])-ground[5]+7.))
        # Caps are low snow grade adjustments, over native support, not raised catwalks.
        z0=max(ground[j]-cross*ds[j] for j in range(2,9))+3.+paint*taper
        table.append((ground,ds,cross,z0,taper))
    heights=[x[3] for x in table]
    if grade!='LINK':
        # Add-only monotonic profile; hold each run to its difficulty cap and let
        # headings rather than a tall artificial ramp do most of the grading work.
        steep={'GREEN':.285,'BLUE':.435,'RED':.64,'BLACK':.753}[grade]
        for _ in range(3):
            for i in range(len(heights)-2,-1,-1):
                ds=F[i+1][-1]-F[i][-1];heights[i]=max(heights[i],heights[i+1]+ds*.004)
            for i in range(1,len(heights)):
                ds=F[i][-1]-F[i-1][-1];heights[i]=max(heights[i],heights[i-1]-ds*steep)
    else:
        for sg in (1,-1):
            for i in (range(1,len(F)) if sg==1 else reversed(range(len(F)-1))):
                p=i-sg
                ds=abs(F[i][-1]-F[p][-1]);heights[i]=max(heights[i],heights[p]-.54*ds)
    rows=[];dirt=0.;min_angle=1.
    for (x,y,nx,ny,d),(raw,ds,cross,z0,taper),z in zip(F,table,heights):
        out=[]
        for j,dd in enumerate(ds):
            cut=z+cross*dd
            if j==0 or j==len(ds)-1:cut=raw[j]-11.
            elif j in (1,len(ds)-2):cut=max(raw[j]+5.,cut*.45+raw[j]*.55)
            dirt=max(dirt,cut-raw[j])
            out.append((x+nx*dd,y+ny*dd,cut))
        rows.append(out)
    grade_values=[(h-k)/(b[-1]-a[-1]) for h,k,a,b in zip(heights,heights[1:],F,F[1:])]
    assert dirt<=365.,(code,name,'snow shoulder fill too high',round(dirt,1))
    assert grade=='LINK' or (heights[0]>heights[-1]+550. and min(grade_values)>-.002),(code,grade_values[:10])
    fit=dict(code=code,name=name,grade=grade,F=F,rows=rows,z=heights,table=table,
      length_m=round(t/100.,1),drop_m=round((heights[0]-heights[-1])/100.,1),
      width_m=round(2*half/100.,1),fill_cm=round(dirt,1),max_pitch_grade_pct=round(max(grade_values)*100.,1))
    return fit
for item in layout.RUNS:
 rec0=survey(*item);fits[rec0['code']]=rec0
for code,name,half,points in layout.LINKS:
 rec0=survey(code,name,'LINK',half,points);connectors[code]=rec0
assert len(fits)==9 and terrain_hits>4000 and small_splices<120,(len(fits),terrain_hits,small_splices)

# Remove only foliage within the groomed footprint. Deliberately keep woodland
# mass outside, and do not touch buildings, lift scenery, monuments or rocks.
# Spatial bins make the point-segment test cheap for the persistent full map.
spatial={}
for f in list(fits.values())+list(connectors.values()):
 F=f['F'];r=f['width_m']*50.+85.
 for a,b in zip(F[::3],F[3::3]+[F[-1]]):
  if a[:2]==b[:2]:continue
  for i in range(math.floor((min(a[0],b[0])-r)/1400), math.floor((max(a[0],b[0])+r)/1400)+1):
   for j in range(math.floor((min(a[1],b[1])-r)/1400), math.floor((max(a[1],b[1])+r)/1400)+1):
    spatial.setdefault((i,j),[]).append((a,b,r))
def inlane(x,y):
 for a,b,r in spatial.get((math.floor(x/1400),math.floor(y/1400)),()):
  dx=b[0]-a[0];dy=b[1]-a[1];l=dx*dx+dy*dy
  t=clamp(((x-a[0])*dx+(y-a[1])*dy)/l,0.,1.)
  if (x-a[0]-t*dx)**2+(y-a[1]-t*dy)**2<r*r:return True
 return False
removed=0
for a in A.get_all_level_actors():
 if not isinstance(a,u.InstancedFoliageActor):continue
 for c in a.get_components_by_class(u.HierarchicalInstancedStaticMeshComponent):
  dead=[]
  for i in range(c.get_instance_count()):
   t=c.get_instance_transform(i,True)
   if isinstance(t,tuple):t=next((v for v in t if isinstance(v,u.Transform)),None)
   if t and inlane(t.translation.x,t.translation.y):dead.append(i)
  for i in reversed(dead):
   if c.remove_instance(i):removed+=1

def stake(code,grade,p):
    x,y,z=p
    box(code+' reversible boundary pole',(x,y,z+93),(14,14,186),'STEEL',shape=post)
    box(code+' difficulty disc',(x,y,z+175),(38,38,24),grade,shape=post)
    box(code+' reflective top',(x,y,z+191),(22,22,12),'REFLECT',shape=post)
def sign(f,i,words,letter=''):
    code=f['code'];grade=f['grade']
    key=grade if grade in grade_colors else 'TOW'
    x,y,nx,ny,d=f['F'][i]
    xyz=f['rows'][i][1]
    x,y=xyz[:2];z=xyz[2]
    # Wall plane normal points uphill; inset text exactly on its visible face.
    yaw=math.degrees(math.atan2(-nx,ny))+180.
    rx,ry=math.cos(math.radians(yaw)),math.sin(math.radians(yaw))
    for offset in (-1,1):
        dx=-ry*134*offset;dy=rx*134*offset
        box(code+' guide sign post',(x+dx,y+dy,z+122),(15,15,245),'STEEL',shape=post)
    box(code+' guide sign fascia',(x,y,z+233),(22,572,120),'PANEL',yaw)
    box(code+' guide grade ribbon',(x+rx*14,y+ry*14,z+277),(11,570,17),key,yaw)
    text(code+' guide wording',words,(x+rx*22,y+ry*22,z+246),yaw,46,grade_colors[key][1])
    text(code+' guide detail',letter,(x+rx*22,y+ry*22,z+203),yaw,27,(236,240,247))
def flag(f,i,end):
    code=f['code'];x,y,z=f['rows'][i][5]
    nx,ny=f['F'][i][2:4]
    yaw=math.degrees(math.atan2(-nx,ny))
    tags=[u.Name('EBM_ALPINE_RUN_'+('FINISH' if end else 'START')),u.Name('HighRidgeRun='+code),
          u.Name('HighRidgeGrade='+f['grade'])]
    if not end:tags.append(u.Name('EBM_MAP_LANDMARK'))
    actor(u.TargetPoint,code+' '+f['name']+(' finish' if end else ''),(x,y,z+3.),yaw,tags,'Trail Map')
    return [round(x,2),round(y,2),round(z+3.,2),round(yaw,3)]

new=[]
for f in fits.values():
 code=f['code'];label=code+' '+f['name'];a,tri=track_geometry(code,label,f['rows'],snow)
 end=len(f['F'])-2
 start_camera=flag(f,1,False);finish=flag(f,end,True)
 sign(f,4,code+'  '+f['name'].upper(),f['grade']+'   /   '+str(round(f['length_m']))+'m')
 sign(f,end,code+'  FINISH','FOLLOW AMBER RETURN SIGNS')
 next_dist=900.
 for i,row in enumerate(f['rows']):
    d=f['F'][i][-1]
    if d>next_dist and i<end:
       for j in (2,8):stake(code,f['grade'],row[j])
       next_dist+=2050.
 new.append(dict(code=code,name=f['name'],grade=f['grade'],start=start_camera,finish=finish,
                 triangles=tri,length_m=f['length_m'],drop_m=f['drop_m'],width_m=f['width_m'],
                 max_pitch_grade_pct=f['max_pitch_grade_pct'],maximum_fill_cm=f['fill_cm']))
for f in connectors.values():
 track_geometry(f['code'],f['name'],f['rows'],snow,True)
 if len(f['F'])>6:sign(f,3,f['name'].upper(),'PUBLIC SKI / WALK LINK')
 if f['length_m']>45.:sign(f,len(f['F'])//2,'RETURN LINK',f['name'].upper())

# Distinguish the existing route as R3 without replacing a single native spline row.
for a in old:
 tags=a.get_editor_property('tags')
 if u.Name('HighRidgeRun=R3') not in tags:
  a.set_editor_property('tags',list(tags)+[u.Name('HighRidgeRun=R3')])
for p,yaw,txt,sub in [
    ((-37500,61200),57,'R3  HIGH RIDGE LONG PISTE','RED  /  658m  /  VILLAGE'),
    ((4590,58480),90,'HIGH RIDGE   /   10 RUNS','2 GREEN   3 BLUE   3 RED   2 BLACK'),
    ((-2720,56140),91,'GREEN PRACTICE AREA','G1 LEARNER MEADOW  /  G2 PINE NURSERY')]:
 z=native(*p);x,y=p
 rx,ry=math.cos(math.radians(yaw+180)),math.sin(math.radians(yaw+180))
 x=x+ry*490.;y=y-rx*490.;z=max(z,native(x,y))
 box('Mountain map support',(x,y,z+152),(51,54,302),'STEEL')
 box('Mountain map fascia',(x,y,z+276),(29,1110,159),'PANEL',yaw+180)
 text('Mountain map title',txt,(x+rx*26,y+ry*26,z+302),yaw+180,57,(235,248,255))
 text('Mountain map subtitle',sub,(x+rx*26,y+ry*26,z+246),yaw+180,33,(181,232,249))
native_checks={}
for f in list(fits.values())+list(connectors.values()):
    ok=0;tested=0;low=1.
    key=u.Name('HighRidgeRun='+f['code'])
    for i in sorted(set(range(3,len(f['rows'])-3,4))|{len(f['rows'])//2}):
      row=f['rows'][i]
      for (x,y,z) in (row[3],row[5],row[7]):
        tested+=1
        q=hit(x,y,z+280.,z-240.)
        if q and abs(q[0]-z)<82. and q[1]>.58:
            if f['grade']=='LINK' or q[2].actor_has_tag(run_tag) or abs(q[0]-z)<18.:
                ok+=1;low=min(low,q[1])
        else:u.log_warning('Ridge native check %s %.1f %.1f intended %.1f hit %r'%(f['code'],x,y,z,q))
    # Small boundary samples can hit the old track or a merge seam, but no
    # generated activity is accepted if broad spans fail the walk floor query.
    native_checks[f['code']]=dict(safe=ok,tested=tested,minimum_floor_normal_z=round(low,3))
    assert tested>=3 and ok>=math.ceil(tested*.94),(f['code'],ok,tested,low)
assert L.save_current_level()
new.append(dict(code='R3',name='High Ridge Long Piste',grade='RED',length_m=657.5,drop_m=157.0,
    start=[-37500,61200,18037.2,57.4],finish=[420,58010,2331.2,-22.],
    existing_geometry_unchanged=True))
hill=next(r for r in new if r['code']=='G1')
cx,cy,cz,cyaw=hill['start']
result=dict(rec)
result.update(map=dst,world=dst,high_ridge_source=src,high_ridge_ten_runs=dict(
    pistes=new,links=[dict(name=r['name'],length_m=r['length_m']) for r in connectors.values()],
    grade_counts={'GREEN':2,'BLUE':3,'RED':3,'BLACK':2},native_substrate_hits=terrain_hits,
    local_substrate_splices=small_splices,foliage_instances_cleared=removed,native_floor_checks=native_checks,
    original_main_piste_preserved=True,
    camera=[cx,cy,cz+98.,-12.,cyaw,0.],
    overview=[-4650,56400,7400,-22.,111.,0.],
    in_game_test='Floor checks only; ski full descents/routing and camera QA remain separate.'))
(S/'HighRidgeTenRunsReceipt.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
u.log('HIGH_RIDGE_10_PISTES_NATIVE_GENERATION_PASS '+repr((len(new),terrain_hits,small_splices,removed,native_checks)))
