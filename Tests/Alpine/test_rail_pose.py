"""Bake, re-import and check the independent POLARIS seat action in Blender."""
import bpy
from mathutils import Vector
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Alpine'))
import rail_pose as rail


def main():
    with TemporaryDirectory() as folder:
        dst=Path(folder)/'R48 Seat'
        rail.run(dst)
        src=dst/(rail.CLIP+'.fbx')
        assert src.read_bytes().startswith(b'Kaydara FBX Binary')
        assert set(dst.iterdir())=={src}
        try:rail.run(dst)
        except ValueError:pass
        else:raise AssertionError('Existing file changed')
        scene=bpy.context.scene
        arm=scene.objects['Armature']
        expected=[]
        for frame in range(1,74):
            scene.frame_set(frame)
            target=rail.train_pose(arm,(frame-1)/72.)
            for name,matrix in target.world.items():
                assert (arm.pose.bones[name].matrix.translation-matrix.translation).length<.002,name
            expected.append({b.name:b.matrix.copy() for b in arm.pose.bones})
        bpy.ops.wm.read_factory_settings(use_empty=True)
        scene=bpy.context.scene
        scene.unit_settings.system='METRIC'
        scene.unit_settings.scale_length=.01
        scene.render.fps=30
        scene.render.fps_base=1
        result=bpy.ops.import_scene.fbx(filepath=str(src),use_anim=True,anim_offset=1.,
                use_custom_normals=False,use_image_search=False,automatic_bone_orientation=False)
        assert 'FINISHED' in result and not bpy.data.meshes
        assert len(scene.objects)==1
        loaded=scene.objects[0]
        assert loaded.type=='ARMATURE' and len(loaded.pose.bones)==47
        assert loaded.animation_data.action is not None
        assert abs(loaded.animation_data.action.frame_range[1]-loaded.animation_data.action.frame_range[0]-72.)<.002
        # FBX poses are compared in armature space, as in the original
        # Classic Coil exporter. The scene importer adds its own basis.
        assert abs(loaded.matrix_world.to_scale().x-1.)<1.e-5
        worst=0.
        for index,sample in enumerate(expected):
            scene.frame_set(index+round(loaded.animation_data.action.frame_range[0]))
            for name,matrix in sample.items():
                actual=loaded.pose.bones[name].matrix
                for test in (Vector((0.,0.,0.)),Vector((1.,2.,3.))):
                    difference=((actual@test)-(matrix@test)).length
                    worst=max(difference,worst)
                    # FBX rotation and translation quantization under 0.2 mm.
                    assert difference<.02,(index,name,difference,actual,matrix)
        print('R48 pose FBX round trip PASS, 73 frames x 47 bones, maximum error cm',worst)


if __name__=='__main__':
    main()
