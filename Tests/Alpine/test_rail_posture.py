"""Render-free Blender check of the real rig motion and rail camera geometry.

Run in factory background mode. Uses public recipes and the original project
train only. No hero skin, material, scene, master mesh or export is needed.
"""
from itertools import product
from math import asin, atan2, cos, hypot, radians, sin, tan
from pathlib import Path
import sys


def main():
    import bpy
    if not bpy.app.background:raise RuntimeError('Use a clean background Blender process')
    from mathutils import Vector as V, Matrix
    from mathutils.bvhtree import BVHTree
    import numpy as np
    root=Path(__file__).resolve().parents[2]
    sys.path[:0]=[str(root/'Tools/Alpine'),str(root/'Tools/ClassicCoil')]
    from motion import pose,CLIPS
    from skin import rig
    import rail_vehicle
    import rail_pose
    fitted='--fitted' in sys.argv

    modes=np.loadtxt(sys.argv[sys.argv.index('--')+1])
    assert modes.shape==(9,11) and CLIPS['Lift']==72
    arm=rig()
    assert len(arm.data.bones)==47

    def joints(t):
        key=rail_pose.train_pose(arm,t) if fitted else pose(arm,'Lift',t)
        for name,matrix in key.world.items():
            if name=='root':continue
            def centre(p):
                # The source skeleton faces -Y. Seat it facing +X with its
                # 80 cm rest pelvis projected onto the real cushion anchor.
                return V((769.5-p.y,54.4-p.x,(rail_pose.PELVIS_Z if fitted else 141.7)+p.z-80.))
            yield name,centre(matrix.translation)
            if name in ('head','ball_l','ball_r'):
                yield name+'_end',centre(matrix @ V((0.,arm.data.bones[name].length,0.)))

    loop=[dict(joints(n/72.)) for n in range(73)]
    assert all((p-loop[-1][key]).length<.001 for key,p in loop[0].items())
    if fitted:
        for s in ('_l','_r'):
            for sample in loop:
                foot=sample['foot'+s]
                knee=sample['calf'+s]
                assert (foot-loop[0]['foot'+s]).length<.0001
                assert 90.<foot.z<92. and 134.<knee.z<136. and 804.<knee.x<813.
                assert abs((sample['thigh'+s]-knee).length-arm.data.bones['thigh'+s].length)<.001
                ratio=(foot-knee).length/arm.data.bones['calf'+s].length
                assert 1.25<ratio<1.43,ratio
    vertices=[]
    faces=[]
    for (g,_,kind),v,f in rail_vehicle.batches(rail_vehicle.GLB):
        if g!=0 or kind==1:continue
        p=v['point'].astype(float)
        x=p[f,0]
        keep=(x.max(1)>615.) & (x.min(1)<1020.)
        if not np.any(keep):continue
        faces.extend((f[keep]+len(vertices)).tolist())
        vertices.extend(p.tolist())
    tree=BVHTree.FromPolygons(vertices,faces,all_triangles=True)
    assert len(faces)>4000

    def visible(a,b):
        d=b-a
        return tree.ray_cast(a,d.normalized(),d.length)[0] is None

    def margin(eye,forward,right,up,point,radius,half):
        # A padded sphere at every bone. The test is conservative at oblique
        # angles and includes finger tips, skull, heel and toe extremities.
        d=point-eye
        x=d.dot(forward)
        assert x>radius
        def edge(axis):
            h=abs(d.dot(axis))
            return tan(atan2(h,x)+asin(radius/hypot(h,x)))
        return edge(right)/half[0],edge(up)/half[1]

    eye=V(modes[0,:3])
    window=V(modes[0,8:])
    assert tree.find_nearest(eye)[3]>18. and tree.find_nearest(window)[3]>18.
    # A narrow far-side toe can be hidden by a facing cushion. Both ankles,
    # shins, knees, hips, hands, elbows, shoulders and head must remain visible.
    checks=0
    for sample in loop:
        for k,p in sample.items():
            if not k.startswith('ball_'):
                assert visible(eye,p),k
                checks+=1
            radius=24. if k in ('head','head_end') else 10.
            assert p.y+radius<window.y,k
    assert not visible(V((859.,-6.,195.)),loop[0]['foot_r'])

    max_x=max_y=0.
    for i,mode in enumerate(modes):
        forward=(V(mode[3:6])-eye).normalized()
        right=V((0,0,1)).cross(forward).normalized()
        up=forward.cross(right)
        half=tan(radians(mode[6])*.5)
        for sample in loop:
            for key,p in sample.items():
                if i and key not in ('head','head_end'):continue
                pad=12. if key in ('head','head_end') else 7.
                u,v=margin(eye,forward,right,up,p,pad,(half,half/mode[7]))
                if not i:
                    max_x=max(max_x,u)
                    max_y=max(max_y,v)
                    assert u<.85 and v<.87,(key,u,v)
                else:assert u<1. and v<1.,(key,u,v)
        # A coach-local composition remains in frame on the steepest grades.
        for tilt,heading in product((-13.,0.,13.),(-179.,-90.,45.,179.)):
            rotate=Matrix.Rotation(radians(heading),3,'Z')@Matrix.Rotation(radians(tilt),3,'Y')
            head=loop[18]['head_end']
            base=margin(eye,forward,right,up,head,12.,(half,half/mode[7]))
            tilted=margin(*(rotate@v for v in (eye,forward,right,up,head)),12.,(half,half/mode[7]))
            assert np.allclose(base,tilted,atol=2.e-6)
    # All four corners aim out of the occupied side at every allowed pan,
    # including the scripted Ascent shot. A head behind that plane cannot enter.
    span=tan(radians(87.)*.5)
    for yaw,pitch,u,v in product(range(56,121),range(-15,18),(-span,span),(-span/1.33,span/1.33)):
        angle,elev=radians(yaw),radians(pitch)
        outward=sin(angle)*cos(elev)+u*cos(angle)-v*sin(angle)*sin(elev)
        assert outward>0.
    print('R48 framing PASS',checks,'joint rays, 73 poses, 9 zoom levels,',
          'maximum padded neutral half-frame X/Y',round(max_x,4),round(max_y,4))


if __name__=='__main__':main()
