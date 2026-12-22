"""Private grand monument upgrade. Clones C (or B); never edits prior candidate."""
import json,os
from pathlib import Path
import unreal as u
E=u.get_editor_subsystem(u.EditorAssetSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
r=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert r.name==os.environ.get("EBM_MONUMENT_EXPECTED_PROJECT","RivercrestArcadeCandidate-20261222")
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
S=r/"Saved"
def load(p):return json.loads(p.read_text(encoding="utf-8-sig"))
prior=load(S/"MonumentBRepairReceipt.json")
final=load(S/"RivercrestFinalReceipt.json") if (S/"RivercrestFinalReceipt.json").exists() else prior
base=final.get("map") or final.get("world")
if not base or not base.endswith(("ArcadeMonumentB","ArcadeMonumentC")) or not E.does_asset_exist(base):
    base=prior["world"]
assert base.endswith(("ArcadeMonumentB","ArcadeMonumentC")) and E.does_asset_exist(base)
dest=base[:-1]+"E";assert not E.does_asset_exist(dest)
clone=E.duplicate_asset(base,dest);assert clone and E.save_loaded_asset(clone,False) and L.load_level(dest)
world=W.get_editor_world();assert world.get_path_name().split(".")[0]==dest
V=u.Vector
OX,OY,OZ=prior["site"]
tag=u.Name("EBM_FRANKIE_MONUMENT")
all=A.get_all_level_actors(); own=[o for o in all if o.actor_has_tag(tag)]
assert len(own)>20
existing=[o for o in all if o not in own and any(k in o.get_actor_label().lower() for k in ("coaster","ride","entrance","arcade","queue","fence","tree","rail","walkway","road","path"))]
def ground(x,y,z):
    h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z+2700),V(x,y,z-2200),u.Name("Pawn"),True,own,u.DrawDebugTrace.NONE,False)
    if not h:return None
    v=h.to_tuple()
    if v[7].z<.78 or not -1600<v[5].z<2400:return None
    return v[5].z
from collections import Counter
rejected=Counter()
site=None; surveyed_tiles=None
candidates=[(OX,OY)]+sorted(((x,y) for x in range(14500,22001,400) for y in range(55000,62001,400)),
                   key=lambda v:(v[0]-19380)**2+(v[1]-58550)**2)
bounds=[(o.get_actor_bounds(True),o.get_actor_label().lower()) for o in existing]
for X,Y in candidates:
    if not (X+376<19700 or X-850>25300 or Y-660>52550 or Y+660<48750):
        rejected["arcade footprint"]+=1;continue
    protected=False
    for (p,e),label in bounds:
        if max(e.x,e.y)>5200:continue
        is_floor=any(k in label for k in ("road","path","walkway","paver","deck","carriageway"))
        if is_floor and abs(p.x-X)<e.x+300 and abs(p.y-Y)<e.y+300:
            protected=True;break
        if e.z>=22 and not is_floor and abs(p.x-X)<e.x+470 and abs(p.y-Y)<e.y+540 and p.z+e.z>OZ-60 and p.z-e.z<OZ+1100:
            protected=True;break
    if protected:rejected["pedestal or support bounds"]+=1;continue
    from math import hypot
    gs=[ground(X+x,Y+y,OZ) for x,y in ((0,0),(-230,-230),(-230,230),(230,-230),(230,230),(-285,0),(285,0),(0,-285),(0,285))]
    if None in gs:rejected["pedestal no native ground"]+=1;continue
    if max(gs)-min(gs)>95:rejected["pedestal grade"]+=1;continue
    Z0=max(gs)+2.
    cache={}
    for i in range(9):
        for j in range(10):
            xx=X-850+i*136;yy=Y-660+j*132
            pts=((xx,yy),(xx+133,yy),(xx+133,yy+129),(xx,yy+129))
            zs=[]
            for xy in pts:
                if xy not in cache:cache[xy]=ground(*xy,Z0)
                zs.append(cache[xy])
            if None in zs or max(zs)-min(zs)>72:break
        else:continue
        break
    else:
        probes=((X-360,Y-535),(X-360,Y+535),(X-620,Y-580),(X-620,Y+580),(X-785,Y-580),(X-785,Y+580))
        if any(ground(xx,yy,Z0) is None for xx,yy in probes):
            rejected["furnishing support"]+=1;continue
        site=(X,Y,Z0,min(gs));surveyed_tiles=cache;break
    rejected["plaza tile support/grade"]+=1
u.log("EBM_GRAND_MONUMENT_SITE_SCAN "+json.dumps(dict(chosen=site,rejected=dict(rejected))))
assert site, ("No surveyed clear grand monument site",dict(rejected))
X,Y,Z,Low=site
folder="/Game/Generated/PrivateRivercrestMonument"
stone=E.load_asset(folder+"/M_DesignerHonedStone");gold=E.load_asset(folder+"/M_DesignerPolished24KGold")
tilemat=E.load_asset(folder+"/M_PrivatePlazaSandstone_B")
assert stone and gold and tilemat
circle=E.load_asset("/Engine/BasicShapes/Cylinder");cube=E.load_asset("/Engine/BasicShapes/Cube")
def spawn(cls,label,p,yaw=0.):
    o=A.spawn_actor_from_class(cls,V(*p),u.Rotator(yaw=yaw));assert o,label
    o.set_actor_label(label);o.set_folder_path("Rivercrest/Private Designer Monument/Grand")
    o.set_editor_property("tags",[tag]);return o
