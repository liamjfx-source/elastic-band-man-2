"""Unreal Editor only. Build a new native Woodland art candidate (never modify the smoke map)."""
import hashlib
import json
import math
from pathlib import Path
import runpy
import sys

import unreal

SCRIPTS = Path(__file__).resolve().parent
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))

from generate_woodland_013c import actor_records, inspect_map, same_level, vector
from generate_woodland_013d import make_palette, mesh_component, spawn
from woodland_013c.geometry import LAYOUT_DIR
from woodland_013d.visuals import BASE_FINISH, MESHES, plan
from woodland_013f.dressing import (
    FAB_STATIC, LIGHT, REQUIRED_MESHES, SURFACES, VERSION, make_dressing, sample_dressing,
)

ROOT = "/Game/ArtApproved/Woodland013F"
MAP_ROOT = "/Game/Generated/WoodlandArt"
FAB_ROOT = "/Game/ArtApproved/Woodland013F/FabSample"


def require(assets, path, kind):
    value = assets.load_asset(path)
    if not isinstance(value, kind):
        raise RuntimeError(f"Missing or wrong type: {path}; see the Woodland art intake")
    return value


def verify_intake(assets):
    meshes = {k: require(assets, f"{ROOT}/SM_{k}", unreal.StaticMesh) for k in REQUIRED_MESHES}
    surfaces = {k: require(assets, f"{ROOT}/M_{v}", unreal.MaterialInterface)
                for k,v in SURFACES.items()}
    # Record target identities; the private intake ID identifies their revision.
    names = sorted(a.get_path_name() for a in (*meshes.values(), *surfaces.values()))
    return meshes, surfaces, names


