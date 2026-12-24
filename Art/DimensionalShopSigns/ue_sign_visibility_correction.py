import unreal,os,pathlib,json,math
stage=pathlib.Path(os.environ["EBM_SIGN_STAGE"]); target=os.environ["EBM_SIGN_MAP"]
assert unreal.EditorLoadingAndSavingUtils.load_map(target)
sub=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
actors=sub.get_all_level_actors()
def exact(label):
    found=[a for a in actors if a.get_actor_label()==label];assert len(found)==1,(label,len(found));return found[0]
def coords(v):return [v.x,v.y,v.z]
rows=[]
# Stonewatch board was obstructed by a timber trim post at y97350. Measured clear
# bay is 97180..97300 between trim faces; place 112 cm wide within it.
a=exact("Dimensional Sign | stonewatch_lantern_inn")
support=exact("Stonewatch_InnFrontUpper")
o,e=support.get_actor_bounds(False,False)
assert abs(o.x-157709)<.6 and abs(o.y-97240)<.6 and abs(o.z-3071)<.6
for label,y in [("Stonewatch_InnTrim1",97130),("Stonewatch_InnTrim2",97350)]:
    b=exact(label); bo,be=b.get_actor_bounds(False,False)
    assert abs(bo.y-y)<.6 and abs(be.y-50)<.6
scale=.56; assert 97240-200*scale/2>97180 and 97240+200*scale/2<97300
assert 3071-120*scale/2-2802>=230
mesh=a.get_editor_property("static_mesh_component").get_editor_property("static_mesh"); b=mesh.get_bounding_box()
front=1 if b.max.y>-b.min.y else -1;rear=b.min.y if front>0 else b.max.y
loc=unreal.Vector(o.x+e.x+1.2-front*rear*scale,97240,3071-(b.max.z+b.min.z)*.5*scale)
a.set_actor_location(loc,False,False);a.set_actor_scale3d(unreal.Vector(scale,scale,scale))
lamp=exact("Dimensional Sign | stonewatch_lantern_inn | local spill")
p,ext=a.get_actor_bounds(False,False);lamp.set_actor_location(p+unreal.Vector(80,0,35),False,False)
rows.append({"id":"stonewatch_lantern_inn","position":coords(loc),"clearance":3071-120*scale/2-2802,"width":112})
# Revert ski hire to the first, fully unobscured actual camera view, under its measured entrance head.
a=exact("Dimensional Sign | high_ridge_ski_hire")
support=exact("Hire entry header");o,e=support.get_actor_bounds(False,False)
assert abs(o.x-4500)<.6 and abs(o.y-58907)<.6 and abs(o.z-2373.59148)<.6
scale=.551; assert 2373.59148-100*scale/2-2096.592>=230
mesh=a.get_editor_property("static_mesh_component").get_editor_property("static_mesh");b=mesh.get_bounding_box()
front=1 if b.max.y>-b.min.y else -1;rear=b.min.y if front>0 else b.max.y
loc=unreal.Vector(o.x,o.y-e.y-.7+front*rear*scale,o.z-(b.max.z+b.min.z)*.5*scale)
a.set_actor_location(loc,False,False);a.set_actor_scale3d(unreal.Vector(scale,scale,scale))
lamp=exact("Dimensional Sign | high_ridge_ski_hire | local spill")
p,ext=a.get_actor_bounds(False,False);lamp.set_actor_location(p+unreal.Vector(0,-80,35),False,False)
rows.append({"id":"high_ridge_ski_hire","position":coords(loc),"clearance":2373.59148-100*scale/2-2096.592})
world=unreal.get_editor_subsystem(unreal.UnrealEditorSubsystem).get_editor_world()
assert unreal.EditorLoadingAndSavingUtils.save_map(world,target)
(stage/"NativeSignVisibilityCorrectionReceipt.json").write_text(json.dumps(rows,indent=2))
unreal.log("EBM_SIGN_VISIBILITY_CORRECTION_PASS count=2")
