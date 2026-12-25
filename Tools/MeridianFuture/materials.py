"""UE editor material graphs. No texture imports or changes to donor materials."""
import unreal as u


# Metric UVs. Rows share canopy depth, but room tint, sash and blind height
# differ. Soften small details when a player pulls the camera out to flight.
PANE = r"""
float2 scaled = UV / float2(2.68, 3.4);
float2 cell = floor(scaled);
float2 p = frac(scaled);
float2 d = min(p, 1.-p);
float fine = 1.-smoothstep(.14,.63,max(fwidth(scaled.x),fwidth(scaled.y)));
float key = frac(sin(dot(cell+floor(Tint.xy*230.),float2(51.242,17.035)))*733.17);
float frame = smoothstep(.015,.031,d.x)*smoothstep(.058,.086,d.y);
float rail = smoothstep(.007,.019,abs(p.x-.5));
float slit = smoothstep(.02,.067,abs(p.y-.741));
float sash = frame*rail*slit;
float blind = smoothstep(.39+.43*key,.402+.43*key,p.y);
"""
EXTERIOR = PANE+r"""
float3 deep = Tint.rgb * (.50+.42*key+.13*p.y);
float3 sky = lerp(deep, float3(.23,.46,.71), .15+.28*p.y);
sky = lerp(sky, Tint.rgb*.48, .38*blind);
float3 glass = lerp(float3(.40,.54,.64), sky, sash);
return lerp(Tint.rgb*.78+float3(.043,.064,.087), glass, fine);
"""
WINDOWS = PANE+r"""
float warm = smoothstep(.48,.53,key);
float3 source = lerp(float3(.27,.68,1.),float3(1.,.62,.31),warm);
float row = frac(sin(dot(cell.yy,float2(9.34,81.2)))*317.31);
float occupied = step(.42+.18*row,key);
float inside = (1.-.61*blind)*sash*(.84+p.y*.47);
float3 light = source*inside*occupied*(1.1+key*2.);
float3 reflection = float3(.03,.084,.16)*sash;
return Night*lerp(float3(.24,.26,.29), light+reflection, fine);
"""
WATER = r"""
float wave = sin(UV.x*2.4+UV.y*.25+Seconds*.96);
float crossWave = sin(UV.x*.21-UV.y*4.8+Seconds*.74);
float caustic = pow(saturate(.54+.24*wave+.22*crossWave),8.);
return Tint.rgb*(.40+.11*wave)+float3(.19,.37,.41)*caustic;
"""
LENS = r"""
// The daylight component is always readable in a sheltered entrance.
// Only optical trim has an alpha mask. The metal never self-illuminates.
float ripple = .95+.05*sin(UV.x*.34+UV.y*.59-Seconds*.87);
float3 light = Tint.rgb * Mask * (.86+5.72*Night) * ripple;
return light;
"""


def create(layer, root, art=None, mode=None, reduced=False):
    lib=u.MaterialEditingLibrary
    prop=u.MaterialProperty
    assets=u.AssetToolsHelpers.get_asset_tools()
    mat=assets.create_asset('M_Future_'+layer,root,u.Material,u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError('New material could not be created for '+layer)

    def node(cls,x,y):
        result=lib.create_material_expression(mat,cls,x,y)
        if not result: raise RuntimeError('Missing material expression '+str(cls))
        return result

    def output(src,port):
        if not lib.connect_material_property(src,'',port):
            raise RuntimeError('Material link refused at '+str(port))

    def fixed(number,port):
        obj=node(u.MaterialExpressionConstant,-275,810)
        obj.set_editor_property('r',float(number))
        output(obj,port)

    def program(code,inputs,y):
        e=node(u.MaterialExpressionCustom,-330,y)
        links=[]
        for name in inputs:
            c=u.CustomInput()
            c.set_editor_property('input_name',u.Name(name))
            links.append(c)
        e.set_editor_property('inputs',links)
        e.set_editor_property('code',code)
        e.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT3)
        for name,(parent,pin) in inputs.items():
            if not lib.connect_material_expressions(parent,pin,e,name):
                raise RuntimeError('Material input refused, '+layer+' '+name)
        return e

    vertex=node(u.MaterialExpressionVertexColor,-1300,-250)
    if layer=='Glass':
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property('two_sided',True)
        output(vertex,prop.MP_BASE_COLOR)
        fixed(.205,prop.MP_OPACITY)
    else:
        rough={'Structure':.38,'Detail':.34,'Facade':.18,'Spiral':.68,'Water':.113,'LightArt':.31}
        metal={'Structure':.19,'Detail':.24,'Facade':.41,'Water':.2}
        fixed(rough.get(layer,.52),prop.MP_ROUGHNESS)
        fixed(metal.get(layer,.0),prop.MP_METALLIC)
        uv=node(u.MaterialExpressionTextureCoordinate,-1310,240)
        inputs=dict(UV=(uv,''),Tint=(vertex,''))
        if layer=='Water':
            seconds=node(u.MaterialExpressionTime,-1210,390)
            output(program(WATER,dict(inputs,Seconds=(seconds,'')),0),prop.MP_BASE_COLOR)
        elif layer=='Spiral':
            output(vertex,prop.MP_BASE_COLOR)
        else:
            night=node(u.MaterialExpressionScalarParameter,-1220,620)
            night.set_editor_property('parameter_name',u.Name('EBM_Night'))
            night.set_editor_property('default_value',0.)
            if layer=='Facade':
                output(program(EXTERIOR,inputs,-290),prop.MP_BASE_COLOR)
                if art and not reduced:
                    normal=node(u.MaterialExpressionPixelNormalWS,-1250,780)
                    eye=node(u.MaterialExpressionCameraVectorWS,-1250,930)
                    args=dict(inputs,Night=(night,''),OuterNormal=(normal,''),ToEye=(eye,''))
                    output(program(PANE+art.ROOMS,args,214),prop.MP_EMISSIVE_COLOR)
                else:
                    output(program(WINDOWS,dict(inputs,Night=(night,'')),214),prop.MP_EMISSIVE_COLOR)
            elif layer=='LightArt':
                if not art:raise RuntimeError('Missing LightArt source')
                # A dark, tangible LED backing. All movement is in the
                # emitted pattern. Avoid translucent sorting or screen grabs.
                fixed(.019,prop.MP_BASE_COLOR)
                if mode=='still':
                    seconds=node(u.MaterialExpressionConstant,-1250,770)
                    seconds.set_editor_property('r',4.7)
                else:
                    seconds=node(u.MaterialExpressionTime,-1250,770)
                args=dict(inputs,Night=(night,''),Seconds=(seconds,''))
                output(program(art.screen(reduced),args,205),prop.MP_EMISSIVE_COLOR)
            else:
                output(vertex,prop.MP_BASE_COLOR)
                seconds=node(u.MaterialExpressionTime,-1210,390)
                output(program(LENS,dict(inputs,Mask=(vertex,'A'),Night=(night,''),
                                         Seconds=(seconds,'')),270),prop.MP_EMISSIVE_COLOR)
    lib.layout_material_expressions(mat)
    lib.recompile_material(mat)
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):
        raise RuntimeError('Cannot save '+layer)
    return mat

