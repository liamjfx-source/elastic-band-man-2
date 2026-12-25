"""Two private materials, no textures, Niagara, lights or component ticks."""
import unreal as u


# Only the open projector cones and the optical film use cutouts. Derivative
# fade resolves to a quiet solid colour at distance. Labels stay solid.
CUTOUT="""
float band=UV.y*25.0;
float footprint=fwidth(band);
if(UV.y<8.0) return 1.0;
float wave=cos(6.2831853*band);
return lerp(.58+.42*wave,1.0,smoothstep(.24,.74,footprint));
"""

GLOW="""
float face=floor(max(UV.y,0.)*.5);
float2 p=float2(UV.x,UV.y-2.*face);
float widthUV=max(fwidth(UV.x),fwidth(UV.y));
float t=Seconds;
float3 c=Tint.rgb;
float drive=Gain*(.54+3.96*saturate(Night));
if(face<.5) return c*drive;
if(face<1.5){
    // Backlit enamel and a subdued, oblique sweep behind static titles.
    float tilt=.37+.28*cos(7.1*p.x+4.2*p.y-.52*t);
    float2 dots=frac(p*float2(88.,39.))-.5;
    float diffusion=1.-smoothstep(.08,.245,dot(dots,dots));
    float detail=lerp(diffusion,.47,smoothstep(.003,.019,widthUV));
    return c*(drive+.31+.71*Night)*(.42+.75*tilt+.21*detail);
}
if(face<2.5){
    // Individual instrument columns. A small, continuous change in height
    // carries the movement. There is no binary flashing or animated text.
    float col=floor(p.x*17.);
    float wave=.54+.22*sin(col*2.21+.78*t)+.16*cos(col*.77-.54*t);
    float glint=1.-smoothstep(.012,.099,abs(wave-p.y));
    float height=1.-smoothstep(wave-.06,wave+.06,p.y);
    float lo=lerp(.18+.75*height+.45*glint,.62,smoothstep(.025,.11,widthUV));
    return c*(.21+drive)*lo;
}
if(face<3.5){
    float comet=pow(saturate(.5+.5*cos(6.2831853*p.x-.71*t)),5.);
    return c*(.17+drive)*(.72+.43*comet);
}
float slice=.42+.58*pow(saturate(.5+.5*sin(10.4*p.y-1.42*t)),3.);
return c*(.26+drive)*slice;
"""


def noise(name,point):
    """Emit smooth value noise with subpixel octaves removed in the distance."""
    return """
    float NAME;
    {
        float2 p=POINT;
        float2 i=floor(p);
        float2 w=frac(p); w=w*w*(3.-2.*w);
        float4 x=i.x+float4(0,1,0,1);
        float4 y=i.y+float4(0,0,1,1);
        // A small modular hash avoids the large-coordinate sine lattice.
        x=frac(x*.1031); y=frac(y*.11369);
        float4 z=frac((i.x+i.y+float4(0,1,1,2))*.13787);
        float4 key=x*(y+33.33)+y*(z+33.33)+z*(x+33.33);
        float4 v=frac((x+y+2.*key)*(z+key));
        float footprint=max(length(ddx(p)),length(ddy(p)));
        NAME=lerp(lerp(lerp(v.x,v.y,w.x),lerp(v.z,v.w,w.x),w.y),
                  .5,smoothstep(.31,1.13,footprint));
    }
    """.replace('NAME',name).replace('POINT',point)


