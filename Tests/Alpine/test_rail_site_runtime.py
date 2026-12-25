"""Drive the real C++ sampler, private staging and receipt parser on fake inputs."""
import argparse
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[2]
TOOLS=ROOT/'Tools/Alpine'
sys.path.insert(0,str(TOOLS))
import runtime_site as survey

LEVEL='/Game/Maps/Trial/AlpineSkiTradeSynthetic'
REL=Path('Content')/(LEVEL[6:]+'.umap')
DUMMY=b'QA fixture, no map data'
HASH=hashlib.sha256(DUMMY).hexdigest()
ID='a54d'*8
PWSH=None
CXX='g++'


def all_bytes(folder):
    return {p.relative_to(folder):p.read_bytes() for p in folder.rglob('*') if p.is_file()}


class TestStandalone(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        tmp=tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        folder=Path(tmp.name)
        program=folder/('sample.exe' if os.name=='nt' else 'sample')
        subprocess.run([CXX,'-std=c++17','-O2','-Werror','-Wall','-Wextra','-Wpedantic',
                        '-fno-rtti','-fno-exceptions','-I',str(TOOLS/'SiteTrial'),
                        str(Path(__file__).with_suffix('.cpp')),'-o',str(program)],check=True,timeout=90)
        data=folder/'sample.grid'
        subprocess.run([str(program),str(data),ID,HASH],check=True,timeout=30)
        cls.raw=data.read_text()

    def setUp(self):
        temp=tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.ref=Path(temp.name)/'Read only'
        self.copy=Path(temp.name)/'Independent copy'
        for root in [self.ref,self.copy]:
            for name in survey.REQUIRED:
                p=root/name
                p.parent.mkdir(parents=True,exist_ok=True)
                p.write_text('// sample inputs only')
            (root/survey.REQUIRED[0]).write_text(json.dumps({
                'Modules':[dict(Name='ElasticBandManV2',Type='Runtime')]}))
            (root/REL).parent.mkdir(parents=True)
            (root/REL).write_bytes(DUMMY)
        self.base=all_bytes(self.ref)
        session=patch.dict(os.environ,dict(EBM_R48_REFERENCE=str(self.ref),EBM_R48_COPY=str(self.copy),
                          EBM_R48_LEVEL=LEVEL,EBM_R48_HASH=HASH,EBM_R48_ID=ID))
        session.start()
        self.addCleanup(session.stop)

    def tearDown(self):
        self.assertEqual(all_bytes(self.ref),self.base)

    def test_full_private_receipt(self):
        survey.perform('check')
        self.assertEqual(self.base,all_bytes(self.copy))
        survey.perform('stage')
        survey.perform('ready')
        paths=survey.bind()[-1]
        self.assertEqual({p.name for p in (self.copy/survey.STAGE).iterdir()},set(survey.ADAPTER))
        paths['grid'].write_bytes(self.raw.replace('\n','\r\n').encode())
        rows,lifts,edges,counts,z=survey.decode(self.raw,ID,HASH)
        self.assertEqual((len(rows),len(edges),z),(32760,64969,2100.))
        self.assertEqual(set(lifts),set(survey.site.LIFTS))
        self.assertEqual((counts['line'],counts['capsule']),(97913,130490))
        finish=(f'EBM_R48_SITE_RUNTIME {ID} samples=32761 usable={len(rows)} '
                f'edges={len(edges)} ground={counts["ground"]}\n')
        good=f'EBM_R48_SITE_BEGIN {ID} standalone=1\n'+finish
        for invalid in [finish,good+finish,good+'EBM_WORLD_FALL',good+'EBM_R48_SITE_FAIL',
                        good.replace('samples=32761','samples=31761')]:
            paths['log'].write_text(invalid)
            with self.assertRaisesRegex(ValueError,'standalone'):survey.perform('finish')
            self.assertFalse(paths['json'].exists())
        paths['log'].write_text(good)
        survey.perform('finish')
        result=json.loads(paths['json'].read_bytes())
        self.assertTrue(result['original_source_and_config_unchanged'])
        self.assertFalse(result['placement_authorised'] or result['join_verified'])
        self.assertEqual(result['samples'],32761)
        self.assertEqual(len(result['protected_routes']),21)
        self.assertLess(result['connected'],result['usable'])
        for group in result['sites'].values():
            self.assertTrue(group['inspection_only'])
            for item in group['inspection_only']:
                self.assertLess(item['centre_xy_cm'][0],survey.site.HIRE[0]+1250.)
        after=all_bytes(self.copy)
        for key,val in self.base.items():self.assertEqual(after[key],val)
        with self.assertRaisesRegex(ValueError,'fresh'):survey.perform('stage')
        with self.assertRaisesRegex(ValueError,'Used'):survey.perform('ready')

    def test_grid_refusals(self):
        def change(index,data):
            parts=self.raw.splitlines()
            parts[index]=data
            return '\n'.join(parts)
        for bad in [self.raw[:-100],self.raw+'0 0\n',self.raw.replace(ID,'0'*32),
                    self.raw.replace(HASH,'b'*64),change(2,'L 0 8100 0 0'),
                    change(1,'L 0 1 2 nan'),change(7,'210000 5'),
                    change(7,'210000 9'),change(7,'210000 16'),change(7,'210000 2'),
                    change(7,'210000 0'),change(7,'9999999 1'),change(7,'-9999999 1'),
                    change(7,'0 0'),change(8,'214000 5'),change(-1,'END 32761 0 0 0 0 0 0')]:
            with self.assertRaises(ValueError):survey.decode(bad,ID,HASH)

    def test_changed_map_or_config(self):
        survey.perform('stage')
        for item in (REL,*survey.REQUIRED[1:],survey.STAGE/survey.ADAPTER[0]):
            file=self.copy/item
            data=file.read_bytes()
            file.write_bytes(data+b'changed')
            with self.assertRaises(ValueError):survey.perform('ready')
            file.write_bytes(data)
        survey.perform('ready')

    def test_forbidden_copy(self):
        for name in ('.git','Saved/SaveGames/profile.sav',survey.STAGE/'existing.cpp'):
            obj=self.copy/name
            obj.parent.mkdir(parents=True,exist_ok=True)
            obj.write_bytes(b'preserve')
            with self.assertRaises(ValueError):survey.perform('stage')
            self.assertEqual(obj.read_bytes(),b'preserve')
            obj.unlink()
        self.assertFalse((self.copy/survey.STAGE/survey.ADAPTER[0]).exists())

    def test_no_shared_module(self):
        asset=Path(survey.REQUIRED[-1])
        (self.copy/asset).unlink()
        (self.copy/asset).hardlink_to(self.ref/asset)
        with self.assertRaisesRegex(ValueError,'Unshared'):survey.perform('check')

    def test_dry_run(self):
        if not PWSH:self.skipTest('supply --pwsh')
        ps=TOOLS/'Measure-R48Runtime.ps1'
        cmd=[PWSH,'-NoProfile','-NonInteractive','-File',str(ps),
             '-Reference',str(self.ref),'-Copy',str(self.copy),'-Level',LEVEL,
             '-MapSha256',HASH,'-Python',sys.executable]
        proc=subprocess.run(cmd,capture_output=True,text=True,timeout=50)
        self.assertEqual(proc.returncode,0,proc.stderr)
        self.assertIn('No files staged or engine started',proc.stdout)
        if os.name!='nt':
            proc=subprocess.run([*cmd,'-Capture'],capture_output=True,text=True,timeout=50)
            self.assertNotEqual(proc.returncode,0)
            self.assertIn('Native Windows slot required',proc.stderr)
        self.assertEqual(self.base,all_bytes(self.copy))

    def test_launch_isolation(self):
        ps=(TOOLS/'Measure-R48Runtime.ps1').read_text(encoding='ascii')
        self.assertNotIn('-NullRHI',ps)
        self.assertNotIn('-run=',ps)
        self.assertNotIn('Stop-Process',ps)
        self.assertIn("'-game','-EBMR48SiteRuntime'",ps)
        self.assertIn('R48SiteMode',ps)
        self.assertIn("'-DisablePlugins=AndroidFileServer'",ps)
        self.assertLess(ps.index("Invoke-R48Phase 'ready'"),ps.index('Start-Process'))
        self.assertLess(ps.index('WaitForExit'),ps.index("Invoke-R48Phase 'finish'"))


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--pwsh')
    cli.add_argument('--cxx',default='g++')
    args,tail=cli.parse_known_args()
    PWSH,CXX=args.pwsh,args.cxx
    unittest.main(argv=[sys.argv[0],*tail])
