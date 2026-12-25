"""Original UE materials for the city bake. Imported by install_editor.py."""
import unreal as u

# These use metre-based UVs. No external texture paths, protected art or new
# world lighting. Per-corner linear colour carries the district palette.
PIXEL={
 'Basalt': """
    float u=Tex.x*.6+sin(Tex.y*.22)*.26;
    float v=Tex.y+sin(u*.33)*.32;
    float grain=frac(sin(dot(floor(Tex*8.),float2(15.53,22.71)))*139.42);
    float bedding=sin(v*5.+sin(u*2.)*.3+sin(v*1.6)*2.)*.068;
    return Col*(.94+.14*grain+bedding+sin(u*9.)*.083);
 """,
 'Water': """
    float q=sin(Tex.x*7.49+sin(Tex.y*4.04))*.15;
    float caustic=sin(Tex.y*4.92+q*6.)*sin(Tex.x*4.47);
    return Col*(.85+.34*caustic+q);
 """,
 'Facade': """
    float2 cell=Tex/float2(2.18,3.4);
    float2 p=frac(cell);
    float2 d=min(p,1-p);
    float pane=smoothstep(.036,.051,d.x)*smoothstep(.113,.132,d.y);
    float mullion=1-smoothstep(.012,.026,abs(p.x-.5));
    float key=frac(sin(dot(floor(cell),float2(45.75,8.23)))*153.18);
    float3 glass=Col*(.58+.31*key+.13*p.y);
    float3 frame=lerp(Col*.44,float3(.26,.32,.33),step(.29,key));
    return lerp(frame,glass,pane*(1-.75*mullion));
 """,
 'Brick': """
    float2 row=Tex/float2(.24,.084);
    row.x+=fmod(abs(floor(row.y)),2.)*.5;
    float2 d=min(frac(row),1.-frac(row));
    float mortar=smoothstep(.012,.038,d.x)*smoothstep(.031,.073,d.y);
    float f=frac(sin(dot(floor(row),float2(12.31,48.543)))*571.21);
    return lerp(float3(.32,.278,.219),Col*(.78+.38*f),mortar);
 """,
 'Paving': """
    float2 tile=Tex/float2(.64,.42);
    tile.x+=fmod(abs(floor(tile.y)),2.)*.5;
    float2 d=min(frac(tile),1.-frac(tile));
    float joint=smoothstep(.002,.018,min(d.x,d.y));
    float grit=frac(sin(dot(floor(tile),float2(56.923,12.23)))*189.4);
    return Col*(.58+.38*joint+.08*grit);
 """,
 'Asphalt': """
    float2 xy=floor(Tex*89.);
    float grit=frac(sin(dot(xy,float2(5.651,9.72)))*482.159);
    float roll=sin(Tex.x*.74+sin(Tex.y*.41))*.054;
    float wet=sin(Tex.x*.31+sin(Tex.y*.7))*sin(Tex.y*.43);
    return Col*(.842+.24*grit+roll+wet*.123);
 """,
 'Lawn': """
    float grain=frac(sin(dot(floor(Tex*9.),float2(12.72,14.29)))*189.81);
    float undulation=sin(Tex.y*.3)*sin(Tex.x*.19)+sin(Tex.y*.183+Tex.x*.21);
    return Col*(.91+.19*grain+.096*undulation);
 """,
}
LIT="""
    float2 cell=Tex/float2(2.18,3.4);
    float2 p=frac(cell);
    float2 d=min(p,1-p);
    float inside=smoothstep(.04,.052,d.x)*smoothstep(.131,.15,d.y);
    float mullion=smoothstep(.016,.034,abs(p.x-.5));
    float seed=frac(sin(dot(floor(cell)+floor(Col.xy*79.),float2(4.504,17.92)))*82.35);
    float occupied=smoothstep(.47,.49,seed);
    float3 bulb=lerp(float3(1.,.66,.31),float3(.6,.81,1.),step(.81,seed));
    return bulb*Night*occupied*inside*mullion*(1.75+p.y*1.33);
"""

