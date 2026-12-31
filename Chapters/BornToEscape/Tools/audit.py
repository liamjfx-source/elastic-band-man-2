"""UE 5.9 read-only cold recipient audit. Invoke in a second editor process.

Any missing reflection API or engine variation is a hold for native review.
Never save an asset, repair a donor, launch gameplay or scan a sibling game.
"""
import json
import math
from pathlib import Path
import sys
import traceback
import unreal as u

ROOT=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
if Path(__file__).resolve().parents[1]!=ROOT or not (ROOT/"BornToEscape.uproject").is_file():
    raise RuntimeError("Use the detached BornToEscape project only")
sys.path.insert(0,str(ROOT/"Tools"))
import stage
import contract as rules

RAW=ROOT/"PrivateIntake"
require=stage.require
get=lambda obj,name: obj.get_editor_property(name)
LIB=u.EditorAssetLibrary


def origin(asset):
    return asset.get_path_name().split(".",1)[0] if asset else ""


def only(seq,label):
    values=list(seq)
    require(len(values)==1,f"Expected one {label}, got {len(values)}")
    return values[0]


def census():
    registry=u.AssetRegistryHelpers.get_asset_registry()
    registry.wait_for_completion()
    hero=rules.character()
    packages={**hero,**rules.products()}
    actual=set()
    for root in ("/Game/Characters/ClassicCoil",rules.GAME):
        actual.update(str(p).split(".",1)[0] for p in LIB.list_assets(root,True,False))
    require(actual==set(packages),"Extra or missing asset registry packages")
    options=u.AssetRegistryDependencyOptions()
    for field in ("include_hard_package_references","include_game_package_references",
                  "include_editor_only_package_references"):
        options.set_editor_property(field,True)
    edges={}
    for parent in sorted(packages):
        links=registry.get_dependencies(parent,options)
        require(links is not None,"No registry row for "+parent)
        edges[parent]=sorted(str(p) for p in links)
    rules.validate_edges(edges)
    loaded={}
    for name,kind in packages.items():
        if kind=="World":
            continue
        asset=LIB.load_asset(name)
        require(isinstance(asset,getattr(u,kind)) and origin(asset)==name,
                f"Missing or redirected {kind} {name}")
        loaded[name]=asset
    return loaded,edges


def character(assets):
    spec=stage.NATIVE["rig"]
    mesh=assets[spec["mesh"]]
    require(origin(get(mesh,"skeleton"))==spec["skeleton"],"Classic Coil skeleton")
    binding=only(get(mesh,"materials"),"original Classic Coil material")
    require(origin(get(binding,"material_interface"))==spec["palette"],"Unapproved appearance")
    names=sorted(x.get_name() for x in get(mesh,"morph_targets"))
    require(names==sorted(spec["morphs"]),"Changed facial controls")
    # A transient component reads the reference mesh. No spawning, animation
    # playback, physics or temporary level changes are required for this check.
    probe=u.SkeletalMeshComponent()
    probe.set_skeletal_mesh_asset(mesh)
    bones=[str(probe.get_bone_name(i)) for i in range(probe.get_num_bones())]
    require(len(bones)==spec["bones"]==len(set(bones)) and bones[0]=="root","Classic Coil hierarchy")
    required=["pelvis","spine_01","spine_02","spine_03","neck_01","head"]
    for limb in ("clavicle","upperarm","lowerarm","hand","thigh","calf","foot"):
        required.extend([limb+"_l",limb+"_r"])
    require(set(required)<=set(bones),"Missing stretch joint")
    for digit in ("index","middle","ring","thumb"):
        parent="hand_r"
        for joint in range(1,4):
            name=f"{digit}_0{joint}_r"
            require(name in bones and str(probe.get_parent_bone(name))==parent,"Wave chain "+name)
            parent=name
    clips={}
    for name,kind in rules.character().items():
        if kind=="AnimSequence":
            clip=assets[name]
            require(origin(get(clip,"skeleton"))==spec["skeleton"] and clip.get_play_length()>0,
                    "Wrong clip "+name)
            clips[clip.get_name()]=clip.get_play_length()
    require(len(clips)==spec["clips"],"Classic Coil library incomplete")
    return dict(bones=bones,poses=clips,morphs=names,material=spec["palette"])


def compression():
    plugin=u.PluginBlueprintLibrary.get_plugin_content_dir("ACLPlugin")
    require(plugin,"No ACLPlugin content directory")
    root=stage.clean(u.Paths.convert_relative_path_to_full(plugin))
    pins={}
    for name,sha in stage.NATIVE["acl"].items():
        path=root/(name.split("/")[-1]+".uasset")
        pins[name]=stage.receipt(path)
        require(pins[name][1]==sha and origin(LIB.load_asset(name))==name,
                "Different or unavailable ACL compression package "+name)
    return pins


