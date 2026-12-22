"""Move the three racing cabinet Use markers out of the seat footprint on a NEW map."""
import json, math, os
from pathlib import Path
import unreal as u
S=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_saved_dir())).resolve()
R=S/'RivercrestArcadeReceipt.json'
rec=json.loads(R.read_text(encoding='utf-8-sig'))
rep=S/'MonumentBRepairReceipt.json'
if not rep.exists():rep=S/'MonumentNativeReceipt.json'
mon=json.loads(rep.read_text(encoding='utf-8-sig'))
src=os.environ.get('EBM_ARCADE_CLEARANCE_SRC',mon['world'])
dst=os.environ.get('EBM_ARCADE_CLEARANCE_DST',src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeMonumentC')
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
assert 'RivercrestResortArcade' in src and 'RivercrestResortArcade' in dst and src!=dst
assert E.does_asset_exist(src) and not E.does_asset_exist(dst)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
cl=E.duplicate_asset(src,dst)
assert cl and E.save_loaded_asset(cl,False) and L.load_level(dst)
world=W.get_editor_world()
assert world.get_path_name().split('.')[0]==dst
wanted={u.Name('ArcadeId=Cabinet%02d'%i) for i in (1,4,7)}
moved={}
for a in A.get_all_level_actors():
 if not a.actor_has_tag(u.Name('EBM_RIVERCREST_ARCADE')):continue
 ids=[key for key in wanted if a.actor_has_tag(key)]
 if not ids:continue
 x=a.get_actor_location()
 y=math.radians(a.get_actor_rotation().yaw)
 q=u.Vector(x.x+34.*math.cos(y)-54.*math.sin(y),x.y+34.*math.sin(y)+54.*math.cos(y),x.z)
 res=u.SystemLibrary.line_trace_single_by_profile(world,u.Vector(q.x,q.y,q.z+106),u.Vector(q.x,q.y,q.z-50),
        u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 assert res and abs(res.to_tuple()[5].z-q.z)<12,(a.get_actor_label(),q)
 assert a.set_actor_location(q,False,False),a.get_actor_label()
 ident=str(ids[0]);moved[ident]=[q.x,q.y,q.z]
assert len(moved)==3,moved
for record in rec['arcade']['stations']:
 if record['id'] in moved:record['xyz']=moved[record['id']]
rec['arcade']['racing_station_capsule_fix']=moved
rec['arcade']['racing_station_clearance_parent']=src
rec['map']=dst
checked=[]
for a in A.get_all_level_actors():
 if not a.actor_has_tag(u.Name('EBM_RIVERCREST_ARCADE')):continue
 q=a.get_actor_location()
 p=u.Vector(q.x,q.y,q.z+100)
 ahead=u.Vector(p.x,p.y,p.z+.5)
 res=u.SystemLibrary.capsule_trace_single_by_profile(world,p,ahead,38.,90.,
     u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
 assert not res,('Native arcade stand capsule blocked',a.get_actor_label(),q,res.to_tuple() if res else None)
 checked.append(a.get_actor_label())
assert len(checked)==25,checked
rec['arcade']['native_standing_capsule_checks']=checked
rec['world']=dst
rec['monument']={**mon,'world':dst,'verified_in_source':mon.get('runtime_visual_verified',False)}
rec['monument_camera']=mon['camera']
rec['camera']=mon['camera']
assert L.save_current_level()
(S/'RivercrestFinalReceipt.json').write_text(json.dumps(rec,indent=2),encoding='utf-8')
u.log('RIVERCREST_ARCADE_CLEARANCE_PATCH_PASS '+str((moved,len(checked))))
