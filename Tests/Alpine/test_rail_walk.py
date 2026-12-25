"""Replay the private pedestrian guard with two synthetic standalone measurements."""
import argparse
import json
import os
from pathlib import Path
import subprocess
import sys
import unittest
from unittest.mock import patch

import test_rail_access as local
import walk_site as walk

RUN='6da3'*8
PWSH=None
CXX='g++'


def fixture(seal):
    length=seal['length_cm']
    return '\n'.join([
        f'EBM_R48_WALK_BEGIN {RUN} access={local.RUN}',
        f'EBM_R48_WALK_BODY points={seal["points"]} length_cm={length:.2f} radius=38 half=90',
        f'EBM_R48_WALK_OUT {RUN} grounded=1',
        f'EBM_R48_WALK_TURN {RUN} grounded=1 distance_cm={length:.2f}',
        f'EBM_R48_WALK_END {RUN} frames=4200 seconds=100.00 covered_cm={length*2:.2f} '
        'drift_cm=5.70 height_cm=7.64 speed_cm_s=173.92'])


class Input(unittest.TestCase):
    def test_incomplete_walk(self):
        seal=dict(points=70,length_cm=4100.,run=RUN,access=local.RUN)
        log=fixture(seal)
        self.assertEqual(walk.parse(log,seal)['covered_cm'],8200.)
        for old,new in [('4200','0'),('height_cm=7.64','height_cm=89.55'),('drift_cm=5.70','drift_cm=nan'),
                        ('grounded=1','grounded=0'),('4100.00','4000.00'),('radius=38','radius=50'),
                        ('TURN','OUT'),('covered_cm=8200.00','covered_cm=0.00'),('173.92','0.22')]:
            with self.assertRaises(ValueError):walk.parse(log.replace(old,new),seal)
        for extra in (log,'\nFatal error:','\nEBM_WORLD_FALL waiting','\nEBM_R48_WALK_FAIL'):
            with self.assertRaises(ValueError):walk.parse(log+extra,seal)
        for sample in [log[:-48],log[1:],log.replace(local.RUN,RUN)]:
            with self.assertRaises(ValueError):walk.parse(sample,seal)

    def test_no_automatic_steep_promotion(self):
        report={'steeper_walk_diagnostic_only':{'sites':{'apron':{'inspection_only':[dict(id=1)]}}}}
        with self.assertRaises(ValueError):walk.choose(report,1,False)
        with self.assertRaises(ValueError):walk.choose(report,2,True)
        entry,label=walk.choose(report,1,True)
        self.assertEqual(entry,dict(id=1))
        self.assertIn('diagnostic_only',label)

    def test_controller_is_only_input(self):
        mode=(walk.HERE/'WalkTrial/R48WalkMode.cpp').read_text()
        self.assertIn('Hero->AddMovementInput',mode)
        self.assertIn('Motion->MovementMode==MOVE_Walking',mode)
        for word in ('TeleportTo','SetActorLocation','SetWorldLocation','SetMovementMode',
                     'SetActorEnableCollision','LaunchCharacter','SetActorTransform','SetVelocity',
                     'AddActorWorldOffset','SaveGameToSlot','SavePackage','AlwaysSpawn'):
            self.assertNotIn(word,mode)


class Replay(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        local.CXX=CXX
        local.Access.setUpClass.__func__(cls)

    def setUp(self):
        local.Access.setUp(self)
        parent=local.prior.survey
        local.survey.perform('stage')
        paths=local.survey.preflight()[-1]
        nodes,diag=local.Access.parse(self,self.flat)
        paths['grid'].write_text(self.flat)
        paths['log'].write_text(f'EBM_R48_ACCESS_BEGIN {local.RUN} parent={local.ID}\n'
            f'EBM_R48_ACCESS_BODY radius=38.00 half=90.00\nEBM_R48_ACCESS_END {local.RUN} '
            f'reachable={len(nodes)} line={diag["line"]} capsule={diag["support"]+diag["sweeps"]}\n')
        local.survey.perform('finish')
        local.transit.review()
        self.orig=local.prior.all_bytes(self.copy)
        env=patch.dict(os.environ,dict(EBM_R48_ID=RUN,EBM_R48_ACCESS=local.RUN,
                                      EBM_R48_CHOICE='1',EBM_R48_STEEP='0'))
        env.start()
        self.addCleanup(env.stop)
        self.folder=self.copy/'Saved/R48'
        self.assertTrue((self.copy/parent.STAGE).is_dir())

    def tearDown(self):
        local.Access.tearDown(self)
        after=local.prior.all_bytes(self.copy)
        self.assertTrue(all(after[k]==value for k,value in self.orig.items()))

    def test_full_walk(self):
        walk.perform('check')
        if PWSH:
            result=subprocess.run([PWSH,'-NoProfile','-NonInteractive','-File',
                str(walk.HERE/'Measure-R48Runtime.ps1'),'-Reference',str(self.ref),'-Copy',str(self.copy),
                '-Level',local.prior.LEVEL,'-MapSha256',local.HASH,'-Python',sys.executable,
                '-AccessFrom',local.ID,'-WalkFrom',local.RUN],capture_output=True,text=True,timeout=90)
            self.assertEqual(result.returncode,0,result.stderr)
            self.assertIn('R48 walk preflight OK',result.stdout)
        self.assertEqual(local.prior.all_bytes(self.copy),self.orig)
        walk.perform('stage')
        walk.perform('ready')
        paths={key:self.folder/f'Walk-{RUN}.{key}' for key in ('seal','path','json','log')}
        seal=json.loads(paths['seal'].read_bytes())
        data=paths['path'].read_bytes()
        self.assertEqual(len(data.splitlines()),seal['points']+7)
        self.assertEqual(data.splitlines()[0].decode(),f'R48W1 {RUN} {local.RUN} {local.HASH}')
        self.assertTrue(seal['length_cm']>=1000.)
        paths['path'].write_bytes(data[:-4])
        with self.assertRaisesRegex(ValueError,'Changed walk'):walk.perform('ready')
        paths['path'].write_bytes(data)
        paths['log'].write_text(fixture(seal))
        walk.perform('finish')
        report=json.loads(paths['json'].read_bytes())
        self.assertEqual(report['access_run'],local.RUN)
        self.assertTrue(report['walk_verified'])
        self.assertFalse(report['placement_authorised'] or report['join_verified'] or
                         report['accessible_route_approved'])
        with self.assertRaisesRegex(ValueError,'Preserve previous'):walk.perform('finish')
        target=self.copy/walk.FOLDER/walk.FILES[-1]
        target.write_text('different source')
        with self.assertRaisesRegex(ValueError,'Keep existing walk'):walk.preflight()
        self.assertEqual(target.read_text(),'different source')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--cxx',default='g++')
    cli.add_argument('--pwsh')
    args,tail=cli.parse_known_args()
    CXX,PWSH=args.cxx,args.pwsh
    unittest.main(argv=[sys.argv[0],*tail])
