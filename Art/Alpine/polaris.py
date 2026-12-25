"""Assemble an editable POLARIS 3091 with rigged wheelsets, doors and rack drive.

Blender 4.3+, SI metres. Original modelling from the reference dimensions.
The straight demonstration animation is kept separate from the game simulation.
"""
import argparse
import json
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector
sys.path.insert(0,str(Path(__file__).resolve().parent))
import polaris_cab
import polaris_chassis
import polaris_interior
import polaris_roof
import polaris_shell
import polaris_track


def empty(label,parent=None):
    obj=bpy.data.objects.new(label,None)
    bpy.context.collection.objects.link(obj)
    obj.empty_display_type='PLAIN_AXES'
    obj.empty_display_size=.3
    obj.parent=parent
    return obj


def make(raised=True):
    root=empty('GGB 3091 | POLARIS')
    frames=[empty(s,root) for s in ('01 | Uphill coach','02 | Valley coach','03 | Articulation')]
    meshes=[]
    for name,parts in (('Bodies',polaris_shell.build()),('Cabs',polaris_cab.build()),
                       ('Running gear',polaris_chassis.build()),('Interior',polaris_interior.build()),
                       ('Roof',polaris_roof.build(raised=raised))):
        for obj in parts:
            if obj.type!='MESH': raise ValueError(obj.name)
            bounds=[(obj.matrix_basis@Vector(c)).x for c in obj.bound_box]
            centre=(min(bounds)+max(bounds))*.5
            if obj.name.startswith(('Jacobs','Joint')): side=2
            elif obj.name.startswith(('ShellA','DriveA','UnderA','InteriorA','DoorA','CabA')):side=0
            elif obj.name.startswith(('ShellB','DriveB','UnderB','InteriorB','DoorB','CabB')):side=1
            else:side=1 if centre<0 else 0
            obj.parent=frames[side]
            obj['assembly']=name
            meshes.append(obj)
    root['reference_length_m']=34.6
    root['seats']=sum(obj.get('seat_count',0) for obj in meshes)
    root['wheelchair_places']=sum(obj.get('wheelchair_places',0) for obj in meshes)
    if root['seats']!=104 or root['wheelchair_places']!=2:
        raise ValueError('Incomplete passenger saloon')
    if len([o for o in meshes if 'slide_m' in o])!=8:
        raise ValueError('Missing sliding door')
    bpy.context.view_layer.update()
    return root,frames,meshes


def animate(scene,root,meshes):
    scene.render.fps=24
    scene.frame_start=1
    scene.frame_end=241
    # Inspection rig. Positive Y is the left side when looking uphill in
    # Blender. Doors on the right of the train are the -Y pair on each car.
    for obj in meshes:
        if 'slide_m' in obj and obj['side_y']==-1:
            x=obj.location.x
            for frame,ratio in [(1,0),(12,0),(50,1),(105,1),(143,0),(241,0)]:
                obj.location.x=x+obj['slide_m']*ratio
                obj.keyframe_insert('location',index=0,frame=frame)
        radius=obj.get('rolling_radius_m',obj.get('pitch_radius_m',None))
        if radius is not None:
            # The separate pinion and tyre have different rolling radii.
            driver=obj.driver_add('rotation_euler',1).driver
            var=driver.variables.new()
            var.name='travel'
            var.type='SINGLE_PROP'
            var.targets[0].id=root
            var.targets[0].data_path='location[0]'
            driver.expression='travel / '+str(radius)
    for frame,d in ((1,0.),(150,0.),(241,4.8)):
        root.location.x=d
        root.keyframe_insert('location',index=0,frame=frame)
    for k,f in [('Closed',1),('Doors open',50),('Doors close',105),('Dispatch',150)]:
        scene.timeline_markers.new(k,frame=f)
    scene.frame_set(1)


def inventory(meshes):
    bpy.context.view_layer.update()
    bounds=[obj.matrix_world@Vector(p) for obj in meshes for p in obj.bound_box]
    return dict(meshes=len(meshes),triangles=sum(len(o.data.loops)-2*len(o.data.polygons) for o in meshes),
                bounds_m=[[round(op(p[i] for p in bounds),5) for i in range(3)] for op in (min,max)],
                seats=sum(o.get('seat_count',0) for o in meshes),
                wheelchair_places=sum(o.get('wheelchair_places',0) for o in meshes),
                doors=len([o for o in meshes if 'slide_m' in o]),
                wheelsets=len([o for o in meshes if 'rolling_radius_m' in o]),
                pinions=len([o for o in meshes if 'pitch_radius_m' in o]))


def save_assets(directory):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    directory.mkdir(parents=True,exist_ok=True)
    scene=bpy.context.scene
    scene.unit_settings.system='METRIC'
    root,_,meshes=make(True)
    receipt=inventory(meshes)
    receipt['model']='Bhe 4/6 3091 • original visual approximation'
    receipt['units']='m'
    receipt['GLB']='raised collectors, doors shut, editable individual parts, no display track'
    receipt['blend']='straight rail test, 24 fps, 241 frames, doors and rolling gears'
    print(receipt,flush=True)
    if not math.isclose(receipt['bounds_m'][1][0]-receipt['bounds_m'][0][0],34.6,abs_tol=.001):
        raise ValueError('Unexpected train length')
    export=directory/'POLARIS-3091.glb'
    bpy.ops.export_scene.gltf(filepath=str(export),export_format='GLB',export_animations=False,
                              export_yup=True,export_extras=True,export_cameras=False,export_lights=False)
    track=polaris_track.build(length=48,wires=True)
    fixture=empty('Display track | 48 m tangent')
    for obj in track:obj.parent=fixture
    animate(scene,root,meshes)
    import terrain_view
    terrain_view.environment(scene,1600,32)
    bpy.ops.object.camera_add(location=(28.,15.,4.9))
    camera=scene.camera=bpy.context.object
    camera.data.lens=43.
    camera.rotation_euler=(Vector((5.,0.,1.7))-camera.location).to_track_quat('-Z','Y').to_euler()
    bpy.ops.object.select_all(action='DESELECT')
    root.select_set(True)
    bpy.context.view_layer.objects.active=root
    for screen in bpy.data.screens:
        for area in screen.areas:
            if area.type=='VIEW_3D':
                v=area.spaces.active
                v.overlay.show_overlays=False
                v.region_3d.view_perspective='CAMERA'
                v.shading.color_type='MATERIAL'
                v.shading.light='STUDIO'
    bpy.context.preferences.filepaths.save_version=0
    bpy.ops.wm.save_as_mainfile(filepath=str(directory/'POLARIS-3091.blend'),compress=True)
    (directory/'POLARIS-3091.json').write_text(json.dumps(receipt,indent=2,ensure_ascii=False)+'\n',encoding='utf8')


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('output',type=Path)
    save_assets(p.parse_args(sys.argv[sys.argv.index('--')+1:]).output.resolve())
