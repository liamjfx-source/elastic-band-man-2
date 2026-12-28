"""UE5.9 material graphs for the four shores. All art is original and procedural.

Metre UVs, sRGB palette expanded in the mesh reader, alpha codes in steps of 16.
A single bounded night parameter changes windows and the sky. Time affects
low-contrast ripples only. No per-pawn material or screen exposure effect.
"""

import unreal as u

SURFACE = r"""
float2 xy = UV;
float scale=max(fwidth(xy.x),fwidth(xy.y));
float fine=1-smoothstep(.036,.25,scale);
float medium=1-smoothstep(.45,2.4,scale);
float k=floor(Tag*15.9375+.5);
float2 grainCoord=floor(xy*4.4);
float g=frac(sin(dot(grainCoord,float2(11.8,53.6)))*594.36);
float3 c=Tint.rgb;
if(k==1 || k==2 || k==10 || k==11){
    float2 tile=xy/(k==1?float2(.24,.092):(k==2?float2(.67,.42):
                    (k==10?float2(.36,.23):float2(.22,2.5))));
    if(k!=11) tile.x+=.5*fmod(abs(floor(tile.y)),2.);
    float2 st=frac(tile);
    float2 di=min(st,1-st);
    float seamMix=smoothstep(.021,.046,min(di.x,di.y));
    float seed=frac(sin(dot(floor(tile),float2(39.4,7.32)))*269.22);
    float3 joint=k==1?float3(.41,.317,.237):c*.5;
    return lerp(c,lerp(joint,c*(.87+.22*seed),seamMix),k==1?fine:1-smoothstep(.11,.44,scale));
}
if(k==3 || k==12 || k==13 || k==14){
    float wave=cos(.072*xy.x+sin(xy.y*.061))*sin(.096*xy.y+.23)+.54*cos(dot(xy,float2(.011,.043)));
    return c*max(.52,.987+wave*(k==12?.042:.114)+.15*fine*(g-.5));
}
if(k==4)return c*(.93+.12*fine*g+.025*medium*sin(.9*xy.x));
if(k==5)return lerp(c,c*.75,.15+.3*cos(xy.y*.12));
if(k==7 || k==8){
    float2 p=xy/float2(2.6,3.28);
    float2 d=min(frac(p),1-frac(p));
    float glass=smoothstep(.014,.038,d.x)*smoothstep(.042,.075,d.y);
    float shimmer=.9+.2*sin(3.3*xy.x*.07+xy.y*.27);
    float3 env=lerp(float3(.057,.185,.31),float3(.48,.86,.99),saturate(.55+Eye.z*.86));
    float3 shade=lerp(c,env,k==7?.39:.29);
    return lerp(shade*.48,shade*shimmer,lerp(.92,glass,medium));
}
return c;
"""
LUMINANCE = r"""
float k=floor(Tag*15.9375+.5);
float3 c=Tint.rgb;
float3 base=c*(.105+Night*.109);
if(k==9)return c*(.97+Night*2.25);
if(k==7 || k==8){
    float2 p=UV/float2(2.6,3.28);
    float2 d=min(frac(p),1-frac(p));
    float nearPane=1-smoothstep(.35,1.,max(fwidth(p.x),fwidth(p.y)));
    float pane=smoothstep(.032,.071,d.x)*smoothstep(.07,.108,d.y);
    float v=frac(sin(dot(floor(p),float2(7.23,18.12)))*459.71);
    float3 hue=lerp(float3(1.,.51,.17),float3(.09,.61,.89),step(.73,v));
    float3 afar=lerp(float3(.013,.086,.17),float3(.34,.187,.069),step(7.5,k));
    float3 warm=lerp(afar,hue*step(.51,v)*pane,nearPane);
    return base+Night*warm*(k==7?.88:1.52);
}
return base;
"""
ROUGH = r"""
float k=floor(Tag*15.9375+.5);
if(k==7 || k==8)return .18;
return k==5?.27:((k==1 || k==3)?.88:.63);
"""
ESTUARY = r"""
float2 p=UV;
float fade=1-smoothstep(.4,3.4,max(fwidth(p.x),fwidth(p.y)));
float wave=sin(.88*p.x+sin(p.y*.5)+T*.47)+.82*sin(.72*p.y-.39*p.x-T*.71);
float highlight=smoothstep(1.42,1.8,wave)*fade;
float broad=sin(dot(p,float2(.036,.042))+.45*sin(p.y*.06));
float fresnel=pow(1.-saturate(abs(Eye.z)),3.);
float3 surface=Tint.rgb*(.95+.09*broad)+highlight*float3(.25,.41,.43);
return lerp(surface,float3(.51,.82,1.),fresnel*.65);
"""
DOME = r"""
float3 d=normalize(-Eye.xyz);
float z=saturate(d.z);
float horizon=pow(1.-z,4.);
float3 blue=lerp(float3(.055,.267,.68),float3(.72,.91,1.08),horizon);
float3 twilight=lerp(float3(.016,.038,.124),float3(.19,.30,.52),horizon);
float2 p=d.xy/max(.18,z+.21);
float rolls=sin(p.x*3.8+sin(p.y*3.65)*.7)+.45*cos(dot(p,float2(15.,5.3)))+.28*sin(26.*p.y+4.6*p.x);
float haze=smoothstep(.62,1.58,rolls)*smoothstep(.03,.28,z);
float sun=saturate(dot(d,normalize(float3(-.429,-.521,.738))));
float halo=pow(sun,77.)*.38+smoothstep(.99981,.99992,sun)*2.1;
float3 clearSky=lerp(blue,float3(1.,1.05,1.12),haze*.48)+halo*float3(1.,.79,.52);
return lerp(clearSky,twilight*(1.+.15*haze),saturate(Night));
"""


