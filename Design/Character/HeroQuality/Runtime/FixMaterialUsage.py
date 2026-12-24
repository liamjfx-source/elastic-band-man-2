import unreal,json,pathlib
dest="/Game/Characters/EBMOption1"
out=[]
for name in ["Classic","Candy","Ocean","Galaxy","Sunset","Forest"]:
 m=unreal.EditorAssetLibrary.load_asset(dest+"/M_"+name)
 assert m
 m.set_editor_property("used_with_skeletal_mesh",True)
 assert m.get_editor_property("used_with_skeletal_mesh")
 unreal.EditorAssetLibrary.save_loaded_asset(m,only_if_is_dirty=False)
 out.append({"material":m.get_path_name(),"skeletal_usage":True})
pathlib.Path(__file__).with_name("HeroMaterialUsageReceipt.json").write_text(json.dumps(out,indent=2))
unreal.log("EBM_HERO_MATERIAL_USAGE_PASS")
