"""Site screening tests on synthetic floors and the actual approved atlas.

No editor starts. These cases can never approve a world placement.
"""
import argparse
from collections import namedtuple
import hashlib
import os
from pathlib import Path, PureWindowsPath
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Alpine'))
import capture_high_ridge as capture
import ridge_site as site

XYZ=namedtuple('XYZ','x y z')
LEVEL='/Game/Maps/Test/AlpineSkiTradeRivercrestExample'
BLOB=b'not an engine map, isolated test input'
HASH=hashlib.sha256(BLOB).hexdigest()
POWERSHELL=None


class Marker:
    def __init__(self,tag='',position=(0.,0.,0.),title='Mock landscape terrain'):
        self.tag,self.position,self.title=tag,position,title

    def get_editor_property(self,field):
        if field!='tags':raise AssertionError(field)
        return [self.tag]

    def get_actor_location(self):return XYZ(*self.position)
    def get_actor_label(self):return self.title
    def get_actor_bounds(self,colliding):return self.get_actor_location(),XYZ(1.,1.,1.)
    def get_component_by_class(self,kind):return None


class Impact:
    def __init__(self,z):self.z=z
    def to_tuple(self):
        return (True,False,None,None,None,XYZ(0.,0.,self.z),None,XYZ(0.,0.,1.),None,Marker())


class Trace:
    @staticmethod
    def line_trace_single_by_profile(world,a,b,*args):
        # Flat test world with a 4 m gully and no crossing on the east.
        if not a.z>=2100.>=b.z or 9000.<a.x<9400.:return None
        return Impact(2100.)

    @staticmethod
    def capsule_trace_single_by_profile(world,a,b,radius,half,*args):
        if min(a.z,b.z)-half<=2100.:return Impact(2100.)
        if a.x<2600. and a.y>60200. and b.z>2500.:return Impact(2440.)
        return None


class EditorFixture:
    log=staticmethod(lambda value:None)
    StaticMeshComponent=object
    Vector=XYZ
    SystemLibrary=Trace
    Name=str
    class DrawDebugTrace:NONE=0


def markers():
    for k,route in enumerate(site.LIFTS):
        for end,x in [('BASE',-2500.),('SUMMIT',-25600.)]:
            tag='EBM_ALPINE_VILLAGE_LIFT_'+end if not k else 'EBM_EXTRA_LIFT_'+end+'_'+route
            yield Marker(tag,(x,55500.+8100*k,2100.))


class TestFootprint(unittest.TestCase):
    def test_all_routes(self):
        runs=site.atlas()
        self.assertEqual(len(runs),18)
        self.assertEqual(sum(len(p)-1 for p,_ in runs.values()),433)
        reserved=set()
        site.reserve(reserved,site.xy(-20,0),site.xy(20,0),301.)
        self.assertIn((0,3),reserved)
        self.assertNotIn((0,4),reserved)
        with self.assertRaises(ValueError):site.exclusions({})

    def test_ramp_not_just_track(self):
        template=site.mask('platform',0)
        self.assertIn((12,19),template)
        self.assertIn((40,0),template)
        self.assertIn((-33,-3),template)
        self.assertNotIn((30,15),template)
        rotated=site.mask('platform',90)
        self.assertEqual({(-y,x) for x,y in template},set(rotated))

    def test_disconnected(self):
        g={(0,0):21.,(1,0):34.,(2,0):33.,(0,1):27.,(1,1):29.}
        edges={((0,0),(1,0)),((0,0),(0,1))}
        self.assertEqual(set(site.walkable(g,edges)[0]),{(0,0),(0,1)})
        with self.assertRaises(ValueError):site.walkable({})

    def test_unknown_and_roofs_are_not_buildable(self):
        self.assertEqual(capture.category('High Ridge snow roof'),'reject')
        self.assertEqual(capture.category('R3 Snow Piste Marker'),'walk')
        self.assertEqual(capture.category('Shop floor'),'walk')
        self.assertEqual(capture.category('Unidentified actor'),'unclassified')
        self.assertEqual(capture.category('Northern Terrain 1'),'ground')

    def test_bad_samples(self):
        with self.assertRaisesRegex(ValueError,'Incomplete'):
            site.assess([],{},[],HASH,0)
        for invalid in (float('nan'),0.,5000.):
            with self.assertRaises(ValueError):
                site.assess([[0,0,invalid,True]],{},[],HASH,site.SIDE**2)
        with self.assertRaisesRegex(ValueError,'Invalid ground'):
            site.assess([[0,0,2100.,True]]*2,{},[],HASH,site.SIDE**2)

    def test_no_collision_no_candidates(self):
        with self.assertRaisesRegex(ValueError,'lift endpoints'):
            capture.inspect(None,list(markers())[:-1],EditorFixture)
        with patch.object(Trace,'capsule_trace_single_by_profile',return_value=None):
            with self.assertRaisesRegex(ValueError,'Control capsule'):
                capture.inspect(None,list(markers()),EditorFixture)
        messages=[]
        with patch.object(Trace,'line_trace_single_by_profile',return_value=None), \
                patch.object(EditorFixture,'log',messages.append):
            with self.assertRaisesRegex(ValueError,'hire floor'):
                capture.inspect(None,[*markers(),Marker(position=site.HIRE)],EditorFixture)
        self.assertEqual(sum(m.startswith('R48_HIRE_DIAG ') for m in messages),14)
        self.assertEqual(sum(m.startswith('R48_HIRE_BROAD ') for m in messages),7)

    def test_two_sides_of_gully(self):
        with patch.dict(os.environ,{'EBM_R48_HASH':HASH}):
            result=capture.inspect(None,list(markers()),EditorFixture)
        self.assertTrue(result['connected']<result['usable'])
        self.assertEqual(len(result['protected_routes']),21)
        self.assertFalse(result['placement_authorised'] or result['join_verified'])
        self.assertEqual(result['samples'],32761)
        reserved=site.exclusions(result['lift_endpoints_cm'])
        for shape,report in result['sites'].items():
            self.assertTrue(report['inspection_only'])
            for item in report['inspection_only']:
                x,y=item['centre_xy_cm']
                i=round((x-site.HIRE[0])/100)
                j=round((y-site.HIRE[1])/100)
                for u,v in site.mask(shape,item['bearing_deg']):
                    self.assertNotIn((i+u,j+v),reserved)
                    a,b=site.xy(i+u,j+v)
                    self.assertLessEqual(a,9000.)
                    self.assertFalse(a<2600. and b>60200.)
                self.assertEqual(item['approach_cm'][0][:2],list(site.HIRE[:2]))
                self.assertLessEqual(max(p[0] for p in item['approach_cm']),9000.)
        print('Synthetic trace receipt',result['samples'],result['verified_edges'],result['protected_routes'])


