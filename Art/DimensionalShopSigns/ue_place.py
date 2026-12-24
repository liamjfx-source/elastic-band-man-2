"""Apply signs to a MEASURED, exclusive, isolated copy only.
Run ue_import_survey.py first. The placement plan is Dot-authored after
inspecting the actual map and imported mesh bounds. No automatic guessing
from floor labels; no edits to other actors or prototype maps.
"""
import os,json,pathlib,unreal,traceback,math
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"]).resolve()
target=os.environ["EBM_SIGN_MAP"]
plan=json.loads((stage/"MeasuredPlacements.json").read_text())
catalog={d["id"]:d for d in json.loads((stage/"catalog.json").read_text())}
assert plan["map"]==target and plan["approved_measured"] is True
lib=unreal.EditorAssetLibrary
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
worlds=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
TAG="EBM_DIMENSIONAL_SIGN"
def v(x):return unreal.Vector(*x)
def r(x):return unreal.Rotator(pitch=x[0],yaw=x[1],roll=x[2])
def coords(x):return [x.x,x.y,x.z]
def close(a,b,tolerance):return all(abs(x-y)<=tolerance for x,y in zip(a,b))
def find(label, allow_same_support=False):
    items=[a for a in sub.get_all_level_actors() if a.get_actor_label()==label]
    if len(items)!=1:
        if not (allow_same_support and items and all(close(coords(a.get_actor_bounds(False,False)[0]),coords(items[0].get_actor_bounds(False,False)[0]),.5) and close(coords(a.get_actor_bounds(False,False)[1]),coords(items[0].get_actor_bounds(False,False)[1]),.5) for a in items)):raise RuntimeError(f"Expected unique or geometrically equivalent {label}, got {len(items)}")
    return items[0]
try:
    assert unreal.EditorLoadingAndSavingUtils.load_map(target)
    assert target.split("/")[-1] in worlds.get_editor_world().get_path_name()
    ids=[p["id"] for p in plan["placements"]]
    assert len(ids)==len(set(ids)) and set(ids)<=set(catalog)
    candidates=[]
    # Full preflight BEFORE any map modification.
    for p in plan["placements"]:
        d=catalog[p["id"]]
        assert p["measured_clearance_cm"]>=230 and p["measured_support_width_cm"]>0 and p["measured_support_height_cm"]>0
        assert 0.25<=p["scale"]<=1.5
        assert d["width"]*100*p["scale"]<=p["measured_support_width_cm"]+.5
        assert d["height"]*100*p["scale"]<=p["measured_support_height_cm"]+.5
        support=find(p["support_label"],True)
        origin,extent=support.get_actor_bounds(False,False)
        assert close(coords(origin),p["expected_support_center_cm"],.5)
        assert close(coords(extent),p["expected_support_extent_cm"],.5)
        mesh=lib.load_asset("/Game/Generated/DimensionalShopSigns/SM_Sign_"+p["id"])
        assert mesh is not None
        old=[find(label) for label in p["replace_text_labels"]]
        assert all(x!=support for x in old)
        assert all(len(x.get_components_by_class(unreal.TextRenderComponent))>0 or (p["id"]=="riverside_coffee" and x.get_actor_label()=="Riverside Coffee illuminated sign" and isinstance(x,unreal.StaticMeshActor)) for x in old), "Only verified old lettering actors can be hidden"
        # Any specialty projecting sign uses unique measured bracket support.
        assert d["mount"]!="projecting" or p.get("mount_proof")=="verified_bracket"
        label="Dimensional Sign | "+p["id"]
        assert not any(x.get_actor_label()==label for x in sub.get_all_level_actors()),"Already installed, do not duplicate"
        candidates.append((p,d,mesh,old,label))
    rows=[]
    with unreal.ScopedEditorTransaction("Measured dimensional storefront signage"):
        for p,d,mesh,old,label in candidates:
            b=mesh.get_bounding_box()
            # UE FBX axis conversion may mirror local Y. The sign extends only forward from its rear origin.
            front=1 if b.max.y>-b.min.y else -1
            yaw=p["rotation_deg"][1]-90*front
            theta=math.radians(p["rotation_deg"][1])
            normal=unreal.Vector(math.cos(theta),math.sin(theta),0)
            # Translate rear plane onto existing support, and centre height.
            rear=b.min.y if front>0 else b.max.y
            zmid=(b.max.z+b.min.z)*.5*p["scale"]
            loc=v(p["location_cm"])+normal*(.7-front*rear*p["scale"])-unreal.Vector(0,0,zmid)
            a=sub.spawn_actor_from_class(unreal.StaticMeshActor,loc,unreal.Rotator(pitch=0,yaw=yaw,roll=0))
            if not a:raise RuntimeError("spawn failed "+p["id"])
            a.set_actor_label(label)
            a.set_actor_scale3d(unreal.Vector(p["scale"],p["scale"],p["scale"]))
            a.set_editor_property("tags",[TAG,"EBM_SIGN_"+p["id"]])
            c=a.get_editor_property("static_mesh_component")
            c.set_static_mesh(mesh);c.set_collision_profile_name("NoCollision")
            for x in old:
                x.set_actor_hidden_in_game(True);x.set_actor_enable_collision(False)
                x.set_editor_property("tags",list(x.get_editor_property("tags"))+["EBM_SIGN_REPLACED_TEXT"])
            lights=[]
            for L in p.get("measured_lights",[]):
                assert 0<L["lumens"]<=800 and 50<=L["attenuation_cm"]<=400
                lamp=sub.spawn_actor_from_class(unreal.SpotLight,v(L["location_cm"]),r(L["rotation_deg"]))
                lamp.set_actor_label(label+" | local spill "+str(len(lights)+1))
                lamp.set_editor_property("tags",[TAG,"EBM_SIGN_LIGHT_"+p["id"]])
                lc=lamp.get_editor_property("light_component")
                lc.set_editor_property("intensity",L["lumens"])
                lc.set_editor_property("attenuation_radius",L["attenuation_cm"])
                lc.set_editor_property("cast_shadows",False)
                lc.set_editor_property("use_temperature",True);lc.set_editor_property("temperature",float(d["kelvin"]))
                lights.append(lamp.get_actor_label())
            rows.append({"id":p["id"],"actor":label,"support":p["support_label"],"old_text_hidden":p["replace_text_labels"],"lights":lights})
    assert unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,False)
    (stage/"NativeSignPlacementReceipt.json").write_text(json.dumps({"status":"PLACED_PENDING_GAMEPLAY_AND_VISUAL_QA","map":target,"placements":rows},indent=2))
    unreal.log("EBM_SIGN_PLACEMENT_OK "+str(len(rows)))
except Exception:
    (stage/"NativeSignPlacementFailure.txt").write_text(traceback.format_exc())
    raise
