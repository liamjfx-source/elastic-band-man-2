"""Optional headless Cycles photography of the actual indexed environment buffers.
Only operates with blender --background --factory-startup. Does not load a hero or a game.
"""
from pathlib import Path
import math
import sys
import json
import bpy
import numpy as np
from mathutils import Vector

if not bpy.app.background or "--factory-startup" not in sys.argv:
    raise RuntimeError("Start a separate, empty background Blender invocation")
args=sys.argv[sys.argv.index("--")+1:]
case,tag=args[:2]
resolution=int(args[2]) if len(args)>2 else 960
samples=int(args[3]) if len(args)>3 else 12
base=Path("PortableBuild").resolve()
folder=base/"Surface01"
catalog=json.loads((folder/"maps.json").read_text())
camera_views={
    "station":((1.974,1.664,1.433),(3.861,-.276,1.064),71),
    "brass":((2.522,.338,1.277),(3.826,-.148,1.203),86),
    "lever":((1.253,-.463,1.329),(1.822,-.106,1.087),96),
    "glass":((.252,-.59,1.446),(2.08,-.141,1.267),86),
    "tools":((4.38,-2.933,1.457),(5.019,-4.2,1.27),71),
    "aisle":((.27,-.452,1.62),(6.386,.69,1.543),76),
    "hall":((5.66,3.797,1.834),(.45,.28,1.615),77)
}
with (base/(case+".mesh")).open("rb") as f:
    def take(fmt,n):
        length=int(np.fromfile(f,"<u4",1)[0])
        return np.fromfile(f,fmt,length*n).reshape(-1,n)
    verts=take("<f4",12)
    tri=np.vstack([take("<u4",1),take("<u4",1)]).reshape(-1,3)
    lights=take("<f4",12)
bpy.ops.wm.read_factory_settings(use_empty=True)
scene=bpy.context.scene
scene.render.engine="CYCLES"
scene.cycles.device="CPU"
scene.cycles.samples=samples
scene.cycles.max_bounces=5
scene.cycles.transparent_max_bounces=7
scene.cycles.use_denoising="--denoise" in sys.argv
scene.cycles.sample_clamp_indirect=4.
scene.render.resolution_x=resolution
scene.render.resolution_y=resolution*9//16
scene.render.resolution_percentage=100
scene.view_settings.view_transform="AgX"
scene.view_settings.look="AgX - Medium High Contrast"
scene.view_settings.exposure=.42
scene.world=bpy.data.worlds.new("Overcast night")
scene.world.use_nodes=True
scene.world.node_tree.nodes.get("Background").inputs[0].default_value=(.053,.088,.14,1.)
sgn=np.array([1.,-1.,1.])
tri=tri[:,::-1].copy()
selected=np.unique(verts[:,11]).astype(int)
geo=bpy.data.meshes.new("Inspection geometry")
geo.from_pydata((verts[:,:3]*sgn).tolist(),[],tri.tolist())
geo.update()
geo.polygons.foreach_set("use_smooth",np.ones(len(tri),dtype=bool))
geo.normals_split_custom_set_from_vertices((verts[:,3:6]*sgn).tolist())
uv=geo.uv_layers.new(name="Metres")
uvs=verts[tri.reshape(-1),6:8].copy()
uvs[:,1]=1.-uvs[:,1]
uv.data.foreach_set("uv",uvs.ravel())
pal=geo.color_attributes.new(name="Enamel",type="FLOAT_COLOR",domain="POINT")
va=verts[:,8:12].copy()
va[:,:3]=np.power(va[:,:3],2.2)
va[:,3]=1.
pal.data.foreach_set("color",va.ravel())
obj=bpy.data.objects.new("BTE environment",geo)
scene.collection.objects.link(obj)
def surface(i):
    name=catalog["styles"][i]
    mat=bpy.data.materials.new(name)
    mat.use_nodes=True
    ns=mat.node_tree.nodes
    link=mat.node_tree.links.new
    shader=ns.get("Principled BSDF")
    output=ns.get("Material Output")
    attr=ns.new("ShaderNodeVertexColor")
    attr.layer_name="Enamel"
    src=attr.outputs["Color"]
    def tex(ending):
        node=ns.new("ShaderNodeTexImage")
        node.image=bpy.data.images.load(str(folder/f"T_{name}_{ending}.png"))
        if ending!="C":
            node.image.colorspace_settings.name="Non-Color"
        return node.outputs[0]
    if (folder/f"T_{name}_ORM.png").exists():
        split=ns.new("ShaderNodeSeparateColor")
        link(tex("ORM"),split.inputs[0])
        link(split.outputs[1],shader.inputs["Roughness"])
        link(split.outputs[2],shader.inputs["Metallic"])
        norm=ns.new("ShaderNodeNormalMap")
        norm.inputs[0].default_value=.59
        flip=ns.new("ShaderNodeVectorMath")
        flip.operation="MULTIPLY_ADD"
        link(tex("N"),flip.inputs[0])
        flip.inputs[1].default_value=(1,-1,1)
        flip.inputs[2].default_value=(0,1,0)
        link(flip.outputs[0],norm.inputs[1])
        link(norm.outputs[0],shader.inputs["Normal"])
        tint=ns.new("ShaderNodeMixRGB")
        tint.blend_type="MULTIPLY"
        tint.inputs[0].default_value=1.
        link(src,tint.inputs[1]);link(tex("C"),tint.inputs[2])
        src=tint.outputs[0]
    link(src,shader.inputs["Base Color"])
    if name in ("Bulb","Glow","Frost","TV","Snow","Beam"):
        if name=="TV":
            shader.inputs["Emission Color"].default_value=(.037,.122,.216,1.)
            shader.inputs["Base Color"].default_value=(.02,.034,.044,1.)
        else:
            link(src,shader.inputs["Emission Color"])
        shader.inputs["Emission Strength"].default_value={
            "Bulb":9.5,"Glow":5.1,"Frost":3.6,"TV":1.8,"Snow":.53,"Beam":.77
        }[name]
    if name in ("Beam","Glass"):
        a=ns.new("ShaderNodeBsdfTransparent")
        mix=ns.new("ShaderNodeMixShader")
        mix.inputs[0].default_value=.032 if name=="Beam" else .098
        link(a.outputs[0],mix.inputs[1]);link(shader.outputs[0],mix.inputs[2]);link(mix.outputs[0],output.inputs[0])
    return mat
