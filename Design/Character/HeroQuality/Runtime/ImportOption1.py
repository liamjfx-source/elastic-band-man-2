import unreal, json, pathlib, traceback
stage=pathlib.Path(__file__).resolve().parent
dest="/Game/Characters/EBMOption1"
lib=unreal.EditorAssetLibrary
tools=unreal.AssetToolsHelpers.get_asset_tools()
def task(src,name,opts=None):
 path=dest+"/"+name
 if lib.does_asset_exist(path): return lib.load_asset(path)
 t=unreal.AssetImportTask();t.filename=str(src);t.destination_path=dest;t.destination_name=name;t.automated=True;t.save=True;t.replace_existing=False
 if opts: t.options=opts
 tools.import_asset_tasks([t])
 result=lib.load_asset(path)
 if not result: raise RuntimeError(f"Import failed {name}: {t.imported_object_paths}")
 return result
def fbx(src,name,skeleton=None):
 animation=skeleton is not None
 opts=unreal.FbxImportUI();opts.automated_import_should_detect_type=False;opts.import_as_skeletal=True;opts.import_mesh=not animation;opts.import_animations=animation;opts.import_materials=False;opts.import_textures=False
 opts.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION if animation else unreal.FBXImportType.FBXIT_SKELETAL_MESH
 if animation:
  opts.skeleton=skeleton
  opts.anim_sequence_import_data.set_editor_property("use_default_sample_rate",True)
 return task(src,name,opts)
def material(tex,name):
 path=dest+"/"+name
 if lib.does_asset_exist(path): return lib.load_asset(path)
 m=tools.create_asset(name,dest,unreal.Material,unreal.MaterialFactoryNew())
 ed=unreal.MaterialEditingLibrary
 sample=ed.create_material_expression(m,unreal.MaterialExpressionTextureSample,-350,-80)
 sample.set_editor_property("texture",tex)
 ed.connect_material_property(sample,"RGB",unreal.MaterialProperty.MP_BASE_COLOR)
 for value,prop,i in [(0.,unreal.MaterialProperty.MP_METALLIC,0),(.48,unreal.MaterialProperty.MP_ROUGHNESS,1),(.28,unreal.MaterialProperty.MP_SPECULAR,2)]:
  const=ed.create_material_expression(m,unreal.MaterialExpressionConstant,-350,120+i*80);const.set_editor_property("r",value);ed.connect_material_property(const,"",prop)
 lib.save_loaded_asset(m)
 return m
try:
 mesh=fbx(stage/"Candidate"/"EBM_Detailed_UE5_Rig.fbx","SK_Option1")
 skeleton=mesh.get_editor_property("skeleton")
 assert skeleton
 walk=fbx(next((stage/"Walk").rglob("*.fbx")),"AN_Option1_Walk",skeleton)
 run=fbx(next((stage/"Run").rglob("*.fbx")),"AN_Option1_Run",skeleton)
 assert walk.get_editor_property("skeleton")==skeleton and run.get_editor_property("skeleton")==skeleton
 names=["Classic","Candy","Ocean","Galaxy","Sunset","Forest"]
 mats=[]
 for name in names:
  tex=task(stage/"Palettes"/("T_"+name+".png"),"T_"+name)
  mats.append(material(tex,"M_"+name))
 slots=mesh.get_editor_property("materials")
 assert len(slots)>0
 slot=unreal.SkeletalMaterial();slot.set_editor_property("material_interface",mats[0]);slot.set_editor_property("material_slot_name",slots[0].get_editor_property("material_slot_name"));slots[0]=slot
 mesh.set_editor_property("materials",slots)
 lib.save_loaded_asset(mesh)
 lib.save_directory(dest,only_if_is_dirty=False,recursive=True)
 receipt={"mesh":mesh.get_path_name(),"skeleton":skeleton.get_path_name(),"walk":walk.get_path_name(),"run":run.get_path_name(),"walk_length":walk.get_play_length(),"run_length":run.get_play_length(),"materials":[m.get_path_name() for m in mats],"result":"PASS"}
 (stage/"NativeImportReceipt.json").write_text(json.dumps(receipt,indent=2))
 unreal.log("EBM_OPTION1_IMPORT_PASS "+str(receipt))
except Exception:
 (stage/"NativeImportFailure.txt").write_text(traceback.format_exc());unreal.log_error(traceback.format_exc());raise




