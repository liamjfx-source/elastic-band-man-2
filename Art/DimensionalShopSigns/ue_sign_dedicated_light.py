"""Replace selected overly dark letter/board slots with dedicated emissive materials for the fixed exposure."""
import unreal,os,pathlib,json
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"])
catalog={d["id"]:d for d in json.loads((stage/"catalog.json").read_text())}
lib=unreal.EditorAssetLibrary;ed=unreal.MaterialEditingLibrary;P=unreal.MaterialProperty;dest="/Game/Generated/DimensionalShopSigns"
tools=unreal.AssetToolsHelpers.get_asset_tools()
def lin(h):
    rgb=[int(h[i:i+2],16)/255 for i in (1,3,5)]
    return [(x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in rgb]
rows=[]
for key in ["old_terrace_shop","larch_bakery","matterhorn_view_inn","high_ridge_ski_hire","meadow_golf_clubhouse","stonewatch_lantern_inn","rivercrest_arcade","high_ridge_ski_lodge"]:
    d=catalog[key];mesh=lib.load_asset(dest+"/SM_Sign_"+key);assert mesh
    mats=mesh.get_editor_property("static_materials")
    roles=("Letters","Icon") if key!="high_ridge_ski_lodge" else ("Base",)
    for i,slot in enumerate(mats):
        name=str(slot.get_editor_property("material_slot_name"))
        role=next((r for r in roles if name.startswith(r+"_")),None)
        if role is None:continue
        path=dest+"/M_"+key+"_"+role+"_IlluminatedFinal"
        if lib.does_asset_exist(path):m=lib.load_asset(path)
        else:m=tools.create_asset(path.rsplit("/",1)[1],dest,unreal.Material,unreal.MaterialFactoryNew())
        assert m
        ed.delete_all_material_expressions(m)
        m.set_editor_property("shading_model",unreal.MaterialShadingModel.MSM_UNLIT)
        col=d["bg"] if role=="Base" else d["face"] if role=="Letters" else d["trim"]
        strength=200.0 if role=="Letters" else 140.0 if role=="Icon" else 145.0
        if key=="rivercrest_arcade":strength=250.0
        c=[x*strength for x in lin(col)]
        n=ed.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-300,0)
        n.set_editor_property("constant",unreal.LinearColor(*c,1))
        assert ed.connect_material_property(n,"",P.MP_EMISSIVE_COLOR)
        ed.recompile_material(m);assert lib.save_loaded_asset(m,False)
        old=mesh.get_material(i)
        mesh.set_material(i,m)
        assert mesh.get_material(i)==m
        rows.append({"id":key,"slot":name,"old":old.get_path_name() if old else None,"new":m.get_path_name(),"emissive":c})
    assert lib.save_loaded_asset(mesh,False)
assert len(rows)>=8
(stage/"NativeSignDedicatedLightReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("EBM_SIGN_DEDICATED_LIGHT_PASS "+str(len(rows)))
