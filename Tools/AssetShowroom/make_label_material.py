"""Create an unlit, high-contrast, font-sampled label material, no level edits."""
from pathlib import Path
import json
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AssetShowroomCandidate-20261223'
E=u.get_editor_subsystem(u.EditorAssetSubsystem)
T=u.AssetToolsHelpers.get_asset_tools(); M=u.MaterialEditingLibrary
root='/Game/Generated/AssetShowroom'
name='M_ShowroomReadableText'
assert not E.does_asset_exist(root+'/'+name)
E.make_directory(root)
mat=T.create_asset(name,root,u.Material,u.MaterialFactoryNew()); assert mat
mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
mat.set_editor_property('two_sided',True)
mat.set_editor_property('opacity_mask_clip_value',.45)
font=E.load_asset('/Engine/EngineFonts/RobotoDistanceField.RobotoDistanceField');assert font
f=M.create_material_expression(mat,u.MaterialExpressionFontSampleParameter,-400,100)
f.set_editor_property('font',font);f.set_editor_property('font_texture_page',0);f.set_editor_property('parameter_name',u.Name('Font'))
c=M.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-400,-100);c.set_editor_property('constant',u.LinearColor(5,5,5,1))
assert M.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert M.connect_material_property(f,'A',u.MaterialProperty.MP_OPACITY_MASK)
# Native render compiles this saved material on first use. NullRHI cannot compile shaders.
assert E.save_loaded_asset(mat,False)
(S:=R/'Saved'/'AssetShowroomLabelMaterial.json').write_text(json.dumps(dict(material=mat.get_path_name(),font=font.get_path_name(),emissive=5,mask=.45)),encoding='utf-8')
u.log('EBM_SHOWROOM_LABEL_MATERIAL_PASS '+mat.get_path_name())
