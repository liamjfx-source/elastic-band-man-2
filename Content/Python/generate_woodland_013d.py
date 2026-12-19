"""Unreal Editor only: build a new, isolated Woodland scenery preview."""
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
from woodland_013c.geometry import Anchor, LAYOUT_DIR
from woodland_013d.visuals import BASE_FINISH, LIGHTING, MESHES, PALETTE, plan


def colour(swatch):
    def linear(v):
        x = int(v, 16) / 255
        return x / 12.92 if x <= .04045 else ((x + .055)/1.055)**2.4
    return unreal.LinearColor(*(linear(swatch[i:i+2]) for i in (0,2,4)), 1.0)


def make_palette(assets, root):
    # Never write to a material package that already exists.
    library = unreal.MaterialEditingLibrary
    factory = unreal.MaterialFactoryNew()
    tools = unreal.AssetToolsHelpers.get_asset_tools()
    for name in PALETTE:
        if assets.does_asset_exist(root + "/M_" + name):
            raise RuntimeError("Versioned palette exists; use a clean preview checkout")
    materials = {}
    for name, (swatch, roughness) in PALETTE.items():
        mat = tools.create_asset("M_" + name, root, unreal.Material, factory)
        if not isinstance(mat, unreal.Material):
            raise RuntimeError(f"Cannot create generated material {name}")
        tint = library.create_material_expression(mat, unreal.MaterialExpressionConstant3Vector,
                                                  -400, -50)
        rough = library.create_material_expression(mat, unreal.MaterialExpressionConstant,
                                                   -400, 120)
        tint.set_editor_property("constant", colour(swatch))
        rough.set_editor_property("r", roughness)
        if not (library.connect_material_property(tint, "", unreal.MaterialProperty.MP_BASE_COLOR)
                and library.connect_material_property(rough, "", unreal.MaterialProperty.MP_ROUGHNESS)):
            raise RuntimeError(f"Cannot connect generated material {name}")
        library.recompile_material(mat)
        if not assets.save_loaded_asset(mat, only_if_is_dirty=False):
            raise RuntimeError(f"Cannot save generated material {name}")
        materials[name] = mat
    return materials


def spawn(actors, cls, pos, label, folder, yaw=0, pitch=0, roll=0, tags=()):
    a = actors.spawn_actor_from_class(cls, vector(pos),
                                     unreal.Rotator(pitch=pitch,yaw=yaw,roll=roll))
    if a is None:
        raise RuntimeError(f"Cannot spawn {label}")
    a.set_actor_label(label)
    a.set_folder_path(folder)
    a.set_editor_property("tags", [unreal.Name(t) for t in tags])
    return a


def mesh_component(actor, mesh, material, profile, shadows=True, max_distance=None):
    c=actor.get_editor_property("static_mesh_component")
    c.set_static_mesh(mesh)
    c.set_material(0, material)
    c.set_editor_property("use_default_collision", False)
    c.set_collision_profile_name(unreal.Name(profile))
    c.set_editor_property("cast_shadow", shadows)
    if max_distance:
        c.set_editor_property("ld_max_draw_distance", max_distance)


