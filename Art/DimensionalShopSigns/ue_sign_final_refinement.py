import os,pathlib
p=pathlib.Path(os.environ["EBM_SIGN_STAGE"])
exec(compile((p/"ue_holdout_wall_mounts.py").read_text(encoding="utf-8-sig"),"ue_holdout_wall_mounts.py","exec"))
# Native screenshots found the two signs obscured by roof snow. Drop them to below the eaves; maintain 230cm clearance.
for key,center,scale,floor in [("high_ridge_ski_hire",2390.6,.84,2096.592),("high_ridge_ski_lodge",2680.5,.52,2422.383)]:
    a=exact("Dimensional Sign | "+key);d=catalog[key]
    assert center-d["height"]*100*scale/2-floor>=230
    mesh=a.get_editor_property("static_mesh_component").get_editor_property("static_mesh")
    b=mesh.get_bounding_box();old=a.get_actor_location();old_scale=a.get_actor_scale3d().x
    front=1 if b.max.y>-b.min.y else -1; rear=b.min.y if front>0 else b.max.y
    position=unreal.Vector(old.x,old.y+front*rear*(scale-old_scale)-3.,center-(b.max.z+b.min.z)*.5*scale)
    a.set_actor_location(position,False,False); a.set_actor_scale3d(unreal.Vector(scale,scale,scale))
    lamp=exact("Dimensional Sign | "+key+" | local spill")
    origin,e=a.get_actor_bounds(False,False)
    lamp.set_actor_location(origin+unreal.Vector(0,-80,35),False,False)
    rows.append({"id":key,"adjustment":"below snow edge","new_center_z":center,"scale":scale})
# A separate duplicate wayfinding face on the real canopy, not replacing the entrance sign.
base=exact("Dimensional Sign | old_terrace_services")
canopies=[a for a in actors if a.get_actor_label()=="South Link | Canopy painted fascia"]
measured=[a for a in detail["old_terrace_services"]["near"] if a["label"]=="South Link | Canopy painted fascia" and abs(a["origin"][0]-25977)<1]
# Earlier full native survey captured both exact labels; use the outer road-facing one after verifying coordinates.
support=next(a for a in canopies if abs(a.get_actor_bounds(False,False)[0].x-25493)<.5)
o,e=support.get_actor_bounds(False,False)
assert abs(o.y-13170)<.6 and abs(o.z-517.172775552086)<.6 and close(coords(e),[7,313,17.5])
label="Dimensional Sign | old_terrace_services_canopy"
assert not any(a.get_actor_label()==label for a in actors)
mesh=base.get_editor_property("static_mesh_component").get_editor_property("static_mesh")
b=mesh.get_bounding_box();front=1 if b.max.y>-b.min.y else -1;rear=b.min.y if front>0 else b.max.y
scale=.94;assert 460*scale<2*e.y
at=unreal.Vector(o.x-e.x-1.2+front*rear*scale,o.y,o.z-(b.max.z+b.min.z)*.5*scale)
a=sub.spawn_actor_from_class(unreal.StaticMeshActor,at,unreal.Rotator(pitch=0,yaw=180-90*front,roll=0));assert a
a.set_actor_label(label); a.set_actor_scale3d(unreal.Vector(scale,scale,scale)); a.set_editor_property("tags",["EBM_DIMENSIONAL_SIGN","EBM_SIGN_old_terrace_services_canopy"])
c=a.get_editor_property("static_mesh_component");c.set_static_mesh(mesh);c.set_collision_profile_name("NoCollision")
txt=exact("South Link | Forecourt canopy sign");assert txt.get_components_by_class(unreal.TextRenderComponent)
txt.set_actor_hidden_in_game(True);txt.set_actor_enable_collision(False)
rows.append({"id":"old_terrace_services_canopy","support":"South Link | Canopy painted fascia (road facing)","location":coords(at),"scale":scale})
# Increase only sign-local material emission for readability under actual fixed game exposure.
for key in catalog:
    d=catalog[key]
    strong=key in ("old_terrace_shop","larch_bakery","matterhorn_view_inn","high_ridge_ski_hire","meadow_golf_clubhouse","cedar_tea_house","stonewatch_lantern_inn")
    levels=[("Letters",d["face"],60.0 if strong else 42.0),("Trim",d["trim"],15.0 if key!="rivercrest_arcade" else 30.0),("Icon",d["trim"],24.0),("Base",d["bg"],.15)]
    if key=="high_ridge_ski_lodge":levels=[("Letters",d["face"],.1),("Trim",d["trim"],.15),("Icon",d["trim"],.2),("Base",d["bg"],45.0)]
    if key=="rivercrest_arcade":levels=[("Letters",d["face"],100.0),("Trim",d["trim"],30.0),("Icon",d["trim"],30.0),("Base",d["bg"],.15)]
    for role,h,mul in levels:
        m=lib.load_asset("/Game/Generated/DimensionalShopSigns/M_"+key+"_"+role)
        if not m:continue
        n=ed.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-700,-270)
        n.set_editor_property("constant",unreal.LinearColor(*(v*mul for v in lin(h)),1))
        assert ed.connect_material_property(n,"",P.MP_EMISSIVE_COLOR); assert lib.save_loaded_asset(m)
assert unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,False)
(stage/"NativeSignFinalRefinementReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("EBM_SIGN_FINAL_REFINEMENT_PASS")
