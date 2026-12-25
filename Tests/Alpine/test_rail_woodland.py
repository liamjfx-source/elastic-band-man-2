"""Check the R48 stand independently of the placement algorithm."""
from pathlib import Path
import json
import sys
import unittest

import numpy as np
from scipy.spatial import cKDTree
import shapely as sh

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools/Alpine'))
from rail_woodland import (PROFILE,MASK,STAND,GROUND,Ground,HEADER,VERTEX,FACE,
                           digest,profile_bytes)

class Placement(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.mask=json.loads(profile_bytes(MASK))
        cls.record=json.loads(profile_bytes(STAND))
        cls.rows=np.asarray(cls.record['trees'])
        cls.xy=cls.rows[:,:2]
        cls.profile=json.loads(profile_bytes(PROFILE))
        cls.route=np.asarray(cls.profile['points_cm'])[:,:2]
        cls.raw=(CACHE/'R48Ground.r48').read_bytes()

    def test_provenance(self):
        self.assertEqual(self.record['profile_sha256'],digest(profile_bytes(PROFILE)))
        self.assertEqual(self.record['mask_sha256'],digest(profile_bytes(MASK)))
        self.assertEqual(self.record['ground_sha256'],digest(self.raw))
        self.assertEqual(digest(self.raw),GROUND)
        self.assertEqual(self.mask['source_timestamp'],self.profile['timestamp'])
        self.assertEqual(self.mask['centre_lv95_m'],self.profile['centre_m'][:2])
        self.assertIn('ODbL',self.record['licence'])
        self.assertEqual(len(self.mask['polygons']),94)
        self.assertEqual(self.mask['input_counts']['forest_holes'],15)
        self.assertEqual(self.mask['area_after_m2'],1228424)

    def test_canopies_respect_mask_including_holes(self):
        woods=sh.union_all([sh.Polygon(p[0],p[1:]) for p in self.mask['polygons']])
        self.assertTrue(sh.is_valid(woods))
        self.assertEqual(round(woods.area/1e4),self.mask['area_after_m2'])
        safe=woods.buffer(-300)
        sh.prepare(safe)
        self.assertTrue(np.all(sh.contains_xy(safe,*self.xy.T)))
        self.assertLessEqual(max(self.rows[:,4]),289)

    def test_spacing(self):
        xy=self.xy
        self.assertEqual(len(xy),13313)
        self.assertEqual(len(np.unique(xy,axis=0)),len(xy))
        self.assertEqual(self.record['population'],{str(i):int(n) for i,n in enumerate(np.bincount(self.rows[:,6]))})
        self.assertEqual(set(self.rows[:,6]),set(range(6)))
        pairs=cKDTree(xy).query_pairs(750,output_type='ndarray')
        i,j=pairs.T
        clearance=np.linalg.norm(xy[i]-xy[j],axis=1)-self.rows[i,4]-self.rows[j,4]
        self.assertGreaterEqual(clearance.min(),136)

    def test_platforms_track_and_village(self):
        pts=sh.points(self.xy)
        stops=self.route[[s['index'] for s in self.profile['stops']]]
        rail=sh.distance(pts,sh.LineString(self.route))
        self.assertGreaterEqual(rail.min(),1540.)
        self.assertLessEqual(rail.max(),33000.)
        self.assertGreaterEqual(cKDTree(stops).query(self.xy)[0].min(),4750.)
        self.assertGreaterEqual(np.linalg.norm(self.xy-self.route[0],axis=1).min(),79500.)

    def test_crown_and_trunk_contact(self):
        # The maximal crown disk at two radii is more conservative than the
        # actual inner boughs. Check all variants at 16 points on both rings.
        xy=self.xy
        ground=Ground(self.raw,[*xy.min(axis=0),*xy.max(axis=0)])
        heights=self.rows[:,3]
        radius=self.rows[:,4]
        base=self.rows[:,2]
        skirt=np.array([.284,.298,.301,.300,.293,.279])[self.rows[:,6]]
        for angle in np.arange(16)*np.pi/8:
            direction=np.array([np.cos(angle),np.sin(angle)])
            for ring in (.5,1.):
                samples=xy+radius[:,None]*ring*direction
                z,_=ground.sample(samples)
                self.assertLessEqual(max(z-base-heights*skirt),0.)
            samples=xy+radius[:,None]*.134*direction
            z,_=ground.sample(samples)
            self.assertLessEqual(max(base-.115*heights-z),0.)

    def test_visible_budget(self):
        # Sample the actual 3D line every metre. This bound counts across all
        # viewing directions before any frustum rejection, not GPU timings.
        route=np.array(self.profile['points_cm'])
        distances=np.r_[0.,np.cumsum(np.linalg.norm(np.diff(route,axis=0),axis=1))]
        pos=np.arange(0.,distances[-1],100.)
        points=np.column_stack([np.interp(pos,distances,axis) for axis in route.T])
        tree=cKDTree(self.rows[:,:3])
        for radius,limit in [(8200.,540),(33500.,4600)]:
            count=tree.query_ball_point(points,radius,return_length=True)
            self.assertLess(int(count.max()),limit)
            print('peak roots within',radius,'cm of sampled route',int(count.max()))

    def test_roots_on_correct_face(self):
        # Use closest face centres and signed sub-triangle areas, independently
        # of Matplotlib's trapezoidal map and plane fitting in the generator.
        _,_,n,f=HEADER.unpack_from(self.raw)
        p=np.frombuffer(self.raw,VERTEX,n,16)['p'].astype(np.float64)
        indices=np.frombuffer(self.raw,FACE,f,16+n*VERTEX.itemsize)['corners']
        spatial=cKDTree(p[indices,:2].mean(axis=1))
        def det(a,b):
            return a[...,0]*b[...,1]-a[...,1]*b[...,0]
        for rows in np.array_split(self.rows,16):
            _,near=spatial.query(rows[:,:2],k=18)
            a,b,c=np.moveaxis(p[indices[near]],2,0)
            q=rows[:,None,:3]
            denom=det(b-a,c-a)
            self.assertTrue(np.all(denom<0))
            u=det(b-q,c-q)/denom
            v=det(c-q,a-q)/denom
            w=det(a-q,b-q)/denom
            inside=(u>=0)&(v>=0)&(w>=0)
            self.assertTrue(np.all(inside.any(axis=1)))
            height=(a[:,:,2]*u+b[:,:,2]*v+c[:,:,2]*w)
            errors=np.abs(height-q[:,:,2])
            self.assertLessEqual(errors[inside].max(),.500001)
            normal=np.cross(b-a,c-a)
            grade=np.linalg.norm(normal[:,:,:2],axis=2)/np.abs(normal[:,:,2])
            self.assertTrue(np.all((inside&(grade<.9)).any(axis=1)))
        self.assertGreaterEqual(min(self.rows[:,2])*.01+2800.,1600.)
        self.assertLess(max(self.rows[:,2])*.01+2800.,2265.)


if __name__=='__main__':
    CACHE=Path(sys.argv.pop(1))
    unittest.main()
