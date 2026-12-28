"""Check private staging with temporary, labelled non-Unreal fixtures.

No real user character packages are required or accepted as fixture input.
Only the source copy safeguards and launcher parser run outside Unreal.
"""
import argparse
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory

import test_rail_delivery as delivery
import coil_candidate as candidate

ROOT=delivery.ROOT
MODULE=candidate.MODULE
CHAR=candidate.CHAR


def make_fixture(src):
    for name in ['ElasticBandManV2.uproject','Source/ElasticBandManV2.Target.cs',
                 'Source/ElasticBandManV2Editor.Target.cs',MODULE/'ElasticBandManV2.cpp',
                 MODULE/'ElasticBandManV2.Build.cs',MODULE/'EBMWorld.h']:
        target=src/name
        target.parent.mkdir(exist_ok=True,parents=True)
        target.write_bytes((ROOT/name).read_bytes())
    (src/MODULE/'EBMWorld.cpp').write_text('// Test anchor UEBMCoilAnim::Install\n')
    for name in ['EBMCoilAnim.h','EBMCoilAnim.cpp']:
        (src/MODULE/name).write_bytes((ROOT/'Tools/ClassicCoil'/name).read_bytes())
    (src/CHAR).mkdir(parents=True)
    for name in candidate.REQUIRED:
        (src/CHAR/(name+'.uasset')).write_bytes(b'\xc1\x83\x2a\x9eTEST ONLY / NOT AN UNREAL PACKAGE')
    for name in ['Saved/SaveGames/existing.sav','Content/Maps/live.umap',
                 'Config/DefaultEngine.ini','Source/unrelated.txt',
                 CHAR/'model.blend',CHAR/'do-not-ship.zip','Raw/private.fbx','Plugins/private.dll']:
        path=src/name
        path.parent.mkdir(exist_ok=True,parents=True)
        path.write_text('Fixture that must not be copied')


def snapshot(src):
    return {p.relative_to(src).as_posix():candidate.digest(p) for p in src.rglob('*') if p.is_file()}


