"""UE 5.9 editor script. Fresh recipient only. Does not run the chapter or edit any donor package."""
from pathlib import Path
import sys
import json
import traceback
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
if not (ROOT/"BornToEscape.uproject").is_file() or Path(__file__).resolve().parents[1]!=ROOT:
    raise RuntimeError("This author belongs to the detached BornToEscape recipient only")
sys.path.insert(0,str(ROOT/"Tools"))
import stage
import sequence
import contract

RAW=ROOT/"PrivateIntake"
GAME=contract.GAME
MAP=contract.MAP
LIB=u.EditorAssetLibrary
TOOLS=u.AssetToolsHelpers.get_asset_tools()
P=u.MaterialProperty
EDIT=u.MaterialEditingLibrary


def ingest(path,folder):
    name=path.stem
    package=f"{folder}/{name}"
    if LIB.does_asset_exist(package):
        raise RuntimeError("Refusing asset replacement "+package)
    task=u.AssetImportTask()
    for k,v in dict(filename=str(path),destination_path=folder,destination_name=name,automated=True,
                    replace_existing=False,save=True).items():
        task.set_editor_property(k,v)
    TOOLS.import_asset_tasks([task])
    obj=LIB.load_asset(package)
    if not obj:
        raise RuntimeError("Import failed "+package)
    return obj


def monitor():
    # Match the runtime SceneColorHDR input. A colour-map sampler on a
    # linear HDR target can cause a dark image or fail material validation.
    target=TOOLS.create_asset("RT_Story",GAME+"/Cinema",u.TextureRenderTarget2D,
                              u.TextureRenderTargetFactoryNew())
    if not target:
        raise RuntimeError("Unable to author the chapter monitor")
    for key,value in (("size_x",64),("size_y",36),
                      ("render_target_format",u.TextureRenderTargetFormat.RTF_RGBA16F)):
        target.set_editor_property(key,value)
    if not LIB.save_loaded_asset(target,False):
        raise RuntimeError("Saving RT_Story failed")
    return target


def material(style,textures):
    mat=TOOLS.create_asset("M_"+style,GAME+"/Surfaces",u.Material,u.MaterialFactoryNew())
    if not mat:
        raise RuntimeError("Material already present "+style)
    def node(node_cls,x,y,**props):
        n=EDIT.create_material_expression(mat,node_cls,x,y)
        for prop,val in props.items():n.set_editor_property(prop,val)
        return n
    def wire(a,b,pin,channel=""):
        if not EDIT.connect_material_expressions(a,channel,b,pin):
            raise RuntimeError(f"Node pin {style} {pin} {channel}")
    def output(obj,prop,channel=""):
        if not EDIT.connect_material_property(obj,channel,prop):
            raise RuntimeError(f"Material property {style} {prop}")
    def multiply(a,scale,y):
        dst=node(u.MaterialExpressionMultiply,-214,y,const_b=float(scale))
        wire(a,dst,"A")
        return dst
    def blend(a,b,y):
        dst=node(u.MaterialExpressionMultiply,-448,y)
        wire(a,dst,"A");wire(b,dst,"B")
        return dst
    vcol=node(u.MaterialExpressionVertexColor,-1180,-130)
    mat.set_editor_property("two_sided",True)
    if style in ("Glass","Beam"):
        mat.set_editor_property("blend_mode",u.BlendMode.BLEND_TRANSLUCENT)
        mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        alpha=node(u.MaterialExpressionConstant,-245,100,r=.035 if style=="Beam" else .079)
        output(alpha,P.MP_OPACITY)
    if style=="Firmament":
        mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        # Render an emissive sky beyond the distance fog. UV0.x carries night
        # luminance. The simulation owns the dawn weight, including during pause.
        mat.set_editor_property("is_sky",True)
        uv=node(u.MaterialExpressionTextureCoordinate,-1290,377)
        red=node(u.MaterialExpressionComponentMask,-1056,377,r=True,g=False,b=False,a=False)
        wire(uv,red,"")
        night=node(u.MaterialExpressionConstant3Vector,-1021,153,constant=u.LinearColor(.169,.276,.443,1.))
        blue=blend(red,night,230)
        progress=node(u.MaterialExpressionScalarParameter,-663,541,parameter_name="Sunrise",default_value=0.)
        colour=node(u.MaterialExpressionLinearInterpolate,-127,165)
        wire(blue,colour,"A");wire(multiply(vcol,1.38,-120),colour,"B");wire(progress,colour,"Alpha")
        output(colour,P.MP_EMISSIVE_COLOR)
    elif style=="TV":
        mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        signal=node(u.MaterialExpressionTextureSampleParameter2D,-604,-328,parameter_name="Broadcast",
                    texture=textures["RT_Story"],sampler_type=u.MaterialSamplerType.SAMPLERTYPE_LINEAR_COLOR)
        output(signal,P.MP_EMISSIVE_COLOR)
    elif style in ("Glow","Bulb","Beam"):
        mat.set_editor_property("shading_model",u.MaterialShadingModel.MSM_UNLIT)
        output(multiply(vcol,{"Glow":2.8,"Bulb":6.8,"Beam":1.22}[style],-221),P.MP_EMISSIVE_COLOR)
    else:
        def fetch(name,kind,y):
            return node(u.MaterialExpressionTextureSample,-942,y,texture=textures[style+"_"+name],sampler_type=kind)
        tint=fetch("C",u.MaterialSamplerType.SAMPLERTYPE_COLOR,-356)
        orm=fetch("ORM",u.MaterialSamplerType.SAMPLERTYPE_MASKS,80)
        normal=fetch("N",u.MaterialSamplerType.SAMPLERTYPE_NORMAL,476)
        if style in ("Water","Snow","Foam"):
            uv=node(u.MaterialExpressionTextureCoordinate,-1614,125)
            motion=node(u.MaterialExpressionPanner,-1300,70,speed_x=.13 if style=="Snow" else .022,
                        speed_y=15.7 if style=="Snow" else -.047)
            wire(uv,motion,"Coordinate")
            for tex in [tint,orm,normal]:wire(motion,tex,"UVs")
        surface=blend(tint,vcol,-203)
        if style!="Glass":
            output(surface,P.MP_BASE_COLOR)
            output(normal,P.MP_NORMAL)
            output(orm,P.MP_AMBIENT_OCCLUSION,"R")
            output(orm,P.MP_ROUGHNESS,"G")
            output(orm,P.MP_METALLIC,"B")
        if style in ("Frost","Glass","Snow","Foam","Water"):
            gain={"Frost":.76,"Glass":.84,"Snow":.58,"Foam":.19,"Water":.133}[style]
            output(multiply(surface,gain,-466),P.MP_EMISSIVE_COLOR)
    # The project can be authored under NullRHI. Material compilation belongs
    # to the explicit renderer pass in the same detached project.
    if not LIB.save_loaded_asset(mat,False):raise RuntimeError("Material save "+style)


