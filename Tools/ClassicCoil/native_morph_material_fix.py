import unreal,pathlib,json
p=pathlib.Path(__file__).resolve().parent
lib=unreal.EditorAssetLibrary
ed=unreal.MaterialEditingLibrary
rows=[]
for n in ("Classic","Candy","Ocean","Galaxy","Sunset","Forest"):
    m=lib.load_asset("/Game/Characters/ClassicCoil/M_"+n)
    assert m
    before=m.get_editor_property("used_with_morph_targets")
    m.set_editor_property("used_with_morph_targets",True)
    m.set_editor_property("used_with_skeletal_mesh",True)
    ed.recompile_material(m)
    assert lib.save_loaded_asset(m)
    assert m.get_editor_property("used_with_morph_targets")
    rows.append({"palette":n,"previous_morph_usage":before,"morph_usage":True})
(p/"DotMorphMaterialReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("COIL_MORPH_MATERIAL_FLAG_PASS")
