import bpy, sys,json
from mathutils import Vector
from pathlib import Path
base=Path(sys.argv[sys.argv.index('--')+1])
result=[]
for path in [base/'EBM_Detailed_UE5_Rig.fbx',*base.glob('walk/**/*.fbx'),*base.glob('run/**/*.fbx')]:
 bpy.ops.wm.read_factory_settings(use_empty=True)
 bpy.ops.import_scene.fbx(filepath=str(path))
 bpy.context.view_layer.update()
 meshes=[o for o in bpy.context.scene.objects if o.type=='MESH']
 arms=[o for o in bpy.context.scene.objects if o.type=='ARMATURE']
 bnds=[o.matrix_world@Vector(c) for o in meshes for c in o.bound_box]
 actions=[{'name':a.name,'frames':list(a.frame_range)} for a in bpy.data.actions]
 rec={'file':path.name,'mesh_count':len(meshes),'triangles':sum(sum(len(p.vertices)-2 for p in o.data.polygons) for o in meshes),'height_m':max(p.z for p in bnds)-min(p.z for p in bnds),'armatures':[{'name':o.name,'bone_count':len(o.data.bones),'bones':[b.name for b in o.data.bones]} for o in arms],'actions':actions,'unweighted_vertices':sum(1 for o in meshes for v in o.data.vertices if not any(g.weight>0 for g in v.groups)),'fps':bpy.context.scene.render.fps}
 result.append(rec)
(base/'rig_receipt.json').write_text(json.dumps(result,indent=2))
