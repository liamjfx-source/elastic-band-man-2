"""Read-only native QA for reported unsupported poles / lamps / tall narrow props.
Load the final high-ridge map only when the owner has closed gameplay.
No actors/maps changed, no guessing which object to delete.
"""
import json, math
from pathlib import Path
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=="HighRidgeTenRunsCandidate-20261222"
receipt=json.loads((R/"Saved/HighRidgeExpandedReceipt.json").read_text(encoding="utf-8-sig"))
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert E.does_asset_exist(receipt["map"]) and L.load_level(receipt["map"])
world=W.get_editor_world(); assert world.get_path_name().split(".")[0]==receipt["map"]
V=u.Vector
def vec(x):return [round(float(x.x),1),round(float(x.y),1),round(float(x.z),1)]
look=(28620.,53545.) # Rivercrest Station confirmed in wider screenshot; exact player position unknown.
terms=("lamp","light pole","lightpole","light post","lightpost","lamppost","streetlight","street light","pole","bollard","lantern","pylon","mast","signpost")
rows=[];count=0
for o in A.get_all_level_actors():
    if not isinstance(o,u.StaticMeshActor):continue
    c,e=o.get_actor_bounds(False)
    comp=o.get_component_by_class(u.StaticMeshComponent); mesh=comp.static_mesh if comp else None
    if mesh is None:continue
    label=o.get_actor_label();path=mesh.get_path_name()
    is_named=any(t in (label+" "+path).lower() for t in terms)
    narrow=(e.z>75 and e.z>1.8*max(e.x,e.y) and max(e.x,e.y)<130)
    if not(is_named or narrow):continue
    b=c.z-e.z
    count+=1
    hits=[]
    for dx,dy in ((0,0),(min(e.x*.4,30),0),(-min(e.x*.4,30),0),(0,min(e.y*.4,30)),(0,-min(e.y*.4,30))):
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(c.x+dx,c.y+dy,b+10),V(c.x+dx,c.y+dy,b-50000),u.Name("Pawn"),False,[o],u.DrawDebugTrace.NONE,True)
        if h:
            t=h.to_tuple()
            if t[0]:
                hitactor=t[9] if len(t)>9 else None
                hits.append((round(float(b-t[5].z),1),str(hitactor)))
    gap=min([h[0] for h in hits],default=None)
    if gap is not None and gap<150:continue
    rows.append(dict(label=label,path=path,actor=o.get_path_name(),folder=str(o.get_folder_path()),center=vec(c),extent=vec(e),base_z=round(b,1),gap_cm=gap,support_hits=hits,distance_last_travel_m=round(math.hypot(c.x-look[0],c.y-look[1])/100,1),note="Review visually before moving; aerial decorative or roof-mounted items may be intentional"))
rows.sort(key=lambda r:(r["distance_last_travel_m"],-(r["gap_cm"] or 50000)))
out=dict(map=receipt["map"],screenshot_note="Small dark/gold slender vertical object floating against sky, exact class/position unknown",last_logged_dev_travel_xy=list(look),scanned=count,suspect_count=len(rows),suspects=rows)
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
# The confirmed wider image shows a square stone base and bronze stem at
# Rivercrest Station, matching the original valley park lamp assembly.
# Old generator placed lanterns 08/09/10 with coaster pad Z (cz), not their
# exact substrate. Inspect complete named assemblies, report safe deltas.
from collections import defaultdict
parts=defaultdict(dict)
for o in A.get_all_level_actors():
    label=o.get_actor_label()
    folder=str(o.get_folder_path()).lower()
    if "valley theme park" not in folder and "rivercrest" not in label.lower():continue
    for suffix in (" base"," stem"," head"," cap"," warm light"):
        if not label.lower().endswith(suffix):continue
        group=label[:-len(suffix)]
        if not any(t in group.lower() for t in ("lantern","queue lamp","pool lamp")):continue
        parts[group][suffix.strip()]=o
groups=[]
for name,items in parts.items():
    if not all(k in items for k in ("base","stem","head","cap")):continue
    base=items["base"];c,e=base.get_actor_bounds(False);bottom=c.z-e.z
    if any(math.hypot(o.get_actor_location().x-c.x,o.get_actor_location().y-c.y)>55 for o in items.values()):continue
    hits=[]
    for dx,dy in ((0,0),(15,15),(15,-15),(-15,15),(-15,-15)):
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(c.x+dx,c.y+dy,bottom+8),V(c.x+dx,c.y+dy,bottom-50000),
            u.Name("Pawn"),False,list(items.values()),u.DrawDebugTrace.NONE,True)
        if h:
            t=h.to_tuple()
            if t[0] and t[7].z>.73:hits.append(dict(z=round(float(t[5].z),1),normal=round(float(t[7].z),3),support=str(t[9])))
    gap=round(bottom-max([h["z"] for h in hits],default=bottom),1)
    spread=max([h["z"] for h in hits],default=bottom)-min([h["z"] for h in hits],default=bottom)
    groups.append(dict(label=name,center=vec(c),bottom=round(bottom,1),gap_cm=gap,supports=hits,
         exact_parts={k:o.get_path_name() for k,o in items.items()},recommend_ground_translation_cm=round(-gap,1) if len(hits)==5 and spread<30 and gap>65 else None,
         station_distance_m=round(math.hypot(c.x-look[0],c.y-look[1])/100,1)))
out["rivercrest_lamp_groups"]=sorted(groups,key=lambda r:(r["station_distance_m"],-r["gap_cm"]))
out["confirmed_area"]="Rivercrest Station, near the arcade (61m in wider screenshot), original valley park bronze lantern assembly."
# Audit only. No map or actor changes.
assert not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
(R/"Saved/HighRidgeFloatingPropAudit.json").write_text(json.dumps(out,indent=2),encoding="utf-8")
u.log("EBM_FLOATING_PROP_AUDIT scanned=%d suspects=%d (no map writes)"%(count,len(rows)))