def author():
    contract.confirm_inputs(ROOT)
    owner=Path(u.Paths.convert_relative_path_to_full(u.Paths.get_project_file_path())).resolve()
    if owner!=ROOT/"BornToEscape.uproject":
        raise RuntimeError("Wrong project selected")
    if (RAW/"author.json").exists() or LIB.does_asset_exist(MAP) or LIB.list_assets(GAME,True,False):
        raise RuntimeError("Chapter assets found. Never repair in place.")
    if not u.SystemLibrary.get_engine_version().startswith("5.9."):
        raise RuntimeError("This recipe requires UE 5.9")
    catalog=json.loads((ROOT/"Assets/Surfaces.v1.json").read_text(encoding="utf8"))
    sounds=json.loads((ROOT/"Assets/Foley.v1.json").read_text(encoding="utf8"))
    textures={}
    for filename in catalog["files"]:
        path=RAW/"Generated/Surface01"/filename
        obj=ingest(path,GAME+"/Textures")
        key=path.stem[2:]
        suffix=key.split("_")[-1]
        obj.set_editor_property("srgb",suffix=="C")
        obj.set_editor_property("compression_settings",{
            "C":u.TextureCompressionSettings.TC_DEFAULT,
            "N":u.TextureCompressionSettings.TC_NORMALMAP,
            "ORM":u.TextureCompressionSettings.TC_MASKS}[suffix])
        if not LIB.save_loaded_asset(obj,False):raise RuntimeError("Texture save "+key)
        textures[key]=obj
    textures["RT_Story"]=monitor()
    for style in [*catalog["styles"],"Firmament"]:material(style,textures)
    for key in list(sounds)+["Reporter","Arthur","Tape"]:
        wav=RAW/f"A_{key}.wav" if key in ("Reporter","Arthur","Tape") else RAW/"Generated/Foley01"/f"A_{key}.wav"
        clip=ingest(wav,GAME+"/Sound")
        if not isinstance(clip,u.SoundWave):raise RuntimeError(key)
        # The 7 s ambience stems are the only loops. Speech and one-shots never repeat.
        clip.set_editor_property("looping",key in contract.LOOPS)
        if key in contract.LOOPS or key in ("Reporter","Arthur","Tape"):
            clip.set_editor_property("virtualization_mode",u.VirtualizationMode.PLAY_WHEN_SILENT)
        if not LIB.save_loaded_asset(clip,False):raise RuntimeError("Sound save "+key)
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    if not levels.new_level(MAP):raise RuntimeError("Cannot create independent test level")
    sequence.create(ROOT,TOOLS)
    if not levels.save_current_level():raise RuntimeError("Detached level save failed")
    contract.confirm_inputs(ROOT,authored=True)
    packages={name:stage.receipt(ROOT/contract.file_for(name)) for name in sorted(contract.products())}
    result={"level":MAP,"packages":packages,
            "engine":u.SystemLibrary.get_engine_version()}
    with (RAW/"author.json").open("x",encoding="utf8") as stream:
        json.dump(result,stream,indent=2)
    u.log("BTE author pass. Import only. Game, render and reload pending.")


try:
    author()
except Exception:
    u.log_error(traceback.format_exc())
    raise
