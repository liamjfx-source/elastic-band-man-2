import ast
import json
from pathlib import Path
import sys
import unittest

from export_coppice_mound import COLS, ROWS, height, records
from stage_polyhaven import public_source

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[2]
sys.path.insert(0, str(ROOT/"Content"/"Python"))

from woodland_013f.dressing import (FAB_STATIC, LIGHT, MAX_DRESSING, REQUIRED_MESHES, SURFACES,
                                  clear_of_gameplay, make_dressing, sample_dressing, segment_distance)


class TestDressing(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.layout = json.loads((HERE.parent/"starter_layout.json").read_text())
        cls.dressing = make_dressing(cls.layout)

    def test_stable_and_capped(self):
        self.assertEqual(self.dressing, make_dressing(self.layout))
        self.assertEqual(len(self.dressing), 126)
        self.assertLessEqual(len(self.dressing), MAX_DRESSING)
        self.assertEqual(len({q.key for q in self.dressing}), len(self.dressing))
        self.assertEqual({q.mesh for q in self.dressing}, set(REQUIRED_MESHES))

    def test_fab_sample_supports_two_assets_without_moving_gameplay(self):
        sample = sample_dressing(self.layout)
        self.assertEqual(sample, sample_dressing(self.layout))
        self.assertEqual({p.mesh for p in sample}, set(FAB_STATIC))
        self.assertLessEqual(len(sample), 48)
        self.assertEqual(sum(p.mesh == "EuropeanAsh" for p in sample), 28)
        self.assertEqual(sum(p.mesh == "RiverBoulder" and p.group.endswith("riverbank")
                             for p in sample), 12)
        by_key = {p.key: p for p in self.dressing}
        for prop in sample:
            src = by_key[prop.key]
            self.assertEqual((prop.position, prop.size, prop.clearance),
                             (src.position, src.size, src.clearance))
            self.assertTrue(clear_of_gameplay(self.layout, prop.position, prop.clearance))

    def test_no_incursion(self):
        for q in self.dressing:
            self.assertTrue(clear_of_gameplay(self.layout, q.position, q.clearance), q.key)
        for e in self.layout["edges"]:
            a,b=(self.layout["nodes"][e[k]] for k in ("from","to"))
            for q in self.dressing:
                self.assertGreaterEqual(segment_distance(q.position,a,b),
                                        e["width_cm"]/2+q.clearance+110)
        self.assertFalse(clear_of_gameplay(self.layout,(7500,1000,0),40))
        self.assertFalse(clear_of_gameplay(self.layout,(19200,-385,0),1))
        self.assertFalse(clear_of_gameplay(self.layout,(14000,4450,0),25))

    def test_degenerate_distance_and_nonzero_sizes(self):
        self.assertEqual(segment_distance((3,4),(0,0),(0,0)), 5)
        self.assertTrue(all(min(q.size)>0 and 0<=q.yaw<360 for q in self.dressing))

    def test_asset_contract(self):
        m = json.loads((HERE/"sources.json").read_text())
        expected = {f"SM_{a}" for a in REQUIRED_MESHES} | {f"M_{a}" for a in SURFACES.values()}
        self.assertEqual({x["target"] for x in m["assets"]}, expected)
        self.assertEqual(len(expected), len(m["assets"]))
        self.assertFalse(m["raw_files_in_git"])
        self.assertTrue(all(x["license"]=="CC0" if x["source"] else
                            x["license"]=="project-original" for x in m["assets"]))

    def test_original_landform(self):
        faces = [row for row in records() if row.startswith("f ")]
        self.assertEqual(len(faces), (COLS-1)*(ROWS-1)*2)
        indices = [int(v.split("/")[0]) for f in faces for v in f.split()[1:]]
        self.assertEqual((min(indices),max(indices)),(1,ROWS*COLS))
        for n in (-1,-.7,0,.7,1):
            self.assertEqual(height(n,-1),0)
            self.assertEqual(height(1,n),0)
        self.assertGreater(height(0,0),.5)

    def test_asset_source_paths(self):
        m={"url":"https://dl.polyhaven.org/file/ph-assets/a.bin","size":5}
        self.assertEqual(str(public_source("textures/a.bin",m)[0]),"textures/a.bin")
        with self.assertRaises(ValueError):
            public_source("../a.bin",m)
        with self.assertRaises(ValueError):
            public_source("a.bin",{**m,"url":"http://dl.polyhaven.org/file/ph-assets/a.bin"})
        with self.assertRaises(ValueError):
            public_source("a.bin",{**m,"url":"https://dl.polyhaven.org.example/file/ph-assets/a.bin"})

    def test_scope_and_lighting_guard(self):
        source = (ROOT/"Content"/"Python"/"generate_woodland_013f.py").read_text()
        ast.parse(source)
        self.assertIn('MAP_ROOT = "/Game/Generated/WoodlandArt"', source)
        self.assertIn('q.actor_tags(p.base.fingerprint)', source)
        self.assertIn('if assets.does_asset_exist(target):', source)
        self.assertNotIn("get_player_controller", source)
        self.assertNotIn("set_game_default_map", source)
        self.assertLess(LIGHT["low_ev"], LIGHT["high_ev"])


if __name__ == "__main__":
    unittest.main()
