"""Run from private output directory. Never modify the study or game."""
from weave import *
from skin import rig,skin
import json,sys
b.ops.wm.read_factory_settings(use_empty=True)
scene=b.context.scene
scene.unit_settings.system='METRIC'
scene.unit_settings.scale_length=.01
scene.render.fps=30
scene.render.fps_base=1
def export(path,arm,ob=None):
    b.ops.object.select_all(action='DESELECT')
    arm.select_set(True)
    if ob:ob.select_set(True)
    b.context.view_layer.objects.active=arm
    b.context.view_layer.update()
    result=b.ops.export_scene.fbx(filepath=str(Path(path).resolve()),
        use_selection=True,object_types={'ARMATURE','MESH'} if ob else {'ARMATURE'},
        apply_unit_scale=True,apply_scale_options='FBX_SCALE_UNITS',axis_forward='-Y',axis_up='Z',
        use_space_transform=False,add_leaf_bones=False,use_mesh_modifiers=False,
        mesh_smooth_type='FACE',use_tspace=False,use_triangles=False,
        bake_anim=not ob,bake_anim_use_nla_strips=False,bake_anim_use_all_actions=False,
        bake_anim_force_startend_keying=True,bake_anim_simplify_factor=0,
        path_mode='STRIP',embed_textures=False)
    assert 'FINISHED' in result

def model():
    atlas()
    objects=read_choice()
    arm=rig()
    material=b.data.materials.new('Rubber')
    material.use_nodes=True
    nodes=material.node_tree.nodes
    shader=nodes.get('Principled BSDF')
    sample=nodes.new('ShaderNodeTexImage')
    sample.image=b.data.images.load(str(Path('T_Classic.png').resolve()))
    sample.image.alpha_mode='CHANNEL_PACKED'
    sample.image.pack()
    shader.inputs['Roughness'].default_value=.40
    links=material.node_tree.links
    links.new(sample.outputs['Color'],shader.inputs['Base Color'])
    links.new(sample.outputs['Alpha'],shader.inputs['Specular IOR Level'])
    rough=nodes.new('ShaderNodeTexImage')
    rough.image=b.data.images.load(str(Path('T_Rubber_R.png').resolve()))
    rough.image.colorspace_settings.name='Non-Color'
    rough.image.pack()
    links.new(rough.outputs['Color'],shader.inputs['Roughness'])
    sample.location=(-500,300)
    rough.location=(-500,-40)
    shader.location=(-100,300)
    info={'choice':DIGEST,'bones':[bone.name for bone in arm.data.bones],
          'morphs':KEYS,'textures':list(PALETTES),'lods':[]}
    for lod in range(3):
        ob,pos,blocks=create(objects,lod)
        ob.data.materials.append(material)
        skin(arm,ob,pos,blocks)
        path='SK_Coil_LOD%d.fbx'%lod
        info['lods'].append(dict(file=path,vertices=len(pos),triangles=2*len(ob.data.polygons)))
        export(path,arm,ob)
        print(info['lods'][-1],flush=True)
        ob.hide_render=bool(lod)
        ob.hide_set(bool(lod))
    with b.data.libraries.load(str(Path('CoilActions.blend').resolve())) as (src,dst):
        dst.actions=[n for n in src.actions if n.startswith('AN_Coil_')]
    for action in dst.actions: action.use_fake_user=True
    arm.animation_data_create()
    arm.animation_data.action=b.data.actions['AN_Coil_Idle']
    scene.frame_start=1
    scene.frame_end=91
    scene.frame_set(1)
    Path('authoring.json').write_text(json.dumps(info,indent=2))
    b.ops.wm.save_as_mainfile(filepath=str(Path('ClassicCoil.blend').resolve()),compress=True)

if __name__=='__main__':
    if 'motion' in sys.argv:
        from motion import animate
        animate(rig(),scene,export)
    else:
        model()
