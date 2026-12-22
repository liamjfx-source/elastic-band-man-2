"""Private High Ridge continuous snowpark overlay. Standalone --check."""
from pathlib import Path
import hashlib,json,math,os,sys
OLD=Path.home()/"Documents/ChatGPT/Eb2/FabSample-013F/RoofPilotV2/Saved"
sys.path.insert(0,str(OLD))
import northern_reach_plan as n
X0,X1,Y0,Y1=-3400,600,63000,69000
D=100; CENTER=-1740
def ss(t):
    t=max(0.,min(1.,t)); return t*t*(3.-2.*t)
def pulse(x,c,w):
    return .5+.5*math.cos(math.pi*(x-c)/w) if abs(x-c)<w else 0.
def art_z(x,y,base,cbase):
    dx=abs(x-CENTER)
    length=ss((y-Y0)/1150)*ss((Y1-y)/1150)
    # Shared ground/halfpipe surface. The floor rises slightly enough to clear
    # the original sloped hillside; parabolic side transitions never step.
    cross=ss((1410-dx)/860)
    basin=cbase+72+125*(min(max((dx-140)/760.,0.),1.)**2)
    z=base+length*cross*(max(basin,base+11.)-base)
    # East off-piste rollers and banked bypass are part of the same mesh so
    # footprint/collision heights agree. All features taper into the ground.
    if x>CENTER+1040:
        xx=x-(CENTER+1500)
        lane=max(0,1-(xx/460)**2)
        z+=length*lane*(80*pulse(y,67450,630)+60*pulse(y,65950,570)+99*pulse(y,64700,750))
        z+=length*38*pulse(x,CENTER+1910,215)*(.5+.5*math.sin(y*.0016))
    if x<CENTER-1080:
        z+=length*42*pulse(x,CENTER-1310,255)*(pulse(y,66500,520)+pulse(y,65500,460))
    # Ground overlap along border removes the abrupt floating ribbon edge.
    border=ss(min(x-X0,X1-x,y-Y0,Y1-y)/240)
    return base+(z-base)*border+4*border-4*(1-border)
def quality(sample):
    rows=[[art_z(x,y,sample(x,y),sample(CENTER,y)) for x in range(X0,X1+1,D)] for y in range(Y0,Y1+1,D)]
    assert len(rows)==61 and len(rows[0])==41
    ax=max(abs(b-a)/D for row in rows for a,b in zip(row,row[1:]))
    ay=max(abs(b-a)/D for a,b in zip(rows,rows[1:]) for a,b in zip(a,b))
    assert ax<1.35 and ay<.78,(ax,ay)
    mid=round((CENTER-X0)/D)
    assert rows[47][mid]-rows[10][mid]>115
    return rows,dict(max_cross_grade=round(ax,3),max_downhill_grade=round(ay,3),
        pipe_sample_drop_cm=round(rows[47][mid]-rows[10][mid]),native_collision_expected=True)
if "--check" in sys.argv:
    _,metrics=quality(n.height);print(json.dumps(metrics))
