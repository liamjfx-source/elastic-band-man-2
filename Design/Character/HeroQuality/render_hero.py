"""Private visual preview: original rig + master mesh on the same inherited pose."""
import bpy,sys,math,json,hashlib
from pathlib import Path
from mathutils import Vector, Matrix
p=Path(__file__).resolve().parent; root=p.parent
bpy.ops.wm.read_factory_settings(use_empty=True)
s=bpy.context.scene
def bb(o,eval=False):
 ob=o.evaluated_get(bpy.context.evaluated_depsgraph_get()) if eval else o
 v=[ob.matrix_world@Vector(q) for q in ob.bound_box]
 return [(min(q[i] for q in v),max(q[i] for q in v)) for i in range(3)]
def active(o):
 bpy.ops.object.select_all(action='DESELECT');o.select_set(True);bpy.context.view_layer.objects.active=o
def material(name,col,rough=.5,metal=0):
 m=bpy.data.materials.new(name);m.use_nodes=True;pr=m.node_tree.nodes.get('Principled BSDF');pr.inputs['Base Color'].default_value=(*col,1);pr.inputs['Roughness'].default_value=rough;pr.inputs['Metallic'].default_value=metal;return m
def light(name,position,energy,size,target,color=(1,1,1)):
 d=bpy.data.lights.new(name,'AREA');d.energy=energy;d.shape='DISK';d.size=size;d.color=color;o=bpy.data.objects.new(name,d);s.collection.objects.link(o);o.location=position;o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler()
def cam(position,target,ortho):
 c=bpy.data.cameras.new('Review camera');c.type='ORTHO';c.ortho_scale=ortho;o=bpy.data.objects.new('Review camera',c);s.collection.objects.link(o);o.location=position;o.rotation_euler=(Vector(target)-o.location).to_track_quat('-Z','Y').to_euler();s.camera=o
 return o
# Import both exact inputs, same world-space rest shape.
master_path=root/'Tanglewraith_Master_1011256.glb'
bpy.ops.import_scene.gltf(filepath=str(master_path)); master=next(o for o in bpy.context.selected_objects if o.type=='MESH');master.name='Private original high-detail geometry'
bpy.ops.import_scene.fbx(filepath=str(next(root.glob('*Walking.fbx'))))
rig=next(o for o in bpy.context.selected_objects if o.type=='ARMATURE')
base=next(o for o in bpy.context.selected_objects if o.type=='MESH');base.name='150k original rig comparison'
rig.data.pose_position='REST';bpy.context.view_layer.update()
mb=bb(master); rb=bb(base); f=(rb[2][1]-rb[2][0])/(mb[2][1]-mb[2][0]); center=lambda b:[(q[1]+q[0])*.5 for q in b]
shift=Vector(center(rb))-Vector(center(mb))*f
master.data.transform(Matrix.Translation(shift)@Matrix.Scale(f,4)@master.matrix_world);master.matrix_world=Matrix.Identity(4)
print('ALIGNED',bb(master),rb,'scale',f,flush=True)
# Copy existing rig's skin weights only in this private Blender candidate.
active(master)
for vg in base.vertex_groups: master.vertex_groups.new(name=vg.name)
dt=master.modifiers.new('Transfer original skeleton skin weights','DATA_TRANSFER');dt.object=base;dt.use_vert_data=True;dt.data_types_verts={'VGROUP_WEIGHTS'};dt.vert_mapping='POLYINTERP_NEAREST';dt.layers_vgroup_select_src='ALL';dt.layers_vgroup_select_dst='NAME';dt.mix_mode='REPLACE';dt.mix_factor=1
bpy.ops.object.modifier_apply(modifier=dt.name)
weights=[sum(g.weight for g in v.groups) for v in master.data.vertices]
bad=sum(x<.8 or x>1.2 for x in weights);missing=sum(x<.001 for x in weights)
print('WEIGHTS',len(weights),'missing',missing,'outside 0.8..1.2',bad,flush=True)
assert missing==0 and bad < len(weights)*.001,(bad,missing)
bpy.ops.object.vertex_group_normalize_all(lock_active=False)
a=master.modifiers.new('Original animation rig','ARMATURE');a.object=rig; a.use_deform_preserve_volume=True
old=master.data.materials[0];old.name='Original master PBR (preserved)'
new=old.copy();new.name='V2 Vivid rubber preview';nt=new.node_tree;bs=nt.nodes.get('Principled BSDF')
base_tex=bs.inputs['Base Color'].links[0].from_node;im=bpy.data.images.load(str(p/'Hero_Rubber_BaseColor_8K.jpg'),check_existing=False);base_tex.image=im
# Purposeful dielectric rubber finish: no metal reflections, fine texture normals,
# restrained soft coat. Preserve UVs and original normal map.
for label,val in [('Metallic',0.),('Roughness',.40),('Coat Weight',.10),('Coat Roughness',.43),('Specular IOR Level',.36)]:
 socket=bs.inputs.get(label)
 if socket:
  for ln in list(socket.links):nt.links.remove(ln)
  socket.default_value=val
