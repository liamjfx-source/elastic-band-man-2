import hashlib,json,math,os,pathlib,zipfile,unreal
ROOT=pathlib.Path(os.environ["EBM_ZERMATT_CANDIDATE"]).resolve()
assert pathlib.Path(unreal.Paths.project_dir()).resolve()==ROOT.resolve()
kind="Valley"; mode="valley"
name="ZermattValleyRoadWaterFBX.zip";want="22fa22e48c74cdba322d3719c48e0c5a04fa84badf9413550e5db6563bf23c8f";count=22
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
items=doc["tiles"]
tools=unreal.AssetToolsHelpers.get_asset_tools()
assetlib=unreal.EditorAssetLibrary
material=assetlib.load_asset("/Game/Generated/ZermattNative/M_ZermattShellVertex")
assert material is not None
asphalt=assetlib.load_asset("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_Asphalt")
water_path=os.environ.get("EBM_ZERMATT_WATER_MATERIAL","")
water=assetlib.load_asset(water_path) if water_path else None
if water_path:assert water is not None
unreal.log("EBM_ZERMATT_VALLEY_WATER "+(water_path if water else "vertex-colour preview only"))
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
    mesh.set_material(0, water if item["layer"]=="water" and water else asphalt if item["layer"]=="lane" and asphalt else material)
    bs=mesh.get_editor_property("body_setup");assert bs is not None
    flag=unreal.CollisionTraceFlag.CTF_USE_DEFAULT if item.get("visual_only",False) else unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
    bs.set_editor_property("collision_trace_flag",flag)
    assert bs.get_editor_property("collision_trace_flag")==flag
    assert assetlib.save_loaded_asset(mesh,False)
    receipt.append({"name":nm,"asset":path,"actual_bounds_cm":actual,"expected_bounds_cm":expect,"origin_cm":item["origin_cm"],"source_sha256":item["fbx_sha256"],"collision":"none_visual" if item.get("visual_only",False) else "complex_as_simple"})
    unreal.log("EBM_ZERMATT_STATIC_ASSET_OK "+nm)
(ROOT/("Static"+kind+"_"+mode+"_receipt.json")).write_text(json.dumps({"mode":mode,"assets":receipt}),encoding="utf-8")
unreal.log("EBM_ZERMATT_STATIC_IMPORT_COMPLETE "+kind+" "+str(len(receipt)))





