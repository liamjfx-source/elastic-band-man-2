"""Portable geometry assertions, not Unreal collision tests."""
from copy import deepcopy
import math
from pathlib import Path
import sys
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path[:0] = [str(ROOT/"Content/Python"), str(ROOT/"Design/Woodland")]
from woodland_013c.geometry import Anchor, BLOCK, NONE, check_actor_inventory, geometry
from validate_layout import LayoutError, read, validate


def top(p, end=0):
    a, b = map(math.radians, (p.pitch, p.yaw))
    up = (-math.sin(a)*math.cos(b), -math.sin(a)*math.sin(b), math.cos(a))
    along = (math.cos(a)*math.cos(b), math.cos(a)*math.sin(b), math.sin(a))
    return tuple(x+n*p.size[2]/2+end*t*p.size[0]/2 for x,n,t in zip(p.location, up, along))


class GeneratorTests(unittest.TestCase):
    def setUp(self):
        self.d=read(ROOT/"Design/Woodland/starter_layout.json")
        self.plan=self.make()
        self.by_id={p.key:p for p in self.plan.placements}

    def make(self, anchor=Anchor()):
        return geometry(self.d, anchor, validate)

    def test_every_link_matches_walkable_top_and_endpoints(self):
        for e in self.d["edges"]:
            a,b=sorted((e["from"],e["to"]))
            u,v=(self.d["nodes"][n] for n in (a,b))
            p=self.by_id[f"path.{a}.{b}"]
            self.assertEqual((p.collision,p.size[1]),(BLOCK,e["width_cm"]))
            self.assertLess(math.dist(top(p), tuple((x+y)/2 for x,y in zip(u,v))),1e-7)
            self.assertAlmostEqual(math.dist(top(p,-1),u),2)
            self.assertAlmostEqual(math.dist(top(p,1),v),2)
            self.assertLessEqual(abs(math.tan(math.radians(p.pitch))),.10)

    def test_bridge_underside_clears_water(self):
        r=self.d["river"]
        p=self.by_id["path.bridge_east.bridge_west"]
        self.assertEqual(top(p)[2],80)
        self.assertGreaterEqual(top(p)[2]-p.size[2]-r["water_z_cm"],r["minimum_clearance_cm"])
        r["minimum_clearance_cm"]=180
        with self.assertRaisesRegex(ValueError,"underside"):
            self.make()

    def test_banks_leave_a_real_channel_and_water_does_not_block(self):
        r=self.d["river"]
        xl,_,xr,_=r["bounds_xy_cm"]
        w,e=(self.by_id["terrain."+side] for side in ("west","east"))
        self.assertEqual(w.location[0]+w.size[0]/2,xl)
        self.assertEqual(e.location[0]-e.size[0]/2,xr)
        bed,surface=self.by_id["river.bed"],self.by_id["river.water"]
        self.assertEqual((bed.collision,surface.collision),(BLOCK,NONE))
        self.assertEqual(top(bed)[2],r["bed_z_cm"])
        self.assertEqual(top(surface)[2],r["water_z_cm"])

    def test_guarded_width(self):
        guards=[p for p in self.by_id.values() if p.role=="bridge_guard"]
        self.assertEqual(len(guards),6)
        for p in guards:
            deck=self.by_id["path."+p.key.split(".",1)[1].rsplit(".",1)[0]]
            self.assertEqual(p.collision,BLOCK)
            self.assertGreaterEqual(deck.size[1]-2*p.size[1],280)
            self.assertAlmostEqual(top(p)[2]-top(deck)[2],110,delta=5)

    def test_marker_identity_yaw_and_clear_access(self):
        self.assertEqual([p.key for p in self.by_id.values() if p.role=="player_start"],["player.start"])
        self.assertEqual(self.by_id["player.start"].location,(0,0,96))
        for n,s in self.d["stations"].items():
            p=self.by_id["station."+n]
            self.assertEqual(p.location,tuple(s["use_cm"]))
            self.assertEqual(p.yaw,s["front_yaw_deg"]%360)
            self.assertEqual(p.collision,NONE)
            self.assertEqual(self.by_id["footprint."+n].collision,NONE)
        for r in self.d["resources"]:
            p=self.by_id["resource."+r["id"]]
            self.assertEqual(p.location,tuple(r["ground_cm"]))
            self.assertIn("EBM_RESOURCE="+r["kind"],p.tags)
            self.assertEqual(p.collision,NONE)
        rec=self.by_id["hospital.recovery"]
        self.assertGreater(rec.location[0],self.by_id["town.entry"].location[0])
        self.assertIn("EBM_BUILDING=F111",rec.tags)
        self.assertIn("encounter.warning",self.by_id)
        self.assertTrue(all(p.size[1]>76 and p.collision==BLOCK for p in self.by_id.values()
                            if p.role=="approach"))

    def test_rigid_anchor_preserves_plan(self):
        anchor=Anchor((1250,-500,30),90)
        result=self.make(anchor)
        self.assertNotEqual(result.map_path,self.plan.map_path)
        self.assertEqual(self.by_id.keys(),{p.key for p in result.placements})
        for q in result.placements:
            p=self.by_id[q.key]
            self.assertLess(math.dist(q.location,anchor.position(p.location)),1e-8)
            self.assertAlmostEqual(q.yaw,(p.yaw+90)%360)
            self.assertEqual(q.size,p.size)
            if p.size:
                self.assertLess(math.dist(top(q),anchor.position(top(p))),1e-8)

    def test_same_input_is_stable_and_new_source_does_not_overwrite(self):
        self.assertEqual(self.plan,self.make())
        self.assertEqual(self.plan,self.make(Anchor((0,0,-0.0),360)))
        self.d["resources"][-1]["ground_cm"][1]+=15
        other=self.make()
        self.assertNotEqual(self.plan.map_path,other.map_path)
        self.assertEqual(self.by_id.keys(),{p.key for p in other.placements})

    def test_bad_anchor_rejected(self):
        with self.assertRaisesRegex(ValueError,"Invalid anchor"):
            Anchor(xyz=(0,float("nan"),0))

    def test_unvalidated_schema_rejected_before_placing_anything(self):
        self.d["schema_version"]=1
        with self.assertRaisesRegex(LayoutError,"unsupported"):
            self.make()

    def test_partial_duplicate_foreign_or_edited_map_rejected(self):
        t=[p.actor_tags(self.plan.fingerprint) for p in self.plan.placements]
        check_actor_inventory(t,self.plan)
        for bad in (t[:-1],t+t[:1],t+[["FOREIGN"]]):
            with self.assertRaises(ValueError):
                check_actor_inventory(bad,self.plan)
        broken=deepcopy(t)
        broken[0][2]="EBM_ROLE=wrong"
        with self.assertRaisesRegex(ValueError,"tags differ"):
            check_actor_inventory(broken,self.plan)

    def test_missing_axiom_of_three_scrap_is_rejected(self):
        self.d["resources"].pop()
        with self.assertRaisesRegex(LayoutError,"three safe scrap"):
            self.make()


if __name__=="__main__":
    unittest.main()
