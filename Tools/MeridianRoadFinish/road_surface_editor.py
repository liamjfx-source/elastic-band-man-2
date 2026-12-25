"""E01 smart-road dressing: candidate-level material override only.
Existing local asphalt textures required; no vendor asset redistribution.
"""
import unreal as u
CITY="/Game/Generated/Meridian/EastReachesM02"
ROOT="/Game/Generated/Meridian/ExteriorRoadE01"
TEX="/Game/NeighborhoodMarketRealistic/Textures/T_Supermarket_Asphalt_"
OLD=CITY+"/Materials/M_Meridian_Asphalt.M_Meridian_Asphalt"
EXPECTED={"Road":24,"Cycle":1}

def make_surface(E,label,tint,rough):
    assert not E.does_asset_exist(ROOT+"/"+label)
    color=E.load_asset(TEX+"D.T_Supermarket_Asphalt_D")
    normal=E.load_asset(TEX+"N_DX.T_Supermarket_Asphalt_N_DX")
    assert isinstance(color,u.Texture2D) and isinstance(normal,u.Texture2D)
    lib=u.MaterialEditingLibrary
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset(label,ROOT,u.Material,u.MaterialFactoryNew())
    assert mat
    def node(cls,x,y):
        n=lib.create_material_expression(mat,cls,x,y)
        assert n
        return n
    def link(a,port,b,pin):
        assert lib.connect_material_expressions(a,port,b,pin),pin
    def output(a,pin,prop):
        assert lib.connect_material_property(a,pin,prop),prop
    def constant(value,x,y):
        n=node(u.MaterialExpressionConstant,x,y)
        n.set_editor_property("r",value)
        return n
    # Metric world UVs give continuous aggregate across road cells and seams.
    wp=node(u.MaterialExpressionWorldPosition,-1300,100)
    xy=node(u.MaterialExpressionComponentMask,-1060,100)
    for channel,on in (("r",True),("g",True),("b",False),("a",False)):
        xy.set_editor_property(channel,on)
    link(wp,"",xy,"Input")
    uv=node(u.MaterialExpressionMultiply,-850,100)
    link(xy,"",uv,"A")
    link(constant(.0025,-1040,260),"",uv,"B")
    def sample(texture,sampler,y):
        s=node(u.MaterialExpressionTextureSample,-600,y)
        s.set_editor_property("texture",texture)
        s.set_editor_property("sampler_type",sampler)
        link(uv,"",s,"Coordinates")
        return s
    col=sample(color,u.MaterialSamplerType.SAMPLERTYPE_COLOR,-150)
    nrm=sample(normal,u.MaterialSamplerType.SAMPLERTYPE_NORMAL,280)
    tone=node(u.MaterialExpressionConstant3Vector,-580,-410)
    tone.set_editor_property("constant",u.LinearColor(*tint,1.))
    out=node(u.MaterialExpressionMultiply,-280,-100)
    link(col,"RGB",out,"A")
    link(tone,"",out,"B")
    output(out,"",u.MaterialProperty.MP_BASE_COLOR)
    output(nrm,"RGB",u.MaterialProperty.MP_NORMAL)
    output(constant(rough,-270,200),"",u.MaterialProperty.MP_ROUGHNESS)
    output(constant(0.,-270,400),"",u.MaterialProperty.MP_METALLIC)
    lib.layout_material_expressions(mat)
    lib.recompile_material(mat)
    assert E.save_loaded_asset(mat,False)
    return mat

def get_surfaces(actors):
    result={"Road":[],"Cycle":[]}
    for a in actors:
        tags={str(t) for t in a.get_editor_property("tags")}
        if "EBM_MERIDIAN_2526" not in tags:
            continue
        for kind in result:
            if "EBM_MERIDIAN_"+kind.upper() not in tags:
                continue
            part=a.get_component_by_class(u.StaticMeshComponent)
            assert part is not None
            mesh=part.get_editor_property("static_mesh")
            assert mesh and mesh.get_path_name().startswith(CITY+"/"+kind+"/SM_")
            assert part.get_num_materials()==1
            old=part.get_material(0)
            assert old and old.get_path_name()==OLD,a.get_actor_label()
            result[kind].append((a,part,mesh))
    assert {k:len(v) for k,v in result.items()}==EXPECTED
    return result

def apply_to_candidate(exact_candidate):
    E=u.get_editor_subsystem(u.EditorAssetSubsystem)
    L=u.get_editor_subsystem(u.LevelEditorSubsystem)
    A=u.get_editor_subsystem(u.EditorActorSubsystem)
    W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    assert exact_candidate.startswith("/Game/Maps/WoodlandScenery/")
    assert exact_candidate.endswith("_E1")
    assert not W.get_game_world()
    assert W.get_editor_world().get_path_name().split(".")[0]==exact_candidate
    actors=A.get_all_level_actors()
    surfaces=get_surfaces(actors)
    assert not E.does_asset_exist(ROOT+"/M_MeridianSmartAsphalt")
    assert not E.does_asset_exist(ROOT+"/M_MeridianCycleAsphalt")
    materials={
        "Road":make_surface(E,"M_MeridianSmartAsphalt",(.78,.82,.88),.56),
        "Cycle":make_surface(E,"M_MeridianCycleAsphalt",(.50,.83,.88),.69)}
    for kind,items in surfaces.items():
        for a,part,mesh in items:
            old_profile=part.get_collision_profile_name()
            part.set_material(0,materials[kind])
            assert part.get_editor_property("static_mesh")==mesh
            assert part.get_collision_profile_name()==old_profile
            assert part.get_material(0)==materials[kind]
    assert len(A.get_all_level_actors())==len(actors)
    assert L.save_current_level()
    u.log("EBM_MERIDIAN_E1_SURFACE road=24 cycle=1 geometry=unchanged collision=unchanged")
