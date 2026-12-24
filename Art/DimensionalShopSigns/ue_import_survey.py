"""UE5.9 Editor-only asset import and exact-address frontage survey.
Requires an isolated project and explicit target map. No actor placement until
Dot resolves the survey and reviews actual fitted orientations and supports.
Environment: EBM_SIGN_STAGE=<directory of catalog and Ready>, EBM_SIGN_MAP=<UE object path>,
EBM_SIGN_MODE=survey or import (default survey).
"""
import os, json, pathlib, unreal, traceback, math
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"]).resolve()
catalog=json.loads((stage/"catalog.json").read_text())
target=os.environ["EBM_SIGN_MAP"]
mode=os.environ.get("EBM_SIGN_MODE","survey")
dest="/Game/Generated/DimensionalShopSigns"
lib=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
editor=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem)
actors=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
level=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
def vec(v):return [v.x,v.y,v.z]
def rot(v):return [v.pitch,v.yaw,v.roll]
def linear(h):
    v=[int(h[i:i+2],16)/255 for i in (1,3,5)]
    return unreal.LinearColor(*[(x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in v],1.0)
def material(name,colour,emissive=0,metal=0):
    path=dest+"/"+name
    if lib.does_asset_exist(path):return lib.load_asset(path)
    mat=tools.create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew())
    ed=unreal.MaterialEditingLibrary
    c=ed.create_material_expression(mat,unreal.MaterialExpressionConstant3Vector,-320,0);c.set_editor_property("constant",linear(colour))
    ed.connect_material_property(c,"",unreal.MaterialProperty.MP_BASE_COLOR)
    for i,value,prop in [(0,metal,unreal.MaterialProperty.MP_METALLIC),(1,.42,unreal.MaterialProperty.MP_ROUGHNESS)]:
        v=ed.create_material_expression(mat,unreal.MaterialExpressionConstant,-300,100+i*90);v.set_editor_property("r",value);ed.connect_material_property(v,"",prop)
    if emissive:
        e=ed.create_material_expression(mat,unreal.MaterialExpressionConstant3Vector,-320,-100)
        c0=linear(colour);e.set_editor_property("constant",unreal.LinearColor(c0.r*emissive,c0.g*emissive,c0.b*emissive,1))
        ed.connect_material_property(e,"",unreal.MaterialProperty.MP_EMISSIVE_COLOR)
    lib.save_loaded_asset(mat)
    return mat
def import_mesh(d):
    name="SM_Sign_"+d["id"];path=dest+"/"+name
    if not lib.does_asset_exist(path):
        opts=unreal.FbxImportUI();opts.automated_import_should_detect_type=False
        opts.import_as_skeletal=False;opts.import_mesh=True;opts.import_animations=False;opts.import_textures=False;opts.import_materials=False
        opts.mesh_type_to_import=unreal.FBXImportType.FBXIT_STATIC_MESH
        data=opts.static_mesh_import_data
        data.set_editor_property("combine_meshes",True)
        data.set_editor_property("auto_generate_collision",False)
        t=unreal.AssetImportTask();t.filename=str(stage/"Ready"/(d["id"]+".fbx"));t.destination_path=dest;t.destination_name=name;t.automated=True;t.replace_existing=False;t.save=True;t.options=opts
        tools.import_asset_tasks([t])
    mesh=lib.load_asset(path)
    if not mesh:raise RuntimeError("import failed "+name)
    roles={"Base":(d["bg"],0,0),"Trim":(d["trim"],.45 if d["id"] in ("old_terrace_services","rivercrest_arcade") else 0,.3),"Letters":(d["face"],d["emission"],0),"Icon":(d["trim"],.35 if d["emission"]>.3 else 0,0)}
    mats=mesh.get_editor_property("static_materials")
    seen=[]
    for i,m in enumerate(mats):
        slot=str(m.get_editor_property("material_slot_name"))
        role=next((r for r in roles if slot.startswith(r+"_")),None)
        if role is None:raise RuntimeError("unexpected material slot: "+slot)
        colour,emit,metal=roles[role]
        mesh.set_material(i,material("M_"+d["id"]+"_"+role,colour,emit,metal));seen.append(role)
    assert "Base" in seen and "Letters" in seen, seen
    lib.save_loaded_asset(mesh)
    b=mesh.get_bounding_box()
    dimensions=[b.max.x-b.min.x,b.max.y-b.min.y,b.max.z-b.min.z]
    return {"asset":mesh.get_path_name(),"dimensions_cm":dimensions,"roles":seen}
def text_components(a):
    out=[]
    for t in a.get_components_by_class(unreal.TextRenderComponent):
        try:out.append({"text":str(t.get_editor_property("text")),"rotation":rot(t.get_world_rotation()),"location":vec(t.get_world_location())})
        except Exception:pass
    return out
def record(a):
    o,e=a.get_actor_bounds(False,False)
    return {"label":a.get_actor_label(),"class":a.get_class().get_name(),"loc":vec(a.get_actor_location()),"rot":rot(a.get_actor_rotation()),"origin":vec(o),"extent":vec(e),"text":text_components(a)}
try:
    assert mode in ("survey","import")
    if not unreal.EditorLoadingAndSavingUtils.load_map(target):raise RuntimeError("cannot load expected map")
    world=editor.get_editor_world()
    if not world or target.split("/")[-1] not in world.get_path_name():raise RuntimeError("unexpected world")
    allactors=actors.get_all_level_actors()
    signlike=[a for a in allactors if any(v in a.get_actor_label().lower() for v in ("sign","fascia","storefront","nameplate")) or a.get_components_by_class(unreal.TextRenderComponent)]
    results=[]
    for d in catalog:
        name=d["name"].lower();words=name.split()
        exact=[a for a in allactors if a.get_actor_label().lower()==d["anchor"].lower()]
        candidates=[a for a in signlike if name in a.get_actor_label().lower() or (len(words)>1 and words[0] in a.get_actor_label().lower() and words[1] in a.get_actor_label().lower())]
        # Floor anchors are only survey origins, never mounting transforms.
        if exact:
            center=exact[0].get_actor_location()
            candidates.extend(a for a in signlike if math.dist(vec(a.get_actor_location()), vec(center))<1500)
        seen=set();rows=[]
        for a in candidates:
            if a.get_path_name() not in seen:
                rows.append(record(a));seen.add(a.get_path_name())
        results.append({"id":d["id"],"anchor_matches":[record(a) for a in exact],"sign_candidates":rows})
    imports=[import_mesh(d) for d in catalog] if mode=="import" else []
    receipt={"status":"PASS_SURVEY_IMPORT_ONLY","map":target,"sites":results,"assets":imports,"existing_sign_inventory":[record(a) for a in signlike],"actors_placed":0}
    (stage/"NativeSignSurvey.json").write_text(json.dumps(receipt,indent=2))
    unreal.log("EBM_SIGN_SURVEY_OK sites="+str(len(results))+" assets="+str(len(imports)))
except Exception:
    (stage/"NativeSignFailure.txt").write_text(traceback.format_exc());raise
