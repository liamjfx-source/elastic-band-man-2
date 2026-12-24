"""End-to-end transfer staging from two synthetic survey passes and a walk.

The only real art used here is the public passenger route. All boxes marked
COIL, .uasset and .umap are unit-test text fixtures, never native evidence.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys
import unittest

import test_rail_candidate as donor
import test_rail_walk as walking
import transfer_candidate as transfer
import walk_site as walk

TOOLS=walk.HERE
RUNTIME=walking.local.prior
PWSH='pwsh'
SURFACE=None


def log(which):
    gate='hire' if which=='Direct' else 'outside'
    walked=0. if which=='Direct' else 8012.54
    skin='SYNTHETIC TEST COIL active bones=47 clips=15 height=170.00\n'
    begin=(skin+'EBM_R48_LINK LAND gate=hire returns=0 money=12 grounded=1\n'
           f'EBM_R48_LINK DEPART gate={gate} money=12\n'
           'EBM_R48_LINK ARRIVE stop=0 money=12\n'+skin)
    proof=('EBM_R48_CABIN setup=Aisle lights=8 intervals=5\n'
           'EBM_R48_STOCK unit=3091 groups=27 faces=329224 glass=1 paint=1\n')
    proof+=donor.delivery.fixture('Smoke').replace('train=1176','train=0').replace('cameras=4','cameras=5')
    proof=proof.replace('trial=1\n','trial=1\nEBM_R48_INITIAL stop=0 root_cm=280000 gap_cm=2.15\n'
                         'EBM_R48_GROUNDED stop=0 stable=3 platform=1 coil=1\n',1)
    proof=proof.replace('EBM_R48_BOARD','EBM_R48_SEAT coil=1 attached=1 fitted=0\nEBM_R48_BOARD')
    proof=proof.replace('EBM_R48_EXIT','EBM_R48_UNSEAT restored=1\nEBM_R48_EXIT')
    end=(f'EBM_R48_LINK BACK gate={gate} money=8\n'+skin+
         f'EBM_R48_LINK LAND gate={gate} returns=1 money=8 grounded=1\n'
         f'EBM_R48_LINK COMPLETE gate={gate} returns=1 money=8 home=1 walked_cm={walked:.2f}\n')
    return begin+proof+end


def shell(path,params,success,phrase):
    proc=subprocess.run([PWSH,'-NoProfile','-NonInteractive','-File',str(path),*params],
                        text=True,capture_output=True,timeout=90)
    if (proc.returncode==0)!=success or phrase not in proc.stdout+proc.stderr:
        raise AssertionError(f'{params}\n{proc.stdout}\n{proc.stderr}')


class Arrival(unittest.TestCase):
    def test_settings(self):
        sample="""[/Script/Engine.Engine]
