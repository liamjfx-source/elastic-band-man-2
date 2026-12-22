"""Read-only actor bounds and collision inventory for furnishing an existing shop."""
import json, math
from pathlib import Path
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AstraStorefrontCandidate-20261222'
S=R/'Saved'; E=u.get_editor_subsystem(u.EditorAssetSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem); L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
src=json.loads((S/'UnifiedAtlasReleaseReceipt.json').read_text(encoding='utf-8-sig'))['map']
assert L.load_level(src) and not W.get_game_world()
world=W.get_editor_world(); assert world.get_path_name().split('.')[0]==src
rows=[]
for a in A.get_all_level_actors():
 p,e=a.get_actor_bounds(False); label=a.get_actor_label()
 if not (abs(p.x-1025)<1700 and abs(p.y-56525)<1700 or 'bakery' in label.lower() or 'coffee' in label.lower() or 'cafe' in label.lower()):continue
 c=a.get_component_by_class(u.StaticMeshComponent)
 m=c.get_editor_property('static_mesh') if c else None
 r=a.get_actor_rotation()
 rows.append(dict(label=label,cls=a.get_class().get_name(),bounds=[round(x,2) for x in (p.x,p.y,p.z,e.x,e.y,e.z)],yaw=r.yaw,mesh=m.get_path_name() if m else None,tags=[str(t) for t in a.get_editor_property('tags')],collision=str(c.get_collision_profile_name()) if c else None))
(S/'AstraStorefrontSurvey.json').write_text(json.dumps(dict(map=src,actors=rows),indent=2),encoding='utf-8')
assert len(rows)>10
u.log('EBM_STORE_SURVEY_PASS '+str(len(rows)))
