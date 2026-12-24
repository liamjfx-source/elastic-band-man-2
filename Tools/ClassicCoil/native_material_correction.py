import os, unreal, pathlib, json, traceback
stage=pathlib.Path(__file__).resolve().parent
dest="/Game/Characters/ClassicCoil/"
lib=unreal.EditorAssetLibrary
ed=unreal.MaterialEditingLibrary
P=unreal.MaterialProperty
rows=[]
def texture(m,name,sampler,x,y):
    e=ed.create_material_expression(m,unreal.MaterialExpressionTextureSample,x,y)
    e.set_editor_property("texture",lib.load_asset(dest+name))
    e.set_editor_property("sampler_type",sampler)
    assert e.get_editor_property("texture"),name
    return e
def connect(n,out,p):
    result=ed.connect_material_property(n,out,p)
    assert result, str(out)+" "+str(p)
for palette in ["Classic","Candy","Ocean","Galaxy","Sunset","Forest"]:
    m=lib.load_asset(dest+"M_"+palette)
    assert m
    before={}
    for prop in [P.MP_BASE_COLOR,P.MP_SPECULAR,P.MP_ROUGHNESS,P.MP_NORMAL]:
        try:
            e=ed.get_material_property_input_node(m,prop)
            before[str(prop)]=str(e)
        except Exception as ex:before[str(prop)]=str(ex)
    ed.delete_all_material_expressions(m)
    m.set_editor_property("used_with_skeletal_mesh",True)
    m.set_editor_property("used_with_morph_targets",True)
    color=texture(m,"T_"+palette,unreal.MaterialSamplerType.SAMPLERTYPE_COLOR,-500,-200)
    rough=texture(m,"T_Rubber_R",unreal.MaterialSamplerType.SAMPLERTYPE_MASKS,-500,150)
    normal=texture(m,"T_Rubber_N",unreal.MaterialSamplerType.SAMPLERTYPE_NORMAL,-500,450)
    connect(color,"",P.MP_BASE_COLOR)
    connect(color,"A",P.MP_SPECULAR)
    connect(rough,"R",P.MP_ROUGHNESS)
    connect(normal,"",P.MP_NORMAL)
    # A small colour-proportional fill preserves the black cavity.
    multiply=ed.create_material_expression(m,unreal.MaterialExpressionMultiply,-180,-300)
    multiply.set_editor_property("const_b",0.13)
    assert ed.connect_material_expressions(color,"",multiply,"A")
    connect(multiply,"",P.MP_EMISSIVE_COLOR)
    ed.recompile_material(m)
    assert lib.save_loaded_asset(m)
    rows.append({"palette":palette,"before":before,"base_connected":True,"emissive_fill":0.13})
(stage/"DotMaterialRepairReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("COIL_MATERIAL_REPAIR_PASS")