def lighting(actors):
    def item(cls,key,**rot):
        return spawn(actors,cls,(0,0,0),key,"Woodland_013D/Lighting",**rot,
                     tags=("EBM_VISUAL=light."+key,))
    item(unreal.SkyAtmosphere,"Sky")
    sun=item(unreal.DirectionalLight,"Sun",pitch=LIGHTING["sun_pitch"],yaw=LIGHTING["sun_yaw"])
    c=sun.get_component_by_class(unreal.DirectionalLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("atmosphere_sun_light",True)
    c.set_editor_property("use_temperature",True)
    c.set_temperature(LIGHTING["sun_temperature_k"])
    c.set_intensity(LIGHTING["sun_lux"])
    sky=item(unreal.SkyLight,"SkyFill")
    c=sky.get_component_by_class(unreal.SkyLightComponent)
    c.set_mobility(unreal.ComponentMobility.MOVABLE)
    c.set_editor_property("cast_shadows",False)
    c.set_editor_property("real_time_capture",False)
    c.set_intensity(LIGHTING["sky_intensity"])
    c.recapture_sky()


def generate(anchor=Anchor(), gameplay=False):
    v=runpy.run_path(str(LAYOUT_DIR/"validate_layout.py"))
    p=plan(v["read"](LAYOUT_DIR/"starter_layout.json"),v["validate"],anchor)
    get=unreal.get_editor_subsystem
    levels,env,actors,assets=map(get,(unreal.LevelEditorSubsystem,unreal.UnrealEditorSubsystem,
                                      unreal.EditorActorSubsystem,unreal.EditorAssetSubsystem))
    if not all((levels,env,actors,assets)) or env.get_game_world():
        raise RuntimeError("Run outside PIE with Unreal Editor subsystems available")
    if unreal.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError("Save or close dirty maps before creating the Woodland visuals")
    # Gameplay is explicit opt-in; the original preview path and behavior are unchanged.
    target = ("/Game/Generated/WoodlandPlayable/Play_" + p.digest[:20]
              if gameplay else p.path)
    if assets.does_asset_exist(target):
        raise RuntimeError(f"Versioned preview already exists; open it directly: {target}")
    mode = unreal.GameModeBase.static_class()
    if gameplay:
        mode = unreal.load_class(None, "/Script/ElasticBandManV2.EBMWoodlandGameMode")
        if not mode:
            raise RuntimeError("Compile EBMWoodlandGameMode before generating the playable candidate")
    meshes={k:assets.load_asset(path) for k,path in MESHES.items()}
    if not all(isinstance(m,unreal.StaticMesh) for m in meshes.values()):
        raise RuntimeError("One or more Engine BasicShapes meshes are unavailable")
    bounds={k:m.get_bounds() for k,m in meshes.items()}
    extents={k:(b.box_extent.x,b.box_extent.y,b.box_extent.z) for k,b in bounds.items()}
    if any(min(e)<=0 for e in extents.values()):
        raise RuntimeError("An Engine shape has empty bounds")
    cube=bounds['cube']
    if any(abs(v)>0.01 for v in (cube.origin.x,cube.origin.y,cube.origin.z)) or any(
            abs(v-50)>0.01 for v in extents['cube']):
        raise RuntimeError("Engine cube no longer matches the accepted physical layout")

    materials=make_palette(assets,target+"_Materials")
    if not levels.new_level(target,is_partitioned_world=False):
        raise RuntimeError(f"Cannot create separate visual map {target}")
    world=env.get_editor_world()
    if not same_level(world,target) or actor_records(actors):
        raise RuntimeError("Refusing to add scenery over a non-blank or unexpected level")
    settings=world.get_world_settings()
    settings.set_editor_property("default_game_mode",unreal.GameModeBase.static_class())
    base=[]
    for q in p.base.placements:
        cls=(unreal.StaticMeshActor if q.size else
             unreal.PlayerStart if q.role=="player_start" else unreal.TargetPoint)
        a=spawn(actors,cls,q.location,q.key,"Woodland_013D/Base/"+q.role,
                yaw=q.yaw,pitch=q.pitch,tags=q.actor_tags(p.base.fingerprint))
        base.append(a)
        if q.size:
            mesh_component(a,meshes["cube"],materials[BASE_FINISH[q.role]],q.collision,
                           q.role not in {"water_placeholder","riverbed","station_footprint"})
            a.set_actor_scale3d(vector(tuple(n/100 for n in q.size)))
        elif q.role!="player_start":
            a.set_actor_enable_collision(False)
    inspect_map(base,settings,p.base,meshes["cube"])

    for q in p.props:
        scale=tuple(n/(2*e) for n,e in zip(q.size,extents[q.mesh]))
        origin=bounds[q.mesh].origin
        x,y,z=(v*k for v,k in zip((origin.x,origin.y,origin.z),scale))
        # Offset the pivot so props remain centred inside the design envelope.
        r,w=math.radians(q.roll),math.radians(q.yaw)
        y,z=y*math.cos(r)+z*math.sin(r),-y*math.sin(r)+z*math.cos(r)
        offset=(x*math.cos(w)-y*math.sin(w),x*math.sin(w)+y*math.cos(w),z)
        location=tuple(v-d for v,d in zip(q.pos,offset))
        a=spawn(actors,unreal.StaticMeshActor,location,q.key,"Woodland_013D/"+q.group,
                yaw=q.yaw,roll=q.roll,tags=("EBM_VISUAL="+q.key,"EBM_VISUAL_VERSION="+p.digest))
        a.set_actor_scale3d(vector(scale))
        far=7500 if q.group=="vegetation" else 4500 if q.group=="prop" else None
        mesh_component(a,meshes[q.mesh],materials[q.finish],"BlockAll" if q.block else "NoCollision",
                       q.group not in {"street","prop"},far)

    for q in p.signs:
        a=spawn(actors,unreal.TextRenderActor,q.pos,q.key,"Woodland_013D/Signs",yaw=q.yaw,
                tags=("EBM_VISUAL=sign."+q.key,))
        c=a.get_component_by_class(unreal.TextRenderComponent)
        c.set_text(q.text)
        c.set_world_size(q.font_cm)
        c.set_horizontal_alignment(unreal.HorizTextAligment.EHTA_CENTER)
        c.set_text_render_color(unreal.Color(242,237,217,255))
        c.set_editor_property("ld_max_draw_distance",3600)
        a.set_actor_enable_collision(False)

    lighting(actors)
    if len(actor_records(actors))!=len(base)+len(p.props)+len(p.signs)+3:
        raise RuntimeError("Visual actor count is inconsistent; don't use the incomplete preview")
    settings.set_editor_property("default_game_mode", mode)
    if not levels.save_current_level():
        raise RuntimeError(f"Cannot save visual map {target}")
    unreal.log(json.dumps({"level":target,"base":len(base),"meshes":len(p.props),
                           "signs":len(p.signs),"digest":p.digest,
                           "scope":"gameplay candidate" if gameplay else "visual preview"}))
    return target


if __name__=="__main__":
    generate()
