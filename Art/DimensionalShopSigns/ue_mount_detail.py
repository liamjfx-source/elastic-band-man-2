import unreal, json, os, pathlib, math
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"])
target=os.environ["EBM_SIGN_MAP"]
survey=json.loads((stage/"NativeSignSurvey.json").read_text())
assert unreal.EditorLoadingAndSavingUtils.load_map(target)
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
def v(a):return [a.x,a.y,a.z]
def rec(a):
    o,e=a.get_actor_bounds(False,False)
    return {"label":a.get_actor_label(),"class":a.get_class().get_name(),"origin":v(o),"extent":v(e),"rotation":[a.get_actor_rotation().pitch,a.get_actor_rotation().yaw,a.get_actor_rotation().roll],"location":v(a.get_actor_location())}
actors=[rec(a) for a in sub.get_all_level_actors() if isinstance(a,unreal.StaticMeshActor)]
labels=["shop","South Link | Store front sign","Larch Bakery sign","Riverside Coffee original storefront name","North Ridge Outfitters sign","Matterhorn View Inn sign","Hire shop sign","High Ridge Ski Lodge doorway header","Cedar Tea House | Tea house plaque","Stonewatch Inn | Inn sign","Meadow Golf Clubhouse doorway header","Rivercrest Arcade marquee"]
results=[]
for site,label in zip(survey["sites"],labels):
    signs=[x for x in site["sign_candidates"] if x["label"]==label]
    assert len(signs)==1,(site["id"],label,len(signs))
    sign=signs[0]
    x,y,z=sign["loc"]; yaw=math.radians(sign["rot"][1])
    normal=(math.cos(yaw),math.sin(yaw))
    near=[]
    for a in actors:
        ox,oy,oz=a["origin"]; ex,ey,ez=a["extent"]
        if abs(x-ox)<=ex+250 and abs(y-oy)<=ey+250 and abs(z-oz)<=ez+450:
            if all(val>0 for val in [ex,ey,ez]) and max(ex,ey,ez)<15000:near.append(a)
    # Ground below the actual sign location, offset outwards from the facade.
    traces=[]
    for dist in (35,75,120):
        px=x+normal[0]*dist; py=y+normal[1]*dist
        hit=unreal.SystemLibrary.line_trace_single(world,unreal.Vector(px,py,z-20),unreal.Vector(px,py,z-550),unreal.TraceTypeQuery.TRACE_TYPE_QUERY1,False,[],unreal.DrawDebugTrace.NONE,True)
        if hit:
            traces.append(str(hit))
    results.append({"id":site["id"],"sign":sign,"near":near,"floor_traces":traces})
(stage/"NativeSignMountDetail.json").write_text(json.dumps(results,indent=2))
unreal.log("EBM_SIGN_MOUNT_DETAIL_OK "+str(len(results)))