FLOW="""
    // Stagger two scales of flowing cracks so the hot interior reads at
    // travel distance and the crust moves when the camera is stationary.
    float2 p=Tex*.38+float2(Tick*.052,Tick*.089);
    p+=.32*float2(sin(p.y*1.27+Tick*.15),sin(p.x*1.02-Tick*.31));
    float v=abs(sin(p.x*2.3+cos(p.y*3.1))+sin(p.y*1.76-cos(p.x*1.94)));
    float seams=1.-smoothstep(.022,.17,v);
    float fleck=frac(sin(dot(floor(p*23.),float2(27.1,54.64)))*642.13);
    float glow=.24+seams*4.34+.8*smoothstep(.23,1.55,v)+fleck*.14;
    return Col*glow*3.6+float3(1.,.36,.06)*seams*2.;
"""
def make_material(name,folder):
    tools=u.AssetToolsHelpers.get_asset_tools()
    ed=u.MaterialEditingLibrary
    prop=u.MaterialProperty
    mat=tools.create_asset('M_Calderwick_'+name,folder,u.Material,u.MaterialFactoryNew())
    if not mat:raise RuntimeError('Cannot create material '+name)
    def node(kind,x,y):
        return ed.create_material_expression(mat,kind,x,y)
    def constant(k,x,y):
        obj=node(u.MaterialExpressionConstant,x,y)
        obj.set_editor_property('r',float(k))
        return obj
    def link(src,output,dst,pin):
        if not ed.connect_material_expressions(src,output,dst,pin):
            raise RuntimeError('Material connection '+name+' '+pin)
    def terminal(src,where):
        if not ed.connect_material_property(src,'',where):
            raise RuntimeError('Material property unavailable for '+name)
    def custom(code,pins,y):
        obj=node(u.MaterialExpressionCustom,-405,y)
        values=[]
        for key in pins:
            item=u.CustomInput()
            item.set_editor_property('input_name',u.Name(key))
            values.append(item)
        obj.set_editor_property('inputs',values)
        obj.set_editor_property('code',code)
        obj.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
        for key,value in pins.items():link(value,'',obj,key)
        return obj
    colour=node(u.MaterialExpressionVertexColor,-1100,-220)
    uv=node(u.MaterialExpressionTextureCoordinate,-1100,60)
    tint=custom(PIXEL[name],dict(Tex=uv,Col=colour),-260) if name in PIXEL else colour
    terminal(tint,prop.MP_BASE_COLOR)
    rough={'Metal':.23,'Facade':.227,'Asphalt':.43,'Lawn':.94,'Paving':.53,'Brick':.8,'Water':.118,'Basalt':.87,'Lava':.59}
    if name=='Glass':
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property('two_sided',True)
        terminal(constant(.23,-275,74),prop.MP_OPACITY)
    else:
        terminal(constant(rough.get(name,.51),-306,85),prop.MP_ROUGHNESS)
        if name in ('Metal','Facade'):
            terminal(constant(.39 if name=='Metal' else .24,-315,141),prop.MP_METALLIC)
    if name=='Facade':
        night=node(u.MaterialExpressionScalarParameter,-1050,291)
        night.set_editor_property('parameter_name',u.Name('EBM_Night'))
        night.set_editor_property('default_value',0.)
        terminal(custom(LIT,dict(Tex=uv,Col=colour,Night=night),316),prop.MP_EMISSIVE_COLOR)
    elif name=='Lava':
        clock=node(u.MaterialExpressionTime,-910,460)
        terminal(custom(FLOW,dict(Tex=uv,Col=colour,Tick=clock),323),prop.MP_EMISSIVE_COLOR)
    elif name in ('Opaque','Metal'):
        light=node(u.MaterialExpressionMultiply,-773,330)
        link(colour,'',light,'A')
        link(colour,'A',light,'B')
        gain=node(u.MaterialExpressionMultiply,-442,386)
        link(light,'',gain,'A')
        link(constant(7.5,-756,487),'',gain,'B')
        terminal(gain,prop.MP_EMISSIVE_COLOR)
    ed.layout_material_expressions(mat)
    ed.recompile_material(mat)
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):raise RuntimeError('Material save '+name)
    return mat