def check(surface,pwsh,folder,seat_clip=None):
    src=folder/'private source'
    out=folder/'fresh local copy'
    make_fixture(src)
    original=snapshot(src)
    checks=0

    def fail(expected,target=out):
        nonlocal checks
        try:candidate.derive(src,surface,target,stage=True)
        except ValueError as exc:
            if expected not in str(exc):raise
            checks+=1
        else:raise AssertionError('Expected refusal: '+expected)

    fail('Destination must be new',src)
    fail('sibling folder',src/'overlap')
    fail('sibling folder',ROOT/'test-must-not-exist')
    fail('sibling folder',surface/'bad')
    scratch=folder/'other repo'
    (scratch/'.git').mkdir(parents=True)
    (scratch/'.git/HEAD').write_text('ref: refs/heads/test')
    fail('source-controlled',scratch/'forbidden')
    missing=src/CHAR/'AN_Coil_Lift.uasset'
    previous=missing.read_bytes()
    missing.rename(missing.with_suffix('.disabled'))
    fail('Missing character packages')
    missing.with_suffix('.disabled').rename(missing)
    missing.write_bytes(b'version https://git-lfs.github.com/spec/v1')
    fail('Expected loose Win64')
    missing.write_bytes(previous)
    altered=src/MODULE/'EBMCoilAnim.cpp'
    prior=altered.read_bytes()
    altered.write_bytes(prior+b'\n// unreviewed hook')
    fail('Reviewed Classic Coil source')
    altered.write_bytes(prior)
    # Permit the exact pair of read-only accessors from the main branch's
    # public native_smoke_adapter.py. Keep rejecting all other variants.
    header=src/MODULE/'EBMCoilAnim.h'
    baseline=header.read_bytes()
    canonical=baseline.decode('utf-8-sig').replace('\r\n','\n')
    signature='    void Drive(AEBMCharacter& Hero, float Dt, bool bSki);'
    getters=['    FName GetSmokeState() const { return Current; }',
             '    int32 GetSmokeClipCount() const { return Clips.Num(); }']
    assert canonical.count(signature)==1
    adapted=canonical.replace(signature,'\n'.join([signature,*getters]))
    for test in [adapted.replace(getters[1]+'\n',''),adapted.replace(getters[0]+'\n',''),
                 adapted.replace('return Clips.Num();','return 0;'),
                 adapted.replace('return Current;', 'return FName();'),
                 adapted+'\n// unexpected extension',adapted.replace(signature,signature+'\n'+getters[1])]:
        header.write_bytes(test.encode())
        fail('Reviewed Classic Coil source')
    for data in [adapted.encode(),b'\xef\xbb\xbf'+adapted.replace('\n','\r\n').encode()]:
        header.write_bytes(data)
        before=snapshot(src)
        assert candidate.derive(src,surface,out)['private']
        assert snapshot(src)==before and not out.exists()
        checks+=1
    altered.write_bytes(prior+b'\n// unexpected cpp on a valid test header')
    fail('Reviewed Classic Coil source')
    altered.write_bytes(prior)
    header.write_bytes(baseline)
    rules=src/MODULE/'ElasticBandManV2.Build.cs'
    prior=rules.read_bytes()
    rules.write_bytes(prior+b'\n// EBM_RAIL_COIL')
    fail('Unexpected module rule')
    rules.write_bytes(prior)
    if sys.platform!='win32':
        link=src/CHAR/'linked.uasset'
        link.symlink_to(missing)
        fail('plain local files')
        link.unlink()
    assert not out.exists() and snapshot(src)==original
    dry=candidate.derive(src,surface,out)
    assert not out.exists() and dry['private']
    receipt=candidate.derive(src,surface,out,stage=True)
    assert receipt==dry and json.loads((out/'R48-FILES.json').read_bytes())==dry
    saved=snapshot(out)
    fail('Destination must be new',out)
    assert snapshot(out)==saved and snapshot(src)==original
    assert all(not (out/name).exists() for name in ['Content/Maps','Saved','Source/unrelated.txt',
                                                     CHAR/'model.blend',CHAR/'do-not-ship.zip',
                                                     'Raw/private.fbx','Plugins/private.dll'])
    assert saved['Config/DefaultEngine.ini']!=original['Config/DefaultEngine.ini']
    assert all(saved[r['path']]==r['sha256'] for r in receipt['files'])
    assert all(not str(src) in json.dumps(item) for item in receipt['files'])
    module=(out/MODULE/'ElasticBandManV2.Build.cs').read_text()
    for definition in ['EBM_RAIL_COIL=1','EBM_RAIL_TRIAL=1','ProceduralMeshComponent']:
        assert module.count(definition)==1
    seat=out/MODULE/'AlpineRail/R48Coil.h'
    assert seat.is_file() and (seat.parent/'R48Footing.h').is_file()
    # C1083 on Win64 when a nested adapter relied on implicit sibling paths.
    # Resolve these project headers exactly as a quoted include would.
    for header in ['EBMWorld.h','EBMCoilAnim.h']:
        target='../'+header
        assert f'#include "{target}"' in seat.read_text(encoding='utf-8')
        assert (seat.parent/target).resolve()==(out/MODULE/header).resolve()
        assert (seat.parent/target).is_file()
        checks+=1
    assert (out/MODULE/'EBMCoilAnim.cpp').read_bytes()==altered.read_bytes()
    assert len(candidate.STATES)==15 and len(candidate.PALETTES)==6
    assert (out/CHAR/'AN_Coil_Lift.uasset').read_bytes()==previous

    def shell(script,args,ok,phrase,base=out):
        nonlocal checks
        proc=subprocess.run([pwsh,'-NoProfile','-NonInteractive','-File',str(base/script),*args],
                            capture_output=True,text=True,timeout=45)
        if (proc.returncode==0)!=ok or phrase not in proc.stdout+proc.stderr:
            raise AssertionError(proc.stdout+proc.stderr)
        checks+=1

    shell('Run-R48.ps1',['-Mode','Verify'],True,'Stock Polaris')
    scene=folder/'fresh optional woodland'
    preview=candidate.derive(src,surface,scene,scenic=True)
    assert preview['private'] and preview['scenic'] and not scene.exists()
    assert candidate.derive(src,surface,scene,stage=True,scenic=True)==preview
    assert snapshot(src)==original and snapshot(out)==saved
    scenic=snapshot(scene)
    assert all(scenic[r['path']]==r['sha256'] for r in preview['files'])
    assert not (scene/'Content/Maps').exists() and not (scene/'Saved').exists()
    assert set(scenic)-set(saved)=={'Content/RailTrial/R48Forest.r48f','Provenance/rail_stand.json',
         'Provenance/rail_woodland.json',*((MODULE/'AlpineRail'/n).as_posix() for n in
         ('R48Forest.h','R48Forest.cpp','R48Canopy.h','R48ForestFormat.h','R48Scree.h'))}
    for name in saved:
        if name not in ('R48-FILES.json',(MODULE/'ElasticBandManV2.Build.cs').as_posix()):
            assert scenic[name]==saved[name],name
    rules=(scene/MODULE/'ElasticBandManV2.Build.cs').read_text()
    for token in ['"EBM_RAIL_FOREST=1"','"MeshDescription"','"StaticMeshDescription"',
                  '"EBM_RAIL_COIL=1"','"EBM_RAIL_TRIAL=1"','"ProceduralMeshComponent"']:
        assert rules.count(token)==1,token
    assert 'EBM_RAIL_FOREST' not in module
    shell('Run-R48.ps1',['-Mode','Verify'],True,'Scenery Woodland',scene)
    shell('Run-R48.ps1',['-Mode','Verify','-Scenery','Open'],True,'Scenery Open',scene)
    shell('Run-R48.ps1',['-Mode','Verify','-Scenery','Woodland','-Stock','Light'],False,
          'Woodland requires',scene)
    shell('Run-R48.ps1',['-Mode','Verify','-Pose','Train'],False,'Train pose requires',scene)
    fitted=folder/'new fitted passenger'
    art=folder/'AN_Coil_R48Seat.fbx'
    if seat_clip is None:
        art.write_bytes(b'Kaydara FBX Binary Armature thigh_l foot_r AN_Coil_R48Seat'+bytes(125000))
    else:
        art.write_bytes(seat_clip.read_bytes())
    clip=candidate.derive(src,surface,fitted,stage=True,scenic=True,seat=art)
    assert clip['seat']=='AN_Coil_R48Seat'
    assert (fitted/'Pose'/art.name).read_bytes()==art.read_bytes()
    assert (fitted/'prepare_seat.py').is_file() and snapshot(src)==original
    assert set(snapshot(fitted))-set(scenic)=={'Pose/AN_Coil_R48Seat.fbx','prepare_seat.py'}
    shell('Run-R48.ps1',['-Mode','Verify','-Pose','Train'],True,'Scenery Woodland',fitted)
    shell('Run-R48.ps1',['-Mode','Verify','-Pose','Train','-Stock','Light'],False,'Train pose requires',fitted)
    fake=folder/'synthetic-fixtures-only.log'

    def scenic_events(raw):
        leading=('EBM_R48_CABIN setup=Aisle lights=8 intervals=5\n'
                 'EBM_R48_STOCK unit=3091 groups=27 faces=329224 glass=1 paint=1\n')
        terrain=('EBM_R48_FOREST instances=13313 variants=6 proxies=13313\n'
                 'EBM_R48_SLOPE blend=1 vertices=249966 skylights=1 gain=142\n')
        return leading+raw.replace('train=1176','train=0').replace('EBM_R48_GROUND vertices',
                                                              terrain+'EBM_R48_GROUND vertices')

    capture=folder/'synthetic frame labels'
    capture.mkdir()
    full=scenic_events(delivery.views_fixture(capture,True))
    photoargs=['-LogPath',str(fake),'-Mode','Views','-ViewFolder',str(capture),'-Stock','Polaris',
               '-Glass','-Forest','-Coil']
    fake.write_text(full)
    shell('Check-R48Log.ps1',photoargs,True,'matches',scene)
    scans=full
    for n in range(2,10):
        mark=f'EBM_R48_FRAME id={n} '
        scans=scans.replace(mark,f'EBM_R48_FOOT id={n} aisle_cm=5.75 window_cm=-0.30 '
                            f'cushion_cm=0.00 top_cm=232.16\n{mark}')
    shell('Run-R48.ps1',['-Mode','Verify','-SeatScan'],False,'SeatScan requires',scene)
    extra=photoargs+['-SeatScan','-Finish','Snow']
    scans=('EBM_R48_SURFACE setup=PBR palette=63\n'+scans.replace('EBM_R48_SLOPE',
           'EBM_R48_REFLECT lower=14,16,18 skylights=1\nEBM_R48_SLOPE'))
    fake.write_text(scans)
    shell('Check-R48Log.ps1',extra,True,'FOOT id=9',scene)
    fitted_args=extra+['-Pose','Train']
    shell('Check-R48Log.ps1',fitted_args,False,'Missing or mismatched',fitted)
    fake.write_text(scans.replace('coil=1 attached=1','coil=1 attached=1 fitted=1'))
    shell('Check-R48Log.ps1',fitted_args,True,'FOOT id=9',fitted)
    shell('Check-R48Log.ps1',extra,False,'Unexpected train pose',fitted)
    fake.write_text(scans)
    shell('Check-R48Log.ps1',photoargs+['-Finish','Snow'],False,'Wrong event count',scene)
    fake.write_text(scans.replace('id=2 aisle_cm=5.75','id=2 aisle_cm=NaN'))
    shell('Check-R48Log.ps1',extra,False,'Failed R48 event',scene)
    fake.write_text(scans.replace('FOOT id=9','FOOT id=6'))
    shell('Check-R48Log.ps1',extra,False,'Failed R48 event',scene)
    fake.write_text(full.replace('view=4','view=1'))
    shell('Check-R48Log.ps1',photoargs,False,'Failed R48 event',scene)
    for mode in ['Smoke','RoundTrip','Matrix']:
        log='TEST DATA ONLY | COIL active bones=47 clips=15 height=170.00\n'
        log+=delivery.matrix_fixture() if mode=='Matrix' else delivery.fixture(mode)
        log=log.replace('cameras=4','cameras=5')
        log=log.replace('trial=1\n','trial=1\nEBM_R48_INITIAL stop=0 root_cm=280000 gap_cm=2.15\n'
                                  'EBM_R48_GROUNDED stop=0 stable=3 platform=1 coil=1\n',1)
        log=log.replace('EBM_R48_BOARD','EBM_R48_SEAT coil=1 attached=1\nEBM_R48_BOARD')
        log=log.replace('EBM_R48_EXIT','EBM_R48_UNSEAT restored=1\nEBM_R48_EXIT')
        args=['-LogPath',str(fake),'-Mode',mode,'-Stock','Light','-Coil']
        fake.write_text(log)
        shell('Check-R48Log.ps1',args,True,'matches')
        rendered=scenic_events(log)
        use=['-LogPath',str(fake),'-Mode',mode,'-Stock','Polaris','-Glass','-Coil','-Forest']
        fake.write_text(rendered)
        shell('Check-R48Log.ps1',use,True,'matches',scene)
        for key,value in [('instances=13313','instances=13312'),('SLOPE blend=1','SLOPE blend=0'),
                          ('attached=1','attached=0'),('stable=3','stable=0')]:
            fake.write_text(rendered.replace(key,value))
            shell('Check-R48Log.ps1',use,False,'Failed R48 event',scene)
        fake.write_text('EBM_WORLD_FALL waiting; no automatic respawn\n'+log)
        shell('Check-R48Log.ps1',args,False,'world fall guard')
        for key,value in [('stable=3','stable=1'),('root_cm=280000','root_cm=0'),
                          ('platform=1','platform=0'),('cameras=5','cameras=4'),('attached=1','attached=0'),
                          ('UNSEAT restored=1','UNSEAT restored=0'),('bones=47','bones=46')]:
            if key not in log:continue
            fake.write_text(log.replace(key,value))
            shell('Check-R48Log.ps1',args,False,'47-bone' if 'bones' in key else 'Failed R48 event')
    assert snapshot(src)==original
    print('PASS input unchanged, no map, master, config or save copied,',checks,
          'guard and PowerShell checks. No UE build, play, asset or character claim.')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('surface',type=Path)
    cli.add_argument('--pwsh',default='pwsh')
    cli.add_argument('--seat',type=Path)
    args=cli.parse_args()
    with TemporaryDirectory(prefix='R48-host-fixture-') as tmp:check(args.surface,args.pwsh,Path(tmp),args.seat)
