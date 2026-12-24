"""Private additive Grand F finishing pass, no changes to E."""
import json,os
from pathlib import Path
import unreal as u
E=u.get_editor_subsystem(u.EditorAssetSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem)
W=u.get_editor_subsystem(u.UnrealEditorSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem)
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.name==os.environ.get("EBM_MONUMENT_EXPECTED_PROJECT","RivercrestArcadeCandidate-20261222")
S=root/"Saved";r=json.loads((S/"RivercrestGrandReceipt.json").read_text(encoding="utf-8-sig"))
base=r["map"];assert base.endswith("ArcadeMonumentE") and r["private_monument"]
out=base[:-1]+"F";assert not E.does_asset_exist(out)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
asset=E.duplicate_asset(base,out);assert asset and E.save_loaded_asset(asset,False) and L.load_level(out)
assert W.get_editor_world().get_path_name().split(".")[0]==out
T=u.Name("EBM_FRANKIE_MONUMENT");V=u.Vector
nodes=[o for o in A.get_all_level_actors() if o.actor_has_tag(T)]
found=[o for o in nodes if "gold surround" in o.get_actor_label().lower()]
[frame]=found
[neck]=[o for o in nodes if o.get_actor_label()=="Granite neck"]
p,ex=frame.get_actor_bounds(True);q,ey=neck.get_actor_bounds(True);low=q.z+ey.z;high=p.z-ex.z
assert 1.<high-low<110.,(low,high,p,ex)
folder="/Game/Generated/PrivateRivercrestMonument/"
assets=[E.load_asset(x) for x in ("/Engine/BasicShapes/Cube","/Engine/BasicShapes/Sphere",
    folder+"M_DesignerHonedStone",folder+"M_DesignerPolished24KGold",folder+"M_DesignerFlowerViolet",folder+"M_DesignerFlowerRose")]
assert all(assets),assets
cube,sphere,stone,gold,violet,pink=assets
def emit(label,pos,size,mat,solid=False,mesh=None):
    a=A.spawn_actor_from_class(u.StaticMeshActor,V(*pos));assert a
    a.set_actor_label(label);a.set_folder_path("Rivercrest/Private Designer Monument/Grand Finishing")
    a.set_editor_property("tags",[T])
    c=a.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(mesh or cube)
    c.set_editor_property("use_default_collision",False);c.set_collision_profile_name(u.Name("BlockAll" if solid else "NoCollision"))
    c.set_material(0,mat);a.set_actor_scale3d(V(*(k/100. for k in size)));return a,c
z=(low+high)*.5
cap,collision=emit("Grand monument continuous granite support",(p.x,p.y,z),(max(218.,ex.x*2+9),ex.y*1.8,high-low+7),stone,True)
pt,ext=cap.get_actor_bounds(True)
assert pt.z-ext.z<low and pt.z+ext.z>high and str(collision.get_collision_profile_name())=="BlockAll"
emit("Gold accent across structural cap",(p.x-ex.x-42,p.y,high-5),(6,ex.y*1.66,3.5),gold)
leaf=E.load_asset("/Game/Scene_QuarrySlate/Assets/MS/3D_Plants/Tun_Nor_Bush_EuropeanSpindle_Set_01/SM_Tun_Nor_Bush_EuropeanSpindle_Set_01_A")
planters=[o for o in nodes if o.get_actor_label()=="Frankie plaza planter"]
assert len(planters)==2
for o in planters:
    b,e=o.get_actor_bounds(False)
    if isinstance(leaf,u.StaticMesh):
        bb=leaf.get_bounding_box(); size=bb.max-bb.min
        sc=min(31./max(1.,size.z),e.x*1.7/max(1.,size.x),e.y*1.7/max(1.,size.y))
        if .01<sc<10.:
            centre=(bb.min+bb.max)*.5
            a=A.spawn_actor_from_class(u.StaticMeshActor,V(b.x-centre.x*sc,b.y-centre.y*sc,b.z+e.z-8-bb.min.z*sc))
            a.set_actor_label("Grand planter real foliage");a.set_folder_path("Rivercrest/Private Designer Monument/Grand Finishing")
            a.set_editor_property("tags",[T]);c=a.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(leaf)
            c.set_editor_property("use_default_collision",False);c.set_collision_profile_name(u.Name("NoCollision"));a.set_actor_scale3d(V(sc,sc,sc))
    for i,(dx,dy,dz) in enumerate(((-.50,-.48,7),(-.20,-.55,14),(.25,-.42,8),(.47,-.21,11),(-.52,-.10,13),(.22,.09,15),(.48,.24,8),(-.25,.31,11),(.18,.48,15),(-.53,.53,7),(.42,.54,11))):
        x=b.x+e.x*dx;y=b.y+e.y*dy;top=b.z+e.z
        emit("Grand planter flowering cluster",(x,y,top+dz),(14,15,12),pink if i%3 else violet,mesh=sphere)
assert L.save_current_level()
r.update(map=out,world=out,source=base,plinth_cap_bridges_gap=True,filled_planters=2,visual_verification_pending=True)
(S/"RivercrestGrandFinalReceipt.json").write_text(json.dumps(r,indent=2),encoding="utf-8")
u.log("EBM_GRAND_MONUMENT_FINAL_SAVED")
