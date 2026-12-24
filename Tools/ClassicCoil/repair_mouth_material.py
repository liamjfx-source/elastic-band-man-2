"""Render the intentionally inward-facing black mouth surface in Unreal.
Run on the Classic Coil test project in the Unreal Python commandlet.
Preserves all palette shader connections and geometry.
"""
import unreal
import json
import pathlib

lib = unreal.EditorAssetLibrary
ed = unreal.MaterialEditingLibrary
rows = []
for palette in ("Classic", "Candy", "Ocean", "Galaxy", "Sunset", "Forest"):
    mat = lib.load_asset("/Game/Characters/ClassicCoil/M_" + palette)
    assert mat, palette
    assert mat.get_editor_property("used_with_skeletal_mesh")
    assert mat.get_editor_property("used_with_morph_targets")
    before = bool(mat.get_editor_property("two_sided"))
    mat.set_editor_property("two_sided", True)
    ed.recompile_material(mat)
    assert lib.save_loaded_asset(mat), palette
    assert mat.get_editor_property("two_sided")
    rows.append({"palette": palette, "before": before, "two_sided": True})
pathlib.Path(__file__).with_name("mouth_material_receipt.json").write_text(json.dumps(rows, indent=2), encoding="utf-8")
unreal.log("COIL_MOUTH_TWO_SIDED_PASS " + json.dumps(rows))
