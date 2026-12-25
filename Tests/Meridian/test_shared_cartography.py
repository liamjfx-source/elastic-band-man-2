import importlib.util
from pathlib import Path
import unittest
import copy
import json
ROOT=Path(__file__).resolve().parents[2]
S=importlib.util.spec_from_file_location("atlas", ROOT/"Tools/Meridian/build_shared_cartography.py")
M=importlib.util.module_from_spec(S);S.loader.exec_module(M)
class TestAtlas(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.city=M.read(ROOT/'Art/Meridian/Meridian.json')
        cls.guide=M.read(ROOT/'Art/Meridian/StreetGuide.json')
    def setUp(self):
        self.manifest=dict(layout_sha256=M.LAYOUT_SHA,fit_sha256='fit',survey_sha256='survey',origin_cm=[135600,-27800,0],yaw=-90,
            roads=[dict(name=r['name'],half=r['half'],path=r['path']) for r in self.city['roads']]+[dict(name='Meridian approach',half=3.4,path=self.city['approach'])],
            service=dict(hubs=self.city['hubs'],air=self.city['air'],navigation=self.guide['nodes']))
        self.map='/Game/Maps/WoodlandScenery/Meridian/Joined_TestFixture'
        self.receipt=dict(manifest_sha256='manifest',new_map=self.map,new_map_sha256='map',new_actor_count=3,mesh_groups={'Ground':1})
        self.site=dict(corridor_reviewed=True,resort_clear=True,footprint_clear=True)
        self.runtime=dict(new_map=self.map,new_map_sha256='map',manifest_sha256='manifest',persistent_world_checked=True,geometry_verified=True,runtime_zermatt_clear=True,survey_sha256='survey')
    def run_it(self):
        return M.generate(self.city,self.guide,self.manifest,self.receipt,active_map=self.map,manifest_sha='manifest',active_sha='map',site=self.site,site_sha='fit',runtime=self.runtime)
    def test_pinned_bytes(self):
        self.assertEqual(M.sha(ROOT/'Art/Meridian/Meridian.json'),M.LAYOUT_SHA)
        self.assertEqual(M.sha(ROOT/'Art/Meridian/StreetGuide.json'),M.GUIDE_SHA)
    def test_counts_and_transform(self):
        d=self.run_it();f=d['features']
        self.assertEqual(len([x for x in f if x['kind']=='building']),1277)
        self.assertEqual(len([x for x in f if x['kind']=='road']),27)
        self.assertEqual(len([x for x in f if x['kind']=='destination']),6)
        self.assertEqual(len(d['street_guide']['nodes']),5960)
        self.assertEqual(f[0]['points'][0],[135600,-27800,0])
        self.assertTrue(all(x.get('teleport') is not True for x in f))
    def test_wrong_site_rejected(self):
        self.site['resort_clear']=False
        with self.assertRaises(ValueError):self.run_it()
    def test_wrong_package_rejected(self):
        self.map='/Game/Maps/Meridian/Joined_TestFixture'
        self.receipt['new_map']=self.map
        self.runtime['new_map']=self.map
        with self.assertRaises(ValueError):self.run_it()
    def test_changed_receipt_rejected(self):
        self.receipt['new_map_sha256']='different'
        with self.assertRaises(ValueError):self.run_it()
    def test_missing_native_review_rejected(self):
        self.runtime['runtime_zermatt_clear']=False
        with self.assertRaises(ValueError):self.run_it()
    def test_unreleased_services_not_drawn(self):
        d=self.run_it();native=M.emit_native_index(d)
        self.assertIn('MeridianRoad',native)
        self.assertIn('MeridianBuilding',native)
        self.assertNotIn('MeridianAirRoute',native)
        self.runtime['services_verified']=True
        self.assertIn('MeridianAirRoute',M.emit_native_index(self.run_it()))
    def test_provisional_geometry_requires_explicit_native_receipt(self):
        self.manifest.update(provisional_geometry_only=True,preview=True)
        self.site.update(provisional_geometry_only=True,corridor_reviewed=False)
        self.runtime['services_verified']=True
        with self.assertRaises(ValueError):self.run_it()
        self.runtime['provisional_geometry_verified']=True
        d=self.run_it()
        self.assertTrue(d['provisional_geometry_only'])
        self.assertFalse(d['service_active'])
        native=M.emit_native_index(d)
        self.assertIn('MeridianBuilding',native)
        self.assertNotIn('MeridianAirRoute',native)
        self.assertGreater(len(native.splitlines()),1277)
        self.assertNotIn('\\n',native)

if __name__=='__main__':unittest.main()
