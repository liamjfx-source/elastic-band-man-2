"""Duplicate the ten-piste snowpark map and add two operational chairlift marker pairs."""
import json,os,sys
from pathlib import Path
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve();S=R/'Saved'
assert R.name==os.environ.get('EBM_HIGH_RIDGE_EXPECTED_PROJECT','HighRidgeTenRunsCandidate-20261222')
sys.path.insert(0,str(S));import PlaceHighRidgeSupplementalLifts as lifts
E=u.get_editor_subsystem(u.EditorAssetSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
base=json.loads((S/'HighRidgeTenRunsReceipt.json').read_text(encoding='utf-8-sig'))
park=json.loads((S/'HighRidgeSnowParkReceipt.json').read_text(encoding='utf-8-sig'))
source=os.environ.get('EBM_HIGH_RIDGE_LIFT_SOURCE',park['map'])
destination=os.environ.get('EBM_HIGH_RIDGE_LIFT_DEST',source.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeHighRidgeA')
assert all(k in destination for k in ('AlpineSkiTrade','RivercrestResortArcade','HighRidge'))
assert E.does_asset_exist(source) and not E.does_asset_exist(destination)
dup=E.duplicate_asset(source,destination);assert dup and E.save_loaded_asset(dup,False) and L.load_level(destination)
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==destination
out=lifts.place_supplemental_lifts(u,A,world,'Northern Reach/High Ridge',base)
assert len(out)==4 and {d['route'] for d in out}=={'MEADOW','PARK'}
base.update(map=destination,world=destination,high_ridge_snowpark=park,high_ridge_lift_source=source,collision_verified_stations=out)
assert L.save_current_level()
(S/'HighRidgeExpandedReceipt.json').write_text(json.dumps(base,indent=2),encoding='utf-8')
u.log('EBM_HIGH_RIDGE_LIFT_MARKERS_SAVED '+repr(out))
