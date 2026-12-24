import sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parents[1]/'Tools/WorldLighting'))
from arcade_approach_rules import plan,FOLDER,TAGS,LENS_MATERIAL,STAND_MATERIAL

def pair(i,x=0):
    return [dict(path=f'{i}.pole',label='Arcade approach lamp stand',folder=FOLDER,tags=list(TAGS),material=STAND_MATERIAL,mesh='/Engine/BasicShapes/Cube.Cube',position=[x,0,166],size=[15,15,325]),dict(path=f'{i}.lens',label='Arcade approach lamp lens',folder=FOLDER,tags=list(TAGS),material=LENS_MATERIAL,mesh='/Engine/BasicShapes/Cube.Cube',position=[x,0,335],size=[36,36,33])]

class Tests(unittest.TestCase):
    def test_many_pairs(self):
        rows=sum([pair(i,i*600) for i in range(100)],[])
        r=plan(rows,[]);self.assertEqual(len(r),100);self.assertTrue(all(x['status']=='candidate' for x in r))
        self.assertTrue(all(x['position_cm'][2]==315 and x['base_cm'][2]==3.5 for x in r))
    def test_existing_even_off(self):
        self.assertEqual(plan(pair(1),[dict(location_cm=[0,0,315],intensity=0)])[0]['status'],'existing_light_review')
    def test_moved_or_missing_stand(self):
        p=pair(1);p[0]['position'][0]=50
        self.assertEqual(plan(p,[])[0]['status'],'support_review')
        self.assertEqual(plan(p[1:],[])[0]['status'],'support_review')
    def test_scope(self):
        for k,v in [('folder','wrong'),('material','wrong'),('tags',[]),('size',[40,40,40]),('mesh','wrong')]:
            p=pair(1);p[1][k]=v
            with self.assertRaises(ValueError):plan(p,[])
    def test_duplicate_and_bad_light(self):
        with self.assertRaises(ValueError):plan(pair(1)+pair(1),[])
        self.assertTrue(all(r['status']!='candidate' for r in plan(pair(1)+pair(2),[])))
        with self.assertRaises(ValueError):plan(pair(1),[dict(location_cm=[0,float('nan'),0])])
if __name__=='__main__':unittest.main()
