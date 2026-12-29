"""A01 single opaque signal material. Wave motion stays on lane strokes."""
import unreal as u


def make(root):
    ed=u.MaterialEditingLibrary
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_SkyWay',root,u.Material,u.MaterialFactoryNew())
    if not mat: raise RuntimeError('Cannot create the new A01 material')
    flag=getattr(u.MaterialUsage,'MATUSAGE_INSTANCED_STATIC_MESHES',None)
    if flag is None:flag=getattr(u.MaterialUsage,'MATUSAGE_INSTANCED_STATIC_MESH',None)
    if flag is not None:ed.set_material_usage(mat,flag)
    else:mat.set_editor_property('used_with_instanced_static_meshes',True)

    def node(kind,x,y):return ed.create_material_expression(mat,kind,x,y)
    def scalar(name,value,y):
        knob=node(u.MaterialExpressionScalarParameter,-1200,y)
        knob.set_editor_property('parameter_name',u.Name(name))
        knob.set_editor_property('default_value',value)
        return knob

    col=node(u.MaterialExpressionVertexColor,-1200,-110)
    uv=node(u.MaterialExpressionTextureCoordinate,-1200,40)
    time=node(u.MaterialExpressionTime,-1200,164)
    night=scalar('SkyNight',0.,292)
    motion=scalar('SkyMotion',0.,399)
    expression=node(u.MaterialExpressionCustom,-575,150)
    inputs=[]
    sources=[('Dye',col,''),('Glow',col,'A'),('Way',uv,''),('Seconds',time,''),
             ('Dusk',night,''),('Move',motion,'')]
    for key,src,channel in sources:
        pin=u.CustomInput()
        pin.set_editor_property('input_name',u.Name(key))
        inputs.append(pin)
    expression.set_editor_property('inputs',inputs)
    expression.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
    expression.set_editor_property('code',"""
        float sweep = .5 + .5*cos(6.2831853*(Way.x - Seconds*.295));
        float lanes = step(.5,Way.y)*saturate(Move);
        float energy = lerp(2.55,5.7,saturate(Dusk));
        return Dye.rgb*Glow*energy*lerp(1.,.8+.46*sweep,lanes);
    """)
    for key,src,channel in sources:
        if not ed.connect_material_expressions(src,channel,expression,key):
            raise RuntimeError('Cannot link '+key)
    for node0,slot in ((col,u.MaterialProperty.MP_BASE_COLOR),(expression,u.MaterialProperty.MP_EMISSIVE_COLOR)):
        if not ed.connect_material_property(node0,'',slot):raise RuntimeError('Sky colour channel unavailable')
    ed.layout_material_expressions(mat)
    ed.recompile_material(mat)
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):raise RuntimeError('Cannot save M_SkyWay')
    return mat