for n in nt.nodes:
 if n.type=='NORMAL_MAP':n.inputs['Strength'].default_value=.67
master.data.materials[0]=new
# Preview copies of high-resolution textures reduce render memory; keep full 8K baked source on disk.
for image in bpy.data.images:
 if image.size[0]>4096:
  image.scale(4096,4096);image.pack()
 elif image.size[0]>0 and not image.packed_file and image.source=='FILE':
  try:image.pack()
  except:pass
rig.data.pose_position='POSE';s.frame_set(10);bpy.context.view_layer.update()
print('POSE BOUNDS',bb(master,True),bb(base,True),flush=True)
for ix in range(3):
 assert max(abs(bb(master,True)[ix][j]-bb(base,True)[ix][j]) for j in range(2))<.12, (bb(master,True),bb(base,True))
# Ground and lighting: neutral editorial studio, not an artificial colour grade.
floor=material('Graphite studio floor',(.045,.055,.069),.55)
bpy.ops.mesh.primitive_plane_add(size=200,location=(0,0,-.035));bpy.context.object.data.materials.append(floor)
s.world=bpy.data.worlds.new('Soft dark blue studio');s.world.use_nodes=True;s.world.node_tree.nodes.get('Background').inputs[0].default_value=(.20,.24,.32,1);s.world.node_tree.nodes.get('Background').inputs[1].default_value=.40
light('Large white key',(-3,-4,4.2),550,3.4,(0,0,1.05),(1,.96,.91))
light('Soft white fill',(3,-4,2.2),310,3.2,(0,0,1),(.89,.95,1))
light('Shoulder rim',(1.5,2.3,3.3),600,2,(0,0,1.03),(.90,.95,1))
light('Overhead box',(-.4,0,4.6),230,2.8,(0,0,1), (1,1,1))
c=cam((2.05,-6.9,2.1),(0,0,.98),2.30)
s.render.engine='CYCLES';s.cycles.samples=40;s.cycles.use_denoising=False;s.render.resolution_x=850;s.render.resolution_y=1060;s.render.resolution_percentage=100
s.render.image_settings.file_format='PNG';s.render.film_transparent=False;s.view_settings.view_transform='AgX';s.view_settings.look='AgX - Medium High Contrast'
s.render.threads_mode='FIXED';s.render.threads=8
# Same pose, camera and lighting for each full-body comparison, with the original asset first.
base.hide_render=False;master.hide_render=True
s.render.filepath=str(p/'01_current_150k.png');bpy.ops.render.render(write_still=True)
base.hide_render=True;master.hide_render=False
s.render.filepath=str(p/'02_vivid_master.png');bpy.ops.render.render(write_still=True)
# Chest/head close-up reveals the actual geometry and texture, not just silhouette.
c.location=(.80,-5.8,1.92);c.rotation_euler=(Vector((0,0,1.48))-c.location).to_track_quat('-Z','Y').to_euler();c.data.ortho_scale=1.05
s.render.resolution_x=1050;s.render.resolution_y=1050;s.cycles.samples=48
s.render.filepath=str(p/'03_master_closeup.png');bpy.ops.render.render(write_still=True)
# Store the edited candidate privately, with actual rig and selected textures, never overwrite original.
s.render.filepath=str(p/'03_master_closeup.png');bpy.ops.wm.save_as_mainfile(filepath=str(p/'ElasticBandMan_HeroReview.blend'),compress=True)
receipt=dict(master_triangles=len(master.data.polygons),baseline_triangles=len(base.data.polygons),master_verts=len(master.data.vertices),baseline_verts=len(base.data.vertices),weight_zero=missing,weight_outside_0_8_to_1_2=bad,rest_height=[rb[2][0],rb[2][1]],master_scale=f,posed_bounds_master=bb(master,True),posed_bounds_original=bb(base,True),look='vivid dielectric rubber',roughness=.4,metallic=0,normal_strength=.67,preview_texture_limit=4096,base_texture_full_resolution=8192,source_master_sha=hashlib.sha256(master_path.read_bytes()).hexdigest(),disclaimer='Blender review only. Not a runtime benchmark, no Unreal integration or promotion.')
(p/'hero_review_receipt.json').write_text(json.dumps(receipt,indent=2))
print('HERO_REVIEW_COMPLETE',receipt,flush=True)
