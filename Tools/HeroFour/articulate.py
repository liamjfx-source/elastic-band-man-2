"""Coordinate the facial wrap and mouth sleeve, preserving the neutral mesh."""
import bpy as b, numpy as np, math
from pathlib import Path
for i in range(1,5):
    src=Path(f'private/{i}.blend').resolve()
    b.ops.wm.open_mainfile(filepath=str(src))
    head=next(o for o in b.context.scene.objects if o.name.startswith('Head'))
    mouth=next(o for o in b.context.scene.objects if o.name.startswith('Mouth'))
    rad=[.205,.184,.221,.236][i-1]
    rx=rad*[1.04,.99,1.12,1.01][i-1]*math.sin([.65,.69,.61,.715][i-1])
    hz=1.685-rad*1.028
    for obj in (mouth,head):
        if obj==head:obj.shape_key_add(name='Basis')
        keys=obj.data.shape_keys.key_blocks
        base=np.empty(len(keys[0].data)*3,dtype='f')
        keys[0].data.foreach_get('co',base)
        xyz=base.reshape(-1,3)
        x,y,z=xyz[:,0],xyz[:,1],xyz[:,2]-hz
        f=np.clip((.09-y)/.21,0,1)
        if obj==head:
            w=np.clip((-y/rad-.45)/.47,0,1)
            f*=w*w*(3-2*w)
        for name,peak in [('Smile',6),('Purse',12),('Surprise',18)]:
            pts=xyz.copy()
            if name=='Smile':
                pts[:,0]+=x*.075*f
                pts[:,2]+=(.038*np.minimum(1.1,(x/rx)**2)-.31*z)*f
            if name=='Surprise':
                pts[:,2]+=.095*z*f
                pts[:,0]-=.085*x*f
            if name=='Purse':
                pts[:,0]-=.14*x*f
                pts[:,2]-=.16*z*f
                pts[:,1]-=.017*f
            k=keys[name] if obj==mouth else obj.shape_key_add(name=name,from_mix=False)
            k.data.foreach_set('co',pts.ravel())
            for frame,amount in [(1,0),(peak-5,0),(peak+1,1),(peak+7,0),(25,0)]:
                k.value=amount
                k.keyframe_insert(data_path='value',frame=frame)
    b.context.scene.frame_start=1;b.context.scene.frame_end=25
    b.context.scene.render.fps=8
    b.context.scene.frame_set(1)
    b.ops.wm.save_as_mainfile(filepath=str(src.with_name(f'choice-{i}.blend')),compress=True)
