"""End-to-end private receipt checks using two synthetic sampler runs."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

import test_rail_site_runtime as prior
import access_site as survey
import transit_site as transit

RUN='d78e'*8
ID=prior.ID
HASH=prior.HASH
PWSH=None
CXX='g++'


def isolated(raw):
    lines=raw.splitlines()
    grid=[list(map(int,q.split())) for q in lines[7:-1]]
    mid=len(grid)//2
    for delta in (-181,-1,1,181):
        idx=mid+delta
        grid[idx]=[0,0]
        grid[idx+1][1]&=~4
        grid[idx+181][1]&=~8
    footer=lines[-1].split()
    footer[4]=str(sum(1 for h,_ in grid if h))
    footer[5]=str(sum(bool(f&4)+bool(f&8) for _,f in grid))
    return '\n'.join(lines[:7]+[f'{z} {f}' for z,f in grid]+[' '.join(footer)])


class Access(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        prior.CXX=CXX
        prior.TestStandalone.setUpClass.__func__(cls)
        cls.raw=isolated(cls.raw)
        tmp=tempfile.TemporaryDirectory()
        cls.addClassCleanup(tmp.cleanup)
        folder=Path(tmp.name)
        program=folder/('probe.exe' if os.name=='nt' else 'probe')
        subprocess.run([CXX,'-std=c++17','-O2','-Werror','-Wall','-Wextra','-Wpedantic',
                        '-fno-rtti','-fno-exceptions','-I',str(prior.TOOLS/'AccessTrial'),
                        str(Path(__file__).with_suffix('.cpp')),'-o',str(program)],check=True,timeout=90)
        files=[folder/'flat',folder/'steep']
        subprocess.run([str(program),*map(str,files),RUN,ID,HASH],check=True,timeout=30)
        cls.flat,cls.steep=[p.read_text() for p in files]

    def setUp(self):
        prior.TestStandalone.setUp(self)
        parent=prior.survey
        parent.perform('stage')
        paths=parent.bind()[-1]
        paths['grid'].write_text(self.raw)
        rows,lifts,edges,counts,z=parent.decode(self.raw,ID,HASH)
        self.lifts=lifts
        self.assertEqual(z,2100.)
        self.assertTrue(all((0,0) not in edge for edge in edges))
        paths['log'].write_text(f'EBM_R48_SITE_BEGIN {ID} standalone=1\n'
            f'EBM_R48_SITE_RUNTIME {ID} samples=32761 usable={len(rows)} edges={len(edges)} '
            f'ground={counts["ground"]}\n')
        self.original_paths=paths
        self.before=prior.all_bytes(self.copy)
        env=patch.dict(os.environ,dict(EBM_R48_ID=RUN,EBM_R48_PARENT=ID))
        env.start()
        self.addCleanup(env.stop)

    def tearDown(self):
        prior.TestStandalone.tearDown(self)

    def parse(self,data):
        return survey.decode(data,RUN,ID,HASH,self.lifts,2100.)

    def test_flat_entry(self):
        survey.perform('check')
        self.assertEqual(self.before,prior.all_bytes(self.copy))
        survey.perform('stage')
        survey.perform('ready')
        paths=survey.preflight()[-1]
        nodes,diag=self.parse(self.flat)
        paths['grid'].write_text(self.flat)
        body='EBM_R48_ACCESS_BODY radius=38.00 half=90.00'
        log=(f'EBM_R48_ACCESS_BEGIN {RUN} parent={ID}\n{body}\nEBM_R48_ACCESS_END {RUN} '
             f'reachable={len(nodes)} line={diag["line"]} capsule={diag["support"]+diag["sweeps"]}\n')
        paths['log'].write_text(log.replace('38.00','36.00'))
        with self.assertRaisesRegex(ValueError,'Incomplete'):survey.perform('finish')
        self.assertFalse(paths['json'].exists())
        paths['log'].write_text(log)
        survey.perform('finish')
        report=json.loads(paths['json'].read_bytes())
        self.assertTrue(report['scored'] and report['connected']>200)
        self.assertFalse(report['placement_authorised'] or report['join_verified'])
        self.assertGreater(report['ties']['eligible'],1)
        self.assertEqual(report['access']['first_steps']['south'],'no_floor')
        for row in report['sites'].values():
            self.assertTrue(row['inspection_only'])
            for item in row['inspection_only']:
                route=item['approach_cm']
                self.assertEqual(route[0],[4838.,59047.,2100.])
                self.assertEqual(route[1][2],2100.)
                self.assertNotIn([4838.,58972.,2100.],route)
                self.assertTrue(any(abs(p[0]-4838.)==25. for p in route))
                for a,b in zip(route,route[1:]):
                    self.assertIn(abs(b[0]-a[0])+abs(b[1]-a[1]),[25.,100.])
        current=prior.all_bytes(self.copy)
        self.assertTrue(all(current[key]==data for key,data in self.before.items()))

    def test_steep_does_not_approve(self):
        nodes,diag=self.parse(self.steep)
        base=prior.survey.decode(self.raw,ID,HASH)
        for p in base[0]:
            if abs(p[0])<=10 and p[1] in (-2,-3):p[2]=2023.27
        result=survey.assess(base,nodes,diag,RUN,ID,HASH)
        self.assertGreater(result['ties']['excluded']['steep'],0)
        self.assertEqual(result['connected'],1)
        self.assertFalse(result['scored'] or result['sites'])
        self.assertTrue(result['ties']['steep_diagnostics_only'])
        nodes2,_=self.parse(self.flat)
        cells={(i,j):z for i,j,z,_ in prior.survey.decode(self.raw,ID,HASH)[0]}
        seeds,_,summary=survey.connections(nodes2,cells,{(0,-1)})
        self.assertGreater(summary['excluded']['protected'],0)
        self.assertEqual(len(seeds),1)

    def test_exit_boundary(self):
        line=[(i,0,210000,i-1) for i in range(13)]
        cells={(i,0):2100. for i in range(4)}
        zone={'VILLAGE'}
        for at in [lambda i,j:zone if i<5 or i>7 else set(),
                   lambda i,j:zone if i<5 else {'A1'},
                   lambda i,j:zone if i<5 or i==6.5 else set(),
                   lambda i,j:zone if i<5 else {'MEADOW'}]:
            ties,summary=transit.egress(line,cells,at)
            self.assertFalse(ties)
            self.assertEqual(summary['excluded'],dict(still_inside=2,entered_or_returned=2))
        with self.assertRaisesRegex(ValueError,'piste'):
            transit.egress(line,cells,lambda i,j:{'G1'})
        ties,summary=transit.egress(line,cells,lambda i,j:zone if i<5 else set())
        self.assertEqual([p for p,*_ in ties],[(2,0),(3,0)])
        self.assertEqual(summary['gentle_ties'],2)

    def test_exit_separate_grades(self):
        base=prior.survey.decode(self.raw,ID,HASH)
        steep,_=self.parse(self.steep)
        base[1]['VILLAGE']=[[4238.,59047.,2100.],[-25000.,59047.,2100.]]
        for p in base[0]:
            if p[0] or p[1]:p[2]=2023.27
        result=transit.inspect(base,steep)
        self.assertEqual(result['gentle_inspection'],dict(connected=0,clear=0,sites={}))
        self.assertEqual(result['ties']['gentle_ties'],0)
        self.assertGreater(result['ties']['least_maximum_step_cm'],9.)
        diagnostic=result['steeper_walk_diagnostic_only']
        self.assertGreater(diagnostic['clear'],1000)
        self.assertGreater(diagnostic['sites']['apron']['inspection_only'][0]['max_grade_pct'],38.)

    def test_existing_lift_exit(self):
        def move_lift(raw):
            return raw.replace('L 0 -2500 55500','L 0 4238 59047').replace(
                'L 1 -25600 55500','L 1 -25600 59047')
        self.original_paths['grid'].write_text(move_lift(self.raw))
        self.lifts=prior.survey.decode(move_lift(self.raw),ID,HASH)[1]
        survey.perform('stage')
        paths=survey.preflight()[-1]
        raw=move_lift(self.flat)
        nodes,diag=self.parse(raw)
        paths['grid'].write_text(raw)
        paths['log'].write_text(f'EBM_R48_ACCESS_BEGIN {RUN} parent={ID}\n'
            f'EBM_R48_ACCESS_BODY radius=38.00 half=90.00\nEBM_R48_ACCESS_END {RUN} '
            f'reachable={len(nodes)} line={diag["line"]} capsule={diag["support"]+diag["sweeps"]}\n')
        survey.perform('finish')
        old=paths['json'].read_bytes()
        self.assertFalse(json.loads(old)['scored'])
        paths['json'].write_text('{}')
        with self.assertRaisesRegex(ValueError,'original access'):transit.review()
        paths['json'].write_bytes(old)
        before=prior.all_bytes(self.copy)
        cmd=[sys.executable,'-I','-B',str(prior.TOOLS/'transit_site.py'),'-Reference',str(self.ref),
             '-Copy',str(self.copy),'-Level',prior.LEVEL,'-MapSha256',HASH,
             '-AccessFrom',ID,'-AccessId',RUN]
        run=subprocess.run(cmd,capture_output=True,text=True,timeout=60)
        self.assertEqual(run.returncode,0,run.stderr)
        report=json.loads((self.copy/f'Saved/R48/Transit-{RUN}.json').read_bytes())
        self.assertEqual(report['ties']['control_reservations'],['VILLAGE'])
        self.assertGreater(report['ties']['gentle_ties'],0)
        self.assertNotIn('steeper_walk_diagnostic_only',report)
        self.assertFalse(report['walk_verified'] or report['placement_authorised'] or
                         report['join_verified'] or report['original_scored'])
        reserved=survey.site.exclusions(self.lifts)
        for kind,rows in report['gentle_inspection']['sites'].items():
            self.assertTrue(rows['inspection_only'])
            for row in rows['inspection_only']:
                self.assertEqual(row['max_grade_pct'],0.)
                x,y=row['centre_xy_cm']
                for i,j in survey.site.mask(kind,row['bearing_deg']):
                    self.assertNotIn(((x-4838)/100+i,(y-59047)/100+j),reserved)
                self.assertEqual(row['approach_cm'][0],[4838.,59047.,2100.])
        current=prior.all_bytes(self.copy)
        self.assertEqual(len(current),len(before)+1)
        self.assertTrue(all(current[k]==value for k,value in before.items()))
        with self.assertRaisesRegex(ValueError,'already exists'):transit.review()

    def test_reject_malformed_links(self):
        def change(index,value):
            parts=self.flat.splitlines()
            parts[index]=value
            return '\n'.join(parts)
        for invalid in [self.flat.replace(ID,RUN),self.flat.replace(HASH,'d'*64),
                        self.flat.replace('L 0 -2500','L 0 -2400'),self.flat[:-9],
                        change(7,'0 0 210100 -1'),change(8,'1 0 210000 1'),
                        change(8,'0 0 210000 0'),change(8,'2 0 210000 0'),
                        change(8,'1 0 220000 0')]:
            with self.assertRaises(ValueError):self.parse(invalid)

    def test_keep_old_evidence(self):
        survey.perform('stage')
        for key in ['log','grid','seal']:
            p=self.original_paths[key]
            old=p.read_bytes()
            p.write_bytes(old+b'\n')
            with self.assertRaises(ValueError):survey.perform('ready')
            p.write_bytes(old)
        survey.perform('ready')
        p=self.copy/survey.FOLDER/survey.FILES[0]
        p.write_text('changed')
        with self.assertRaisesRegex(ValueError,'protected'):survey.perform('ready')
        self.assertEqual(p.read_text(),'changed')

    def test_preflight_no_launch(self):
        if not PWSH:self.skipTest('supply --pwsh')
        ps=prior.TOOLS/'Measure-R48Runtime.ps1'
        cmd=[PWSH,'-NoProfile','-NonInteractive','-File',str(ps),'-Reference',str(self.ref),
             '-Copy',str(self.copy),'-Level',prior.LEVEL,'-MapSha256',HASH,'-Python',sys.executable,
             '-AccessFrom',ID]
        result=subprocess.run(cmd,capture_output=True,text=True,timeout=60)
        self.assertEqual(result.returncode,0,result.stderr)
        self.assertIn('R48 access preflight OK',result.stdout)
        self.assertEqual(prior.all_bytes(self.copy),self.before)


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--pwsh')
    cli.add_argument('--cxx',default='g++')
    args,tail=cli.parse_known_args()
    PWSH,CXX=args.pwsh,args.cxx
    unittest.main(argv=[sys.argv[0],*tail])