# M02 Road carries two real vertex swatches. Retain its original concrete
# calculation and .79 roughness in all six courts, on the same UVs.
MINERAL=noise('seal','Tex*.105')+noise('chip','float2(Tex.x*.89+Tex.y*.37,Tex.y*.89-Tex.x*.37)*4.17')
ASPHALT=MINERAL+noise('grit','Tex*32.81+float2(1.64,-.92)')+noise(
    'grain','float2(Tex.x*.68-Tex.y*.71,Tex.y*.68+Tex.x*.71)*83.18')+"""
if(Col.g>.14){
    float2 xy=floor(Tex*89.);
    float original=frac(sin(dot(xy,float2(5.651,9.72)))*482.159);
    float roll=sin(Tex.x*.74+sin(Tex.y*.41))*.054;
    return Col.rgb*(.925+.14*original+roll);
}
float3 binder=lerp(float3(.020,.024,.032),float3(.032,.037,.046),seal);
float3 gritTone=lerp(float3(.85,.91,1.),float3(1.,.94,.85),chip);
float basalt=.76+.29*chip+.31*(grit-.5)+.30*(grain-.5);
float pores=1.-.37*(1.-smoothstep(.09,.32,grain));
float quartz=.037*smoothstep(.705,.976,grit)*smoothstep(.48,.82,grain);
return binder*(basalt*pores)+quartz*gritTone;
"""
ROUGH=MINERAL+"""
if(Col.g>.14) return .79;
return clamp(.785+.095*(chip-.5)+.176*(seal-.5),.645,.919);
"""


def create(layer,root,still=False):
    lib=u.MaterialEditingLibrary
    prop=u.MaterialProperty
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset(
        'M_Marquee_'+layer,root,u.Material,u.MaterialFactoryNew())
    if not mat:raise RuntimeError('New material refused '+layer)

    def node(cls,x,y):
        obj=lib.create_material_expression(mat,cls,x,y)
        if not obj:raise RuntimeError('Missing expression '+str(cls))
        return obj

    def output(obj,port):
        if not lib.connect_material_property(obj,'',port):
            raise RuntimeError('Could not wire '+str(port))

    def program(code,pins,y,scalar=False):
        expr=node(u.MaterialExpressionCustom,-330,y)
        links=[]
        for name in pins:
            link=u.CustomInput()
            link.set_editor_property('input_name',u.Name(name))
            links.append(link)
        expr.set_editor_property('inputs',links)
        expr.set_editor_property('code',code)
        output_type=u.CustomMaterialOutputType
        expr.set_editor_property('output_type',output_type.CMOT_FLOAT1 if scalar else output_type.CMOT_FLOAT3)
        for name,(parent,pin) in pins.items():
            if not lib.connect_material_expressions(parent,pin,expr,name):
                raise RuntimeError('Could not bind '+layer+' '+name)
        return expr

    def constant(value,y):
        obj=node(u.MaterialExpressionConstant,-1100,y)
        obj.set_editor_property('r',float(value))
        return obj

    colour=node(u.MaterialExpressionVertexColor,-1200,-180)
    uv=node(u.MaterialExpressionTextureCoordinate,-1200,150)
    if layer=='Surface':
        args=dict(Tex=(uv,''),Col=(colour,''))
        output(program(ASPHALT,args,-210),prop.MP_BASE_COLOR)
        output(program(ROUGH,args,120,True),prop.MP_ROUGHNESS)
    elif layer=='Lantern':
        mat.set_editor_property('blend_mode',u.BlendMode.BLEND_MASKED)
        mat.set_editor_property('opacity_mask_clip_value',.47)
        mat.set_editor_property('two_sided',True)
        night=node(u.MaterialExpressionScalarParameter,-1150,380)
        night.set_editor_property('parameter_name',u.Name('EBM_Night'))
        night.set_editor_property('default_value',0.)
        seconds=constant(4.7,660) if still else node(u.MaterialExpressionTime,-1190,660)
        args=dict(UV=(uv,''),Tint=(colour,''),Gain=(colour,'A'),Night=(night,''),Seconds=(seconds,''))
        output(colour,prop.MP_BASE_COLOR)
        output(constant(.36,860),prop.MP_ROUGHNESS)
        output(program(GLOW,args,150),prop.MP_EMISSIVE_COLOR)
        output(program(CUTOUT,dict(UV=(uv,'')),-265,True),prop.MP_OPACITY_MASK)
    else:raise RuntimeError('Unknown material '+layer)
    lib.layout_material_expressions(mat)
    lib.recompile_material(mat)
    if not u.EditorAssetLibrary.save_loaded_asset(mat,False):raise RuntimeError('Material save '+layer)
    return mat

