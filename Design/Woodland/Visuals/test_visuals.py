"""Portable contracts for the 013D preview; not a native render/test."""
from pathlib import Path
import math
import runpy
import sys
import unittest

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "Content" / "Python"))
from woodland_013c.geometry import Anchor, LAYOUT_DIR, geometry, check_actor_inventory
from woodland_013d.visuals import BASE_FINISH, BUDGET, MESHES, PALETTE, _segment_distance, plan

v=runpy.run_path(str(LAYOUT_DIR/"validate_layout.py"))
d=v["read"](LAYOUT_DIR/"starter_layout.json")
p=plan(d,v["validate"])


class Visuals(unittest.TestCase):
    def test_repeatable(self):
        self.assertEqual(plan(d,v["validate"]),p)

    def test_separate_map(self):
        self.assertTrue(p.path.startswith("/Game/Generated/WoodlandVisuals/"))
        self.assertNotEqual(p.path,p.base.map_path)

    def test_physics_contract(self):
        base=geometry(d,Anchor(),v["validate"])
        self.assertEqual(p.base,base)
        self.assertEqual(len(base.placements),75)
        check_actor_inventory((q.actor_tags(base.fingerprint) for q in p.base.placements),base)

    def test_role_material_coverage(self):
        self.assertLessEqual({q.role for q in p.base.placements if q.size},BASE_FINISH.keys())
        self.assertLessEqual(set(BASE_FINISH.values()),PALETTE.keys())

    def test_visual_identity(self):
        self.assertEqual(len({q.key for q in (*p.props,*p.signs)}),len(p.props)+len(p.signs))
        self.assertFalse(any(q.key.startswith(("station.","resource.","player.","hospital.recovery"))
                             for q in p.props))

    def test_dimensions(self):
        for q in p.props:
            with self.subTest(q=q.key):
                self.assertTrue(all(math.isfinite(x) for x in (*q.pos,*q.size,q.yaw,q.roll)))
                self.assertGreater(min(q.size),0)
                self.assertIn(q.mesh,MESHES)
                self.assertIn(q.finish,PALETTE)

    def test_budget(self):
        self.assertLessEqual(len(p.props),BUDGET["mesh_placements"])
        self.assertLessEqual(len(p.signs),BUDGET["signs"])
        self.assertEqual(sum(q.group=="vegetation" for q in p.props),44)
        self.assertLessEqual(len(PALETTE),BUDGET["materials"])

    def test_protected_tree_envelopes(self):
        for q in (q for q in p.props if q.group=="vegetation"):
            self.assertFalse(q.block)
            self.assertFalse(7000 < q.pos[0] < 8200)
            for e in d["edges"]:
                a,b=(d["nodes"][e[x]] for x in ("from","to"))
                self.assertGreaterEqual(_segment_distance(q.pos,a,b),e["width_cm"]/2+370)

    def test_visual_blockers_keep_markers_clear(self):
        for q in (q for q in p.props if q.block):
            self.assertEqual((q.mesh,q.yaw,q.roll),("cube",0,0))
            for b in (b for b in p.base.placements if not b.size):
                dx=max(0,abs(q.pos[0]-b.location[0])-q.size[0]/2)
                dy=max(0,abs(q.pos[1]-b.location[1])-q.size[1]/2)
                self.assertGreaterEqual(math.hypot(dx,dy),70,(q.key,b.key))

    def test_entrance_width_and_headroom(self):
        by_key={q.key:q for q in p.props}
        for k in ("mill","shop","hospital"):
            left,right,top=(by_key[k+"."+x] for x in ("front_left","front_right","lintel"))
            gap=right.pos[0]-right.size[0]/2-left.pos[0]-left.size[0]/2
            self.assertGreaterEqual(gap,225)
            self.assertEqual(top.pos[2]-top.size[2]/2,245)

    def test_town_hospital_and_terrace(self):
        self.assertIn("TOWN HOSPITAL",{s.text for s in p.signs})
        self.assertIn("EBM_BUILDING=F111",next(x for x in p.base.placements
                                             if x.key=="hospital.recovery").tags)
        self.assertEqual(len({q.size[1] for q in p.props if q.key.endswith(".bay")}),3)

    def test_rigid_anchor(self):
        anchor=Anchor((150,-200,22),90)
        other=plan(d,v["validate"],anchor)
        self.assertNotEqual(p.path,other.path)
        self.assertEqual(other.base,geometry(d,anchor,v["validate"]))
        for a,b in zip(p.props,other.props):
            self.assertEqual(a.key,b.key)
            self.assertEqual(anchor.position(a.pos),b.pos)
            self.assertEqual((a.yaw+90)%360,b.yaw)


if __name__=="__main__":
    unittest.main()
