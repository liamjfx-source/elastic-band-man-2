import bpy, math, sys, json
from mathutils import Vector
from pathlib import Path
args=sys.argv[sys.argv.index('--')+1:]
src=Path(args[0]); output=Path(args[1]); output.mkdir(parents=True,exist_ok=True)
bpy.ops.wm.read_factory_settings(use_empty=True)
if src.suffix.lower()=='.fbx': bpy.ops.import_scene.fbx(filepath=str(src))
else: bpy.ops.import_scene.gltf(filepath=str(src))
meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
armatures=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
bpy.context.scene.frame_set(13 if any('Walking' in a.name for a in bpy.data.actions) else 1)
bpy.context.view_layer.update()
points=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
lo=Vector([min(p[i] for p in points) for i in range(3)]); hi=Vector([max(p[i] for p in points) for i in range(3)])
center=(hi+lo)/2; h=hi.z-lo.z
print('BOUNDS',lo,hi,'height',h)
for m in bpy.data.materials:
 if m.use_nodes:
  for n in m.node_tree.nodes:
   if n.type=='BSDF_PRINCIPLED':
    for key,v in [('Metallic',0.),('Roughness',.48),('Specular IOR Level',.28)]:
     if key in n.inputs and not n.inputs[key].is_linked: n.inputs[key].default_value=v
scene=bpy.context.scene
receipt={'source':src.name,'mesh_objects':len(meshes),'triangles':sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in meshes),'vertices':sum(len(o.data.vertices) for o in meshes),'bounds_m':[list(lo),list(hi)],'armatures':[{'name':r.name,'bones':len(r.data.bones),'bone_names':[b.name for b in r.data.bones]} for r in armatures],'materials':[m.name for m in bpy.data.materials],'images':[{ 'name':i.name,'size':list(i.size)} for i in bpy.data.images]}
(output/'mesh_receipt.json').write_text(json.dumps(receipt,indent=2))
# The reference imported from glTF is front-facing -Y in Blender.
def mat(name,color,rough=.9):
 m=bpy.data.materials.new(name);m.diffuse_color=(*color,1);m.use_nodes=True;n=m.node_tree.nodes.get('Principled BSDF');n.inputs['Base Color'].default_value=(*color,1);n.inputs['Roughness'].default_value=rough;return m
bpy.ops.mesh.primitive_plane_add(size=h*200,location=(center.x,center.y,lo.z-h*.005));floor=bpy.context.object; floor.data.materials.append(mat('Studio charcoal',(.075,.09,.115)))
def aim(o,p):o.rotation_euler=(Vector(p)-o.location).to_track_quat('-Z','Y').to_euler()
def light(name,xyz,power,size):
 data=bpy.data.lights.new(name,'AREA');data.energy=power*h*h;data.shape='DISK';data.size=size*h;o=bpy.data.objects.new(name,data);scene.collection.objects.link(o);o.location=center+Vector(xyz)*h;aim(o,center)
light('Large softbox',(-1.0,-1.5,1.0),110,1.0);light('Soft fill',(1.1,-.65,.4),65,1.2);light('Rim',(.5,1.0,.9),100,.8)
world=bpy.data.worlds.new('Soft studio');scene.world=world;world.use_nodes=True;world.node_tree.nodes['Background'].inputs[0].default_value=(.15,.18,.23,1);world.node_tree.nodes['Background'].inputs[1].default_value=.4
data=bpy.data.cameras.new('Hero Camera');cam=bpy.data.objects.new('Hero Camera',data);scene.collection.objects.link(cam);scene.camera=cam;data.type='ORTHO';data.ortho_scale=max(h,hi.x-lo.x,hi.y-lo.y)*1.14
scene.render.engine='CYCLES';scene.cycles.samples=24;scene.cycles.use_denoising=False;scene.render.resolution_x=800;scene.render.resolution_y=800;scene.render.resolution_percentage=100;scene.view_settings.view_transform='AgX';scene.view_settings.look='AgX - Medium High Contrast';scene.view_settings.exposure=-.55;scene.render.image_settings.file_format='PNG'
for name,xyz in [('walking_front',(.05,-2.8,.18)),('walking_threequarter',(1.4,-2.5,.22))]:
 cam.location=center+Vector(xyz)*h;aim(cam,center);scene.render.filepath=str(output/(name+'.png'));bpy.ops.render.render(write_still=True)
