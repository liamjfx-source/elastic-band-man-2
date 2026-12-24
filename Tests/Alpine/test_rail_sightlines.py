"""Check the player camera against the actual converted train triangles."""
from pathlib import Path
import sys
import unittest
import numpy as np

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Alpine'))
import rail_vehicle


def unobstructed(tris,start,ray):
    # Two-sided intersection. Restrict to triangles that can lie between
    # the observer and this window to avoid building a separate BVH.
    end=start+ray
    low=np.minimum(start,end)
    high=np.maximum(start,end)
    subset=tris[np.all((tris.max(1)>=low)&(tris.min(1)<=high),axis=1)]
    if not len(subset):return True
    a,b,c=subset.transpose((1,0,2))
    e1,e2=b-a,c-a
    h=np.cross(ray,e2)
    dot=lambda x,y:np.sum(x*y,axis=1)
    det=dot(e1,h)
    keep=np.abs(det)>1.e-10
    inv=np.divide(1.,det,out=np.zeros_like(det),where=keep)
    s=start-a
    q=np.cross(s,e1)
    u=dot(s,h)*inv
    v=dot(q,ray)*inv
    t=dot(q,e2)*inv
    return not np.any(keep & (u>=0.) & (v>=0.) & (u+v<=1.) & (t>0.) & (t<1.))


class Camera(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        opaque=[]
        panes=[]
        for (group,_,kind),p,f in rail_vehicle.batches(rail_vehicle.GLB):
            if group!=0:continue
            tris=p['point'][f].astype(float)
            mask=((tris[:,:,0].min(1)<975.) & (tris[:,:,0].max(1)>635.) &
                  (tris[:,:,2].min(1)<300.) & (tris[:,:,2].max(1)>120.))
            (panes if kind==1 else opaque).append(tris[mask])
        cls.solid=np.concatenate(opaque)
        cls.glass=np.concatenate(panes)
        if len(cls.glass)<8 or len(cls.solid)<100:raise ValueError('Incorrect camera region')

    def test_both_windows(self):
        for side in (-1.,1.):
            start=np.array([805.,side*57.,202.])
            main=np.array([4.,side*123.,-4.])
            self.assertTrue(unobstructed(self.solid,start,main))
            self.assertFalse(unobstructed(self.glass,start,main))
            rays=[main+[u,0.,v] for u in (-40.,-20.,0.,20.,40.) for v in (-24.,-12.,0.,12.,24.)]
            clear=sum(unobstructed(self.solid,start,r) for r in rays)
            print('Side',int(side),'clear central rays',clear,'of',len(rays))
            self.assertEqual(clear,25)
            for axis in np.eye(3):
                for sign in (-1.,1.):
                    self.assertTrue(unobstructed(self.solid,start,axis*sign*12.))

    def test_refuses_an_unreviewed_asset(self):
        with self.assertRaisesRegex(ValueError,'LFS'):
            rail_vehicle.read(Path(__file__))


if __name__=='__main__':unittest.main()