class TestInputs(unittest.TestCase):
    def setUp(self):
        d=tempfile.TemporaryDirectory()
        self.addCleanup(d.cleanup)
        self.work=Path(d.name)
        self.copy=self.work/'New trial'
        self.original=self.work/'Existing project'
        self.map=Path('Content')/(LEVEL[6:]+'.umap')
        for root in [self.copy,self.original]:
            (root/self.map).parent.mkdir(parents=True)
            (root/self.map).write_bytes(BLOB)
            (root/'ElasticBandManV2.uproject').write_text('{}')

    def test_long_nt_paths(self):
        path=PureWindowsPath('C:/Trial')/('Alpine'*30)/('HighRidge'*15+'.umap')
        self.assertGreater(len(str(path)),300)
        with patch.object(capture,'Path',PureWindowsPath),patch.object(capture.os,'name','nt'):
            long_path=capture.winio(path)
            self.assertEqual(str(long_path),'\\\\?\\'+str(path))
            self.assertEqual(capture.winio(long_path),long_path)
            for other in [r'\\server\volume\map.umap',r'C:relative.umap',r'\no-drive.umap']:
                with self.assertRaisesRegex(ValueError,'Local drive'):capture.winio(other)

    def test_source_preserved(self):
        candidate,original=capture.inputs(self.copy,self.original,LEVEL,HASH)
        self.assertFalse(candidate.samefile(original))
        self.assertEqual(original.read_bytes(),BLOB)
        with self.assertRaises(ValueError):capture.inputs(self.copy,self.copy,LEVEL,HASH)
        with self.assertRaises(ValueError):capture.inputs(self.copy,self.original,LEVEL+'../etc',HASH)
        candidate.write_bytes(b'changed')
        with self.assertRaises(ValueError):capture.inputs(self.copy,self.original,LEVEL,HASH)
        self.assertEqual(original.read_bytes(),BLOB)

    def test_links(self):
        path=self.copy/self.map
        path.unlink()
        path.hardlink_to(self.original/self.map)
        with self.assertRaises(ValueError):capture.inputs(self.copy,self.original,LEVEL,HASH)

    def test_no_writes_when_checking(self):
        if not POWERSHELL:self.skipTest('provide --pwsh')
        cmd=[POWERSHELL,'-NoProfile','-NonInteractive','-File',str(ROOT/'Tools/Alpine/Measure-R48Site.ps1'),
             '-Reference',str(self.original),'-Level',LEVEL,'-Copy']
        for folder,sha,ok,phrase in ((self.copy,HASH,True,'No engine started'),
                                 (self.original,HASH,False,'separate private'),
                                 (self.copy,'f'*64,False,'must match')):
            proc=subprocess.run([*cmd,str(folder),'-MapSha256',sha],capture_output=True,text=True,timeout=45)
            self.assertEqual(proc.returncode==0,ok,proc.stderr)
            self.assertIn(phrase,proc.stdout+proc.stderr)
        for root in [self.copy,self.original]:
            self.assertFalse((root/'Saved').exists())
            self.assertEqual((root/self.map).read_bytes(),BLOB)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--pwsh')
    args,tail=cli.parse_known_args()
    POWERSHELL=args.pwsh
    unittest.main(argv=[sys.argv[0],*tail])
