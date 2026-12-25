"""Offline release checks for the survey. These never run Unreal."""
import copy
from hashlib import sha256
import json
from pathlib import Path
import shutil
import sys
from tempfile import TemporaryDirectory
import unittest
from types import SimpleNamespace as Bag

import numpy as np
from PIL import Image
ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools'/'Alpine'))
import landscape
import preview_ue
import route_guides as guides
import staging


class Survey(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.field=landscape.verify()
        cls.src=json.loads(guides.SOURCE.read_bytes())
        cls.plans=guides.build(cls.src)
        cls.meta=json.loads((landscape.TILES/'terrain.json').read_bytes())

    def test_scale_and_expected_heights(self):
        self.assertEqual(4033**2,self.field.size)
        self.assertEqual(2*63*32+1,landscape.N)
        self.assertAlmostEqual(self.meta['spacing_m']*(landscape.N-1)/1000,20.16)
        self.assertEqual(sha256(self.field.tobytes()).hexdigest(),
                         '2fd74f13df1195cc8cb5f7f280e77c3f12b8199439a3e9c5c017fc1b26ca5d79')
        self.assertLessEqual(self.meta['maximum_round_trip_error_m'],.036)
        self.assertEqual(self.meta['matterhorn'][:2],[2617050.,1091675.])
        for (name,pt),expected in zip(staging.PROBES.items(),[167706,-59354,-21771,-119528,28901],strict=True):
            with self.subTest(name=name):
                self.assertEqual(staging.ground(self.field,*pt),expected)
        self.assertEqual(guides.xy(self.meta['matterhorn'][:2]),[-703000,274500])

    def test_source_lock(self):
        survey=guides.DATA/'swissalti3d.json'
        tiles=json.loads(survey.read_bytes())['tiles']
        self.assertEqual(len(tiles),380)
        self.assertEqual(len({(t['x'],t['y']) for t in tiles}),380)
        self.assertEqual(landscape.sha(survey), self.meta['sources']['swiss'])
        self.assertTrue(all(t['url'].startswith('https://data.geo.admin.ch/') for t in tiles))

    def test_tile_corruption(self):
        with TemporaryDirectory() as temp:
            folder=Path(temp)/'tiles'
            shutil.copytree(landscape.TILES,folder)
            tile=folder/landscape.tile_name(1,0)
            a=landscape.load_height(tile,1009).copy()
            a[17,0]+=1
            Image.fromarray(a).save(tile)
            with self.assertRaisesRegex(ValueError,'digest'):
                landscape.verify(folder)
            meta=copy.deepcopy(self.meta)
            meta['tiles'][tile.name]=landscape.sha(tile)
            (folder/'terrain.json').write_text(json.dumps(meta))
            with self.assertRaisesRegex(ValueError,'west seam'):
                landscape.verify(folder)

    def test_exact_guides(self):
        self.assertEqual(self.plans,json.loads(guides.GUIDES.read_bytes()))
        counts=self.plans['counts']
        self.assertEqual(counts['downhill'],261)
        self.assertEqual(counts['connection'],14)
        self.assertEqual(counts['gondola'],9)
        self.assertEqual(counts['chair_lift'],11)
        self.assertFalse(any("stillgelegt" in f["name"] for f in self.plans['features']))
        self.assertEqual(self.src['context'],[])
        self.assertEqual(len(self.plans['features']),sum(counts.values()))

    def test_train_paths_and_station_order(self):
        paths={t['kind']:t for t in self.plans['features'] if 'source_ways' in t}
        self.assertEqual([paths[k]['plan_length_m'] for k in ['rack','valley']],[9338.64,5923.08])
        self.assertEqual(len(paths['rack']['source_ways']),40)
        stops=self.plans['rack_stops']
        self.assertEqual([s['station'] for s in stops],
                         ['Zermatt GGB','Findelbach','Riffelalp','Riffelberg','Rotenboden','Gornergrat'])
        self.assertLess(max(s['offset_to_source_m'] for s in stops),13.)
        self.assertEqual(guides.rail({1:({},[[2624080,1094420],[2624081,1094420]]),
                                     2:({},[[2624082,1094420],[2624081,1094420]])},
                                    [('w',1,''),('w',2,'')],[2624080,1094420]),
                         [[0,0],[100,0],[200,0]])

    def test_no_inferred_joins(self):
        with self.assertRaisesRegex(ValueError,'gap'):
            guides.rail({1:({},[[1,2],[1,3]]),2:({},[[1,4],[1,5]])},
                        [('w',1,''),('w',2,'')],[1,2])
        with self.assertRaisesRegex(ValueError,'outside'):
            guides.xy([0,0])

    def test_drapes_fit(self):
        for r in self.plans['features']:
            pts=staging.drape(self.field,r['xy_cm'])
            self.assertEqual(pts[0][:2],r['xy_cm'][0])
            self.assertEqual(pts[-1][:2],r['xy_cm'][-1])
            self.assertTrue(all(-140000<=z<=186000 for x,y,z in pts))
            self.assertTrue(all(0<np.hypot(b[0]-a[0],b[1]-a[1])<=2002 for a,b in zip(pts,pts[1:])))
            self.assertIn(preview_ue.style(dict(kind=r['kind'],grade=r.get('difficulty','')))[1],preview_ue.COLOURS)
        with self.assertRaises(ValueError):
            staging.ground(self.field,1008001,0)

    def test_preview_rejects_play_mode_and_wrong_world(self):
        with self.assertRaisesRegex(RuntimeError,'End play'):
            preview_ue.render(Bag(UnrealEditorSubsystem=None,get_editor_subsystem=lambda _:Bag(get_game_world=lambda:True)),{})
        stub=Bag(get_game_world=lambda:None,get_editor_world=lambda:Bag(get_path_name=lambda:'/Game/Existing.Game'))
        with self.assertRaisesRegex(RuntimeError,'Open only'):
            preview_ue.render(Bag(UnrealEditorSubsystem=None,get_editor_subsystem=lambda _:stub),{})


if __name__=='__main__':
    unittest.main(verbosity=2)