else:
    import unreal as u
    E=u.get_editor_subsystem(u.EditorAssetSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem)
    L=u.get_editor_subsystem(u.LevelEditorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    assert root.name==os.environ.get("EBM_SNOWPARK_PROJECT","RivercrestArcadeCandidate-20261222")
    assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
    source=os.environ.get("EBM_SNOWPARK_SOURCE")
    if not source:
        for pattern in ("*Ten*Piste*Receipt.json","*Nine*Piste*Receipt.json","*Ten*Run*Receipt.json"):
            for p in (root/"Saved").glob(pattern):
                doc=json.loads(p.read_text(encoding="utf-8-sig"))
                source=doc.get("map") or doc.get("world")
                if source and E.does_asset_exist(source):break
            if source:break
    assert source and E.does_asset_exist(source) and source.startswith("/Game/Maps/WoodlandScenery/"),source
    target=os.environ.get("EBM_SNOWPARK_DEST") or (source.rsplit("/",1)[0]+"/RidgeSnowPark01")
    assert source!=target and not E.does_asset_exist(target)
    cloned=E.duplicate_asset(source,target);assert cloned and E.save_loaded_asset(cloned,False) and L.load_level(target)
    world=W.get_editor_world();assert world.get_path_name().split(".")[0]==target
    V=u.Vector
    def trace(x,y):
        guess=n.height(x,y)
        hit=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,guess+420),V(x,y,guess-310),
            u.Name("Pawn"),True,[],u.DrawDebugTrace.NONE,True)
        assert hit and hit.to_tuple()[7].z>.64,(x,y,guess)
        z=hit.to_tuple()[5].z
        assert abs(z-guess)<135,(x,y,z,guess)
        return z
    # Native probe every 400 cm, then bilinear terrain sampling with exact
    # measurements. Recheck center against more traces before authoring.
    G=400
    sample={(x,y):trace(x,y) for y in range(Y0,Y1+1,G) for x in range(X0,X1+1,G)}
    def native(x,y):
        a=max(X0,min(X1-G,X0+math.floor((x-X0)/G)*G));b=max(Y0,min(Y1-G,Y0+math.floor((y-Y0)/G)*G))
        tx=(x-a)/G;ty=(y-b)/G
        return (1-ty)*(sample[a,b]*(1-tx)+sample[a+G,b]*tx)+ty*(sample[a,b+G]*(1-tx)+sample[a+G,b+G]*tx)
    deviations=[abs(trace(CENTER,y)-native(CENTER,y)) for y in range(Y0+200,Y1,400)]
    assert max(deviations)<48,deviations
    rows,metrics=quality(native)
    start=(CENTER,Y1-500);finish=(CENTER,Y0+500)
    assert all(not (X0<o.get_actor_location().x<X1 and Y0<o.get_actor_location().y<Y1)
               for o in A.get_all_level_actors() if any(k in o.get_actor_label().lower() for k in ("lift station","ski lift base","ski lift tower","alpine chalet","piste surface")))
    folder="/Game/Generated/HighRidgeSnowPark";E.make_directory(folder)
    mpath="/Game/Generated/EastReaches/AlpineWinter/Tracks/M_AlpinePackedSnow"
    mat=E.load_asset(mpath)
    assert isinstance(mat,u.MaterialInterface),mpath
    def surface(label,asset,org,verts,faces):
        buf=u.GeometryScriptSimpleMeshBuffers();dm=u.DynamicMesh()
        for k,v in (("vertices",[V(*q) for q in verts]),("triangles",[u.IntVector(*q) for q in faces]),
          ("uv0",[u.Vector2D((q[0]+org[0])/435.,(q[1]+org[1])/435.) for q in verts])):
            buf.set_editor_property(k,v)
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buf);assert dm.get_triangle_count()==len(faces)
        op=u.GeometryScriptCreateNewStaticMeshAssetOptions()
        op.set_editor_property("enable_collision",True)
        op.set_editor_property("collision_mode",u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
        op.set_editor_property("enable_recompute_normals",True)
        op.set_editor_property("enable_recompute_tangents",True)
        assert not E.does_asset_exist(folder+"/"+asset)
        mesh,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,folder+"/"+asset,op)
        assert mesh and E.save_loaded_asset(mesh,False)
        o=A.spawn_actor_from_class(u.StaticMeshActor,V(*org));assert o
        o.set_actor_label(label);o.set_folder_path("High Ridge/Snow Park")
        o.set_editor_property("tags",[u.Name("EBM_ALPINE_LONG_PISTE"),u.Name("EBM_HIGH_RIDGE_SNOWPARK")])
        c=o.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(mesh);c.set_material(0,mat)
        c.set_editor_property("use_default_collision",False);c.set_collision_profile_name(u.Name("BlockAll"))
        return o
    cols=len(rows[0]);verts=[(i*D,j*D,h) for j,row in enumerate(rows) for i,h in enumerate(row)]
    faces=[]
    for j in range(len(rows)-1):
        for i in range(cols-1):
            k=j*cols+i;faces.extend(((k,k+1,k+cols),(k+1,k+cols+1,k+cols)))
    park=surface("High Ridge | Halfpipe, banks and powder rollers","SM_HighRidgeSnowPark01",(X0,Y0,0),verts,faces)
    # Existing lower piste is centered near x=-4500/y64000; a bank passage
    # overlaps its eastern edge, then joins the lower west entry/rejoin.
    v=[];f=[]
    for i in range(14):
        x=-4420+i*80.; y=63900-i*7.
        for dy in (-235,235):
            z=trace(x,y+dy)
            v.append((x+4420,y+dy-63900,z+7 if i<13 else z+3))
        if i:
            k=(i-1)*2;f.extend(((k,k+2,k+1),(k+1,k+2,k+3)))
    surface("High Ridge | Piste return connector","SM_HighRidgeSnowLink01",(-4420,63900,0),v,f)
    def sign(label,text,x,y,yaw,colour):
        z=trace(x,y)
        o=A.spawn_actor_from_class(u.TextRenderActor,V(x,y,z+183),u.Rotator(yaw=yaw))
        assert o;o.set_actor_label(label);o.set_folder_path("High Ridge/Snow Park")
        c=o.get_component_by_class(u.TextRenderComponent);c.set_text(text);c.set_world_size(42);c.set_text_render_color(u.Color(*colour,255))
        # Text only placed on shoulders, deliberately outside slide lanes.
    sign("Snow Park | Return board","SNOW PARK  /  HALFPIPE", -3250,64100,180,(247,237,198))
    sign("Snow Park | Top board","HALFPIPE   |   BYPASS EAST", -3260,68240,90,(247,237,198))
    sign("Snow Park | Powder board","POWDER ROLLERS", -50,67500,90,(178,226,250))
    assert L.save_current_level()
    data=dict(map=target,source=source,site_bounds=[X0,Y0,X1,Y1],triangles=len(faces),
        checks=metrics,native_preflight_max_error_cm=max(deviations),
        top=[*start,art_z(*start,native(*start),native(CENTER,start[1]))+110,-8,-90,0],
        finish=list(finish),connector_at=[-4420,63900],runtime_ski_descent_pending=True)
    (root/"Saved/HighRidgeSnowParkReceipt.json").write_text(json.dumps(data,indent=2),encoding="utf-8")
    u.log("EBM_HIGH_RIDGE_SNOW_PARK_SAVED")

