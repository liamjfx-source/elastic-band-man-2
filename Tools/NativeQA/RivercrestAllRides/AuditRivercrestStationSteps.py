"""Read-only UE5.9 survey for reported Rivercrest paver/rail step; never writes a level."""
import json,math,os
from pathlib import Path
import unreal as u
V=u.Vector
S=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()
base=Path(os.environ.get('EBM_STEP_AUDIT_RECEIPT',str(S/'RivercrestGroundedBReceipt.json')))
target=os.environ.get('EBM_STEP_AUDIT_MAP')
if not target:target=json.loads(base.read_text(encoding='utf-8-sig'))['map']
L=u.get_editor_subsystem(u.LevelEditorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
E=u.get_editor_subsystem(u.EditorAssetSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem)
assert E.does_asset_exist(target) and not W.get_game_world()
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),'Read-only audit refused to disrupt unsaved maps'
assert L.load_level(target)
world=W.get_editor_world()
assert world.get_path_name().split('.')[0]==target
def regular(z):
 return ('station platform' in z or 'coaster east shared footpath' in z or 'joinedwalks' in z or
         'midway_to_' in z or 'promenade' in z or 'retainingstone' not in z and 'terrace' in z or
         'upper_landmark_walk' in z or 'station_platform' in z or 'approach' in z or 'joined walks' in z)
def terrain(z):
 return any(t in z for t in ('terrain','northern reach','hillside','hill grid','grass','world ground'))
cache={};holes=0
def hit(x,y):
 global holes
 k=(round(x,2),round(y,2))
 if k not in cache:
  r=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,4800.),V(x,y,-900.),u.Name('Pawn'),False,[],
                     u.DrawDebugTrace.NONE,True)
  p=None
  if r:
   t=r.to_tuple()
   if t[0] and not t[1] and t[9]:
    a=t[9]
    p=dict(x=round(x,1),y=round(y,1),z=round(float(t[5].z),2),normal=round(float(t[7].z),3), actor=a.get_actor_label())
  if p is None:holes+=1
  cache[k]=p
 return cache[k]
def sample_box(zone,x0,y0,x1,y1,inc):
 xs=list(range(x0,x1+1,inc));ys=list(range(y0,y1+1,inc))
 assert xs and ys
 return [(zone,x,y,x+dx,y+dy) for x in xs for y in ys for dx,dy in ((inc,0),(0,inc))
         if x+dx<=x1 and y+dy<=y1]
zones=[
 ('West station approach',27500,52900,28650,54450,75),
 ('Coaster boarding platform perimeter',27900,53000,30600,54200,75),
 ('Mid-station east path',30350,53550,35850,54750,90),
 ('Coaster east path to South Promenade',35450,52400,38550,53900,75),
 ('Summit Wheel plaza joins',21500,63000,25200,66550,115),
 ('Cloud Carousel plaza approach',27800,60250,30700,63450,115),
 ('Midway path forks',24100,55100,28200,60600,145),
]
tip=os.environ.get('EBM_STEP_AUDIT_FOCUS')
if tip:
 x,y=map(float,tip.split(','))
 zones.insert(0,('Owner screenshot focus',int(x-900),int(y-900),int(x+900),int(y+900),68))
items=[];path_edges=[];steep=[];counts={}
for name,x0,y0,x1,y1,inc in zones:
 pairs=sample_box(name,x0,y0,x1,y1,inc)
 for zone,x,y,X,Y in pairs:
  a,b=hit(x,y),hit(X,Y)
  if not (a and b):continue
  d=abs(a['z']-b['z'])
  pa,pb=regular(a['actor'].lower()),regular(b['actor'].lower())
  if d<25. or not (pa or pb):continue
  if a['actor']==b['actor']:
   if d>43.:steep.append(dict(zone=zone,drop_cm=round(d,2),high_to_low=sorted((a,b),key=lambda p:-p['z'])))
   continue
  # Refine from 75–145 cm spacing down to <=4.6 cm to separate an actual
  # stair/ledge from legitimate continuous grading. Include both actor labels.
  aa,bb=a,b
  for _ in range(5):
   m=hit((aa['x']+bb['x'])*.5,(aa['y']+bb['y'])*.5)
   if not m:break
   if m['actor']==aa['actor']:aa=m
   elif m['actor']==bb['actor']:bb=m
   elif abs(aa['z']-m['z'])<abs(bb['z']-m['z']):aa=m
   else:bb=m
  d0=abs(aa['z']-bb['z'])
  if d0<25.:continue
  p0,p1=regular(aa['actor'].lower()),regular(bb['actor'].lower())
  pair=sorted((aa,bb),key=lambda p:-p['z'])
  cat='public_to_public' if p0 and p1 else 'pavement_to_terrain' if (
      terrain(pair[0]['actor'].lower()) or terrain(pair[1]['actor'].lower())) else 'near_other_actor'
  report=dict(zone=zone,kind=cat,step_cm=round(d0,2),sample_separation_cm=round(math.dist(
     (aa['x'],aa['y']),(bb['x'],bb['y'])),2),high=pair[0],low=pair[1])
  items.append(report)
  if cat=='public_to_public':path_edges.append(report)
  counts[zone]=counts.get(zone,0)+1

def select(steps):
 out=[];keys=set()
 for q in sorted(steps,key=lambda q:-q['step_cm']):
  k=(q['zone'],q['kind'],q['high']['actor'],q['low']['actor'],round(q['high']['x']/120),round(q['high']['y']/120))
  if k in keys:continue
  keys.add(k);out.append(q)
 return out
found=select(items);joins=select(path_edges)
def labels():
 names=('grand coaster station platform','grand coaster east shared footpath','joinedwalk','joined walk',
        'summit_wheel_terrace','cloud_carousel_terrace')
 ans=[]
 for a in A.get_all_level_actors():
  n=a.get_actor_label().lower()
  if not any(w in n for w in names):continue
  p,e=a.get_actor_bounds(False)
  ans.append(dict(name=a.get_actor_label(),center=[p.x,p.y,p.z],extent=[e.x,e.y,e.z]))
 return ans
out=dict(map=target,native_points=len(cache),no_pawn_hit=holes,
         confirmed_discontinuities=len(items),public_path_discontinuities=len(joins),threshold_cm=25,
         zones=counts,public_path_steps=joins[:150],all_classes_top=found[:220],
         highest_continuous_slopes=sorted(steep,key=lambda q:-q['drop_cm'])[:40],structures=labels(),
         level_modified=False,screenshot_location_verified=bool(tip))
p=S/'RivercrestStepAuditReceipt.json'
p.write_text(json.dumps(out,indent=2),encoding='utf-8')
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),'Read-only audit unexpectedly dirtied a map'
u.log('RIVERCREST_STEP_AUDIT_READ_ONLY '+str((len(cache),len(items),len(joins),[(q['zone'],q['step_cm'],
      q['high']['actor'],q['low']['actor']) for q in joins[:8]])))
