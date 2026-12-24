import os, pathlib, unreal, json, traceback
stage=pathlib.Path(__file__).resolve().parent
src=stage/"Final"
dest="/Game/Characters/ClassicCoil"
lib=unreal.EditorAssetLibrary; tools=unreal.AssetToolsHelpers.get_asset_tools()
assets=[]; warnings=[]
def task(p,name,opts=None):
    dst=dest+"/"+name
    if lib.does_asset_exist(dst):return lib.load_asset(dst)
    t=unreal.AssetImportTask(); t.filename=str(p);t.destination_path=dest;t.destination_name=name;t.automated=True;t.save=True;t.replace_existing=False
    if opts:t.options=opts
    tools.import_asset_tasks([t])
    a=lib.load_asset(dst)
    if not a:raise RuntimeError("missing "+name+" paths "+str(t.imported_object_paths))
    return a
def fbx(p,name,skeleton=None):
    anim=skeleton is not None
    o=unreal.FbxImportUI();o.automated_import_should_detect_type=False;o.import_as_skeletal=True;o.import_mesh=not anim;o.import_animations=anim;o.import_materials=False;o.import_textures=False
    o.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION if anim else unreal.FBXImportType.FBXIT_SKELETAL_MESH
    if anim:
        o.skeleton=skeleton;o.anim_sequence_import_data.set_editor_property("use_default_sample_rate",True)
    else:
        o.skeletal_mesh_import_data.set_editor_property("import_morph_targets",True)
        o.skeletal_mesh_import_data.set_editor_property("normal_import_method",unreal.FBXNormalImportMethod.FBXNIM_IMPORT_NORMALS)
    return task(p,name,o)
def tex(n,kind):
    t=task(src/(n+".png"),n)
    if kind=="normal":
        t.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_NORMALMAP)
        t.set_editor_property("srgb",False)
    elif kind=="rough":
        t.set_editor_property("srgb",False)
        t.set_editor_property("compression_settings",unreal.TextureCompressionSettings.TC_MASKS)
    lib.save_loaded_asset(t)
    return t
def material(n,t,r,normal):
    p=dest+"/M_"+n
    if lib.does_asset_exist(p):return lib.load_asset(p)
    m=tools.create_asset("M_"+n,dest,unreal.Material,unreal.MaterialFactoryNew())
    ed=unreal.MaterialEditingLibrary
    m.set_editor_property("used_with_skeletal_mesh",True)
    m.set_editor_property("used_with_morph_targets",True)
    for x,y,text,stype in [(-350,-180,t,unreal.MaterialSamplerType.SAMPLERTYPE_COLOR),(-350,160,r,unreal.MaterialSamplerType.SAMPLERTYPE_MASKS),(-350,420,normal,unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL)]:
        expr=ed.create_material_expression(m,unreal.MaterialExpressionTextureSample,x,y)
        expr.set_editor_property("texture",text);expr.set_editor_property("sampler_type",stype)
        if text==t:
            ed.connect_material_property(expr,"RGB",unreal.MaterialProperty.MP_BASE_COLOR)
            ed.connect_material_property(expr,"A",unreal.MaterialProperty.MP_SPECULAR)
        elif text==r:ed.connect_material_property(expr,"R",unreal.MaterialProperty.MP_ROUGHNESS)
        else:ed.connect_material_property(expr,"RGB",unreal.MaterialProperty.MP_NORMAL)
    ed.recompile_material(m);lib.save_loaded_asset(m)
    return m
try:
    mesh=fbx(src/"SK_Coil_LOD0.fbx","SK_Coil")
    skeleton=mesh.get_editor_property("skeleton")
    assert skeleton
    lib.save_loaded_asset(skeleton);lib.save_loaded_asset(mesh)
    subsystem=unreal.get_editor_subsystem(unreal.SkeletalMeshEditorSubsystem)
    lods=[]
    for i in (1,2):
        if subsystem.get_lod_count(mesh)<=i:
            result=subsystem.import_lod(mesh,i,str(src/("SK_Coil_LOD%d.fbx"%i)))
            if result!=i: warnings.append("LOD%d import result %s"%(i,result))
        lods.append(subsystem.get_lod_count(mesh))
    lib.save_loaded_asset(mesh)
    clips={}
    for path in sorted(src.glob("AN_Coil_*.fbx")):
        a=fbx(path,path.stem,skeleton);assert a.get_editor_property("skeleton")==skeleton
        length=a.get_play_length()
        assert length>0
        clips[path.stem]={"path":a.get_path_name(),"length":length}
    assert len(clips)==15
    rough=tex("T_Rubber_R","rough"); normal=tex("T_Rubber_N","normal")
    mats=[]
    for n in ["Classic","Candy","Ocean","Galaxy","Sunset","Forest"]:
        mats.append(material(n,tex("T_"+n,"colour"),rough,normal))
    slots=mesh.get_editor_property("materials")
    assert len(slots)>=1
    for i,slot in enumerate(slots):
        slot.set_editor_property("material_interface",mats[0]);slots[i]=slot
    mesh.set_editor_property("materials",slots)
    lib.save_loaded_asset(mesh)
    lib.save_directory(dest,only_if_is_dirty=False,recursive=True)
    receipt={"status":"IMPORT_ONLY","mesh":mesh.get_path_name(),"skeleton":skeleton.get_path_name(),"clip_count":len(clips),"clips":clips,"lod_count":subsystem.get_lod_count(mesh),"materials":[m.get_path_name() for m in mats],"material_slot_count":len(slots),"warnings":warnings,"native_playtest":"PENDING"}
    (stage/"DotNativeImportReceipt.json").write_text(json.dumps(receipt,indent=2))
    unreal.log("COIL_IMPORT_PASS "+str(receipt))
except Exception:
    (stage/"DotNativeImportFailure.txt").write_text(traceback.format_exc())
    unreal.log_error(traceback.format_exc());raise
