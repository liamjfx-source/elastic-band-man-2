"""Offline catalogue invariants; native scan JSON remains private."""
import json,sys,unittest
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
from catalogue import build,ROOMS

class TestCatalogue(unittest.TestCase):
    def test_partition_and_pages(self):
        assets=[
           dict(path='/Game/FreeFurniturePack/Meshes/SM_Chair.SM_Chair',name='SM_Chair',kind='static',root='FreeFurniturePack'),
           dict(path='/Game/Megaplant_Library/Tree_A/SM_Tree.SM_Tree',name='SM_Tree',kind='skeletal',root='Megaplant_Library'),
           dict(path='/Game/Generated/RivercrestResortB/SM_Ride.SM_Ride',name='SM_Ride',kind='static',root='Generated'),
           dict(path='/Game/Characters/SK_EBM.SK_EBM',name='SK_EBM',kind='skeletal',root='Characters')]
        x=build(dict(stats=dict(total=len(assets)),assets=assets))
        self.assertEqual(len(x['rooms']),12)
        self.assertEqual(x['total'],4)
        self.assertEqual({i['path'] for r in x['rooms'] for i in r['items']},{i['path'] for i in assets})
        self.assertEqual({i['id'] for r in x['rooms'] for i in r['items']},{'A0001','A0002','A0003','A0004'})
        self.assertEqual(x['rooms'][0]['items'][0]['name'],'SM_Chair')
        self.assertEqual(x['rooms'][4]['items'][0]['name'],'SM_Tree')
        self.assertEqual(x['rooms'][8]['items'][0]['name'],'SK_EBM')
        self.assertEqual(x['rooms'][9]['items'][0]['name'],'SM_Ride')
    def test_duplicate_and_outside_rejected(self):
        a=dict(path='/Game/X/Y.Y',name='Y',kind='static',root='X')
        with self.assertRaises(AssertionError):build(dict(stats=dict(total=2),assets=[a,a]))
        with self.assertRaises(AssertionError):build(dict(stats=dict(total=1),assets=[dict(a,path='/Engine/Cube.Cube')]))
if __name__=='__main__':unittest.main()
