from pathlib import Path
import bpy,json,math
from mathutils import Vector
root=Path(__file__).resolve().parent
catalog=json.loads((root/'catalog.json').read_text())
bpy.ops.object.select_all(action='SELECT');bpy.ops.object.delete(use_global=False)
# Each cell keeps correct aspect ratio; normalize width only.
for i,d in enumerate(catalog):
    before=set(bpy.data.objects)
    bpy.ops.import_scene.gltf(filepath=str(root/'Ready'/(d['id']+'.glb')))
    obs=[o for o in bpy.data.objects if o not in before]
    col=i%3;row=i//3;center=Vector(((col-1)*4.25,0,(1.5-row)*1.74))
    f=3.72/d['width']
    for ob in obs:
        if ob.parent is None:
            ob.location*=f;ob.scale*=f;ob.location+=center
scene=bpy.context.scene
def light(name,loc,power,size,colour):
    l=bpy.data.lights.new(name,'AREA');l.energy=power;l.shape='DISK';l.size=size;l.color=colour
    o=bpy.data.objects.new(name,l);scene.collection.objects.link(o);o.location=loc;o.rotation_euler=(Vector((0,0,0))-o.location).to_track_quat('-Z','Y').to_euler()
light('Warm fascia key',(-4,-6,6),1550,7,(1,.88,.71))
light('Cool broad fill',(4,-5,1),750,8,(.72,.83,1))
light('Overhead highlights',(0,-1,7),1050,5,(1,.97,.9))
world=bpy.data.worlds.new('Midnight charcoal');scene.world=world;world.use_nodes=True;bg=world.node_tree.nodes.get('Background');bg.inputs[0].default_value=(.065,.075,.11,1);bg.inputs[1].default_value=.5
cam=bpy.data.cameras.new('Board');cam.type='ORTHO';cam.ortho_scale=13.4
co=bpy.data.objects.new('Board',cam);scene.collection.objects.link(co);co.location=(0,-22,.5);co.rotation_euler=(Vector((0,0,0))-co.location).to_track_quat('-Z','Y').to_euler();scene.camera=co
scene.render.engine='CYCLES';scene.cycles.samples=32;scene.cycles.use_denoising=False
scene.render.resolution_x=1800;scene.render.resolution_y=1000;scene.render.resolution_percentage=100
scene.view_settings.view_transform='AgX';scene.render.image_settings.file_format='PNG';scene.render.filepath=str(root/'ActualSignMeshes.png')
bpy.ops.render.render(write_still=True)