def build(key):
    folder, name = key.rsplit("/", 1)
    kind = name[2:]
    e = u.MaterialEditingLibrary
    p = u.MaterialProperty
    tools = u.AssetToolsHelpers.get_asset_tools()
    m = tools.create_asset(name, folder, u.Material, u.MaterialFactoryNew())
    if not m or m.get_path_name() != key + "." + name:
        raise RuntimeError("Material creation: " + key)
    m.set_editor_property("two_sided", True)

    def node(cls, x, y):
        a = e.create_material_expression(m, cls, x, y)
        if not a:
            raise RuntimeError("Cannot create " + str(cls))
        return a

    def output(expr, port):
        if not e.connect_material_property(expr, "", port):
            raise RuntimeError("Cannot connect " + str(port))

    def constant(value, x, y):
        a = node(u.MaterialExpressionConstant, x, y)
        a.set_editor_property("r", float(value))
        return a

    def custom(code, pins, y=0, scalar=False):
        expr = node(u.MaterialExpressionCustom, -322, y)
        inputs = []
        for pin in pins:
            v = u.CustomInput()
            v.set_editor_property("input_name", u.Name(pin))
            inputs.append(v)
        expr.set_editor_property("inputs", inputs)
        expr.set_editor_property("code", code)
        expr.set_editor_property(
            "output_type",
            u.CustomMaterialOutputType.CMOT_FLOAT1 if scalar else u.CustomMaterialOutputType.CMOT_FLOAT3,
        )
        for key, a in pins.items():
            if not e.connect_material_expressions(a, "A" if key == "Tag" else "", expr, key):
                raise RuntimeError("Pin " + key)
        return expr

    night = node(u.MaterialExpressionScalarParameter, -1020, 405)
    night.set_editor_property("parameter_name", u.Name("FS_Night"))
    night.set_editor_property("default_value", 0.0)
    eye = node(u.MaterialExpressionCameraVectorWS, -1020, 620)
    if kind == "Sky":
        m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        if hasattr(m, "is_sky"):
            m.set_editor_property("is_sky", True)
        output(custom(DOME, dict(Eye=eye, Night=night)), p.MP_EMISSIVE_COLOR)
    elif kind == "Vapour":
        m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        colour = node(u.MaterialExpressionVertexColor, -1020, -385)
        uv = node(u.MaterialExpressionTextureCoordinate, -1020, 0)
        clock = node(u.MaterialExpressionTime, -1020, 210)
        output(
            custom("return (.24+Tint.rgb*.63)*(1.-Night*.7);", dict(Tint=colour, Night=night), -210),
            p.MP_EMISSIVE_COLOR,
        )
        output(
            custom(
                "float2 q=UV*.34-float2(.37,.66)*T; return .074+.043*sin(q.y+sin(q.x)*1.39)+.021*cos(dot(q,float2(1.,1.67)));",
                dict(UV=uv, T=clock),
                155,
                True,
            ),
            p.MP_OPACITY,
        )
    elif kind == "Pane":
        m.set_editor_property("blend_mode", u.BlendMode.BLEND_TRANSLUCENT)
        m.set_editor_property("shading_model", u.MaterialShadingModel.MSM_UNLIT)
        output(
            custom(
                "return float3(.12,.39,.58)*(.85-Night*.4)+pow(1.-abs(Eye.z),6.)*.11;",
                dict(Eye=eye, Night=night),
            ),
            p.MP_EMISSIVE_COLOR,
        )
        output(constant(0.28, -461, 220), p.MP_OPACITY)
    else:
        colour = node(u.MaterialExpressionVertexColor, -1020, -420)
        uv = node(u.MaterialExpressionTextureCoordinate, -1020, 0)
        if kind == "Sea":
            clock = node(u.MaterialExpressionTime, -1020, 230)
            output(custom(ESTUARY, dict(Tint=colour, UV=uv, T=clock, Eye=eye), -265), p.MP_BASE_COLOR)
            output(
                custom("return Tint.rgb*(.14+.061*Night);", dict(Tint=colour, Night=night), 145),
                p.MP_EMISSIVE_COLOR,
            )
            output(constant(0.31, -327, 425), p.MP_ROUGHNESS)
        elif kind == "City":
            output(custom(SURFACE, dict(Tint=colour, Tag=colour, UV=uv, Eye=eye), -310), p.MP_BASE_COLOR)
            output(
                custom(LUMINANCE, dict(Tint=colour, Tag=colour, UV=uv, Night=night), 167),
                p.MP_EMISSIVE_COLOR,
            )
            output(custom(ROUGH, dict(Tag=colour), 515, True), p.MP_ROUGHNESS)
        else:
            raise RuntimeError("Unexpected material " + kind)
    e.layout_material_expressions(m)
    e.recompile_material(m)
    if not u.EditorAssetLibrary.save_loaded_asset(m, False):
        raise RuntimeError("Material save " + key)
    return m
