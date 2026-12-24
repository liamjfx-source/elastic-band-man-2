import bpy as b,sys,os
from pathlib import Path
from mathutils import Vector
from math import *
s=b.context.scene
b.ops.wm.read_factory_settings(use_empty=True)
s=b.context.scene
s.render.engine="CYCLES"
s.cycles.samples=int(os.getenv("SAMPLES",8))
s.cycles.max_bounces=3
s.cycles.use_denoising=True
s.render.threads_mode='FIXED'
s.render.threads=8
s.view_settings.view_transform='AgX'
s.view_settings.look='AgX - Medium High Contrast'
s.world=b.data.worlds.new('Softbox')
s.world.color=(.24,.27,.36)
s.view_settings.exposure=-1.35
s.render.film_transparent=True
s.render.image_settings.color_mode='RGBA'
s.render.resolution_percentage=100
def point(obj,pos,target):
    obj.location=pos
    obj.rotation_euler=(Vector(target)-Vector(pos)).to_track_quat('-Z','Y').to_euler()
def light(n,p,power,size,color):
    dat=b.data.lights.new(n,'AREA')
    dat.energy=power;dat.shape='DISK';dat.size=size;dat.color=color
    ob=b.data.objects.new(n,dat)
    s.collection.objects.link(ob)
    point(ob,p,(0,0,1.06))
light("Key",(-1.8,-2.4,3.55),245,2.1,(1,.9,.75))
light("Fill",(1.8,-2.4,1.65),140,2.2,(.72,.87,1))
light("Edge",(1.1,1.1,2.6),290,1.4,(.65,.82,1))
light("Warm edge",(-1.3,.65,1.4),100,1.1,(1,.48,.25))
cam=b.data.objects.new("Lens",b.data.cameras.new("Lens"));s.collection.objects.link(cam);s.camera=cam
def render(path,w,h,scale,z,angle=13,elev=4):
    cam.data.type='ORTHO';cam.data.ortho_scale=scale
    a=radians(angle)
    point(cam,(5*sin(a),-5*cos(a),z+5*tan(radians(elev))),(0,0,z))
    s.render.resolution_x=w;s.render.resolution_y=h
    s.render.filepath=str(Path(path).resolve())
    b.ops.render.render(write_still=True)
if __name__=='__main__':
    b.ops.import_scene.gltf(filepath=str(Path(sys.argv[1]).resolve()))
    meshes=[o for o in s.objects if o.type=='MESH' and len(o.data.vertices)>200]
    print('objects',[(m.name,len(m.data.vertices)) for m in meshes])
    p=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
    lo=Vector(map(min,zip(*p))); hi=Vector(map(max,zip(*p)))
    print(lo,hi)
    size=1.7/(hi.z-lo.z)
    for o in list(s.objects):
        if o!=cam and o.type not in ['LIGHT','CAMERA'] and not o.parent:
            o.location=(o.location-Vector(((lo.x+hi.x)*.5,(lo.y+hi.y)*.5,lo.z)))*size
            o.scale*=size
    render("current.png",650,850,2.05,.85,12)
