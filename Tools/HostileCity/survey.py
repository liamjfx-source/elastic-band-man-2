import unreal as u, json, math
from pathlib import Path
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
S=R/'Saved'
rec=json.loads((S/'AssetShowroomReceipt.json').read_text(encoding='utf-8-sig'))
L=u.get_editor_subsystem(u.LevelEditorSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert L.load_level(rec['map'])
w=W.get_editor_world()
V=u.Vector
rows=[]
for a in A.get_all_level_actors():
 c,e=a.get_actor_bounds(False)
 if c.x+e.x>=178000 and c.x-e.x<=207000 and c.y+e.y>=13500 and c.y-e.y<=34500:
  rows.append(dict(label=a.get_actor_label(),pos=[float(c.x),float(c.y),float(c.z)],extent=[float(e.x),float(e.y),float(e.z)],tags=[str(t) for t in a.get_editor_property('tags')],cls=a.get_class().get_name()))
def trace(x,y):
 for c in (False,True):
  h=u.SystemLibrary.line_trace_single_by_profile(w,V(x,y,10500),V(x,y,-1000),u.Name('Pawn'),c,[],u.DrawDebugTrace.NONE,True)
  if h:
   t=h.to_tuple()
   if t[0] and t[9]:return [round(float(t[5].z),2),round(float(t[7].z),3),t[9].get_actor_label()]
 return None
hits=[]
for x in range(178000,207001,1000):
 for y in range(14000,34001,1000):hits.append([x,y,trace(x,y)])
payload=dict(map=rec['map'],actors=rows,hits=hits)
(S/'HostileCitySurvey.json').write_text(json.dumps(payload,indent=2),encoding='utf-8')
u.log('EBM_HOSTILE_SURVEY actors=%d hits=%d'%(len(rows),sum(h[2]!=None for h in hits)))
