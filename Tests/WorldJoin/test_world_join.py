import importlib.util,json,subprocess,sys,tempfile,unittest
from pathlib import Path
ROOT=Path(__file__).resolve().parent
TOOLS=ROOT if (ROOT/"plan_zermatt_join.py").exists() else ROOT.parents[1]/"Tools/Alpine/WorldJoin"
sys.path.insert(0,str(TOOLS))
spec=importlib.util.spec_from_file_location("join",TOOLS/"plan_zermatt_join.py")
join=importlib.util.module_from_spec(spec);spec.loader.exec_module(join)

import plan_zermatt_wide as wide
class JoinTest(unittest.TestCase):
    def test_rigid_rotation_and_segment_overlap(self):
        import math
        a=(-581944.,-421421.);b=(570891.,866047.)
        self.assertAlmostEqual(math.dist(a,b),math.dist(wide.transform(a),wide.transform(b)),places=6)
        for x,y in zip(a,wide.inverse(wide.transform(a))):self.assertAlmostEqual(x,y,places=7)
        self.assertTrue(wide.intersects((-130000,100000),(250000,100000)))
        self.assertFalse(wide.intersects((-130000,130000),(250000,130000)))
        self.assertTrue(wide.intersects((45500,126601),(45500,126599)))
    def test_actual_wide_receipt(self):
        p=ROOT/"ZermattWidePlan.json"
        if not p.exists():self.skipTest("native receipt absent")
        d=json.loads(p.read_text())
        self.assertEqual(d["mapped_guides"],327);self.assertEqual(d["non_valley_overlapping_main"],[])
        self.assertEqual(d["gondola_routes_checked"],10);self.assertEqual(len(d["stations"]),8)
        self.assertEqual(d["intentional_valley_overlap"],["r14616807"])
    def test_crossing(self):
        self.assertEqual(join.crosses([[0,0],[10,10]],4),[4.0])
        self.assertEqual(join.crosses([[0,0],[10,0]],4),[])
        self.assertEqual(join.crosses([[0,0],[10,10]],0),[0.0])
    def test_hash_guard(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)/"bad.json";p.write_text('{}')
            with self.assertRaises(ValueError):join.load_valley(p)
            with self.assertRaises(ValueError):join.ground_at(p,[(0,0)])
            with self.assertRaises(ValueError):join.read_git_json(p,join.GUIDE_BLOB)
    def test_retirement_scoped(self):
        with tempfile.TemporaryDirectory() as d:
            p=Path(d)
            def a(i,label,tags,pos=(2000,58000,1000)):
                return dict(name=str(i),label=label,tags=tags,position=pos,**{"class":"StaticMeshActor"})
            items=[a(i,"Piste fixture "+str(i),["EBM_HIGH_RIDGE_TEN_RUNS"]) for i in range(900)]
            items += [a(901,"High Meadow Chalet wall",[]),
                      a(902,"High Meadow Chalet wall",["EBM_RIVERCREST_ARCADE_GEOMETRY"]),
                      a(903,"Piste marker",["EBM_HIGH_RIDGE_TEN_RUNS","EBM_WOODLAND_013C"]),
                      a(904,"High Meadow Chalet wall",[],(500000,500000,0)),
                      a(905,"Ridge path support 1",["EBM_RIDGE_WALK"]),
                      a(906,"Village Park approach",["EBM_VALLEYPARK"]),
                      a(907,"Dimensional Sign | larch_bakery | local spill",["EBM_DIMENSIONAL_SIGN","EBM_SIGN_LOCAL_SPILL"])]
            (p/"ZermattActorSurvey.json").write_text(json.dumps({"input_sha256":"x","actor_count":len(items),"actors":items}))
            subprocess.run([sys.executable,str(TOOLS/"select_retirement.py"),d],check=True,capture_output=True)
            out=json.loads((p/"ZermattRetirementSelection.json").read_text())
            ids={int(a["name"]) for a in out["selected"]}
            self.assertEqual(len(ids),902)
            self.assertEqual(ids&set(range(901,908)),{901,907})
            self.assertTrue(out["requires_replacement_ready"])
    def test_native_plan_if_supplied(self):
        # This receipt is private; tests use it only where actual native data exists.
        p=ROOT/"ZermattJoinPlan.json"
        if not p.exists():self.skipTest("native receipt absent")
        d=json.loads(p.read_text());self.assertEqual(d["status"],"proposed_not_activated")
        self.assertEqual(d["seam_world_y_cm"],126600)
        self.assertAlmostEqual(d["river_reference"]["main_river_xy_cm"][0],45500.)
        self.assertEqual(d["world_extent_xy_cm"][1],126600)
        self.assertEqual(len(d["stations"]),8)
        for a in d["stations"]:
            self.assertGreater(a["world_xy_cm"][1],126600)
            self.assertEqual(a["status"],"site_survey_required")
if __name__=="__main__":unittest.main(verbosity=2)



