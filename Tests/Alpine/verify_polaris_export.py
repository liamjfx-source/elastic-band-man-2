"""Reload the artist's deliverables in a separate Blender process."""
import json
import math
from pathlib import Path
import sys
import bpy
from mathutils import Vector

folder=Path(sys.argv[sys.argv.index('--')+1])
report=json.loads((folder/'POLARIS-3091.json').read_bytes())
assert (report['doors'],report['wheelsets'],report['pinions'])==(8,6,5)
assert (report['seats'],report['wheelchair_places'])==(104,2)
bpy.ops.wm.open_mainfile(filepath=str(folder/'POLARIS-3091.blend'))
scene=bpy.context.scene
root=bpy.data.objects['GGB 3091 | POLARIS']
assert scene.frame_end==241 and scene.render.fps==24
leaves=[ob for ob in scene.objects if 'slide_m' in ob]
axles=[ob for ob in scene.objects if 'pitch_radius_m' in ob or 'rolling_radius_m' in ob]
assert len(leaves)==8 and len(axles)==11
for f,expected in [(1,0),(50,1),(105,1),(143,0),(150,0),(241,0)]:
    scene.frame_set(f)
    for obj in leaves:
        dx=expected*obj['slide_m'] if obj['side_y']==-1 else 0.
        assert abs(obj.location.x-dx)<1.e-5,(f,obj.name,obj.location.x)
    for ob in axles:
        radius=ob.get('pitch_radius_m',ob.get('rolling_radius_m',None))
        assert abs(ob.rotation_euler.y*radius-root.location.x)<.00002,(f,ob.name)
    if f<=150: assert abs(root.location.x)<1.e-5
    else: assert abs(root.location.x-4.8)<.0001
print('PASS Doors and 11 independent gearing / wheel pivots on reopened timeline')
bpy.ops.wm.read_factory_settings(use_empty=True)
bpy.ops.import_scene.gltf(filepath=str(folder/'POLARIS-3091.glb'))
bpy.context.view_layer.update()
objects=[ob for ob in bpy.context.scene.objects if ob.type=='MESH']
assert len(objects)==report['meshes']
faces=sum(len(o.data.polygons) for o in objects)
assert faces==report['triangles'],(faces,report['triangles'])
assert sum(o.get('seat_count',0) for o in objects)==104
assert sum(o.get('wheelchair_places',0) for o in objects)==2
assert sum('slide_m' in o for o in objects)==8
verts=[o.matrix_world@Vector(corner) for o in objects for corner in o.bound_box]
for i,bounds in enumerate((min,max)):
    for axis in range(3):
        value=bounds(p[axis] for p in verts)
        assert math.isfinite(value) and abs(value-report['bounds_m'][i][axis])<.0001
assert all(len(o.data.materials)>0 for o in objects)
print('PASS GLB re-import',len(objects),'meshes',faces,'triangles, exact bounds, glazing, door partitions and passenger capacity')
