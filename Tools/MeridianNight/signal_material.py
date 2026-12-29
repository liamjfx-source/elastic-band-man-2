"""Create one original signal material in an unused N01 root. No level edits."""
import unreal as ue

ROOT = '/Game/Generated/MeridianNight/N01'
NAME = 'M_NightGlass'
LIB = ue.MaterialEditingLibrary
ASSETS = ue.EditorAssetLibrary
if ASSETS.does_asset_exist(ROOT + '/' + NAME):
    raise RuntimeError('N01 signal already exists. Preserve it and use a clean duplicate.')
M = ue.AssetToolsHelpers.get_asset_tools().create_asset(NAME, ROOT, ue.Material, ue.MaterialFactoryNew())
if not M:
    raise RuntimeError('Signal material creation failed')
M.set_editor_property('shading_model', ue.MaterialShadingModel.MSM_UNLIT)
M.set_editor_property('used_with_instanced_static_meshes', True)


def node(kind, x, y):
    expression = LIB.create_material_expression(M, kind, x, y)
    if not expression:
        raise RuntimeError('Missing expression ' + str(kind))
    return expression


tint = node(ue.MaterialExpressionVectorParameter, -640, -60)
tint.set_editor_property('parameter_name', ue.Name('Tint'))
tint.set_editor_property('default_value', ue.LinearColor(.18, .9, 1., 1.))
time = node(ue.MaterialExpressionTime, -640, 150)
lamp = node(ue.MaterialExpressionCustom, -290, 10)
names = ['Hue', 'Elapsed']
pins = []
for name in names:
    pin = ue.CustomInput()
    pin.set_editor_property('input_name', ue.Name(name))
    pins.append(pin)
lamp.set_editor_property('inputs', pins)
lamp.set_editor_property('output_type', ue.CustomMaterialOutputType.CMOT_FLOAT3)
# A smooth ten-second breath of less than four percent either side of
# the steady brightness. No flashing, camera changes or direct lights.
lamp.set_editor_property('code', 'return Hue.rgb * (0.96 + 0.035 * sin(Elapsed * 0.628319));')
for source, name in zip((tint, time), names):
    if not LIB.connect_material_expressions(source, '', lamp, name):
        raise RuntimeError('Missing material connection ' + name)
if not LIB.connect_material_property(lamp, '', ue.MaterialProperty.MP_EMISSIVE_COLOR):
    raise RuntimeError('Missing emissive output')
LIB.recompile_material(M)
if not ASSETS.save_loaded_asset(M, only_if_is_dirty=False):
    raise RuntimeError('Signal material was not saved')
ue.log('Meridian N01 single material saved. No level change.')

