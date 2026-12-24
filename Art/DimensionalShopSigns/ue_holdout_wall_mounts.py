"""Final two sign mounts, measured alternative wall mounts; run once on isolated refit map."""
import unreal, os, pathlib, json, math
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"])
target=os.environ["EBM_SIGN_MAP"]
detail={q["id"]:q for q in json.loads((stage/"NativeSignMountDetail.json").read_text())}
catalog={q["id"]:q for q in json.loads((stage/"catalog.json").read_text())}
lib=unreal.EditorAssetLibrary
ed=unreal.MaterialEditingLibrary
P=unreal.MaterialProperty
assert unreal.EditorLoadingAndSavingUtils.load_map(target)
sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors=sub.get_all_level_actors()
def coords(v):return [v.x,v.y,v.z]
def close(a,b):return all(abs(x-y)<.6 for x,y in zip(a,b))
def exact(label):
    found=[a for a in actors if a.get_actor_label()==label]
    assert len(found)==1,(label,len(found))
    return found[0]
def lin(h):
    rgb=[int(h[i:i+2],16)/255 for i in (1,3,5)]
    return [(x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in rgb]
# Cedar: east-side entry jamb, plaque mounted beside entrance not across head clearance.
# Stonewatch: flush on upper timber facade, no projecting hardware or collision.
spec=[
("cedar_tea_house","CedarLantern_TeaEntryJamb1",-180,.48,64600,1649,1468,"Cedar Tea House | Tea house plaque","wall plaque clear of door and entry lantern"),
("stonewatch_lantern_inn","Stonewatch_InnFrontUpper",0,.63,97310,3071,2802,"Stonewatch Inn | Inn sign","flush timber wall mounting instead of projecting bracket")
]
rows=[]
for key,support_label,yaw,scale,y,z,floor,old_label,reason in spec:
    label="Dimensional Sign | "+key
    assert not any(x.get_actor_label()==label for x in actors)
    support=exact(support_label); so,se=support.get_actor_bounds(False,False)
    measured=next(x for x in detail[key]["near"] if x["label"]==support_label)
    assert close(coords(so),measured["origin"]) and close(coords(se),measured["extent"])
    d=catalog[key]
    assert abs(y-so.y)+d["width"]*100*scale/2<=se.y
    assert abs(z-so.z)+d["height"]*100*scale/2<=se.z
    if key=="stonewatch_lantern_inn":assert z-d["height"]*100*scale/2-floor>=230
    else:
        assert y-d["width"]*100*scale/2>64517 # measured entry lantern upper Y
        assert y-d["width"]*100*scale/2>64425.8 # door jamb / threshold opening
    normal=unreal.Vector(math.cos(math.radians(yaw)),math.sin(math.radians(yaw)),0)
    mesh=lib.load_asset("/Game/Generated/DimensionalShopSigns/SM_Sign_"+key); assert mesh
    b=mesh.get_bounding_box(); front=1 if b.max.y>-b.min.y else -1
    rear=b.min.y if front>0 else b.max.y
    loc=unreal.Vector(so.x+normal.x*se.x,y,z-(b.max.z+b.min.z)*.5*scale)+normal*(1.2-front*rear*scale)
    a=sub.spawn_actor_from_class(unreal.StaticMeshActor,loc,unreal.Rotator(pitch=0,yaw=yaw-90*front,roll=0))
    assert a
    a.set_actor_label(label); a.set_actor_scale3d(unreal.Vector(scale,scale,scale))
    a.set_editor_property("tags",["EBM_DIMENSIONAL_SIGN","EBM_SIGN_"+key])
    c=a.get_editor_property("static_mesh_component"); c.set_static_mesh(mesh); c.set_collision_profile_name("NoCollision")
    old=exact(old_label); assert old.get_components_by_class(unreal.TextRenderComponent)
    old.set_actor_hidden_in_game(True); old.set_actor_enable_collision(False)
    # Quiet warm lettering, not neon, consistent with historical streets.
    for role,h,mul in [("Letters",d["face"],7.0),("Trim",d["trim"],3.5),("Base",d["bg"],.12)]:
        m=lib.load_asset("/Game/Generated/DimensionalShopSigns/M_"+key+"_"+role); assert m
        n=ed.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-450,-260)
        n.set_editor_property("constant",unreal.LinearColor(*(v*mul for v in lin(h)),1))
        assert ed.connect_material_property(n,"",P.MP_EMISSIVE_COLOR); assert lib.save_loaded_asset(m)
    o,e=a.get_actor_bounds(False,False)
    lamp=sub.spawn_actor_from_class(unreal.PointLight,o+normal*80+unreal.Vector(0,0,35),unreal.Rotator())
    lamp.set_actor_label(label+" | local spill");lamp.set_editor_property("tags",["EBM_DIMENSIONAL_SIGN","EBM_SIGN_LOCAL_SPILL"])
    lc=lamp.get_editor_property("light_component");lc.set_editor_property("intensity",450.);lc.set_editor_property("attenuation_radius",240.);lc.set_editor_property("cast_shadows",False);lc.set_editor_property("use_temperature",True);lc.set_editor_property("temperature",float(d["kelvin"]))
    rows.append({"id":key,"support":support_label,"location":coords(loc),"scale":scale,"old_text_hidden":old_label,"mount":reason})
assert unreal.EditorLoadingAndSavingUtils.save_dirty_packages(True,False)
(stage/"NativeSignHoldoutReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("EBM_SIGN_HOLDOUT_PASS count=2")
