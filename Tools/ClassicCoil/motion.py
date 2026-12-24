"""In-place Classic Coil action library. Bake the pole-vector IK before FBX export."""
import bpy as b
from mathutils import Vector as V, Quaternion, Matrix, Euler
from math import sin,cos,pi,tau,radians,sqrt
from skin import sides,digits
from pathlib import Path
import json

# Values are the number of 30 Hz intervals including the seam to the next loop.
CLIPS={'Idle':90,'Walk':24,'Run':18,'Jump':12,'Fall':27,'Land':10,'Grab':8,
       'Hang':48,'Climb':15,'Stretch':38,'Grapple':24,'Release':10,
       'Lift':72,'Coaster':36,'Ski':48}
def smooth(t):
    t=max(0,min(1,t))
    return t*t*(3-2*t)
def rot(x=0,y=0,z=0):
    return Euler(tuple(map(radians,(x,y,z))),'XYZ').to_quaternion()

class Pose:
    def __init__(self,arm):
        self.bones=arm.data.bones
        self.world={}
    def put(self,n,point=None,rotation=None):
        bone=self.bones[n]
        rest=bone.matrix_local
        mat=(self.world[bone.parent.name]@bone.parent.matrix_local.inverted()@rest
             if bone.parent else rest.copy())
        if point is None:point=mat.translation
        if rotation is not None:
            mat=(rotation@rest.to_quaternion()).to_matrix().to_4x4()
        mat.translation=point
        self.world[n]=mat
        return mat.translation.copy()
    def solve(self,first,second,end,target,pole,rot_end,extension=1.0):
        # Two segment chain. Distribute excess reach equally in proportion to
        # rest lengths, keeping the parent and collision capsule unscaled.
        a=self.put(first)
        m=self.bones[second].head_local-self.bones[first].head_local
        n=self.bones[end].head_local-self.bones[second].head_local
        delta=V(target)-a
        direction=delta.normalized()
        scale=max(1,min(extension,delta.length/(.984*(m.length+n.length))))
        l1,l2=m.length*scale,n.length*scale
        d=min(delta.length,l1+l2-.08)
        d=max(d,abs(l1-l2)+.08)
        along=(l1*l1-l2*l2+d*d)/(2*d)
        up=V(pole)-direction*direction.dot(V(pole))
        elbow=a+direction*along+up.normalized()*sqrt(max(0,l1*l1-along*along))
        c=a+direction*d
        self.put(first,a,m.rotation_difference(elbow-a))
        self.put(second,elbow,n.rotation_difference(c-elbow))
        self.put(end,c,rot_end)
    def bake(self,arm,frame,prev):
        for bone in self.bones:
            name=bone.name
            mat=self.world[name]
            if bone.parent:
                mat=bone.parent.matrix_local@self.world[bone.parent.name].inverted()@mat
            mat=bone.matrix_local.inverted()@mat
            p=arm.pose.bones[name]
            q=mat.to_quaternion()
            if name in prev and q.dot(prev[name])<0:q.negate()
            prev[name]=q
            p.rotation_mode='QUATERNION'
            p.rotation_quaternion=q
            p.location=mat.translation
            for prop in ('location','rotation_quaternion'):
                p.keyframe_insert(data_path=prop,frame=frame,group=name)