for i in selected:geo.materials.append(surface(i))
indices=np.searchsorted(selected,verts[tri[:,0],11]).astype("i4")
geo.polygons.foreach_set("material_index",indices)
def make_light(label,kind,p,color,energy,soft,dir=None,angle=0):
    source=bpy.data.lights.new(label,kind)
    lamp=bpy.data.objects.new(label,source)
    scene.collection.objects.link(lamp)
    lamp.location=Vector(p*sgn)
    source.color=list(color)
    source.energy=energy
    source.shadow_soft_size=soft
    if dir is not None:
        lamp.rotation_euler=Vector(dir*sgn).to_track_quat("-Z","Y").to_euler()
        source.spot_size=angle
        source.spot_blend=.71
for j,a in enumerate(lights):
    direct=np.linalg.norm(a[8:11])>.32
    make_light("Practical "+str(j),"SPOT" if direct else "POINT",
               a[:3],np.power(a[4:7],1.85),float(a[3])*.189,
               .047 if a[7]<3 else .153,a[8:11] if direct else None,2.*math.acos(a[11]))
cam=bpy.data.cameras.new("Review")
obj=bpy.data.objects.new("Review",cam)
scene.collection.objects.link(obj);scene.camera=obj
position,target,angle=camera_views[tag]
obj.location=Vector(position*sgn)
obj.rotation_euler=(Vector(target*sgn)-obj.location).to_track_quat("-Z","Y").to_euler()
cam.sensor_fit="HORIZONTAL"
cam.angle=math.radians(angle)
cam.clip_start=.031
cam.clip_end=1200.
cam.dof.use_dof=True
cam.dof.focus_distance=math.dist(position,target)
cam.dof.aperture_fstop=3.45 if tag in ("lever","brass") else 2.2
scene.render.use_stamp=True
for attr in dir(scene.render):
    if attr.startswith("use_stamp_") and attr!="use_stamp_note" and isinstance(getattr(scene.render,attr),bool):
        setattr(scene.render,attr,False)
scene.render.use_stamp_note=True
scene.render.stamp_note_text="BORN TO ESCAPE     /     "+tag.upper()+"     /     CYCLES MATERIAL STUDY     /     NOT UNREAL"
scene.render.stamp_font_size=max(11,resolution//90)
scene.render.stamp_background=(.009,.021,.025,.77)
scene.render.filepath=str(base/(tag+"-study.png"))
bpy.ops.render.render(write_still=True)
