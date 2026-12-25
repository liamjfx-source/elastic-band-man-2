"""Feed synthetic station receipts to PowerShell. No captured game images."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image

from test_rail_controls_log import HERE,example
from test_rail_cab_log import UP,DOWN


def fixture(coil,signals,ramps=False,scan=False,chart=False):
    prefix='SYNTHETIC TEST ONLY | EBM_R48_'
    raw=example(coil)[0].split(prefix+'INPUT step=1')[0]
    if signals:
        raw=raw.replace(prefix+'CABIN',prefix+UP[8:]+'\n'+prefix+
                        'SIGNALS covers=1416 ends=2 active=2 palette=65\n'+prefix+'CABIN')
    if ramps:
        raw=raw.replace(prefix+'GEOMETRY',
                        prefix+'TERMINI stops=2 shoes=4 lamps=4 clamps=4 pieces=107\n'+
                        prefix+f'ENTRANCE stations=6 signs=12 panes=20 clear={int(coil)} pieces=286\n'+prefix+'GEOMETRY')
    def foot(index):
        return f'FOOT id={index} aisle_cm=0.03 window_cm=-0.17 cushion_cm=0.10 top_cm=226.82 car=B'
    records=['RELIEF pixels=1024 metres=5500 stops=6'] if chart else []
    for s in range(6):
        countdown=24 if s in (0,5) else 15
        terminus=5 if s<5 else 0
        to=s+1 if s<5 else 0
        calls=s+1 if s<5 else 10
        money=12-s*2
        if ramps:
            records.append(f'RAMP_LAND stop={s} terrain=1 board=0 money={money} guide_cm=1699.20 distance_cm=2431.90 '
                           f'file={s+1:02}-Landing.png')
            if chart:
                records.append(f'ON_FOOT stop={s} nearest={s} guide_cm=1699.23 pin_cm=0.042 turn_deg=0.003 '
                               f'buttons=1 cash={money} file={s+1:02}-Walk.png')
            records.append(f'RAMP_BACK stop={s} deck=1 from=A to=A money={money} distance_cm=4865.20 samples=1722 error_cm=4.20')
        for at,view in (('A','Door'),('gap','Board')):
            records.append(f'PLATFORM stop={s} at={at} end={terminus} closes={countdown} money={money} small=1 '
                           f'file={s+1:02}-{view}.png')
        records.append(f'CROSS stop={s} from=A via=gap to=B accepted=0 distance_cm=972.25 samples=750')
        if coil:records.append('SEAT coil=1 attached=1 fitted=1')
        records.append(f'BOARD start={s} target={to} money={money-2} car=B')
        if scan:records.append(foot(2*s+1))
        if signals and to in (5,0):records.append((DOWN if to==5 else UP)[8:])
        records.append(f'SKIP stop={to} arrivals={calls}')
        if scan:records.append(foot(2*s+2))
        if coil:records.append('UNSEAT restored=1')
        records.append(f'EXIT stop={to} money={money-2} at=(fixture)')
        records.append(f'BAY stop={to} car=B camera=1 exit=B via=gap to=A distance_cm=970.50 samples=899')
    if ramps:records.append(f'RAMPS_PASS stations=6 walks=12 frames={24 if chart else 18} arrivals=10 paid=12 money=0 restored=1')
    else:records.append('PLATFORMS_PASS stations=6 walks=6 frames=12 arrivals=10 paid=12 money=0 restored=1')
    return raw+''.join(prefix+v+'\n' for v in records)


def main(pwsh):
    with TemporaryDirectory() as tmp:
        folder=Path(tmp)
        num=0
        log=folder/'fiction.log'
        for s in range(6):
            for at in ('Door','Board'):
                file=folder/f'{s+1:02}-{at}.png'
                image=Image.new('RGB',(640,360),(s,40,90 if at=='Door' else 128))
                image.save(file,compress_level=0)

        def check(raw,ok=False,coil=True,signals=True,ramps=False,scan=False,chart=False):
            nonlocal num
            log.write_text(raw,encoding='utf-8')
            flags=['-Mode','Ramps' if ramps else 'Platforms','-LogPath',str(log),'-ViewFolder',str(folder)]
            if coil:flags+=['-Coil','-Stock','Polaris','-Pose','Train','-Glass','-Forest','-Finish','Snow']
            if signals:flags+=['-Signals']
            if scan:flags+=['-SeatScan']
            if chart:flags+=['-WalkMap']
            run=subprocess.run([pwsh,'-NoProfile','-NonInteractive','-File',str(HERE/'Check-R48Log.ps1'),*flags],
                               capture_output=True,text=True,timeout=30)
            if (run.returncode==0)!=ok:raise AssertionError(f'check {num} '+run.stdout+run.stderr)
            if ok:
                assert '5833.5 cm' in run.stdout
                assert '5823 cm' in run.stdout
                total=67 if signals else 66 if coil else 46
                if scan:
                    assert 'Coach B seat check, twelve samples in range.' in run.stdout
                    total+=12
                if ramps:
                    views='Twenty-four' if chart else 'Eighteen'
                    assert views+' unique PNG' in run.stdout and '29191.2 cm' in run.stdout
                    if chart:total+=6
                    total+=12
                else:assert 'Twelve unique PNG' in run.stdout
                assert f'matches all {total} expected events' in run.stdout,run.stdout[-300:]
            num+=1

        check(fixture(False,False),True,False,False)
        check(fixture(True,False),True,True,False)
        good=fixture(True,True)
        check(good,True)
        measured=fixture(True,True,scan=True)
        check(measured,True,scan=True)
        check(measured)
        check(good,scan=True)
        check(fixture(False,False,scan=True),False,False,False,scan=True)
        for field,value in (('id=4 aisle','id=3 aisle'),('FOOT id=11','NO_READ id=11'),
                            ('0.03 window','0.51 window'),('0.03 window','-0.51 window'),
                            ('-0.17 cushion','0.59 cushion'),('-0.17 cushion','-0.61 cushion'),
                            ('0.10 top','0.62 top'),('0.10 top','-0.79 top'),
                            ('226.82 car','224.99 car'),('226.82 car','229.01 car'),
                            ('226.82 car=B','226.82 car=A'),('226.82 car=B','226.82'),
                            ('0.10 top','NaN top')):
            assert field in measured
            check(measured.replace(field,value,1),scan=True)
        for key,replace in (('at=A','at=B'),('from=A','from=B'),('via=gap','via=A'),('accepted=0','accepted=1'),
                            ('car=B','car=A'),('camera=1','camera=0'),('exit=B','exit=A'),('BAY stop=3','BAY stop=1'),
                            ('to=A distance','to=B distance'),('970.50','500.00'),('970.50','1100.01'),
                            ('samples=899','samples=7'),('samples=899','samples=100001'),
                            ('small=1','small=0'),(' small=1 file=04-Door',' file=04-Door'),
                            ('closes=24','closes=15'),('closes=15','closes=14'),('972.25','902.00'),
                            ('972.25','1100.10'),('samples=750','samples=4'),('restored=1','restored=0'),
                            (DOWN,''),('end=0','end=5'),('file=04-Board','file=03-Board'),
                            ('money=10','money=8'),('money=0','money=2'),('arrivals=10','arrivals=7')):
            assert key in good
            check(good.replace(key,replace,1))
        check(good+'EBM_R48_FAIL fixture')
        one=folder/'01-Door.png'
        one.unlink()
        check(good)
        one.write_bytes((folder/'03-Board.png').read_bytes())
        check(good)
        Image.new('RGB',(640,360),(0,40,90)).save(one,compress_level=0)
        for s in range(6):
            Image.new('RGB',(640,360),(s,110,170)).save(folder/f'{s+1:02}-Landing.png',compress_level=0)
        check(fixture(False,False,True),True,False,False,True)
        check(fixture(True,False,True),True,True,False,True)
        walks=fixture(True,True,True)
        check(walks,True,ramps=True)
        check(fixture(True,True,True,True),True,ramps=True,scan=True)
        check(walks)
        check(good,ramps=True)
        endrow=next(r for r in walks.splitlines() if 'EBM_R48_TERMINI' in r)
        check(walks.replace(endrow,''),ramps=True)
        check(walks.replace(endrow,endrow+'\n'+endrow),ramps=True)
        check(walks.replace(endrow,'')+'\n'+endrow,ramps=True)
        for key,replace in (('shoes=4','shoes=3'),('lamps=4','lamps=2'),('clamps=4','clamps=0'),
                            ('pieces=107','pieces=1070'),('TERMINI stops=2','TERMINI stops=1'),
                            ('clear=1 pieces','clear=0 pieces'),('pieces=286','pieces=0'),
                            ('panes=20','panes=19'),('ENTRANCE stations','INCOMPLETE stations'),
                            ('terrain=1','terrain=0'),('board=0','board=1'),('deck=1','deck=0'),
                            ('from=A to=A','from=B to=A'),('money=12 guide','money=10 guide'),
                            ('guide_cm=1699.20','guide_cm=1500.00'),('2431.90','500.00'),
                            ('2431.90','2508.15'),('4865.20','9999.00'),('samples=1722','samples=0'),
                            ('error_cm=4.20','error_cm=29.45'),('02-Landing.png','06-Landing.png'),
                            ('walks=12','walks=6'),('frames=18','frames=12'),('RAMP_LAND','LOST')):
            assert key in walks
            check(walks.replace(key,replace,1),ramps=True)
        check(walks+'EBM_WORLD_FALL',ramps=True)
        check(walks+'TravelFailure: bad level',ramps=True)
        foot=folder/'01-Landing.png'
        foot.unlink()
        check(walks,ramps=True)
        foot.write_bytes(one.read_bytes())
        check(walks,ramps=True)
        Image.new('RGB',(640,360),(0,110,170)).save(foot,compress_level=0)
        for s in range(6):
            Image.new('RGB',(640,360),(s,90,50)).save(folder/f'{s+1:02}-Walk.png',compress_level=0)
        maps=fixture(True,True,True,chart=True)
        check(maps,True,ramps=True,chart=True)
        check(fixture(False,False,True,chart=True),True,False,False,True,chart=True)
        check(fixture(True,True,True,True,True),True,ramps=True,scan=True,chart=True)
        check(maps,ramps=True)
        check(maps,chart=True)
        check(walks,ramps=True,chart=True)
        for a,b in (('RELIEF pixels','NO_MAP pixels'),('pixels=1024','pixels=512'),('metres=5500','metres=4400'),
                    ('stops=6','stops=5'),('nearest=1','nearest=2'),('ON_FOOT stop=4','ON_FOOT stop=3'),
                    ('ON_FOOT stop=2','MISSING stop=2'),('guide_cm=1699.23','guide_cm=1681.50'),
                    ('pin_cm=0.042','pin_cm=2.001'),('pin_cm=0.042','pin_cm=-0.120'),
                    ('turn_deg=0.003','turn_deg=0.501'),('turn_deg=0.003','turn_deg=NaN'),
                    ('buttons=1','buttons=2'),('cash=12','cash=10'),('01-Walk.png','02-Walk.png'),
                    ('frames=24','frames=18')):
            assert a in maps
            check(maps.replace(a,b,1),ramps=True,chart=True)
        check(maps+'EBM_R48_NO_RELIEF',ramps=True,chart=True)
        check(maps+'EBM_R48_RELIEF pixels=1024 metres=5500 stops=6',ramps=True,chart=True)
        check(maps+'EBM_R48_ON_FOOT stop=6',ramps=True,chart=True)
        chart=folder/'06-Walk.png'
        chart.unlink()
        check(maps,ramps=True,chart=True)
        chart.write_bytes(foot.read_bytes())
        check(maps,ramps=True,chart=True)
        print('PASS',num,'synthetic platform, ramp, walking map, image and payment receipt checks. No UE claim.')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--pwsh',required=True)
    main(parser.parse_args().pwsh)
