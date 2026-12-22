"""Ground only verified unsupported Rivercrest lantern assemblies in a new map."""
import json,math
from pathlib import Path
from collections import defaultdict
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
S=R/'Saved'
assert R.name=='HighRidgeTenRunsCandidate-20261222'
receipt=json.loads((S/'HighRidgeExpandedReceipt.json').read_text(encoding='utf-8-sig'))
src=receipt['map']; dst=src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeHighRidgeGroundedB'
E=u.get_editor_subsystem(u.EditorAssetSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert E.does_asset_exist(src) and not E.does_asset_exist(dst)
duplicate=E.duplicate_asset(src,dst);assert duplicate and E.save_loaded_asset(duplicate,False) and L.load_level(dst)
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==dst
V=u.Vector
def trace(x,y,z0,z1,ignore):
    h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z0),V(x,y,z1),u.Name('Pawn'),False,ignore,u.DrawDebugTrace.NONE,True)
    if h:
        t=h.to_tuple()
        if t[0] and not t[1] and t[9]:
            return dict(z=float(t[5].z),normal=float(t[7].z),actor=t[9].get_actor_label())
    return None
# Control at previously verified ski rental floor, to reject an uninitialized query scene.
control=trace(4838,59047,2500,1600,[])
assert control and control['normal']>.5,('query scene unavailable',control)
parts=defaultdict(dict)
for o in A.get_all_level_actors():
    label=o.get_actor_label()
    for suffix in (' base',' stem',' head',' cap',' warm light'):
        if not label.lower().endswith(suffix):continue
        group=label[:-len(suffix)]
        if not group.startswith('Rivercrest lantern '):continue
        key=suffix.strip()
        assert key not in parts[group],(group,key)
        parts[group][key]=o
rows=[]; moved=[]
for name,items in sorted(parts.items()):
    if not all(k in items for k in ['base','stem','head','cap']):continue
    base=items['base'];c,e=base.get_actor_bounds(False);bottom=c.z-e.z
    assert all(math.hypot(o.get_actor_location().x-c.x,o.get_actor_location().y-c.y)<55 for o in items.values()),name
    def probes(b):
        return [trace(c.x+dx,c.y+dy,b+150,b-20000,list(items.values())) for dx,dy in ((0,0),(15,15),(15,-15),(-15,15),(-15,-15))]
    hits=probes(bottom); row=dict(label=name,bottom=bottom,probes=hits)
    if not all(h and h['normal']>.7 for h in hits):
        row['status']='needs review';rows.append(row);continue
    zs=[h['z'] for h in hits]; gap=bottom-max(zs);row['gap_cm']=gap
    if max(zs)-min(zs)>30 or gap<8:
        row['status']='unchanged';rows.append(row);continue
    # Never accept incidental ride track/platform as substrate without confirmation.
    if any('coaster' in h['actor'].lower() or 'train' in h['actor'].lower() for h in hits):
        row['status']='ride support needs review';rows.append(row);continue
    dz=-gap-1
    for o in items.values():
        p=o.get_actor_location();assert o.set_actor_location(V(p.x,p.y,p.z+dz),False,False),(name,o.get_actor_label())
    nc,ne=base.get_actor_bounds(False);after=nc.z-ne.z
    verify=probes(after)
    assert len(verify)==5 and all(h for h in verify),name
    residual=after-max(h['z'] for h in verify)
    assert abs(residual)<3,(name,residual)
    row.update(status='grounded',delta=dz,after_gap_cm=residual,parts=[o.get_actor_label() for o in items.values()])
    moved.append(name);rows.append(row)
out={'original':src,'map':dst,'control':control,'groups':rows,'grounded':moved}
(S/'RivercrestGroundedBReceipt.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
assert moved,'No verified unsupported lanterns; original unchanged'
assert L.save_current_level()
u.log('EBM_RIVERCREST_GROUNDED '+str(moved))


