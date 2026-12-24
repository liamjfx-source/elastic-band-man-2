import unreal,os,pathlib,json,math
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"])
target=os.environ["EBM_SIGN_MAP"]
detail={q["id"]:q for q in json.loads((stage/"NativeSignMountDetail.json").read_text())}
cat={q["id"]:q for q in json.loads((stage/"catalog.json").read_text())}
lib=unreal.EditorAssetLibrary
ed=unreal.MaterialEditingLibrary
P=unreal.MaterialProperty
assert unreal.EditorLoadingAndSavingUtils.load_map(target)
sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
allactors=sub.get_all_level_actors()
def coords(x):return [x.x,x.y,x.z]
def near(a,b,tol=.6):return all(abs(x-y)<tol for x,y in zip(a,b))
def exact(label):
    a=[x for x in allactors if x.get_actor_label()==label]
    assert len(a)==1,(label,len(a))
    return a[0]
# Refit against outer face of actual surveyed balcony rail / eave, not behind it.
# supports: id, label, yaw, scale, centre Z, minimum measured interior threshold/floor.
spec=[
("old_terrace_shop","OldTerrace | sealed aluminium housing",-90,1.42,348,-1),
("old_terrace_services","Services | sealed aluminium housing",180,.94,498.1728,170.173),
("larch_bakery","Larch Bakery balcony rail 1",0,.92,2575,2265),
("north_ridge_outfitters","North Ridge Outfitters balcony rail 1",180,.85,2567,2257),
("matterhorn_view_inn","Matterhorn View Inn balcony rail 1",0,.82,2620,2310),
("high_ridge_ski_hire","Hire roof deck",-90,.84,2426.5915,2096.592),
("high_ridge_ski_lodge","High Ridge Ski Lodge timber roof",-90,.72,2721.3823,2422.383),
("meadow_golf_clubhouse","Meadow Golf Clubhouse timber roof",-90,.72,1227.0191,928.020)
]
rows=[]
for key,label,yaw,scale,z,floor in spec:
    old=exact("Dimensional Sign | "+key)
    support=exact(label); so,se=support.get_actor_bounds(False,False)
    record=next(a for a in detail[key]["near"] if a["label"]==label)
    assert near(coords(so),record["origin"]) and near(coords(se),record["extent"])
    d=cat[key]; assert z-d["height"]*100*scale/2-floor>=230
    normal=unreal.Vector(math.cos(math.radians(yaw)),math.sin(math.radians(yaw)),0)
    face=so+normal*(abs(normal.x)*se.x+abs(normal.y)*se.y)
    c=old.get_editor_property("static_mesh_component")
    mesh=c.get_editor_property("static_mesh")
    b=mesh.get_bounding_box(); front=1 if b.max.y>-b.min.y else -1
    rear=b.min.y if front>0 else b.max.y
    loc=unreal.Vector(face.x,face.y,z-(b.max.z+b.min.z)*.5*scale)+normal*(1.2-front*rear*scale)
    old.set_actor_location(loc,False,False)
    old.set_actor_rotation(unreal.Rotator(pitch=0,yaw=yaw-90*front,roll=0),False)
    old.set_actor_scale3d(unreal.Vector(scale,scale,scale))
    assert near(coords(old.get_actor_location()),coords(loc))
    rows.append({"id":key,"new_support":label,"scale":scale,"location":coords(loc),"clearance":z-d["height"]*100*scale/2-floor})
# Keep the existing safety and structure. Hide only exact superseded legacy LED lettering.
for label,where in [("OldTerrace | LED lettering","old_terrace_shop"),("Services | LED lettering","old_terrace_services"),("Bakery | LED lettering","larch_bakery"),("Outfitters | LED lettering","north_ridge_outfitters")]:
    matches=[x for x in allactors if x.get_actor_label()==label]
    if len(matches)==1:
        actor=matches[0]
        assert isinstance(actor,unreal.StaticMeshActor)
        actor.set_actor_hidden_in_game(True);actor.set_actor_enable_collision(False)
        rows.append({"hidden_superseded_lettering":label})
# Light the real lettering via bounded emissive and nearby nonshadowed local fixtures, never global exposure.
def linear(h):
    v=[int(h[i:i+2],16)/255 for i in (1,3,5)]
    return [(x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in v]
for key in [k for k in cat if k not in ("cedar_tea_house","stonewatch_lantern_inn")]:
    d=cat[key]
    for role,h,mul in [("Letters",d["face"],18.0 if d["emission"]>.3 else 7.0),("Trim",d["trim"],3.5),("Base",d["bg"],.8 if key=="high_ridge_ski_lodge" else .12)]:
        mat=lib.load_asset("/Game/Generated/DimensionalShopSigns/M_"+key+"_"+role)
        if not mat:continue
        # Replace emissive link only, retain PBR base/roughness.
        new=ed.create_material_expression(mat,unreal.MaterialExpressionConstant3Vector,-450,-260)
        c=linear(h);new.set_editor_property("constant",unreal.LinearColor(*(x*mul for x in c),1))
        assert ed.connect_material_property(new,"",P.MP_EMISSIVE_COLOR)
        ed.recompile_material(mat); assert lib.save_loaded_asset(mat)
    obj=exact("Dimensional Sign | "+key); o,e=obj.get_actor_bounds(False,False)
    yaw=detail[key]["sign"]["rot"][1]
    n=unreal.Vector(math.cos(math.radians(yaw)),math.sin(math.radians(yaw)),0)
    pos=o+n*80+unreal.Vector(0,0,35)
    lamp=sub.spawn_actor_from_class(unreal.PointLight,pos,unreal.Rotator())
    lamp.set_actor_label("Dimensional Sign | "+key+" | local spill")
    lamp.set_editor_property("tags",["EBM_DIMENSIONAL_SIGN","EBM_SIGN_LOCAL_SPILL"])
    lc=lamp.get_editor_property("light_component")
    lc.set_editor_property("intensity",550.)
    lc.set_editor_property("attenuation_radius",260.)
    lc.set_editor_property("cast_shadows",False)
    lc.set_editor_property("use_temperature",True);lc.set_editor_property("temperature",float(d["kelvin"]))
assert unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,False)
(stage/"NativeSignVisualRefitReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("EBM_SIGN_VISUAL_REFIT_PASS 8 refits; local illumination 10")