def lights(actors):
    def place(cls,label,**rotation):
        return spawn(actors,cls,(0,0,0),label,"Woodland013F/Lighting",
                     tags=("EBM_ART_LIGHT="+label,),**rotation)
    place(unreal.SkyAtmosphere,"Sky")
    sun=place(unreal.DirectionalLight,"MorningSun",pitch=LIGHT["sun_pitch"],yaw=LIGHT["sun_yaw"])
    c=sun.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("atmosphere_sun_light",True)
    c.set_editor_property("use_temperature",True)
    c.set_temperature(5650)
    c.set_intensity(LIGHT["sun_lux"])

    sky=place(unreal.SkyLight,"CanopyFill")
    c=sky.get_component_by_class(unreal.SkyLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("real_time_capture",False)
    c.set_intensity(.65)

    fog=place(unreal.ExponentialHeightFog,"ValleyHaze")
    c=fog.get_component_by_class(unreal.ExponentialHeightFogComponent)
    c.set_editor_property("fog_density",LIGHT["fog"])
    c.set_editor_property("fog_height_falloff",.24)
    c.set_editor_property("start_distance",1800.0)

    volume=place(unreal.PostProcessVolume,"WoodlandExposure")
    volume.set_editor_property("unbound",True)
    volume.set_editor_property("priority",50.0)
    s=volume.get_editor_property("settings")
    for k,v in (("auto_exposure_min_brightness",LIGHT["low_ev"]),
                ("auto_exposure_max_brightness",LIGHT["high_ev"]),
                ("auto_exposure_bias",LIGHT["bias"])):
        s.set_editor_property("override_"+k,True)
        s.set_editor_property(k,v)
    volume.set_editor_property("settings",s)
    sky.get_component_by_class(unreal.SkyLightComponent).recapture_sky()


def native_dressing(actors, assets_by_key, materials, dressing, digest):
    for q in dressing:
        mesh=assets_by_key[q.mesh]
        b=mesh.get_bounds()
        ext=(b.box_extent.x,b.box_extent.y,b.box_extent.z)
        if min(ext)<=.01:
            raise RuntimeError(f"Empty foliage mesh {q.mesh}")
        # Normalise imported scale and recenter the base. Keep the staged materials.
        scale=tuple(v/(2*e) for v,e in zip(q.size,ext))
        angle=math.radians(q.yaw)
        x,y,z=b.origin.x*scale[0],b.origin.y*scale[1],(b.origin.z-ext[2])*scale[2]
        shift=(x*math.cos(angle)-y*math.sin(angle),x*math.sin(angle)+y*math.cos(angle),z)
        loc=tuple(v-d for v,d in zip(q.position,shift))
        a=spawn(actors,unreal.StaticMeshActor,loc,q.key,
                "Woodland013F/Dressing/"+q.group,yaw=q.yaw,
                tags=("EBM_ART="+q.key,"EBM_ART_VERSION="+digest))
        c=a.get_editor_property("static_mesh_component")
        c.set_static_mesh(mesh)
        c.set_editor_property("use_default_collision",False)
        landform=q.mesh=="CoppiceMound"
        c.set_collision_profile_name(unreal.Name("BlockAll" if landform else "NoCollision"))
        if landform:
            c.set_material(0,materials["grass"])
        canopy=q.mesh in ("Pine","Fir","EuropeanAsh")
        c.set_editor_property("cast_shadow",canopy or landform)
        if not landform:  # collision-backed hills must not vanish in the distance
            c.set_editor_property("ld_max_draw_distance",14000.0 if canopy else 6500.0)
        a.set_actor_scale3d(vector(scale))


def architecture(actors, meshes, palette, props, digest):
    # Keep the collision-backed shell, entrance, hospital reception and signs.
    for q in props:
        if q.group=="vegetation":
            continue  # replaced entirely by approved meshes
        mesh=meshes[q.mesh]
        b=mesh.get_bounds()
        ext=(b.box_extent.x,b.box_extent.y,b.box_extent.z)
        dims=tuple(s/(2*e) for s,e in zip(q.size,ext))
        o=b.origin
        x,y,z=o.x*dims[0],o.y*dims[1],o.z*dims[2]
        roll,yaw=math.radians(q.roll),math.radians(q.yaw)
        y,z=y*math.cos(roll)+z*math.sin(roll),-y*math.sin(roll)+z*math.cos(roll)
        shift=(x*math.cos(yaw)-y*math.sin(yaw),x*math.sin(yaw)+y*math.cos(yaw),z)
        loc=tuple(v-d for v,d in zip(q.pos,shift))
        a=spawn(actors,unreal.StaticMeshActor,loc,q.key,
                "Woodland013F/Architecture/"+q.group,yaw=q.yaw,roll=q.roll,
                tags=("EBM_ART_PROP="+q.key,"EBM_ART_VERSION="+digest))
        c=palette[q.finish]
        mesh_component(a,mesh,c,"BlockAll" if q.block else "NoCollision",
                       q.group not in {"street","prop"})
        a.set_actor_scale3d(vector(dims))

    def trim(label,position,dims,material):
        a=spawn(actors,unreal.StaticMeshActor,position,label,"Woodland013F/Architecture/Trim",
                tags=("EBM_ART_TRIM="+label,))
        mesh_component(a,meshes["cube"],palette[material],"NoCollision",True)
        a.set_actor_scale3d(vector(tuple(d/100 for d in dims)))

    # Individual shop/terrace/hospital rhythm rather than repeated blank upper boxes.
    for i,(x,z) in enumerate(( (17180,490),(17680,490),(18200,490) )):
        trim(f"shop.sash.{i}",(x,566,z),(133,14,167),"cream")
        trim(f"shop.glass.{i}",(x,553,z),(108,10,137),"window")
        trim(f"shop.mullion.{i}",(x,544,z),(9,9,151),"cream")
    for i,x in enumerate((19910,20850,21820)):
        trim(f"terrace.chimney.{i}",(x,1860,790+i*24),(120,106,220),"brick")
        trim(f"terrace.chimney_cap.{i}",(x,1860,900+i*24),(142,131,17),"slate")
        trim(f"terrace.sill.{i}",(x+246,845,318),(286,35,18),"cream")
    for i,x in enumerate((18800,20150,21180,22300)):
        trim(f"clinic.pier.{i}",(x,-640,216),(45,32,396),"buff_brick")
    for i,x in enumerate((9770,10045,10460,10870,11320)):
        if 9915 < x < 10485:  # do not cross the sawmill entrance
            continue
        trim(f"sawmill.post.{i}",(x,-487,175),(27,29,350),"wood")


def generate(intake_id):
    return _generate(intake_id, False)


def generate_fab_sample(intake_id):
    """Create a separate playable candidate from only a baked ash and one boulder."""
    return _generate(intake_id, True)


def _generate(intake_id, fab_sample):
    # intake_id is the local, signed-off art batch identifier, not a filesystem path.
    if not isinstance(intake_id,str) or not intake_id.isascii() or not intake_id.isalnum() or not 8<=len(intake_id)<=64:
        raise ValueError("Supply an 8–64 character ASCII alphanumeric private art intake ID")
    reader=runpy.run_path(str(LAYOUT_DIR/"validate_layout.py"))
    layout=reader["read"](LAYOUT_DIR/"starter_layout.json")
    p=plan(layout,reader["validate"])
    dressing=sample_dressing(layout) if fab_sample else make_dressing(layout)
    get=unreal.get_editor_subsystem
    levels,env,actors,assets=map(get,(unreal.LevelEditorSubsystem,unreal.UnrealEditorSubsystem,
                                    unreal.EditorActorSubsystem,unreal.EditorAssetSubsystem))
    if not all((levels,env,actors,assets)) or env.get_game_world():
        raise RuntimeError("Run outside PIE in an authorised dedicated V2 Editor session")
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Refusing to switch away from unsaved maps")
    mode=unreal.load_class(None,"/Script/ElasticBandManV2.EBMWoodlandGameMode")
    if not mode:
        raise RuntimeError("Build the native Woodland game mode first")
    if fab_sample:
        approved={k:require(assets, f"{FAB_ROOT}/SM_{k}", unreal.StaticMesh) for k in FAB_STATIC}
        materials={}
        names=sorted(a.get_path_name() for a in approved.values())
    else:
        approved,materials,names=verify_intake(assets)
    meshes={k:require(assets,v,unreal.StaticMesh) for k,v in MESHES.items()}
    b=meshes["cube"].get_bounds()
    if any(abs(v-50)>.01 for v in (b.box_extent.x,b.box_extent.y,b.box_extent.z)) or any(
                abs(v)>.01 for v in (b.origin.x,b.origin.y,b.origin.z)):
        raise RuntimeError("Physical layout relies on a centred 100 cm engine cube")
    # Include source bytes as well as input generation IDs, so reruns do not overwrite.
    sources = [Path(__file__), SCRIPTS/"woodland_013f"/"dressing.py"]
    metadata=json.dumps([VERSION,p.digest,intake_id,names,"fab-sample" if fab_sample else "full"],sort_keys=True).encode()
    digest=hashlib.sha256(metadata+b"".join(path.read_bytes() for path in sources)).hexdigest()
    prefix="FabSample" if fab_sample else "Art"
    target=f"{MAP_ROOT}/{prefix}_{digest[:20]}"
    if assets.does_asset_exist(target):
        raise RuntimeError(f"Candidate already exists: {target}; no overwrite")
    palette=make_palette(assets,target+"_Materials")
    palette.update(materials)
    if not levels.new_level(target,is_partitioned_world=False):
        raise RuntimeError(f"Cannot create separate Woodland level: {target}")
    world=env.get_editor_world()
    if not same_level(world,target) or actor_records(actors):
        raise RuntimeError("Target did not open as a blank isolated level")
    settings=world.get_world_settings()
    settings.set_editor_property("default_game_mode",unreal.GameModeBase.static_class())
    base=[]
    for q in p.base.placements:
        cls=(unreal.StaticMeshActor if q.size else
             unreal.PlayerStart if q.role=="player_start" else unreal.TargetPoint)
        a=spawn(actors,cls,q.location,q.key,"Woodland013F/Base/"+q.role,
                yaw=q.yaw,pitch=q.pitch,tags=q.actor_tags(p.base.fingerprint))
        base.append(a)
        if q.size:
            mesh_component(a,meshes["cube"],palette[BASE_FINISH[q.role]],q.collision,
                           q.role not in {"water_placeholder","riverbed","station_footprint"})
            a.set_actor_scale3d(vector(tuple(n/100 for n in q.size)))
        elif q.role!="player_start":
            a.set_actor_enable_collision(False)
    inspect_map(base,settings,p.base,meshes["cube"])

    architecture(actors,meshes,palette,p.props,digest)
    native_dressing(actors,approved,palette,dressing,digest)
    for q in p.signs:
        a=spawn(actors,unreal.TextRenderActor,q.pos,q.key,"Woodland013F/Signs",yaw=q.yaw)
        c=a.get_component_by_class(unreal.TextRenderComponent)
        c.set_text(q.text)
        c.set_world_size(q.font_cm)
        c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        c.set_text_render_color(unreal.Color(241,237,218,255))
        a.set_actor_enable_collision(False)

    lights(actors)
    settings.set_editor_property("default_game_mode",mode)
    if not levels.save_current_level():
        raise RuntimeError(f"Cannot save candidate level: {target}")
    unreal.log(json.dumps({"stage":"unverified art candidate","level":target,"digest":digest,
                           "layout":p.base.fingerprint,"art_assets":intake_id,
                           "base":len(base),"foliage_and_rocks":len(dressing)}))
    return target