+ActiveGameNameRedirects=(OldGameName="ABC",NewGameName="/Script/ElasticBandManV2")
[/Script/EngineSettings.GameMapsSettings]
GameDefaultMap=/Game/Live
[/Script/Engine.CollisionProfile]
+Profiles=(Name="Player")
Key=unwanted
[CoreRedirects]
+ClassRedirects=(OldName="A",NewName="B")
[Unrelated]
+ClassRedirects=unwanted
"""
        result=transfer.level_settings(sample)
        self.assertNotIn(b'unwanted',result)
        self.assertNotIn(b'Live',result)
        self.assertIn(b'Profiles=',result)
        self.assertEqual(result.count(b'ClassRedirects='),1)
        self.assertIn(b'ActiveGameNameRedirects=',result)
        source={'Plugins':[{'Name':n,'Enabled':True} for n in ('PythonScriptPlugin','Unrelated')]}
        source['Plugins'].append({'Name':'ProceduralVegetationEditor','Enabled':False})
        project=json.loads(transfer.local_plugins('{"Plugins":[]}',source))
        self.assertEqual(project['Plugins'],[{'Name':'PythonScriptPlugin','Enabled':True}])

    def test_evidence(self):
        with donor.TemporaryDirectory() as temp:
            file=Path(temp)/'synthetic.log'

            def check(value,ok,answer,way='Walk'):
                file.write_text(value)
                args=['-Mode','ConnectionTest','-LogPath',str(file),'-Stock','Polaris','-Coil','-Glass',
                      '-Approach',way,'-RouteCm','4010.138']
                shell(TOOLS/'NativeTrial/Check-R48Log.ps1',args,ok,answer)

            direct=log('Direct')
            route=log('Walk')
            check(direct,True,'High Ridge return PASS','Direct')
            check(route,True,'High Ridge return PASS')
            check(direct,False,'Invalid connection stage')
            check(direct.replace('walked_cm=0.00','walked_cm=12.44'),False,'Invalid walking','Direct')
            check(route.replace('8012.54','16.81'),False,'Invalid walking')
            check(route.replace('BACK gate=outside','BACK gate=hire'),False,'Invalid connection stage')
            check(route.replace('returns=1 money=8','returns=1 money=12'),False,'Invalid connection stage')
            check(route.replace('LINK LAND','LINK LOST'),False,'Invalid connection stage')
            check(route.replace('COIL active','incorrect',1),False,'Incomplete or failed')
            check(route.replace('EBM_R48_LINK ARRIVE','missing'),False,'Incomplete or failed')
            check(route+'TravelFailure: map error',False,'Incomplete or failed')
            check(route+'EBM_WORLD_FALL waiting',False,'world fall guard')


class Stage(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        walking.Replay.setUpClass.__func__(cls)

    def setUp(self):
        walking.Replay.setUp(self)
        walk.perform('stage')
        target=self.folder/f'Walk-{walking.RUN}'
        self.seal=json.loads(target.with_suffix('.seal').read_bytes())
        target.with_suffix('.log').write_text(walking.fixture(self.seal))
        walk.perform('finish')
        self.receipt=target.with_suffix('.json')
        self.params=(self.ref,self.copy,RUNTIME.LEVEL,RUNTIME.HASH,walking.RUN)

    def tearDown(self):
        walking.Replay.tearDown(self)

    def test_combined(self):
        workspace=self.copy.parent
        src=workspace/'original character'
        donor.make_fixture(src)
        for name in ['Maps/NotThisWorld.umap','Ridge/pine.uasset','Ridge/temporary.fbx',
                     'Developers/notes.uasset','RailTrial/not-this-railway.uasset','cache.ini']:
            path=self.copy/'Content'/name
            path.parent.mkdir(exist_ok=True,parents=True)
            path.write_bytes(b'SYNTHETIC content')
        long=Path('Content/Ridge')/('L'*108)/('M'*116)/'glacier.uasset'
        (self.copy/long).parent.mkdir(parents=True)
        (self.copy/long).write_bytes(b'SYNTHETIC')
        before=donor.snapshot(self.copy)
        original=donor.snapshot(src)
        dest=workspace/'Private Connection'
        combined=transfer.Connection(*self.params)
        options=dict(scenic=True,transfer=combined)
        with self.assertRaisesRegex(ValueError,'separate'):
            combined.augment(src,self.copy/'nested',{},{})
        with self.assertRaisesRegex(ValueError,'Never nest'):
            donor.candidate.derive(src,SURFACE,self.copy/'nested',**options)
        proposal=donor.candidate.derive(src,SURFACE,dest,**options)
        self.assertFalse(dest.exists())
        files=donor.candidate.derive(src,SURFACE,dest,stage=True,**options)
        self.assertEqual(proposal,files)
        self.assertTrue(files['transfer']['trial_only'])
        self.assertFalse(files['transfer']['accessible_walk_approved'] or files['transfer']['placement_authorised'])
        self.assertEqual(list(dest.rglob('*.umap')),[dest/RUNTIME.REL])
        self.assertEqual((dest/RUNTIME.REL).read_bytes(),RUNTIME.DUMMY)
        self.assertTrue((dest/'Content/Ridge/pine.uasset').is_file())
        self.assertEqual((dest/long).read_bytes(),b'SYNTHETIC')
        for name in ['Content/Developers/notes.uasset','Content/RailTrial/not-this-railway.uasset',
                     'Content/Ridge/temporary.fbx','Content/cache.ini','Saved','Config/private.ini']:
            self.assertFalse((dest/name).exists())
        ini=(dest/'Config/DefaultEngine.ini').read_text()
        self.assertEqual(ini.count('GameInstanceClass=/Script/ElasticBandManV2.R48TransferInstance'),1)
        module=dest/donor.MODULE
        self.assertIn('EBM_RAIL_TRANSFER=1',(module/'ElasticBandManV2.Build.cs').read_text())
        self.assertTrue((module/'AlpineRail/R48Pedestrian.h').is_file())
        run=dest/'Run-R48.ps1'
        shell(run,['-Mode','Verify'],True,'Verified a local High Ridge return')
        shell(run,['-Mode','Verify','-Approach','Direct'],False,'Direct route selection')
        manifest=dest/'R48-FILES.json'
        files['transfer']['map_sha256']='c'*64
        manifest.write_bytes(donor.candidate.trial.encode(files))
        shell(run,['-Mode','Verify'],False,'Expected one matching private map')
        self.assertEqual(before,donor.snapshot(self.copy))
        self.assertEqual(original,donor.snapshot(src))
        self.receipt.write_bytes(b'{}')
        with self.assertRaisesRegex(ValueError,'successful two-way'):transfer.Connection(*self.params)


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('surface',type=Path)
    parser.add_argument('--pwsh',default='pwsh')
    parser.add_argument('--cxx',default='g++')
    args,tail=parser.parse_known_args()
    SURFACE,PWSH,walking.CXX=args.surface,args.pwsh,args.cxx
    unittest.main(argv=[sys.argv[0],*tail])
