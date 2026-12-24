"""Private clone-only visibility repair; never run against the base project."""
import json,os
from pathlib import Path
import unreal as u
E=u.get_editor_subsystem(u.EditorAssetSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert root.name==os.environ.get("EBM_MONUMENT_EXPECTED_PROJECT","RivercrestArcadeCandidate-20261222")
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
prior=json.loads((root/"Saved/MonumentNativeReceipt.json").read_text(encoding="utf-8-sig"))
base=prior["world"]
assert base.endswith("ArcadeMonumentA") and prior["portrait_private"]
dest=base[:-1]+"B"
folder="/Game/Generated/PrivateRivercrestMonument"
assert E.does_asset_exist(base) and not E.does_asset_exist(dest)
out=E.duplicate_asset(base,dest); assert out and E.save_loaded_asset(out,False) and L.load_level(dest)
assert W.get_editor_world().get_path_name().split(".")[0]==dest
nodes={o.get_actor_label():o for o in A.get_all_level_actors() if o.actor_has_tag(u.Name("EBM_FRANKIE_MONUMENT"))}
portrait=[o for label,o in nodes.items() if "private" in label.lower() and "portrait" in label.lower()]
assert len(portrait)==1,list(nodes)
portrait=portrait[0]; plaza=nodes["Frankie pedestrian plaza and entrance spur"]
V=u.Vector; lib=u.MaterialEditingLibrary; tools=u.AssetToolsHelpers.get_asset_tools()
tex=E.load_asset(folder+"/T_PrivateDesignerRelief")
assert isinstance(tex,u.Texture2D)
def make(name,tint,texture=None):
    assert not E.does_asset_exist(folder+"/"+name)
    m=tools.create_asset(name,folder,u.Material,u.MaterialFactoryNew());assert m
    m.set_editor_property("two_sided",True)
    def node(cls,x,y):return lib.create_material_expression(m,cls,x,y)
    def scalar(val,x,y):
        n=node(u.MaterialExpressionConstant,x,y);n.set_editor_property("r",val);return n
    def prop(n,p,out=""):
        assert lib.connect_material_property(n,out,getattr(u.MaterialProperty,p))
    if texture:
        image=node(u.MaterialExpressionTextureSample,-600,-50);image.set_editor_property("texture",texture)
        gain=node(u.MaterialExpressionMultiply,-330,110)
        assert lib.connect_material_expressions(image,"RGB",gain,"A")
        assert lib.connect_material_expressions(scalar(.24,-570,165),"",gain,"B")
        prop(image,"MP_BASE_COLOR","RGB");prop(gain,"MP_EMISSIVE_COLOR")
    else:
        c=node(u.MaterialExpressionConstant3Vector,-420,-50)
        c.set_editor_property("constant",u.LinearColor(*tint,1.));prop(c,"MP_BASE_COLOR")
        d=node(u.MaterialExpressionConstant3Vector,-420,60)
        d.set_editor_property("constant",u.LinearColor(*(v*.26 for v in tint),1.));prop(d,"MP_EMISSIVE_COLOR")
    prop(scalar(.0,-410,260),"MP_METALLIC")
    prop(scalar(.55 if texture else .81,-405,360),"MP_ROUGHNESS")
    if os.environ.get("EBM_MONUMENT_RENDER_RHI")=="1":lib.recompile_material(m)
    assert E.save_loaded_asset(m,False)
    return m
m=make("M_PrivatePortraitReadable_B",(0,0,0),tex)
slab=make("M_PrivatePlazaSandstone_B",(.45,.37,.29))
for actor,mat,offset in ((portrait,m,V(-5,0,0)),(plaza,slab,V(0,0,5))):
    c=actor.get_component_by_class(u.StaticMeshComponent)
    assert c and str(c.get_collision_profile_name())=="NoCollision"
    c.set_material(0,mat)
    assert actor.set_actor_location(actor.get_actor_location()+offset,False,False)
    assert c.get_material(0)==mat and str(c.get_collision_profile_name())=="NoCollision"
assert L.save_current_level()
prior.update(world=dest,source=base,portrait_two_sided=True,plaza_two_sided=True,runtime_visual_verified=False)
(root/"Saved/MonumentBRepairReceipt.json").write_text(json.dumps(prior,indent=2),encoding="utf-8")
u.log("EBM_MONUMENT_B_VISIBILITY_SAVED")
