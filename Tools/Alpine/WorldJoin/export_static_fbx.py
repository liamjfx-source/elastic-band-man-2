"""Convert measured native tile local centimetres to FBX with real vertex colors."""
import bpy, numpy as np, json, sys, hashlib
from pathlib import Path
source,dest=map(Path,sys.argv[sys.argv.index('--')+1:])
doc=json.loads((source/'manifest.json').read_text())
dest.mkdir(exist_ok=False)
bpy.ops.wm.read_factory_settings(use_empty=True)
sc=bpy.context.scene
sc.unit_settings.system='METRIC';sc.unit_settings.scale_length=1.
for t in doc['tiles']:
    with np.load(source/(t['name']+'.npz'),allow_pickle=False) as data:
        p=data['pos_cm'].astype(float)*[.01,-.01,.01]  # Blender east, north, up
        faces=data['tri'];rgb=data['linear_rgb']
    mesh=bpy.data.meshes.new(t['name'])
    mesh.from_pydata(p.tolist(),[],faces.tolist());mesh.update()
    col=mesh.color_attributes.new(name="Color",type="FLOAT_COLOR",domain="POINT")
    rgba=np.column_stack((rgb,np.ones(len(rgb),dtype=np.float32))).astype(np.float32).ravel()
    col.data.foreach_set('color',rgba)
    mesh.color_attributes.active_color=col
    for q in mesh.polygons:q.use_smooth=True
    ob=bpy.data.objects.new(t['name'],mesh);sc.collection.objects.link(ob);ob.select_set(True)
    bpy.context.view_layer.objects.active=ob
    mat=bpy.data.materials.new("ZermattTerrainVertexTint");mat.diffuse_color=(.35,.38,.29,1)
    mesh.materials.append(mat)
    path=dest/(t['name']+'.fbx')
    bpy.ops.export_scene.fbx(filepath=str(path),use_selection=True,axis_forward='-Y',axis_up='Z',apply_unit_scale=True,
        apply_scale_options='FBX_SCALE_UNITS',colors_type='LINEAR',add_leaf_bones=False,bake_anim=False,
        object_types={'MESH'},use_mesh_modifiers=True)
    t["fbx_sha256"]=hashlib.sha256(path.read_bytes()).hexdigest()
    t["fbx_bytes"]=path.stat().st_size
    t["bounds_local_cm"]=[np.rint((p*[100,-100,100]).min(axis=0)).astype(int).tolist(),np.rint((p*[100,-100,100]).max(axis=0)).astype(int).tolist()]
    bpy.data.objects.remove(ob,do_unlink=True);bpy.data.meshes.remove(mesh)
    bpy.data.materials.remove(mat)
(dest/'manifest.json').write_text(json.dumps(doc,indent=2))
print('STATIC FBX tiles',len(doc['tiles']),sum(x['fbx_bytes'] for x in doc['tiles']))
