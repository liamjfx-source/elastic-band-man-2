"""Place validated static terrain/town in disposable native map; prove station hits before save."""
import hashlib,json,os,pathlib,unreal
root=pathlib.Path(os.environ["EBM_ZERMATT_CANDIDATE"]).resolve()
original=pathlib.Path(os.environ["EBM_ZERMATT_REFERENCE"]).resolve()
assert root!=original and root not in original.parents and original not in root.parents, "separate QA project required"
assert pathlib.Path(unreal.Paths.project_dir()).resolve()==root.resolve()
package="/Game/Maps/WoodlandScenery/Utilities/Dressed/Hospital/EastReaches/InteractiveAmenities/SouthLink/Sports/RockWorks/ForecourtGrade/TerrainTie/HostileReach/DT/AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomHostileCityFWaitingRoom"
rel=pathlib.Path("Content")/(package[6:]+".umap")
def digest(p):return hashlib.sha256(pathlib.Path("\\\\?\\"+str(p)).read_bytes()).hexdigest()
h="30af847d7994b50b3bddcbf5dcfcc7b361cfdfd12b9e2da1929739f13daf4b7f"
assert digest(original/rel)==h,"original map changed"
mode=os.getenv("EBM_ZERMATT_PLACE_MODE","terrain")
assert mode in ("terrain","town")
kind=mode.capitalize()
if mode=="terrain":assert digest(root/rel)==h
else:
    terrain=json.loads((root/"ZermattStaticTerrainPlacement.json").read_text())
    assert terrain["station_ground_pass"]==8 and terrain["candidate_map_sha256"]==digest(root/rel)
r=json.loads((root/("Static"+kind+"_"+mode+"_receipt.json")).read_text())
assert len(r["assets"])==(55 if mode=="terrain" else 104)
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
assert level.load_level(package)
sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
tag="EBM_ZERMATT_STATIC_"+kind.upper()
existing=sub.get_all_level_actors()
assert not any(tag in [str(v) for v in a.get_editor_property("tags")] for a in existing)
placed=[]
for row in r["assets"]:
    mesh=unreal.EditorAssetLibrary.load_asset(row["asset"])
    assert isinstance(mesh,unreal.StaticMesh)
    loc=unreal.Vector(*row["origin_cm"])
    a=sub.spawn_actor_from_object(mesh,loc,unreal.Rotator(0,0,0))
    assert isinstance(a,unreal.StaticMeshActor)
    a.set_actor_label(row["name"])
    a.set_editor_property("tags",[unreal.Name(tag)])
    c=a.get_component_by_class(unreal.StaticMeshComponent)
    c.set_mobility(unreal.ComponentMobility.STATIC)
    if row["collision"]=="none_visual":
        c.set_collision_enabled(unreal.CollisionEnabled.NO_COLLISION)
    else:
        c.set_collision_profile_name(unreal.Name("BlockAll"))
        c.set_collision_enabled(unreal.CollisionEnabled.QUERY_AND_PHYSICS)
    loc2=a.get_actor_location()
    assert abs(loc2.x-loc.x)<.1 and abs(loc2.y-loc.y)<.1 and abs(loc2.z-loc.z)<.1
    placed.append(a)
unreal.log("EBM_ZERMATT_STATIC_PLACED "+kind+" "+str(len(placed)))
plan=json.loads((root/"ZermattWidePlan.json").read_text())
def trace(x,y,z):
    hit=unreal.SystemLibrary.line_trace_single_by_profile(world,unreal.Vector(x,y,z+30000),
        unreal.Vector(x,y,z-30000),unreal.Name("Pawn"),True,[],unreal.DrawDebugTrace.NONE,False)
    if not hit:return None
    t=hit.to_tuple()
    if not t[0] or t[1] or not t[9]:return None
    return dict(actor=t[9].get_actor_label(),z=float(t[5].z),normal_z=float(t[7].z))
checks=[]
if mode=="terrain":
    for q in plan["stations"]:
        p=q["world_xy_cm"];z=q["proposed_ground_z_cm"];hit=trace(*p,z)
        ok=bool(hit and hit["actor"].startswith("ZTerrain_") and abs(hit["z"]-z)<15 and hit["normal_z"]>.78)
        checks.append(dict(name=q["name"],expected=z,hit=hit,ok=ok));unreal.log("EBM_ZERMATT_STATIC_TRACE "+str(checks[-1]))
    if sum(c["ok"] for c in checks)!=8:
        for a in placed:sub.destroy_actor(a)
        raise RuntimeError("Static terrain trace failed; candidate map not saved")
    banks=[]
    for c in plan["crossings"]:
        if c["kind"]=="river":continue
        x,y=c["world_xy_cm"]
        a,b=trace(x,y-100,0),trace(x,y+100,0)
        banks.append(dict(kind=c["kind"],main=a,region=b,delta=(b["z"]-a["z"]) if a and b else None))
        unreal.log("EBM_ZERMATT_STATIC_SEAM "+str(banks[-1]))
else:banks=[]
# No original game edits, no retirement or terrain travel authority.
assert digest(original/rel)==h
assert level.save_current_level()
after=digest(root/rel)
assert after!=h and digest(original/rel)==h
out={"mode":mode,"placed":len(placed),"original_map_sha256":h,"candidate_map_sha256":after,
     "station_ground_pass":sum(c["ok"] for c in checks),"checks":checks,"seam":banks,"service_operational":False}
(root/("ZermattStatic"+kind+"Placement.json")).write_text(json.dumps(out,indent=2),encoding="utf8")
unreal.log("EBM_ZERMATT_STATIC_MAP_SAVE "+kind+" "+str(len(placed))+" "+after)


