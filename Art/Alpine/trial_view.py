"""Optional Blender proof of the exact R48 ground triangles and C++ vertex paint."""
import hashlib
from pathlib import Path
import struct

import bpy
import numpy as np

GROUND='ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25'
VERTEX=np.dtype([('p','<i4',3),('n','<i2',3),('band','<u2')])
FACE=np.dtype([('corners','<u4',3),('band','<u4')])


def install(source,colour,origin,scene):
    data=Path(source).read_bytes()
    if hashlib.sha256(data).hexdigest()!=GROUND:raise ValueError('Unknown rail trial')
    tag,version,n,f=struct.unpack_from('<4sIII',data)
    if (tag,version,n,f)!=(b'R48G',1,249966,498922):raise ValueError('Unexpected mesh')
    vertices=np.frombuffer(data,VERTEX,n,16)
    triangles=np.frombuffer(data,FACE,f,16+VERTEX.itemsize*n)['corners']
    xyz=(vertices['p'].astype(float)-origin)*np.array([.01,-.01,.01])
    normals=vertices['n'].astype(float)*np.array([1.,-1.,1.])
    normals/=np.linalg.norm(normals,axis=1)[:,None]
    rgb=np.fromfile(colour,dtype=np.uint8).reshape(n,3)/255.
    linear=np.where(rgb<.04045,rgb/12.92,((rgb+.055)/1.055)**2.4)
    rgba=np.column_stack((linear,np.ones(n))).astype(np.float32)
    mesh=bpy.data.meshes.new('R48 engine triangles')
    mesh.vertices.add(n)
    mesh.vertices.foreach_set('co',xyz.astype(np.float32).ravel())
    mesh.loops.add(3*f)
    mesh.loops.foreach_set('vertex_index',triangles.astype(np.int32).ravel())
    mesh.polygons.add(f)
    mesh.polygons.foreach_set('loop_start',np.arange(f,dtype=np.int32)*3)
    mesh.polygons.foreach_set('use_smooth',np.ones(f,dtype=np.bool_))
    mesh.update(calc_edges=True)
    mesh.normals_split_custom_set_from_vertices(normals.astype(np.float32).tolist())
    mesh.color_attributes.new(name='Slope',type='FLOAT_COLOR',domain='POINT').data.foreach_set('color',rgba.ravel())
    ground=bpy.data.objects.new('Trial / connected surface',mesh)
    bpy.context.collection.objects.link(ground)
    mat=bpy.data.materials.new('Slope / snow, scree and forest')
    mat.use_nodes=True
    nodes,links=mat.node_tree.nodes,mat.node_tree.links
    bs=nodes.get('Principled BSDF')
    bs.inputs['Roughness'].default_value=.86
    paint=nodes.new('ShaderNodeVertexColor')
    paint.layer_name='Slope'
    tc=nodes.new('ShaderNodeTexCoord')
    grit=nodes.new('ShaderNodeTexNoise')
    grit.inputs['Scale'].default_value=.84
    grit.inputs['Detail'].default_value=3.
    links.new(tc.outputs['Object'],grit.inputs['Vector'])
    tint=nodes.new('ShaderNodeMixRGB')
    tint.blend_type='MULTIPLY'
    tint.inputs[0].default_value=.18
    links.new(paint.outputs['Color'],tint.inputs[1])
    links.new(grit.outputs['Fac'],tint.inputs[2])
    links.new(tint.outputs[0],bs.inputs['Base Color'])
    mesh.materials.append(mat)
    scene.world.node_tree.nodes['Background'].inputs[1].default_value=1.12
    print('R48 trial vertices',n,'triangles',f,'shades',colour,flush=True)
