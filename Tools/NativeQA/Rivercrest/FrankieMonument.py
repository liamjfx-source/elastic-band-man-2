"""Private UE authoring module; import and call place(world, png=None)."""
import json, os
from pathlib import Path

SITE=(19300,57200)
def place(world,png=None):
    import unreal as u
    E=u.get_editor_subsystem(u.EditorAssetSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem)
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    assert root.name==os.environ.get("EBM_MONUMENT_EXPECTED_PROJECT","RivercrestArcadeCandidate-20261222") and world.get_path_name().startswith("/Game/Maps/")
    assert "Rivercrest" in world.get_path_name()
    X,Y=SITE
    assert not (19700<X<25300 and 48750<Y<52550)
    V=u.Vector
    hits=[]
    for dx,dy in ((0,0),(-65,-120),(65,-120),(-65,120),(65,120)):
        hit=u.SystemLibrary.line_trace_single_by_profile(world,V(X+dx,Y+dy,16000),V(X+dx,Y+dy,-1400),
              u.Name("Pawn"),True,[],u.DrawDebugTrace.NONE,True)
        assert hit and hit.to_tuple()[7].z>.8,(dx,dy)
        hits.append(hit.to_tuple()[5].z)
    assert max(hits)-min(hits)<42,hits
    Z=max(hits)+1
    existing=A.get_all_level_actors()
    assert not any(q.actor_has_tag(u.Name("EBM_FRANKIE_MONUMENT")) for q in existing)
    for q in existing:
        lab=q.get_actor_label().lower()
        if not any(k in lab for k in ("ride","coaster","queue","arcade","entrance","path","paver","road")):continue
        p,ext=q.get_actor_bounds(True)
        if max(ext.x,ext.y)>4000 or ext.z<8:continue
        assert abs(p.x-X)>ext.x+105 or abs(p.y-Y)>ext.y+155 or abs(p.z-(Z+150))>ext.z+150,(lab,p)
    folder="/Game/Generated/PrivateRivercrestMonument"
    E.make_directory(folder)
    tools=u.AssetToolsHelpers.get_asset_tools(); lib=u.MaterialEditingLibrary
    path=Path(png).expanduser().resolve() if png else None
    t=None
    if path:
        assert path.is_file() and path.suffix.lower()==".png" and path.stat().st_size<20*1024*1024
        task=u.AssetImportTask()
        for k,v in dict(filename=str(path),destination_path=folder,destination_name="T_PrivateDesignerRelief",
                automated=True,replace_existing=False,save=True).items():task.set_editor_property(k,v)
        assert not E.does_asset_exist(folder+"/T_PrivateDesignerRelief")
        tools.import_asset_tasks([task])
        result=task.get_editor_property("imported_object_paths")
        assert len(result)==1
        t=E.load_asset(result[0]);assert isinstance(t,u.Texture2D)
    def material(name,col,rough,metal,image=None):
        result=E.load_asset(folder+"/"+name) if E.does_asset_exist(folder+"/"+name) else None
        if result:
            assert not image
            return result
        m=tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew());assert m
        if image:
            c=lib.create_material_expression(m,u.MaterialExpressionTextureSample,-395,-80)
            c.set_editor_property("texture",image)
            tone=lib.create_material_expression(m,u.MaterialExpressionConstant3Vector,-410,10)
            tone.set_editor_property("constant",u.LinearColor(1.,.87,.42,1.))
            multiply=lib.create_material_expression(m,u.MaterialExpressionMultiply,-210,-80)
            assert lib.connect_material_expressions(c,"RGB",multiply,"A")
            assert lib.connect_material_expressions(tone,"",multiply,"B")
            c=multiply;out=""
        else:
            c=lib.create_material_expression(m,u.MaterialExpressionConstant3Vector,-395,-80)
            c.set_editor_property("constant",u.LinearColor(*col,1));out=""
        assert lib.connect_material_property(c,out,u.MaterialProperty.MP_BASE_COLOR)
        for value,prop,y in ((rough,u.MaterialProperty.MP_ROUGHNESS,80),(metal,u.MaterialProperty.MP_METALLIC,200)):
            c=lib.create_material_expression(m,u.MaterialExpressionConstant,-395,y)
            c.set_editor_property("r",value)
            assert lib.connect_material_property(c,"",prop)
        assert E.save_loaded_asset(m,False)
        return m
    stone=material("M_DesignerHonedStone",(.035,.038,.044),.54,0.)
    bronze=material("M_DesignerPolished24KGold",(.94,.63,.18),.18,.92)
    inset=material("M_DesignerPortraitPrivate",(0,0,0),.25,.64,t) if t else bronze
    cube=E.load_asset("/Engine/BasicShapes/Cube");plane=E.load_asset("/Engine/BasicShapes/Plane")
    def spawn(cls,label,pos,rot=u.Rotator()):
        o=A.spawn_actor_from_class(cls,V(*pos),rot);assert o,label
        o.set_actor_label(label);o.set_folder_path("Rivercrest/Private Designer Monument")
        o.set_editor_property("tags",[u.Name("EBM_FRANKIE_MONUMENT")]);return o
    def piece(label,pos,dim,mat,solid=False,mesh=cube,pitch=0):
        o=spawn(u.StaticMeshActor,label,pos,u.Rotator(pitch=pitch))
        c=o.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(mesh);c.set_material(0,mat)
        c.set_editor_property("use_default_collision",False);c.set_collision_profile_name(u.Name("BlockAll" if solid else "NoCollision"))
        o.set_actor_scale3d(V(*(x/100 for x in dim)))
    # Faces west toward visitors; no collision on portrait leaves/frame.
    piece("Frankie monument stone footing",(X,Y,(Z+min(hits)-8+16)*.5),(124,224,Z-min(hits)+24),stone,True)
    piece("Frankie monument honed plinth",(X,Y,Z+74),(95,170,116),stone,True)
    piece("Frankie monument polished gold surround",(X-13,Y,Z+197),(44,151,152),bronze,True)
    if t:
        if os.environ.get("EBM_MONUMENT_RELIEF")=="1":
            import runpy
            helper=runpy.run_path(str(Path(__file__).with_name("FrankieOptionalRelief.py")))
            relief=helper["build"](u,E,folder)
            piece("Frankie monument private shallow portrait relief",(X-36,Y,Z+201),(100,100,100),inset,False,relief)
        else:
            piece("Frankie monument private portrait",(X-36,Y,Z+201),(130,130,1),inset,False,plane,90)
    for dy in (-70,70):
        piece("Frankie monument raised gold stile",(X-38,Y+dy,Z+201),(8,8,140),bronze)
    for dz in (-69,69):
        piece("Frankie monument raised gold edge",(X-38,Y,Z+201+dz),(8,137,8),bronze)
    text=spawn(u.TextRenderActor,"Frankie monument gold inscription",(X-49,Y,Z+119),u.Rotator(yaw=180))
    c=text.get_component_by_class(u.TextRenderComponent)
    private_name=os.environ.get("EBM_MONUMENT_PRIVATE_NAME","").strip()
    private_year=os.environ.get("EBM_MONUMENT_PRIVATE_YEAR","").strip()
    assert len(private_name)<65 and len(private_year)<10 and all(ch.isprintable() for ch in private_name+private_year)
    inscription="\n".join(x for x in (private_name or "FRANKIE",private_year,"DESIGNER OF ELASTIC BAND MAN") if x)
    c.set_text(inscription);c.set_world_size(10)
    c.set_text_render_color(u.Color(255,212,102,255))
    align=getattr(u.HorizTextAligment,"CENTER",None) or getattr(u.HorizTextAligment,"EHTA_CENTER",None)
    if align is not None:c.set_horizontal_alignment(align)
    for dy in (-66,66):
        piece("Frankie monument recessed lamp housing",(X-53,Y+dy,Z+17),(16,20,14),bronze)
        o=spawn(u.PointLight,"Frankie monument warm wash",(X-77,Y+dy,Z+69))
        light=o.get_component_by_class(u.PointLightComponent)
        light.set_cast_shadows(False);light.set_intensity_units(u.LightUnits.LUMENS)
        light.set_intensity(45000);light.set_attenuation_radius(255);light.set_light_color(u.LinearColor(1,.86,.63,1))
    # Plaza uses actual terrain at every corner; its walkable collision stays
    # with the existing Rivercrest ground. No props in the central walking strip.
    def ground(px,py):
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(px,py,Z+160),V(px,py,Z-270),
            u.Name("Pawn"),True,[],u.DrawDebugTrace.NONE,True)
        assert h and h.to_tuple()[7].z>.69,("plaza support",px,py)
        return h.to_tuple()[5].z
    slabs=[]
    for j in range(6):
        for i in range(5):
            x=18575+128*i+(26 if j%2 else 0); y=56800+132*j
            slabs.append((x,y,126,130))
    # Short, 285 cm clear spur toward the existing park entrance approach.
    for i in range(9):
        slabs.append((18875+i*19,57596+i*94,285,92))
    origin=V(X,Y,Z); vertices=[]; uv=[]; indices=[]
    for x,y,dx,dy in slabs:
        corners=[(x+xx*dx*.5,y+yy*dy*.5) for xx,yy in ((-1,-1),(1,-1),(1,1),(-1,1))]
        heights=[ground(a,b) for a,b in corners]
        assert max(heights)-min(heights)<60,("plaza tile grade",x,y,heights)
        idx=len(vertices)
        vertices.extend(V(a-X,b-Y,z-Z+2.2) for (a,b),z in zip(corners,heights))
        uv.extend(u.Vector2D(a/195.,b/195.) for a,b in corners)
        indices.extend((u.IntVector(idx,idx+1,idx+2),u.IntVector(idx,idx+2,idx+3)))
    paver_mat=E.load_asset("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_Sidewalk")
    assert isinstance(paver_mat,u.MaterialInterface)
    pbuf=u.GeometryScriptSimpleMeshBuffers(); dynamic=u.DynamicMesh()
    for key,values in (("vertices",vertices),("triangles",indices),("uv0",uv),("normals",[V(0,0,1)]*len(vertices))):
        pbuf.set_editor_property(key,values)
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic,pbuf)
    opts=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    opts.set_editor_property("enable_collision",False)
    opts.set_editor_property("enable_recompute_normals",True)
    tile_path=folder+"/SM_PrivateDesignerPlaza"
    assert not E.does_asset_exist(tile_path)
    tile,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic,tile_path,opts)
    assert tile and E.save_loaded_asset(tile,False)
    pave=spawn(u.StaticMeshActor,"Frankie pedestrian plaza and entrance spur",(X,Y,Z))
    pc=pave.get_component_by_class(u.StaticMeshComponent)
    pc.set_static_mesh(tile);pc.set_material(0,paver_mat);pc.set_collision_profile_name(u.Name("NoCollision"))
    mk="/Game/NeighborhoodMarketRealistic/Meshes/SM_Supermarket_"
    def vendor(label,asset,x,y,height,yaw=0):
        z=ground(x,y)
        m=E.load_asset(mk+asset);assert isinstance(m,u.StaticMesh)
        b=m.get_bounding_box(); sc=height/(b.max.z-b.min.z)
        assert .07<sc<8.
        import math
        theta=math.radians(yaw);dx=(b.min.x+b.max.x)*.5*sc;dy=(b.min.y+b.max.y)*.5*sc
        o=spawn(u.StaticMeshActor,label,(x-dx*math.cos(theta)+dy*math.sin(theta),
            y-dx*math.sin(theta)-dy*math.cos(theta),z-sc*b.min.z+2),u.Rotator(yaw=yaw))
        c=o.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(m)
        c.set_editor_property("use_default_collision",False);c.set_collision_profile_name(u.Name("NoCollision"))
        o.set_actor_scale3d(V(sc,sc,sc))
        return z
    violet=material("M_DesignerFlowerViolet",(.26,.054,.48),.74,0.)
    pink=material("M_DesignerFlowerRose",(.64,.12,.32),.71,0.)
    sphere=E.load_asset("/Engine/BasicShapes/Sphere")
    for side in (-1,1):
        y=Y+side*310
        vendor("Frankie plaza planter","Planter_A",19170,y,65)
        vendor("Frankie plaza bench","Bench_A",18807,Y+side*362,82,yaw=0 if side<0 else 180)
        pz=ground(19142,y)
        for i,(dx,dy,dz) in enumerate(((-12,-22,63),(7,-9,66),(-5,-2,64),(14,9,68),(-13,18,67),(6,26,68))):
            piece("Plaza flowering accent",(19142+dx,y+dy,pz+dz),(13,14,11),pink if i%3 else violet,mesh=sphere)
        lamp_y=Y+side*428
        h=vendor("Frankie plaza lantern","StreetLamp_A",18645,lamp_y,285)
        o=spawn(u.PointLight,"Warm pedestrian paving pool",(18645,lamp_y,h+244))
        c=o.get_component_by_class(u.PointLightComponent)
        c.set_cast_shadows(False);c.set_intensity_units(u.LightUnits.LUMENS)
        c.set_intensity(85000);c.set_attenuation_radius(440);c.set_light_color(u.LinearColor(1.,.83,.62,1.))
    glow=E.load_asset("/Game/NeighborhoodMarketRealistic/Materials/MI_Supermarket_NeonAmber") or bronze
    for h in (34,107):
        piece("Frankie inset warm plinth strip",(X-49,Y,Z+h),(2.8,140,2.5),glow)
    return dict(world=world.get_path_name().split(".")[0],site=[X,Y,Z],portrait_private=bool(t),
        inscribed=True,plaza_tiles=len(slabs),camera=[X-680,Y-100,Z+175,-2,8,0],runtime_visual_verified=False)

if __name__=="__main__":
    import unreal as u
    L=u.get_editor_subsystem(u.LevelEditorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    E=u.get_editor_subsystem(u.EditorAssetSubsystem)
    assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
    source=os.environ["EBM_MONUMENT_SOURCE"]; dest=os.environ["EBM_MONUMENT_DEST"]
    assert source!=dest and E.does_asset_exist(source) and not E.does_asset_exist(dest)
    E.make_directory(dest.rsplit("/",1)[0]); dup=E.duplicate_asset(source,dest)
    assert dup and E.save_loaded_asset(dup,False) and L.load_level(dest)
    report=place(W.get_editor_world(),os.environ.get("EBM_MONUMENT_PNG"))
    assert report["world"]==dest and L.save_current_level()
    Path(__file__).with_name("MonumentNativeReceipt.json").write_text(json.dumps(report,indent=2),encoding="utf-8")