def pose(arm,action,t):
    p=Pose(arm)
    w=t*tau
    wave=sin(w)
    stride=action in ('Walk','Run')
    run=action=='Run'
    seat=action in ('Lift','Coaster')
    coaster=action=='Coaster'
    land=sin(pi*smooth(t)) if action=='Land' else 0
    wind=smooth(t) if action=='Stretch' else 0
    jump=smooth(t) if action=='Jump' else 0
    reach=smooth(t*1.6) if action=='Grab' else float(action=='Hang')
    climb=smooth(t) if action=='Climb' else 0
    release=1-smooth(t) if action=='Release' else 0
    sway=0; drop=-1.2; lean=1; twist=0; nod=0
    if stride:
        sway=(1.6 if run else 2.7)*wave
        drop=(-4 if run else -3)-(3 if run else 1.75)*cos(2*w)
        lean=(14 if run else 6)+1.8*sin(2*w)
        twist=(12 if run else 8)*cos(w)
    elif seat:
        lean=(8+5*wave if coaster else -5+1.4*wave)
        twist=4*wave;nod=4*sin(2*w);drop=0
    elif action=='Ski':
        lean=21+2*wave;drop=-13;sway=6*wave;twist=6*wave
    elif action=='Climb':
        drop=-9*sin(pi*t);lean=23*sin(pi*t);twist=9*sin(w)
    elif action=='Hang':
        sway=2*wave;lean=-4+1.4*wave;nod=-11
    elif action=='Fall':
        lean=6+3*wave;twist=5*wave;nod=13+3*wave
    elif action=='Grapple':
        lean=-9+2*wave;twist=-12;nod=-14
    elif action=='Idle':
        sway=1.4*wave;drop=-1.8+.72*wave;nod=2.5*sin(w+.6);twist=3*wave
    else:
        drop-=17*land+14*wind
        lean+=22*land+20*wind+13*release-5*jump
        nod+=10*land-9*wind-10*jump
    p.put('root')
    p.put('pelvis',V((sway,0,80+drop)),rot(0,sway*.5,-twist*.35))
    for bone,f in [('spine_01',.3),('spine_02',.65),('spine_03',1)]:
        p.put(bone,rotation=rot(lean*f,-sway*f,twist*f))
    p.put('neck_01',rotation=rot(lean*.7+nod*.4,-sway*.6,twist*.7))
    p.put('head',rotation=rot(lean*.32+nod,-sway*.65,twist*.32))
    for sign,s in sides:
        phase=(t+(.5 if sign<0 else 0))%1
        step=cos(tau*phase)
        swing=sin(tau*phase)
        fx,fy,fz=14.3*sign,sign*6.2,9.5
        pitch=toe=0
        hx,hy,hz=sign*29.2,-9.2,70+sign*2.2
        grip=.13+.06*wave;lift=0;curl=0;extent=1.03
        if stride:
            contact=.34 if run else .52
            flight=max(0,(phase-contact)/(1-contact))
            # In contact the foot travels backwards at uniform speed.
            amplitude=32 if run else 23
            fy=amplitude*((2*phase/contact-1) if phase<contact else 1-2*smooth(flight))
            fz+=(29 if run else 12)*sin(pi*flight)**1.6
            pitch=-(43 if run else 23)*sin(tau*flight)*sin(pi*flight)
            toe=12*sin(pi*flight)
            fx=sign*(10 if run else 11)
            hy=-12+(40 if run else 28)*step
            hx=sign*(23+4*abs(step))
            hz=(99 if run else 81)-(11 if run else 7)*step+4*abs(swing)
            curl=-37 if run else -15
            grip=.72 if run else .4
        elif seat:
            fx=sign*12;fy=-44+(2 if coaster else 5)*sin(w+sign*.4);fz=40
            pitch=-7+4*wave
            hx=sign*21;hy=-38;hz=(104 if coaster else 87)+1.5*wave
            curl=-48;grip=.96 if coaster else .33
        elif action=='Ski':
            fx=sign*15;fy=0;hx=sign*43+sway;hy=-36;hz=81+4*sign*wave;grip=.8
        elif action in ('Grab','Hang','Climb'):
            if action=='Climb':reach=1
            # Edge in capsule space is 62 forward, 48 above the centre.
            # The climb has separate pull-up and push-off portions.
            pull=smooth(t/.48) if action=='Climb' else 0
            over=smooth((t-.48)/.52) if action=='Climb' else 0
            hx=sign*(29-6*reach+6*over)
            hy-=reach*(49-44*over)
            hz+=reach*(68-78*pull+12*over)
            fz+=reach*(9+sign*5)+35*pull*(1-over)*(1+.46*sign)
            fy+=reach*(10+2*wave)-37*pull*(1-over)
            lift=reach*10*(1-over);grip=.15+.83*reach*(1-over);curl=-66*reach*(1-over)
            extent=1.4
        elif action=='Grapple':
            if sign==-1:
                hx=-19;hy=-113+4*wave;hz=166+4*wave;extent=2.2;curl=-98;grip=.98;lift=14
            else:
                hx=47;hy=22;hz=94+4*wave;grip=.32
            fz+=11+6*sign;fy+=22*sign
        elif action=='Fall':
            hx=sign*(68+2*wave);hy=-16+sign*11;hz=146+sign*14*wave
            fz=23+sign*8;fy=sign*19;lift=14;curl=-32;grip=.08
        elif action in ('Jump','Release'):
            a=jump+release
            hx+=sign*13*a;hy-=a*(36+20*sign);hz+=a*(67+17*sign)
            fz+=a*(24-11*sign);fy+=a*sign*24;lift=12*a;curl=-74*a;grip=.35
            extent=1.35
        elif action in ('Land','Stretch'):
            hx+=sign*(16*land+12*wind)
            hy+=44*wind-21*land;hz+=27*wind+4*land
            curl=18*wind-19*land;grip=.3+.6*wind
        else:
            hy+=2.4*sin(w+sign*.52);hx+=sway;hz+=1.5*wave
        p.solve('thigh'+s,'calf'+s,'foot'+s,(fx,fy,fz),(sign*.16,-1,-.06),rot(pitch),1.025)
        p.put('ball'+s,rotation=rot(pitch+toe))
        p.put('clavicle'+s,rotation=rot(lean*.65,-sign*lift,twist))
        p.solve('upperarm'+s,'lowerarm'+s,'hand'+s,(hx,hy,hz),
                (sign*.62,.94,-.45),rot(curl,-sign*lift),extent)
        for digit in digits:
            # Existing digits are compact rounded coils, so curl is relative to the fist.
            angle=0
            for k in range(1,4):
                angle+=grip*(11 if digit=='thumb' else 18)
                p.put(digit+'_0'+str(k)+s,rotation=rot(curl-angle,-sign*lift,
                      sign*angle*.6 if digit=='thumb' else 0))
    return p

def animate(arm,scene,export):
    arm.animation_data_create()
    for name,duration in CLIPS.items():
        action=b.data.actions.new('AN_Coil_'+name)
        action.use_fake_user=True
        arm.animation_data.action=action
        scene.frame_start=1;scene.frame_end=duration+1
        prev={}
        for i in range(duration+1):
            pose(arm,name,i/duration).bake(arm,i+1,prev)
        scene.frame_set(1)
        export(action.name+'.fbx',arm)
    arm.animation_data.action=b.data.actions['AN_Coil_Idle']
    scene.frame_end=1+CLIPS['Idle']
    scene.frame_set(1)
    b.ops.wm.save_as_mainfile(filepath=str(Path('CoilActions.blend').resolve()),compress=True)
    Path('actions.json').write_text(json.dumps(CLIPS,indent=2))
