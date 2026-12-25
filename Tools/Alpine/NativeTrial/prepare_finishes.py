"""Generate stock finishes and, in the optional scenic trial, terrain paint.

Run using the standalone trial launcher's optional Materials mode. No
production folders, third-party material assets or shell commands are used.
"""
import json
from pathlib import Path
import unreal as ue

ROOT=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
META=json.loads((ROOT/'R48-FILES.json').read_text(encoding='utf8'))
PROJECT=json.loads((ROOT/'ElasticBandManV2.uproject').read_text(encoding='utf8'))
if (META.get('build')!='R48-Train-Trial' or META.get('engine')!='5.9' or
        PROJECT.get('Description')!='R48 passenger railway trial. Isolated from the main game.' or
        not (ROOT/'Content/RailTrial/POLARIS.r48v').is_file()):
    raise RuntimeError('R48 material creation is limited to the standalone project with POLARIS.')

PACKAGE='/Game/RailTrial/Finishes'
TOOLS=ue.AssetToolsHelpers.get_asset_tools()
LIB=ue.MaterialEditingLibrary
PROP=ue.MaterialProperty


def add(mat,kind,x,y,**props):
    expr=LIB.create_material_expression(mat,kind,x,y)
    if not expr:raise RuntimeError('Material node unavailable')
    for key,value in props.items():
        expr.set_editor_property(key,value)
    return expr


def connect(src,dst,pin,output=''):
    if not LIB.connect_material_expressions(src,output,dst,pin):
        raise RuntimeError('Connection failed for '+pin)


def flag(src,prop,output=''):
    if not LIB.connect_material_property(src,output,prop):
        raise RuntimeError('Missing material property '+str(prop))


def make(name,glass):
    file=ROOT/'Content/RailTrial/Finishes'/(name+'.uasset')
    if file.exists() or ue.EditorAssetLibrary.does_asset_exist(PACKAGE+'/'+name):
        raise RuntimeError('Existing finishes are protected. Use a new extracted copy.')
    mat=TOOLS.create_asset(name,PACKAGE,ue.Material,ue.MaterialFactoryNew())
    if not mat:raise RuntimeError('Unable to create '+name)
    # The same transient paint and glass are used on instanced station
    # pieces. Generate those shader permutations in the material pass.
    mat.set_editor_property('used_with_instanced_static_meshes',True)
    if glass:
        mat.set_editor_property('blend_mode',ue.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property('two_sided',False)
        if hasattr(ue.TranslucencyLightingMode,'TLM_SURFACE_PER_PIXEL_LIGHTING'):
            mat.set_editor_property('translucency_lighting_mode',
                                    ue.TranslucencyLightingMode.TLM_SURFACE_PER_PIXEL_LIGHTING)
    colour=add(mat,ue.MaterialExpressionVectorParameter,-720,-300,parameter_name='Color',
               default_value=ue.LinearColor(.70,.76,.80,1.))
    flag(colour,PROP.MP_BASE_COLOR)
    roughness=add(mat,ue.MaterialExpressionScalarParameter,-300,50,
                  parameter_name='R48Roughness',default_value=.085 if glass else .37)
    flag(roughness,PROP.MP_ROUGHNESS)
    if glass:
        # Preserve visibility through two panes. The Fresnel term increases
        # reflection on the grazing angles seen from the cab and platform.
        edge=add(mat,ue.MaterialExpressionFresnel,-790,360)
        factor=add(mat,ue.MaterialExpressionLinearInterpolate,-350,360,const_a=.085,const_b=.40)
        connect(edge,factor,'Alpha')
        flag(factor,PROP.MP_OPACITY)
    else:
        metal=add(mat,ue.MaterialExpressionScalarParameter,-280,-130,
                  parameter_name='R48Metallic',default_value=.18)
        flag(metal,PROP.MP_METALLIC)
        glow=add(mat,ue.MaterialExpressionScalarParameter,-720,200,parameter_name='Glow',default_value=0.)
        product=add(mat,ue.MaterialExpressionMultiply,-300,250)
        connect(colour,product,'A')
        connect(glow,product,'B')
        flag(product,PROP.MP_EMISSIVE_COLOR)
    LIB.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat,only_if_is_dirty=False):
        raise RuntimeError('Could not save '+name)
    if not file.is_file():raise RuntimeError('No material package written')


def landscape():
    # Adjacent triangles reference identical per-vertex colours. The subtle
    # world-space grain has no UV seams and uses no third-party texture.
    name='M_R48_Slope'
    file=ROOT/'Content/RailTrial/Finishes'/(name+'.uasset')
    if file.exists() or ue.EditorAssetLibrary.does_asset_exist(PACKAGE+'/'+name):
        raise RuntimeError('Terrain finish exists. Use a fresh copy.')
    mat=TOOLS.create_asset(name,PACKAGE,ue.Material,ue.MaterialFactoryNew())
    if not mat:raise RuntimeError('Unable to create '+name)
    vertex=add(mat,ue.MaterialExpressionVertexColor,-830,-140)
    world=add(mat,ue.MaterialExpressionWorldPosition,-1100,160)
    grit=add(mat,ue.MaterialExpressionNoise,-780,180,scale=.0084,levels=3,
             quality=1,output_min=.82,output_max=1.0)
    connect(world,grit,'World Position')
    product=add(mat,ue.MaterialExpressionMultiply,-310,-120)
    connect(vertex,product,'A')
    connect(grit,product,'B')
    flag(product,PROP.MP_BASE_COLOR)
    flag(add(mat,ue.MaterialExpressionConstant,-360,170,r=.86),PROP.MP_ROUGHNESS)
    flag(add(mat,ue.MaterialExpressionConstant,-360,290,r=.23),PROP.MP_SPECULAR)
    LIB.recompile_material(mat)
    if not ue.EditorAssetLibrary.save_loaded_asset(mat,only_if_is_dirty=False) or not file.is_file():
        raise RuntimeError('Could not save the R48 slope finish')


if META.get('seat'):
    import runpy
    runpy.run_path(str(ROOT/'prepare_seat.py'))


make('M_R48_Paint',False)
make('M_R48_Glass',True)
if (ROOT/'Content/RailTrial/R48Forest.r48f').is_file():
    landscape()
    ue.log('EBM_R48_MATERIALS count=3')
else:
    ue.log('EBM_R48_MATERIALS count=2')
