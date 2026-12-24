import sys
from pathlib import Path
import unittest
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools/WorldLighting'))
from ebm_light_coverage import plan, decision, PROFILES


def room(**kw):
    return dict(dict(id='shop.01',status='untreated',approved=True,existing_fittings='none',circuit='independent_always_on',shape='flat_rectangular',profile='retail',bounds_cm=[0,0,0,600,600,300],floor_actor='Floor',ceiling_actor='Ceiling'),**kw)

class LightingTests(unittest.TestCase):
    def test_profiles_and_budget(self):
        for profile,(k,lumens,_,w,d) in PROFILES.items():
            for tier in ('desktop','reduced'):
                p=decision(room(profile=profile),[],tier)
                self.assertEqual(p['status'],'candidate')
                self.assertEqual(len(p['fixtures']),4)
                self.assertEqual(sum(f['shadowed'] for f in p['fixtures']),tier=='desktop')
                for f in p['fixtures']:
                    self.assertEqual(f['kelvin'],k); self.assertEqual(f['lumens'],lumens)
                    x,y,z=f['position_cm']; self.assertGreaterEqual(z,230)
                    self.assertTrue(w/2 < x < 600-w/2 and d/2 < y < 600-d/2)
    def test_skip_existing_lights_even_off(self):
        self.assertEqual(decision(room(),[dict(location_cm=[300,300,295],radius_cm=400,intensity=0)])['status'],'existing_light_preserved')
        self.assertEqual(decision(room(),[dict(location_cm=[-10,300,295],radius_cm=400)])['status'],'existing_light_preserved')
        self.assertEqual(decision(room(),[dict(location_cm=[-100,300,295],radius_cm=400)])['status'],'nearby_light_review')
        self.assertEqual(decision(room(),[dict(location_cm=[-1000,300,295],radius_cm=400)])['status'],'candidate')
    def test_protect_previous_and_controlled(self):
        for status in ('accepted','pending','review'):
            self.assertFalse(decision(room(status=status),[])['fixtures'])
        for circuit in ('manual','night','emergency','business_hours','moving_vehicle',None):
            self.assertEqual(decision(room(circuit=circuit),[])['status'],'circuit_review_required')
        self.assertFalse(decision(room(approved=False),[])['fixtures'])
        self.assertEqual(decision(room(existing_fittings='emissive panel'),[])['status'],'existing_fitting_review')
        self.assertFalse(decision(room(profile='underground'),[])['fixtures'])
        self.assertFalse(decision(room(shape='vaulted'),[])['fixtures'])
    def test_bounds_and_support(self):
        for b in ([0,0,0,600,600,243], [0,0,0,100,100,300], [0,0,0,600,600,float('nan')], [0,0,0,0,600,300]):
            self.assertFalse(decision(room(bounds_cm=b),[])['fixtures'])
        self.assertFalse(decision(room(floor_actor=''),[])['fixtures'])
        self.assertFalse(decision(room(),[dict(location_cm=[0,0,0],radius_cm=float('inf'))])['fixtures'])
    def test_large_room_requires_zones(self):
        self.assertEqual(decision(room(bounds_cm=[0,0,0,1500,1500,400]),[])['status'],'split_into_measured_zones')
        self.assertEqual(decision(room(bounds_cm=[0,0,0,900,900,400]),[],'reduced')['status'],'split_into_measured_zones')
    def test_overlaps_and_identity(self):
        r=room(); other=room(id='other',status='accepted')
        self.assertEqual(plan([r,other],[])[0]['status'],'overlapping_room_review')
        self.assertEqual(plan([r,room(id='next',bounds_cm=[600,0,0,1200,600,300])],[])[1]['status'],'candidate')
        with self.assertRaises(ValueError): plan([r,r],[])
        with self.assertRaises(ValueError): decision(room(id='../escape'),[])
        with self.assertRaises(ValueError): plan([r],[],'magic')
    def test_thousands_of_measured_rooms(self):
        # synthetic only; varied dimensions and profile budgets, no physical UE claims
        count=0
        for x in range(200,1500,57):
            for y in range(200,1500,53):
                for profile in PROFILES:
                    r=room(profile=profile,bounds_cm=[0,0,0,x,y,310]); out=decision(r,[])
                    if out['status']=='candidate':
                        self.assertLessEqual(len(out['fixtures']),24)
                        for f in out['fixtures']:
                            px,py,pz=f['position_cm']; w,d,_=f['dimensions_cm']
                            self.assertTrue(w/2<px<x-w/2 and d/2<py<y-d/2 and pz>=230)
                    count+=1
        self.assertGreater(count,5000)

if __name__=='__main__': unittest.main()
