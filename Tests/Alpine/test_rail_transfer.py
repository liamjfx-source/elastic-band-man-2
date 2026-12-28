"""End-to-end transfer staging from two synthetic survey passes and a walk.

The only real art used here is the public passenger route. All boxes marked
COIL, .uasset and .umap are unit-test text fixtures, never native evidence.
"""
import argparse
import json
import os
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


def sequence(signals):
    from test_rail_cab_log import UP,DOWN
    stage=log('Direct')
    entry=stage[stage.index('EBM_R48_CABIN'):stage.index('EBM_R48_LINK BACK')]
    entry=entry.replace('fitted=0','fitted=1')
    skin='SYNTHETIC TEST COIL active bones=47 clips=15 height=170.00\n'
    record=skin+'EBM_R48_LINK LAND gate=hire returns=0 money=12 grounded=1\n'
    for turn in range(3):
        calls=0 if not turn else turn*20-10
        away=(0.,30.009,39.502)[turn]
        next_train=0. if not turn else 23.4+3984.-away
        time=max(away-25.,0.)
        speed=939329.30/1844.
        u=min(time/12.,1.)
        distance=12.*speed*u**3*(1.-u*.5)+max(0.,time-12.)*speed
        velocity=speed*u*u*(3.-2.*u)
        funds=12-4*turn
        record+=f'EBM_R48_LINK DEPART gate=hire money={funds} next={next_train:.3f}\n'
        record+=(f'EBM_R48_LINK ARRIVE stop=0 money={funds} visit={turn+1} away={away:.3f} calls={calls} '
                 f'cm={distance:.2f} speed={velocity:.3f} small={turn%2}\n'+skin)
        part=entry.replace('money=10',f'money={funds-2}').replace('money=8',f'money={funds-4}')
        for stop in (5,0):
            n=5 if stop else 10
            part=part.replace(f'SKIP stop={stop} arrivals={n}',f'SKIP stop={stop} arrivals={20*turn+n}')
        if signals:
            part='EBM_R48_SURFACE setup=PBR palette=63\n'+UP+'\nEBM_R48_SIGNALS covers=1416 ends=2 active=2 palette=65\n'+part
            part=part.replace('EBM_R48_SKIP stop=5',DOWN+'\nEBM_R48_SKIP stop=5')
            part=part.replace('EBM_R48_SKIP stop=0',UP+'\nEBM_R48_SKIP stop=0')
        record+=part+f'EBM_R48_LINK BACK gate=hire money={funds-4} calls={20*turn+10} remaining=23.400000 small={1-turn%2}\n'
        record+=skin+f'EBM_R48_LINK LAND gate=hire returns={turn+1} money={funds-4} grounded=1\n'
    return record+'EBM_R48_LINK COMPLETE gate=hire returns=3 money=0 home=1 walked_cm=0.00 calls=50\n'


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

    def test_atlas_report(self):
        from PIL import Image
        with donor.TemporaryDirectory() as temp:
            folder=Path(temp)
            report=folder/'connection.log'
            images=[]
            records=''
            for n,(state,name,zoom) in enumerate((('world','World',1.),('gates','Entrances',36.4523),
                                                   ('outer','OuterPin',36.4523)),1):
                file=folder/f'{n:02}-{name}.png'
                images.append(file)
                Image.new('RGB',(640,360),(n*23,11,92)).save(file,compress_level=0)
                records+=(f'EBM_R48_GATE frame={n} view={state} points=110 zoom={zoom:.4f} '
                          f'pin={int(n==3)} money=12 file={file.name}\n')
            records+='EBM_R48_GATE_PASS frames=3 key=2 pad=1 bare=1 blocked=1 moved=0 money=12 closed=1\n'
            valid=log('Direct').replace('EBM_R48_LINK DEPART',records+'EBM_R48_LINK DEPART')

            def check(raw,ok=False,points=110,mode='ConnectionMap'):
                report.write_text(raw)
                args=['-Mode',mode,'-LogPath',str(report),'-Stock','Polaris','-Coil','-Glass',
                      '-Approach','Direct','-RouteCm','4010.138','-RoutePoints',str(points),'-ViewFolder',str(folder)]
                shell(TOOLS/'NativeTrial/Check-R48Log.ps1',args,ok,'Three unique atlas' if ok else '')

            check(valid,True)
            check(valid,points=146)
            check(valid,mode='ConnectionTest')
            check(log('Direct')+records)
            check(log('Direct'))
            for key,replacement in (
                ('bare=1','bare=0'),('key=2','key=1'),('pad=1','pad=0'),('pin=1','pin=0'),
                ('closed=1','closed=0'),('moved=0','moved=1'),('blocked=1','blocked=0'),
                ('zoom=1.0000','zoom=3.0000'),('zoom=36.4523','zoom=45.2000'),
                ('zoom=36.4523','zoom=36.0023'),('03-OuterPin','02-Entrances'),
                ('frame=2','frame=1'),('pin=0 money=12','pin=0 money=10'),
                ('view=world','view=gates'),('frame=3','frame=4')):
                self.assertIn(key,valid)
                check(valid.replace(key,replacement,1))
            images[0].unlink()
            check(valid)
            images[0].write_bytes(images[1].read_bytes())
            check(valid)

    def test_loop(self):
        with donor.TemporaryDirectory() as temp:
            path=Path(temp)/'synthetic.log'
            def check(value,ok=False,signals=True):
                path.write_text(value)
                args=['-Mode','ConnectionLoop','-LogPath',str(path),'-Stock','Polaris','-Coil','-Glass',
                      '-Approach','Direct','-RouteCm','4010.138','-Pose','Train']
                if signals:args.extend(['-Finish','PBR','-Signals'])
                shell(TOOLS/'NativeTrial/Check-R48Log.ps1',args,ok,'Three High Ridge returns PASS' if ok else '')
            program=path.parent/('readings.exe' if os.name=='nt' else 'readings')
            core=TOOLS.parents[1]/'Source/ElasticBandManV2/AlpineRail'
            subprocess.run([walking.CXX,'-std=c++17','-O2','-Werror','-Wall','-Wextra','-Wpedantic',
                            '-fno-exceptions','-fno-rtti','-I',str(core),'-I',str(TOOLS/'TransferTrial'),
                            '-I',str(TOOLS/'WalkTrial'),str(Path(__file__).with_suffix('.cpp')),
                            '-o',str(program)],check=True,timeout=90)
            readings=subprocess.run([str(program),'--loop-readings'],check=True,timeout=15,
                                    text=True,capture_output=True).stdout.splitlines()
            # The script derives the expected numbers separately. Compare to
            # the exact printed values, then run the Windows parser against them.
            self.assertEqual(len(readings),9)
            expected=[line for line in sequence(False).splitlines()
                      if line.startswith(tuple('EBM_R48_LINK '+op for op in ('DEPART','ARRIVE','BACK')))]
            self.assertEqual(readings,expected)
            check(sequence(False),True,False)
            loop=sequence(True)
            check(loop,True)
            for key,replacement in (
                ('away=30.009','away=30.505'),('next=3977.391','next=3968.000'),('calls=10 cm=','calls=0 cm='),
                ('cm=0.00 speed=0.000','cm=3265.00 speed=0.000'),
                ('cm=0.00 speed=0.000','cm=2.15 speed=0.100'),('calls=30 cm=','calls=30 cm=1'),
                ('visit=2','visit=1'),('small=1','small=0'),('remaining=23.400000','remaining=23.700000'),
                ('gate=hire returns=3','gate=outside returns=3'),('arrivals=45','arrivals=5'),
                ('calls=50','calls=30'),('money=0','money=4'),
                ('money=6','money=10'),('SEAT coil=1 attached=1 fitted=1','SEAT coil=1 attached=1 fitted=0'),
                ('COIL active','missing'),('grounded=1','grounded=0'),('CAB_SWAP leading=0','CAB_SWAP leading=1'),
                ('EBM_R48_LINK COMPLETE','EBM_R48_LINK ARRIVE'),('SKIP stop=0 arrivals=50','SKIP stop=0 arrivals=30')):
                self.assertIn(key,loop)
                check(loop.replace(key,replacement,1))
            check(loop+'EBM_R48_FAIL test')
            check(loop+'EBM_WORLD_FALL')
            check(loop+'LoadMapFailure')

    def test_exit(self):
        with donor.TemporaryDirectory() as temp:
            report=Path(temp)/'exit.log'
            stamp=('EBM_R48_EXIT_LAND stop=0 terrain=1 blocked=1 board=0 money=8 distance_cm=2432.57 '
                   'samples=1746 error_cm=2.52\n')

            def check(value,ok=False,which='Direct',mode='ConnectionExit'):
                report.write_text(value)
                args=['-Mode',mode,'-LogPath',str(report),'-Stock','Polaris','-Coil','-Glass',
                      '-Approach',which,'-RouteCm','4010.138']
                shell(TOOLS/'NativeTrial/Check-R48Log.ps1',args,ok,'Exit via Zermatt landing PASS' if ok else '')

            def card(which):
                gate,pointer=('hire','mouse') if which=='Direct' else ('outside','touch')
                return f'EBM_R48_CARD gate={gate} sample={pointer} drag=0 transfer=1 money=12\n'

            def attach(which,mark=stamp,button=None):
                data=log(which).replace('EBM_R48_LINK BACK',mark+'EBM_R48_LINK BACK')
                pre=card(which) if button is None else button
                return data.replace('EBM_R48_LINK DEPART',pre+'EBM_R48_LINK DEPART')

            check(attach('Direct'),True)
            check(attach('Walk'),True,'Walk')
            check(attach('Direct'),mode='ConnectionTest')
            check(log('Direct'))
            check(log('Direct')+stamp)
            check(stamp+log('Direct'))
            check(attach('Direct',stamp*2))
            direct=card('Direct')
            for invalid in ('',direct*2,card('Walk'),direct.replace('mouse','touch'),
                            direct.replace('drag=0','drag=1'),direct.replace('transfer=1','transfer=0'),
                            direct.replace('money=12','money=10')):
                check(attach('Direct',button=invalid))
            check(direct+attach('Direct',button=''))
            check(attach('Direct',button='')+direct)
            check(attach('Direct',mark=''),mode='ConnectionTest')
            check(attach('Direct',mark=''))
            check(attach('Direct',mark=stamp)+stamp)
            for key,replacement in (('terrain=1','terrain=0'),('blocked=1','blocked=0'),('board=0','board=1'),
                                    ('money=8','money=6'),('stop=0','stop=1'),('2432.57','2520.00'),
                                    ('2432.57','1000.99'),('samples=1746','samples=1'),
                                    ('error_cm=2.52','error_cm=9.15')):
                self.assertIn(key,stamp)
                check(attach('Direct',stamp.replace(key,replacement)))
            check(attach('Direct')+'EBM_R48_RECOVER stop=0 money=8')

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
        shell(run,['-Mode','ConnectionMap'],False,'ConnectionMap requires the --atlas variant')
        manifest=dest/'R48-FILES.json'
        files['transfer']['map_sha256']='c'*64
        manifest.write_bytes(donor.candidate.trial.encode(files))
        shell(run,['-Mode','Verify'],False,'Expected one matching private map')
        self.assertEqual(before,donor.snapshot(self.copy))
        self.assertEqual(original,donor.snapshot(src))
        # A second, opt-in copy adapts the real #33 view, using an
        # invented controller module and level for this staging test.
        import village_atlas
        with_atlas=workspace/'Atlas Connection'
        overlay=transfer.Connection(*self.params,atlas=True)
        params=dict(scenic=True,transfer=overlay)
        with self.assertRaisesRegex(ValueError,'Missing unified atlas'):
            donor.candidate.derive(src,SURFACE,with_atlas,**params)
        self.assertFalse(with_atlas.exists())
        folder=src/donor.MODULE
        for name in village_atlas.REQUIRED:
            data=((village_atlas.ORIGINAL/name).read_bytes() if name.startswith('EBMUnified')
                  else b'// SYNTHETIC HEADER. NO NATIVE CLAIM.\n')
            (folder/name).write_bytes(data)
        paper=folder/'EBMUnifiedAtlas.h'
        paper.write_bytes(b'// Altered projection\n')
        with self.assertRaisesRegex(ValueError,'Unreviewed atlas'):
            donor.candidate.derive(src,SURFACE,with_atlas,**params)
        self.assertFalse(with_atlas.exists())
        paper.write_bytes(b'\xef\xbb\xbf'+(village_atlas.ORIGINAL/paper.name).read_bytes().replace(b'\n',b'\r\n'))
        src_after=donor.snapshot(src)
        preview=donor.candidate.derive(src,SURFACE,with_atlas,**params)
        self.assertFalse(with_atlas.exists())
        receipt=donor.candidate.derive(src,SURFACE,with_atlas,stage=True,**params)
        self.assertEqual(preview,receipt)
        self.assertEqual(src_after,donor.snapshot(src))
        self.assertEqual(before,donor.snapshot(self.copy))
        self.assertEqual((with_atlas/RUNTIME.REL).read_bytes(),RUNTIME.DUMMY)
        out=with_atlas/donor.MODULE
        self.assertEqual((out/'EBMUnifiedAtlas.h').read_bytes(),paper.read_bytes())
        self.assertTrue((out/'AlpineRail/R48GateGuide.h').is_file())
        self.assertNotIn('EBM_RAIL_ATLAS=1',(module/'ElasticBandManV2.Build.cs').read_text())
        self.assertIn('EBM_RAIL_ATLAS=1',(out/'ElasticBandManV2.Build.cs').read_text())
        view=out/'AlpineRail/R48VillageAtlas.inl'
        self.assertEqual(view.read_bytes(),village_atlas.build())
        self.assertEqual(receipt['transfer']['atlas']['overlay'],donor.candidate.digest(view))
        self.assertNotIn('ClickDeveloperAtlas',view.read_text())
        self.assertIn('EBMCityCartography::Get(GetWorld())',view.read_text())
        shell(with_atlas/'Run-R48.ps1',['-Mode','Verify'],True,'Verified #33 UnifiedAtlas')
        receipt['transfer']['atlas']['overlay']='c'*64
        (with_atlas/'R48-FILES.json').write_bytes(donor.candidate.trial.encode(receipt))
        shell(with_atlas/'Run-R48.ps1',['-Mode','Verify'],False,'Incomplete High Ridge atlas')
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
