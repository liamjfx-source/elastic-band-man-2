"""Successor-only coaster overlay: preserve station/deck/boarding, rebuild rail and foundations."""
from pathlib import Path
import os,json,sys,math
import unreal as u
stage=Path(__file__).resolve().parent
sys.path.insert(0,str(stage))
from brake_run import brake_run
import RivercrestGrandCoasterBrake as coaster
A=u.get_editor_subsystem(u.EditorActorSubsystem)
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
S=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()
source=json.loads((S/'RivercrestAllRidesReceipt.json').read_text(encoding='utf-8-sig'))['map']
dst=source.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeAllRidesBrakeRunB'
assert source.endswith('AllRidesA') and E.does_asset_exist(source) and not E.does_asset_exist(dst)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
c=E.duplicate_asset(source,dst)
assert c and E.save_loaded_asset(c,False) and L.load_level(dst)
world=W.get_editor_world()
assert world.get_path_name().split('.')[0]==dst
actors=A.get_all_level_actors()
tag=u.Name('EBM_RIVERCREST_COASTER')
marker,=[a for a in actors if a.actor_has_tag(tag)]
tags=list(marker.get_editor_property('tags'))
items=[]
for t in map(str,tags):
 if t.startswith('CoasterPoint='):
  k,p=t.split('=',1)[1].split(':',1)
  items.append((int(k),tuple(map(float,p.split(',')))))
items.sort()
assert [i for i,_ in items]==list(range(len(items))) and len(items)>300
pts=[p for _,p in items]
station_z=pts[0][2]-22.
V=u.Vector
# Prove the editor has native station collision before accepting empty traces.
foot=marker.get_actor_location()
probe=u.SystemLibrary.line_trace_single_by_profile(world,foot+V(0,0,90),foot-V(0,0,130),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
assert probe and probe.to_tuple()[0], 'Station collision not loaded; native clearance cannot be certified'
feature=u.Name('EBM_RIVERCREST_COASTER_GEOMETRY')
# Actual Pawn trace at the centre and both rail shoulders. The original rails are noncolliding.
# At a minimum leave room below the rail spine and above physical paths/obstructions.
def clear(p):
 x,y,z=p
 # The low flat rail may rest on its paved track bed, but never below it.
 margin=12. if abs(z-(station_z+22.))<1. and abs(y-53100.)<140. else 95.
 for dx,dy in ((0,0),(0,-90),(0,90),(-90,0),(90,0)):
  hit=u.SystemLibrary.line_trace_single_by_profile(world,V(x+dx,y+dy,z+300),V(x+dx,y+dy,z-margin),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
  if hit:
   q=hit.to_tuple()
   if q[0] and q[5].z>z-margin:return False
 return True
new,report=brake_run(pts,clear)
print('BRAKE_RUN_ROUTE',report)
old=[a for a in actors if a.actor_has_tag(feature) and a.get_actor_label().startswith(('Grand Coaster Continuous Steel','Grand Coaster Embedded Trestles'))]
assert len(old)>=5,[a.get_actor_label() for a in old]
for a in old:assert A.destroy_actor(a)
rec={}
coaster.build_grand_coaster(u,E,A,W,world,'Northern Reach/Valley Theme Park',rec,rebuild=(station_z,new,marker))
assert len([a for a in A.get_all_level_actors() if a.actor_has_tag(tag)])==1
assert sum(str(t).startswith('CoasterPoint=') for t in marker.get_editor_property('tags'))==len(new)
assert u.EditorLoadingAndSavingUtils.save_dirty_packages(True,True)
receipt=dict(map=dst,source_unchanged=source,route=report,coaster=rec)
(S/'RivercrestBrakeRunReceipt.json').write_text(json.dumps(receipt,indent=2),encoding='utf-8')
u.log('EBM_RIVERCREST_BRAKE_RUN_BUILT '+str(report))