def media(assets):
    catalog=rules.read(ROOT/"Assets/Surfaces.v1.json")
    for file,(size,_) in catalog["files"].items():
        item=assets[rules.GAME+"/Textures/"+Path(file).stem]
        kind=Path(file).stem.rsplit("_",1)[1]
        require(bool(get(item,"srgb"))==(kind=="C") and
                get(item,"compression_settings")=={"C":u.TextureCompressionSettings.TC_DEFAULT,
                "N":u.TextureCompressionSettings.TC_NORMALMAP,
                "ORM":u.TextureCompressionSettings.TC_MASKS}[kind],f"Colour space or compression {file}")
        require(item.blueprint_get_size_x()==item.blueprint_get_size_y()==size,f"Texture size {file}")
    sky=assets[rules.GAME+"/Surfaces/M_Firmament"]
    tv=assets[rules.GAME+"/Surfaces/M_TV"]
    edit=u.MaterialEditingLibrary
    require(get(sky,"is_sky") and "Sunrise" in map(str,edit.get_scalar_parameter_names(sky)),
            "Dawn material")
    require(origin(edit.get_material_default_texture_parameter_value(tv,"Broadcast"))==rules.FEED,
            "Linear screen input")
    require(get(assets[rules.FEED],"render_target_format")==u.TextureRenderTargetFormat.RTF_RGBA16F,
            "Render target precision")
    foley=rules.read(ROOT/"Assets/Foley.v1.json")
    durations={key:v[0]/32000. for key,v in foley.items()}
    durations.update(Reporter=45.,Arthur=17.5,Tape=13.8)
    for label,length in durations.items():
        item=assets[rules.GAME+"/Sound/A_"+label]
        require(bool(get(item,"looping"))==(label in rules.LOOPS) and
                abs(get(item,"duration")-length)<.015,"Audio loop/duration "+label)
    return dict(sounds=len(durations),textures=len(catalog["files"]),styles=len(catalog["styles"])+1)


def movie(assets):
    levels=u.get_editor_subsystem(u.LevelEditorSubsystem)
    require(levels.load_level(rules.MAP),"Detached level load")
    actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    camera=only((a for a in actors if "BTE_Director" in map(str,get(a,"tags"))),"director")
    require(isinstance(camera,u.CineCameraActor) and origin(camera)==rules.MAP,"Director type and world")
    lens=camera.get_cine_camera_component()
    reel=assets[rules.CINEMA]
    recipe=rules.read(ROOT/"Assets/Broadcast.v1.json")
    rate=reel.get_display_rate()
    require(rate.numerator==100 and rate.denominator==1 and reel.get_playback_start()==0 and
            reel.get_playback_end()==4500,"Wrong news clock")
    cut=only((t for t in reel.get_tracks() if isinstance(t,u.MovieSceneCameraCutTrack)),"camera cut")
    section=only(cut.get_sections(),"cut section")
    require(section.get_start_frame()==0 and section.get_end_frame()==4500,"Incorrect cut")
    ids=reel.get_bindings()
    body=only((b for b in ids if len(b.get_child_possessables())==1),"camera binding")
    glass=only(body.get_child_possessables(),"lens binding")
    # UE 5.9 can return distinct Python wrappers for the same binding value.
    cut_id=section.get_camera_binding_id().export_text()
    camera_id=reel.get_binding_id(body).export_text()
    require(len(ids)==2 and cut_id==camera_id and
            all(field in cut_id for field in ("Guid=","SequenceID=","ResolveParentIndex=")),
            "Wrong bound camera")
    world=u.get_editor_subsystem(u.UnrealEditorSubsystem).get_editor_world()
    require(only(reel.locate_bound_objects(body,world),"bound actor")==camera and
            only(reel.locate_bound_objects(glass,camera),"bound component")==lens,
            "Camera or lens bound to the wrong object")
    filmback=get(get(lens,"filmback"),"sensor_width")
    def channels(binding,kind):
        track=only(binding.get_tracks(),"physical track")
        require(isinstance(track,kind),"Wrong camera driver")
        return only(track.get_sections(),"key section").get_all_channels()
    pose=channels(body,u.MovieScene3DTransformTrack)
    zoom=channels(glass,u.MovieSceneFloatTrack)
    require(len(pose)>=9 and len(zoom)==1,"Camera channels")
    samples=recipe["camera"]
    for i,channel in enumerate([*list(pose)[:6],zoom[0]]):
        keys=channel.get_keys()
        require(len(keys)==len(samples),f"News key count on channel {i}")
        for k,row in zip(keys,samples):
            expected=row[i+1] if i<6 else .5*filmback/math.tan(math.radians(row[7]*.5))
            time=k.get_time()
            require(time.frame_number.value==row[0] and abs(time.sub_frame)<1.e-4 and
                    abs(k.get_value()-expected)<.002 and
                    k.get_interpolation_mode()==u.RichCurveInterpMode.RCIM_LINEAR,
                    f"News key mismatch on channel {i} at {row[0]}")
    return dict(fps=100,end=4500,channels=7,key_count=7*len(samples),director=camera.get_path_name())


def audit():
    project=Path(u.Paths.convert_relative_path_to_full(u.Paths.get_project_file_path())).resolve()
    require(project==ROOT/"BornToEscape.uproject","Wrong editor project")
    engine=u.SystemLibrary.get_engine_version()
    require(engine.startswith("5.9."),"Requires UE 5.9")
    ticket=rules.read(RAW/"author.json")
    require(ticket["engine"]==engine and ticket["level"]==rules.MAP and
            set(ticket["packages"])==set(rules.products()),"Different recipient")
    dest=stage.clean(RAW/"cold.json")
    require(not dest.exists(),"Existing cold receipt")
    def intact():
        rules.confirm_inputs(ROOT,authored=True)
        for name,pin in ticket["packages"].items():
            require(stage.receipt(ROOT/rules.file_for(name))==pin,"Resaved package "+name)
    intact()
    acl=compression()
    assets,edges=census()
    report=dict(engine=engine,compression=acl,edges=edges,character=character(assets),
                media=media(assets),sequence=movie(assets),packages=ticket["packages"],
                authored=stage.receipt(RAW/"author.json"))
    intact()
    with dest.open("x",encoding="utf8") as stream:
        json.dump(report,stream,indent=2)
    u.log("BTE COLD AUDIT complete. No gameplay, rendering or release result.")


try:
    audit()
except Exception:
    u.log_error(traceback.format_exc())
    raise
