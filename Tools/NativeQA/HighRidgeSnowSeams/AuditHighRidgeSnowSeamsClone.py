"""Read-only: trace actual collision and visual snow around Larch Bakery (reported 63m)."""
import math,json,os
from pathlib import Path
import unreal as u
V=u.Vector
S=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()
E=u.get_editor_subsystem(u.EditorAssetSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
src=os.environ.get('EBM_SNOW_SEAM_MAP') or json.loads((S/'RivercrestAllRidesReceipt.json').read_text(encoding='utf-8-sig'))['map']
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
original=src
src=src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeSnowSeamAuditOnly'
assert not E.does_asset_exist(src)
cl=E.duplicate_asset(original,src);assert cl and E.save_loaded_asset(cl,False) and L.load_level(src)
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
world=W.get_editor_world()
assert world.get_path_name().split('.')[0]==src
bakery=(1025.,56525.)
focus=os.environ.get('EBM_SNOW_SEAM_FOCUS')
if focus:bakery=tuple(map(float,focus.split(',')))
radius=8200 if not focus else 1800
minrad=4200 if not focus else 0
def name(a):return a.get_actor_label() if a else ''
def box(a):
 p,e=a.get_actor_bounds(False)
 return [p.x,p.y,p.z,e.x,e.y,e.z]
def snow(a):
 label=name(a).lower()
 return any(k in label for k in ('snow','powder','piste','ridge','learner meadow','pine nursery','village return','glacier','alpine winter'))
records=[]
for a in A.get_all_level_actors():
 if not isinstance(a,u.StaticMeshActor) or not snow(a):continue
 c=a.get_component_by_class(u.StaticMeshComponent)
 if not c:continue
 x,y,z,ex,ey,ez=box(a)
 if math.hypot(max(0,abs(x-bakery[0])-ex),max(0,abs(y-bakery[1])-ey))>radius:continue
 m=c.get_editor_property('static_mesh')
 records.append(dict(label=name(a),bounds=[round(v,1) for v in (x,y,z,ex,ey,ez)],mesh=m.get_path_name() if m else '',profile=str(c.get_collision_profile_name()),pawn=str(c.get_collision_response_to_channel(u.CollisionChannel.ECC_PAWN)),tags=list(map(str,a.get_editor_property('tags')))))
# Read collision floor and snow-render query at every sample in the annulus. No actor changes.
cache={}
def trace(x,y,visual=False):
 f=(getattr(u.SystemLibrary,'line_trace_single',None) if visual else u.SystemLibrary.line_trace_single_by_profile)
 if f is None:return None
 chan=None if visual else u.Name('Pawn')
 if visual:
  # Only use a trace query type explicitly supplied by the native project;
  # querying an arbitrary channel could falsely diagnose a visual snow layer.
  trace_name=os.environ.get('EBM_SNOW_TRACE_QUERY')
  if not trace_name:return None
  chan=getattr(u.TraceTypeQuery,trace_name,None)
  if chan is None:return None
 # For Pawn the actual gameplay collision profile is authoritative. Visual tag
 # traces are supplementary; UE trace-query numbering is checked by profile inventory.
 try:r=f(world,V(x,y,22000),V(x,y,-1000),chan,True,[],u.DrawDebugTrace.NONE,True)
 except Exception:return None
 if r:
  t=r.to_tuple()
  if t[0] and not t[1] and t[9]:return dict(z=round(t[5].z,1),normal=round(t[7].z,3),actor=name(t[9]))
 return None
def hit(x,y):
 k=(round(x,2),round(y,2))
 if k not in cache:cache[k]=trace(*k)
 return cache[k]
step=150;points=[];seams=[];visual_offset=[];missing=[]
for iy in range(-radius,radius+1,step):
 for ix in range(-radius,radius+1,step):
  if not minrad<=math.hypot(ix,iy)<=radius:continue
  x,y=bakery[0]+ix,bakery[1]+iy
  a=hit(x,y)
  if not a:missing.append([x,y]);continue
  if a['normal']<.72:points.append(dict(x=x,y=y,**a))
  v=trace(x,y,True)
  if v and ('snow' in v['actor'].lower() or 'powder' in v['actor'].lower()) and v['z']-a['z']>45:
   visual_offset.append(dict(x=x,y=y,gap=round(v['z']-a['z'],1),visual=v,floor=a))
  for dx,dy in ((step,0),(0,step)):
   b=hit(x+dx,y+dy)
   if not b or a['actor']==b['actor'] or abs(a['z']-b['z'])<55:continue
   if not any(any(k in q['actor'].lower() for k in ('snow','piste','powder','ridge','terrain','northern reach','village return')) for q in (a,b)):continue
   # Refine opposite sides of seam to near capsule step distance.
   last=a;lastxy=(x,y)
   for j in range(1,13):
    xx=x+dx*j/12;yy=y+dy*j/12;next=hit(xx,yy)
    if next and last and abs(next['z']-last['z'])>45 and next['actor']!=last['actor']:
      seams.append(dict(a=dict(x=lastxy[0],y=lastxy[1],**last),b=dict(x=xx,y=yy,**next),step_cm=round(abs(next['z']-last['z']),1)))
    last=next;lastxy=(xx,yy)
hits=sum(v is not None for v in cache.values());u.log('SNOW_SURVEY_HITS '+str(hits))
assert hits>500,'Native collision unavailable; no result can be certified'
result=dict(map=src,source_unchanged=original,bakery_or_focus=bakery,native_hits=hits,snow_meshes=records,missing=missing[:150],steep_faces=points[:500],seams=sorted(seams,key=lambda a:-a['step_cm'])[:300],visual_query_verified=bool(os.environ.get('EBM_SNOW_TRACE_QUERY')),visual_offsets=sorted(visual_offset,key=lambda a:-a['gap'])[:200])
(S/'HighRidgeSnowSeamAudit.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
u.log('EBM_HIGH_RIDGE_SNOW_SEAM_AUDIT '+str(dict(hits=hits,meshes=len(records),seams=len(seams),visual_offsets=len(visual_offset),steep=len(points))))


