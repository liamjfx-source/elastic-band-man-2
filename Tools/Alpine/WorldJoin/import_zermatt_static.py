import hashlib,json,math,os,pathlib,zipfile,unreal
ROOT=pathlib.Path(os.environ["EBM_ZERMATT_CANDIDATE"]).resolve()
assert pathlib.Path(unreal.Paths.project_dir()).resolve()==ROOT.resolve()
specs={
"Terrain":("ZermattStaticTerrainFBX.zip","9b12403194a5e4433b50510e6059b08f3ebd39b5173a669c8ed7979f02defce0",55),
"Town":("ZermattStaticTownFBX.zip","c272afc80b67a4f883325162db5550e3451f080c194d1d25eb504ea025a016c9",104)}
mode=os.environ.get("EBM_ZERMATT_IMPORT_MODE","first")
assert mode in ("first","terrain","town")
kind="Town" if mode=="town" else "Terrain"
name,want,count=specs[kind]
raw=ROOT/name
assert hashlib.sha256(raw.read_bytes()).hexdigest()==want
folder=ROOT/("Static"+kind+"Stage")
if not folder.exists():folder.mkdir()
with zipfile.ZipFile(raw) as z:
    doc=json.loads(z.read("manifest.json"));assert len(doc["tiles"])==count
    for item in doc["tiles"]:
        stem=item["name"]+".fbx";assert pathlib.Path(stem).name==stem
        b=z.read(stem);assert hashlib.sha256(b).hexdigest()==item["fbx_sha256"]
        dest=folder/stem
        if dest.exists():assert hashlib.sha256(dest.read_bytes()).hexdigest()==item["fbx_sha256"]
        else:dest.write_bytes(b)
if mode=="first":items=[next(t for t in doc["tiles"] if t["name"]=="ZTerrain_N01_P00")]
else:items=doc["tiles"]
tools=unreal.AssetToolsHelpers.get_asset_tools()
assetlib=unreal.EditorAssetLibrary
material=assetlib.load_asset("/Game/RailTrial/Finishes/M_R48_Slope")
assert material is not None
if kind=="Town":
    mat_path="/Game/Generated/ZermattNative/M_ZermattShellVertex"
    material=assetlib.load_asset(mat_path) if assetlib.does_asset_exist(mat_path) else None
    if material is None:
        material=tools.create_asset("M_ZermattShellVertex","/Game/Generated/ZermattNative",unreal.Material,unreal.MaterialFactoryNew())
        assert material is not None
        ve=unreal.MaterialEditingLibrary.create_material_expression(material,unreal.MaterialExpressionVertexColor,-400,0)
        rough=unreal.MaterialEditingLibrary.create_material_expression(material,unreal.MaterialExpressionConstant,-400,150)
        rough.set_editor_property("r",.76)
        assert unreal.MaterialEditingLibrary.connect_material_property(ve,"",unreal.MaterialProperty.MP_BASE_COLOR)
        assert unreal.MaterialEditingLibrary.connect_material_property(rough,"",unreal.MaterialProperty.MP_ROUGHNESS)
        unreal.log("Material graph authored; compile deferred until rendering candidate")
        assert assetlib.save_loaded_asset(material,False)
destpath="/Game/Generated/ZermattNative/"+kind
receipt=[]
for item in items:
    nm=item["name"];path=destpath+"/"+nm
    if assetlib.does_asset_exist(path):
        mesh=assetlib.load_asset(path)
    else:
        task=unreal.AssetImportTask()
        task.set_editor_property("filename",str(folder/(nm+".fbx")))
        task.set_editor_property("destination_path",destpath)
        task.set_editor_property("destination_name",nm)
        task.set_editor_property("automated",True)
        task.set_editor_property("replace_existing",False)
        task.set_editor_property("save",False)
        opt=unreal.FbxImportUI()
        opt.set_editor_property("import_mesh",True)
        opt.set_editor_property("import_as_skeletal",False)
        opt.set_editor_property("import_materials",False)
        opt.set_editor_property("import_textures",False)
        opt.set_editor_property("mesh_type_to_import",unreal.FBXImportType.FBXIT_STATIC_MESH)
        opt.set_editor_property("automated_import_should_detect_type",False)
        data=opt.static_mesh_import_data
        data.set_editor_property("combine_meshes",True)
        data.set_editor_property("auto_generate_collision",False)
        data.set_editor_property("vertex_color_import_option",unreal.VertexColorImportOption.REPLACE)
        data.set_editor_property("convert_scene",True)
        data.set_editor_property("force_front_x_axis",False)
        task.set_editor_property("options",opt)
        tools.import_asset_tasks([task])
        mesh=assetlib.load_asset(path)
    assert isinstance(mesh,unreal.StaticMesh),f"Import failed: {path}"
    bounds=mesh.get_bounding_box()
    def xyz(v):return [float(v.x),float(v.y),float(v.z)]
    actual=[xyz(bounds.min),xyz(bounds.max)];expect=item["bounds_local_cm"]
    diff=max(abs(a-b) for x,y in zip(actual,expect) for a,b in zip(x,y))
    unreal.log("EBM_ZERMATT_IMPORT_BOUNDS "+nm+" "+str(actual)+" expected "+str(expect)+" diff="+str(diff))
    if diff>10.:raise RuntimeError("Axis/unit mismatch; no placement "+nm)
    mesh.set_material(0,material)
    bs=mesh.get_editor_property("body_setup");assert bs is not None
    flag=unreal.CollisionTraceFlag.CTF_USE_DEFAULT if item.get("visual_only",False) else unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
    bs.set_editor_property("collision_trace_flag",flag)
    assert bs.get_editor_property("collision_trace_flag")==flag
    assert assetlib.save_loaded_asset(mesh,False)
    receipt.append({"name":nm,"asset":path,"actual_bounds_cm":actual,"expected_bounds_cm":expect,"origin_cm":item["origin_cm"],"source_sha256":item["fbx_sha256"],"collision":"none_visual" if item.get("visual_only",False) else "complex_as_simple"})
    unreal.log("EBM_ZERMATT_STATIC_ASSET_OK "+nm)
(ROOT/("Static"+kind+"_"+mode+"_receipt.json")).write_text(json.dumps({"mode":mode,"assets":receipt}),encoding="utf-8")
unreal.log("EBM_ZERMATT_STATIC_IMPORT_COMPLETE "+kind+" "+str(len(receipt)))




