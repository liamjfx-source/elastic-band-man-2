"""Classic Coil right-hand drive. Art +X left, facing -Y, centimetres.

The clip's time is a steering coordinate. Neither the car nor the controls
are driven from the pose. The existing public 47-bone armature supplies
all four two-link chains and the exact palm offsets.
"""
from pathlib import Path
import sys
from math import sin, cos, radians
from mathutils import Vector as V

HERE=Path(__file__).resolve().parent
COIL=HERE.parent/'ClassicCoil'
sys.path.insert(0,str(COIL))
from motion import Pose, rot
from skin import sides, digits

CLIPS={'Yoke':(60,False)}
MARK={'Left':0,'Centre':30,'Right':60}


def sample(arm,name,t):
    if name!='Yoke' or not 0.<=t<=1.:
        raise ValueError(name)
    steer=2.*t-1.
    angle=38.*steer
    theta=radians(angle)
    p=Pose(arm)
    p.put('root')
    p.put('pelvis',V((0.,0.,80.)),rot(-4.,0.,-2.*steer))
    # Brace hips against the bolster. Shoulders follow the hands. The
    # driver looks through the turn with less roll than the shoulder line.
    for bone,k in (('spine_01',.32),('spine_02',.67),('spine_03',1.)):
        p.put(bone,rotation=rot(-6.+3.5*abs(steer),-4.*steer*k,-9.*steer*k))
    p.put('neck_01',rotation=rot(1.,-2.5*steer,-13.*steer))
    p.put('head',rotation=rot(1.+1.6*abs(steer),-1.9*steer,-17.*steer))
    for s,side in sides:
        # Two distinct footrests. The seat pan is lower than a gondola's.
        ankle=(s*12.,-60.+s*2.6,65.+s)
        toe=rot(-13.,-s*2.,-s*4.)
        p.solve('thigh'+side,'calf'+side,'foot'+side,ankle,(s*.11,-.43,.94),toe,1.02)
        p.put('ball'+side,rotation=toe)
        p.put('clavicle'+side,rotation=rot(3.4*s*steer,-s*3.,-5.*steer))
        centre=V((s*18.*cos(theta),-42.,120.+s*18.*sin(theta)))
        palm=rot(0.,-angle,0.) @ rot(-74.,-s*8.,s*5.)
        finger=p.bones['middle_01'+side].head_local
        rest=p.bones['hand'+side].head_local
        wrist=centre-(palm @ ((finger-rest)*.72))
        p.solve('upperarm'+side,'lowerarm'+side,'hand'+side,wrist,
                (s*.78,.54,-.94),palm,1.06)
        for digit in digits:
            thumb=digit=='thumb'
            for k in (1,2,3):
                p.put(f'{digit}_0{k}'+side,rotation=palm @ rot(
                    -(12. if thumb else 23.)*k, s*7. if thumb else 0., s*12.*k if thumb else 0.))
    return p
