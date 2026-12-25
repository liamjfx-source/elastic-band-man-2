"""Synthetic proof rejection tests. Never accepted as actual performance data."""
import argparse
import json
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory
import test_rail_delivery as verification

LAUNCH=verification.ROOT/'Tools/Alpine/NativeTrial'
STEMS=['01-Bridge','02-Tunnel','03-Spruce','04-Woodland','05-Side','06-Ridge']


def events(scenic):
    lines=['GEOMETRY fixed=33887 train=1176 batches=88 walkable=12',
           'GROUND vertices=249966 faces=498922','READY stops=6 length_m=9393.29 trial=1']
    if scenic:
        lines=['CABIN setup=Aisle lights=8 intervals=5','STOCK unit=3091 groups=27 faces=329224 glass=1 paint=1',
               lines[0].replace('train=1176','train=0'),'FOREST instances=13313 variants=6 proxies=13313',
               'SLOPE blend=1 vertices=249966 skylights=1 gain=142',*lines[1:],
               'INITIAL stop=0 root_cm=280000 gap_cm=2.15','GROUNDED stop=0 stable=3 platform=1 coil=1',
               'SEAT coil=1 attached=1']
    lines.append('BOARD start=0 target=5 money=10')
    for index,(name,station,view,location) in enumerate(zip(STEMS,[0,1,1,1,3,4],[2,3,1,2,2,0],
            ['1590.90','3000.91','3286.17','3365.13','6997.64','8066.36']),1):
        lines.append(f'SAMPLE id={index} stop={station} view={view} count=400 game=8.000 '
                     f'metres=40.752 at={location} file={name}.png')
    if scenic:lines.append('UNSEAT restored=1')
    lines.extend(['EXIT stop=5 money=10 at=(fixture)',
                  'PROFILE_PASS windows=6 arrivals=5 paid=2 restored=1'])
    prefix='SYNTHETIC | COIL active bones=47 clips=15\n' if scenic else ''
    return prefix+'\n'.join('FIXTURE ONLY | EBM_R48_'+r for r in lines)


def check(pwsh,work):
    scans=work/'samples'
    scans.mkdir()
    fake=work/'placeholder'
    fake.mkdir()
    verification.views_fixture(fake)
    # A fixed set of labelled marker containers, no private assets or screenshots.
    timings='20000\n'*378+'10000\n'*18+'50000\n'*3+'110000\n'
    for stem,f in zip(STEMS,sorted(fake.glob('*.png'))):
        (scans/(stem+'.png')).write_bytes(f.read_bytes())
        (scans/(stem+'.us')).write_text(timings)
    script=LAUNCH/'Check-R48Log.ps1'
    log=work/'synthetic-fixture.log'
    checks=0

    def run(raw,scenic,expected=''):
        nonlocal checks
        log.write_text(raw)
        args=[pwsh,'-NoProfile','-NonInteractive','-File',str(script),'-LogPath',str(log),
              '-Mode','Profile','-ViewFolder',str(scans)]
        if scenic:args+=['-Coil','-Forest','-Glass','-Stock','Polaris']
        proc=subprocess.run(args,text=True,capture_output=True,timeout=60)
        output=proc.stdout+proc.stderr
        if (proc.returncode==0)!=bool(not expected) or expected not in output:
            raise AssertionError(output[-1100:])
        if not expected:
            items=json.loads(next(row.split(' ',1)[1] for row in proc.stdout.splitlines()
                                  if row.startswith('R48_PROFILE_JSON ')))
            assert [i['Sample'] for i in items]==STEMS
            for item in items:
                assert item['Frames']==400 and item['Seconds']==8.0 and item['FPS']==50.0,item
                assert item['P50ms']==20 and item['P95ms']==20 and item['P99ms']==20,item
                assert item['MaxMs']==110 and item['Over50ms']==1,item
        checks+=1
    base=events(False)
    full=events(True)
    run(base,False)
    run(full,True)
    for token,wrong in [('at=3365.13','at=3370.14'),('metres=40.752','metres=38.765'),
                        ('SAMPLE id=1','SAMPLE id=2'),('game=8.000','game=6.999'),
                        ('view=2','view=1'),('restored=1','restored=0'),('attached=1','attached=0')]:
        run(full.replace(token,wrong),True,'Failed R48 event')
    run(base.replace('count=400','count=396'),False,'Wrong frame count')
    file=scans/'04-Woodland.us'
    for invalid in ('0','nan','30000001','-1000','1.2'):
        file.write_text(timings.replace('110000',invalid))
        run(base,False,'Invalid frame interval')
    file.unlink()
    run(base,False,'Missing or extra interval')
    file.write_text(timings)
    (scans/'03-Spruce.png').write_bytes((scans/'04-Woodland.png').read_bytes())
    run(base,False,'Duplicate image')
    print('PASS',checks,'integrity and statistics checks on synthetic intervals only')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('--pwsh',default='pwsh')
    args=cli.parse_args()
    with TemporaryDirectory() as tmp:check(args.pwsh,Path(tmp))
