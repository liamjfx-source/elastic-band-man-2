"""Compile only sign materials with rendering enabled, without loading the enormous game map."""
import unreal,os,pathlib,json
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"])
catalog=json.loads((stage/"catalog.json").read_text())
lib=unreal.EditorAssetLibrary;ed=unreal.MaterialEditingLibrary;P=unreal.MaterialProperty
def lin(h):
    rgb=[int(h[i:i+2],16)/255 for i in (1,3,5)]
    return [(x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4) for x in rgb]
rows=[]
for d in catalog:
    key=d["id"]
    strong=key in ("old_terrace_shop","larch_bakery","matterhorn_view_inn","high_ridge_ski_hire","meadow_golf_clubhouse","cedar_tea_house","stonewatch_lantern_inn")
    levels=[("Letters",d["face"],60.0 if strong else 42.0),("Trim",d["trim"],15.0),("Icon",d["trim"],24.0),("Base",d["bg"],.15)]
    if key=="high_ridge_ski_lodge":levels=[("Letters",d["face"],.1),("Trim",d["trim"],.15),("Icon",d["trim"],.2),("Base",d["bg"],45.0)]
    if key=="rivercrest_arcade":levels=[("Letters",d["face"],100.0),("Trim",d["trim"],30.0),("Icon",d["trim"],30.0),("Base",d["bg"],.15)]
    for role,h,mul in levels:
        path="/Game/Generated/DimensionalShopSigns/M_"+key+"_"+role
        if not lib.does_asset_exist(path):continue
        m=lib.load_asset(path)
        n=ed.get_material_property_input_node(m,P.MP_EMISSIVE_COLOR)
        c=[v*mul for v in lin(h)]
        before=None
        if isinstance(n,unreal.MaterialExpressionConstant3Vector):
            v=n.get_editor_property("constant");before=[v.r,v.g,v.b]
        if not isinstance(n,unreal.MaterialExpressionConstant3Vector):
            n=ed.create_material_expression(m,unreal.MaterialExpressionConstant3Vector,-700,-270)
        n.set_editor_property("constant",unreal.LinearColor(*c,1))
        assert ed.connect_material_property(n,"",P.MP_EMISSIVE_COLOR)
        ed.recompile_material(m)
        assert lib.save_loaded_asset(m,False)
        rows.append({"id":key,"role":role,"before":before,"emissive":c})
(stage/"NativeSignMaterialCompileReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("EBM_SIGN_MATERIAL_COMPILE_PASS "+str(len(rows)))
