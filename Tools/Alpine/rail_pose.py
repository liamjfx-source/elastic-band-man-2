"""Bake a separate POLARIS seat loop using the public 47-bone rig recipe.

Run with Blender --background --factory-startup. No character asset, .blend
file or external clip is read. The original lift and coaster remain untouched.
"""
import argparse
import json
from pathlib import Path
import sys
import bpy
from mathutils import Vector

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/ClassicCoil'))
from motion import pose,rot
from skin import rig,sides

# Unreal measurements under the previous Lift pose, #66. Keep the hip
# reference near the middle of the observed 4.91-5.05 cm gap and move the
# ankles another 5.67 cm. Let the bands lengthen below the knees instead
# of pushing the thighs through the cushion. All coordinates are centimetres.
PELVIS_Z=136.75
ANKLE_Z=34.33
FRAMES=72
CLIP='AN_Coil_R48Seat'


def train_pose(arm,t):
    seated=pose(arm,'Lift',t)
    for sign,s in sides:
        upper,lower,foot,ball=(b+s for b in ('thigh','calf','foot','ball'))
        hip=seated.world[upper].translation.copy()
        # Retain the rest femur length and aim the knees along the pan.
        # Give the toes slight separation and keep soles fixed during sway.
        m=seated.bones[lower].head_local-seated.bones[upper].head_local
        n=seated.bones[foot].head_local-seated.bones[lower].head_local
        shin=Vector((sign*10.9,-39.,78.45))
        knee=hip+(shin-hip).normalized()*m.length
        ankle=Vector((sign*12.1,-42.5+1.2*sign,ANKLE_Z))
        seated.put(upper,hip,m.rotation_difference(knee-hip))
        seated.put(lower,knee,n.rotation_difference(ankle-knee))
        seated.put(foot,ankle,rot(-3.))
        seated.put(ball,rotation=rot(-3.))
    return seated


def bake(arm,scene):
    if len(arm.data.bones)!=47:raise ValueError('Unexpected Classic Coil rig')
    action=bpy.data.actions.new(CLIP)
    arm.animation_data_create()
    arm.animation_data.action=action
    scene.frame_start=1
    scene.frame_end=FRAMES+1
    previous={}
    for frame in range(FRAMES+1):
        train_pose(arm,frame/FRAMES).bake(arm,frame+1,previous)
    scene.frame_set(1)


def run(out):
    if not bpy.app.background or bpy.data.filepath:
        raise ValueError('Use a fresh background factory session without a donor')
    out=out.resolve()
    if (out.exists() or not out.parent.is_dir() or ROOT in out.parents or
            any((p/'.git').is_file() or (p/'.git/HEAD').is_file() or
                (p/'ElasticBandManV2.uproject').exists() for p in out.parents)):
        raise ValueError('Use a new local output outside a checkout or project')
    bpy.ops.wm.read_factory_settings(use_empty=True)
    scene=bpy.context.scene
    scene.name=CLIP
    scene.unit_settings.system='METRIC'
    scene.unit_settings.scale_length=.01
    scene.render.fps=30
    scene.render.fps_base=1
    arm=rig()
    bake(arm,scene)
    if len(scene.objects)!=1 or arm.type!='ARMATURE' or bpy.data.meshes:
        raise ValueError('Only the public armature may be baked')
    out.mkdir(mode=0o700)
    dst=out/(CLIP+'.fbx')
    bpy.context.view_layer.objects.active=arm
    arm.select_set(True)
    result=bpy.ops.export_scene.fbx(filepath=str(dst),use_selection=True,object_types={'ARMATURE'},
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
        use_space_transform=False,add_leaf_bones=False,use_mesh_modifiers=False,
        bake_anim=True,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,
        bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0,
        path_mode='STRIP',embed_textures=False)
    if 'FINISHED' not in result or not dst.is_file():raise ValueError('Animation export failed')
    print(json.dumps(dict(clip=CLIP,bones=47,frames=73,hz=30,period_s=2.4,hip_cm=PELVIS_Z,
                           ankle_cm=ANKLE_Z,mesh_count=0,bytes=dst.stat().st_size)))


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out',type=Path)
    start=sys.argv.index('--')+1 if '--' in sys.argv else 1
    run(cli.parse_args(sys.argv[start:]).out)
