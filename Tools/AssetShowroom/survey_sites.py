"""Measure actual floor samples across the loaded world, then choose supported showroom sites."""
import json,math,collections
from pathlib import Path
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AssetShowroomCandidate-20261223'
S=R/'Saved';src=json.loads((S/'AstraStorefrontReceipt.json').read_text(encoding='utf-8-sig'))['map']
L=u.get_editor_subsystem(u.LevelEditorSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert L.load_level(src) and not W.get_game_world()
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==src
V=u.Vector
def trace(x,y):
    h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,50000),V(x,y,-15000),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
    if not h:return None
    t=h.to_tuple()
    if t[0] and not t[1] and t[9]:return dict(z=round(t[5].z,2),normal=round(t[7].z,3),actor=t[9].get_actor_label())
    return None
control=trace(4838,59047)
u.log('EBM_SHOWROOM_SITE_CONTROL '+str(control))
actors=[]
for a in A.get_all_level_actors():
    label=a.get_actor_label();p,e=a.get_actor_bounds(False)
    if max(e.x,e.y)<5:continue
    actors.append((label,[round(v,1) for v in (p.x,p.y,p.z,e.x,e.y,e.z)],[str(t) for t in a.get_editor_property('tags')]))
terrain=[dict(label=l,bounds=b,tags=t) for l,b,t in actors if any('TERRAIN' in v.upper() or 'VERGE' in v.upper() for v in t) or any(k in l.lower() for k in ('terrain tile','landscape','ground tile','terrain patch','ground slab'))]
centers=[]
for y in range(-15000,121000,12000):
    for x in range(-100000,231000,12000):
        h=trace(x,y)
        if not h or h['normal']<.7:continue
        hits=[trace(x+dx,y+dy) for dx in (-4900,0,4900) for dy in (-3700,0,3700)]
        valid=[h for h in hits if h]
        if len(valid)<5:continue
        z=[h['z'] for h in valid];names=collections.Counter(h['actor'] for h in valid)
        z0=h['z'];rel=[(l,b,t) for l,b,t in actors if abs(b[0]-x)<5000+b[3] and abs(b[1]-y)<3800+b[4] and b[3]<8000 and b[4]<8000 and b[2]+b[5]>max(z)+30 and b[5]>8]
        n=len(rel)
        # Prefer existing ground with support all around and little overlap.
        score=(9-len(valid))*2000+(max(z)-min(z))+max(0,.85-min(h['normal'] for h in valid))*5000+n*120
        centers.append(dict(x=x,y=y,min_z=min(z),max_z=max(z),delta=max(z)-min(z),min_normal=min(h['normal'] for h in valid),hits=len(valid),floor_labels=dict(names),obstacles=n,nearby=[dict(label=l,bounds=b,tags=t) for l,b,t in rel[:60]],score=score))
centers.sort(key=lambda r:r['score'])
out=dict(map=src,control=control,terrain=terrain,candidates=centers[:60])
(S/'AssetShowroomSiteSurvey2.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
u.log('EBM_SHOWROOM_SITE2_PASS '+str(len(centers)))
