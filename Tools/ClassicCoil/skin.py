"""Rest-pose rig derived from the approved centre lines. Facing -Y, +X is left."""
import bpy as b
import numpy as np
from mathutils import Vector

sides=[(-1,'_r'),(1,'_l')]
digits=['index','middle','ring','thumb']
def rig():
    data=b.data.armatures.new('ElasticSkeleton')
    obj=b.data.objects.new('Armature',data)
    b.context.scene.collection.objects.link(obj)
    b.context.view_layer.objects.active=obj
    obj.select_set(True)
    b.ops.object.mode_set(mode='EDIT')
    def joint(name,start,end,parent=None):
        bone=data.edit_bones.new(name)
        bone.head=start; bone.tail=end
        if parent: bone.parent=data.edit_bones[parent]
        return bone
    joint('root',(0,0,0),(0,0,9))
    parent='root'
    for name,lo,hi in [('pelvis',80,89),('spine_01',89,103),('spine_02',103,117),
                       ('spine_03',117,128),('neck_01',128,135),('head',135,166)]:
        joint(name,(0,0,lo),(0,0,hi),parent)
        parent=name
    for sign,s in sides:
        def chain(names,pts,parent):
            for name,p,q in zip(names,pts,pts[1:]):
                joint(name+s,(sign*p[0],*p[1:]),(sign*q[0],*q[1:]),parent)
                parent=name+s
        h=66+2.2*sign
        chain(['clavicle','upperarm','lowerarm','hand'],
              [(2,0,126),(12.6,0,129.39),(26.57,1.7,h+30.5),(29.2,-9.2,h+4),
               (29.2,-12,h-4)],'spine_03')
        for i,digit in enumerate(digits):
            x=29.2+(i-1)*3.5
            z=h-6.4+abs(i-1)
            path=[(x,-11,z+3.4),(x,-13,z+.9),(x,-15,z-1.7),(x,-16,z-3.4)]
            if i==3: path=[(26,-12,h+4),(24,-13.5,h+2),(23,-15,h),(23,-16,h-3)]
            chain([digit+'_0'+str(k) for k in range(1,4)],path,'hand'+s)
        y=sign*6.2
        chain(['thigh','calf','foot','ball'],
              [(5.6,0,80),(12.44,y-3,40.8),(14.3,y,9.5),(14.3,y-11,5),
               (14.3,y-19,5)],'pelvis')
    b.ops.object.mode_set(mode='OBJECT')
    return obj

def skin(arm,mesh,xyz,blocks):
    groups={bone.name:mesh.vertex_groups.new(name=bone.name) for bone in arm.data.bones}
    weights=np.zeros((len(xyz),len(groups)),dtype='f')
    for part,j,start,end in blocks:
        x,y,z=xyz[start:end].T
        def bind(name,v=1):
            weights[start:end,groups[name].index]=v
        def ramp(t):
            w=np.clip(t,0,1)
            return w*w*(3-2*w)
        def chain(t,names,edges):
            before=1
            for name,(a,d) in zip(names,edges):
                after=ramp((t-a)/(d-a))
                bind(name,before-after)
                before=after
            bind(names[-1],before)
        if part!='Elastic':
            neck=.22*ramp((134-z)/7)
            bind('neck_01',neck);bind('head',1-neck)
        elif j<57:
            chain(z,['pelvis','spine_01','spine_02','spine_03','neck_01'],
                  [(83,96),(96,110),(110,123),(123,136)])
        else:
            sign,s=sides[(j-57)//182]
            k=(j-57)%182
            h=66+2.2*sign
            if k<42:
                chain(z,['foot'+s,'calf'+s,'thigh'+s,'pelvis'],
                      [(6,15),(34,48),(76,86)])
            elif k<70:
                chain(-y+sign*6.2,['foot'+s,'ball'+s],[(8,16)])
            elif k<114 or k==181:
                # Long ramps distribute additional forearm length on grapple.
                chain(z,['hand'+s,'lowerarm'+s,'upperarm'+s,'clavicle'+s],
                      [(h+1,h+14),(h+21,h+40),(123,135)])
            elif k<135:
                bind('hand'+s)
            else:
                i=min(3,(k-135)//11)
                t=h-z-6.4+abs(i-1) if i<3 else h-z+1
                chain(t,['hand'+s]+[digits[i]+'_0'+str(n)+s for n in (1,2,3)],
                      [(-4,-1.8),(-1.8,.7),(.7,3.1)])
    assert weights.min()>=0 and np.allclose(weights.sum(axis=1),1)
    # Bucket to 8-bit influences. Each vertex is on at most one joint transition.
    for name,g in groups.items():
        w=np.floor(255*weights[:,g.index]+.5).astype(int)
        ids=np.nonzero(w)[0]
        if name!='root' and not len(ids):
            raise ValueError('Unweighted '+name)
        order=ids[np.argsort(w[ids])]
        for bucket in np.split(order,np.nonzero(np.diff(w[order]))[0]+1):
            if len(bucket):g.add(bucket.tolist(),float(w[bucket[0]])/255,'REPLACE')
    mesh.parent=arm
    mesh.modifiers.new('ElasticSkin','ARMATURE').object=arm