def mesh(label,asset,p,size,mat,solid):
    o=spawn(u.StaticMeshActor,label,p);c=o.get_component_by_class(u.StaticMeshComponent)
    c.set_static_mesh(asset);c.set_material(0,mat)
    c.set_editor_property("use_default_collision",False);c.set_collision_profile_name(u.Name("BlockAll" if solid else "NoCollision"))
    o.set_actor_scale3d(V(*(x/100. for x in size)));return o
# Surveyed paved surface, outside the arcade and independent of ride/road collision.
vertices=[];uv=[];tri=[]
for i in range(9):
    for j in range(10):
        a=X-850+i*136;b=Y-660+j*132
        pts=((a,b),(a+133,b),(a+133,b+129),(a,b+129))
        heights=[surveyed_tiles[(x,y)] for x,y in pts]
        assert None not in heights and max(heights)-min(heights)<=72,(a,b)
        k=len(vertices)
        vertices.extend(V(x-X,y-Y,h-Z+6.) for (x,y),h in zip(pts,heights))
        uv.extend(u.Vector2D(x/330.,y/330.) for x,y in pts)
        tri.extend((u.IntVector(k,k+1,k+2),u.IntVector(k,k+2,k+3)))
b=u.GeometryScriptSimpleMeshBuffers();dm=u.DynamicMesh()
for k,v in (("vertices",vertices),("triangles",tri),("uv0",uv),("normals",[V(0,0,1)]*len(vertices))):b.set_editor_property(k,v)
u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,b)
op=u.GeometryScriptCreateNewStaticMeshAssetOptions();op.set_editor_property("enable_collision",False)
op.set_editor_property("enable_recompute_normals",True)
pavepath=folder+"/SM_GrandMonumentE_Paving";assert not E.does_asset_exist(pavepath)
paving,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,pavepath,op)
assert paving and E.save_loaded_asset(paving,False)
surf=spawn(u.StaticMeshActor,"Grand monument terraced public plaza",(X,Y,Z));c=surf.get_component_by_class(u.StaticMeshComponent)
c.set_static_mesh(paving);c.set_material(0,tilemat);c.set_collision_profile_name(u.Name("NoCollision"))
# Monument is approximately 7.6m high above the plaza. Keep the inscription
# on a new column face well below the enlarged private portrait.
for name,diam,lo,hi in (("Grounded granite footing",574,Low-Z-15,25),("Granite terrace",480,25,59),("Granite podium",383,59,109),("Granite drum",299,109,184),("Granite neck",234,184,226)):
    mesh(name,circle,(X,Y,Z+(lo+hi)*.5),(diam,diam,hi-lo),stone,True)
for z,d in ((53,482),(106,385),(181,301)):
    mesh("Fine polished gold rim",circle,(X,Y,Z+z),(d,d,3.5),gold,False)
mesh("Dark granite inscription panel",cube,(X-154,Y,Z+144),(18,259,64),stone,False)

SCALE=3.12
groups={"planter":0,"bench":0,"lantern":0,"paving pool":0}
for o in own:
    lab=o.get_actor_label().lower();p=o.get_actor_location()
    if "inscription" in lab:
        o.set_actor_location(V(X-166,Y,Z+165),False,False)
        comp=o.get_component_by_class(u.TextRenderComponent)
        comp.set_world_size(22);continue
    if ("portrait" in lab or "gold surround" in lab or "raised gold" in lab) and o.get_component_by_class(u.StaticMeshComponent):
        target=V(X+(p.x-OX)*SCALE,Y+(p.y-OY)*SCALE,Z+274+(p.z-OZ-130)*SCALE)
        assert o.set_actor_location(target,False,False)
        o.set_actor_scale3d(o.get_actor_scale3d()*SCALE);continue
    group=next((k for k in groups if "plaza" in lab and k in lab or k=="paving pool" and k in lab),None)
    if group:
        count=groups[group];groups[group]+=1;side=-1 if count%2==0 else 1
        xx=X-360 if group=="planter" else X-620 if group=="bench" else X-785
        yy=Y+side*(580 if group!="planter" else 535)
        hh=ground(xx,yy,Z);assert hh is not None,(lab,xx,yy)
        o.set_actor_location(V(xx,yy,hh+(244 if group=="paving pool" else 2)),False,False);continue
    o.set_actor_hidden_in_game(True);o.set_actor_enable_collision(False)
for side in (-1,1):
    o=spawn(u.PointLight,"Grand portrait warm controlled wash",(X-250,Y+side*125,Z+420))
    c=o.get_component_by_class(u.PointLightComponent);c.set_cast_shadows(False)
    c.set_intensity_units(u.LightUnits.LUMENS);c.set_intensity(150000);c.set_attenuation_radius(600)
    c.set_light_color(u.LinearColor(1.,.86,.66,1.))
assert L.save_current_level()
info=dict(map=dest,world=dest,source=base,site=[X,Y,Z],arcade=[22500,50650],approx_height_m=7.3,
    camera=[X-1040,Y-235,Z+230,13,13,0],private_monument=True,plaza_tiles=90,vertical_clearance_surveyed=True,site_rejections=dict(rejected))
(S/"RivercrestGrandReceipt.json").write_text(json.dumps(info,indent=2),encoding="utf-8")
u.log("EBM_RIVERCREST_GRAND_MONUMENT_SAVED")


