"""Feed synthetic map receipts to PowerShell. No captured game images."""
import argparse
from pathlib import Path
import subprocess
from tempfile import TemporaryDirectory

from PIL import Image

from test_rail_controls_log import HERE,example
from test_rail_cab_log import UP,DOWN


def fixture(coil,signals):
    prefix='SYNTHETIC TEST ONLY | EBM_R48_'
    raw=example(coil)[0].split(prefix+'INPUT step=1')[0]
    if signals:
        raw=raw.replace(prefix+'CABIN',prefix+UP[8:]+'\n'+prefix+
                        'SIGNALS covers=1416 ends=2 active=2 palette=65\n'+prefix+'CABIN')
    records=[]
    records.append('RELIEF pixels=1024 metres=5500 stops=6')
    records.append('CHART id=1 stop=0 chosen=5 buttons=16 cash=12 calls=0 at_cm=0.00 file=01-Select.png')
    if coil:records.append('SEAT coil=1 attached=1 fitted=1')
    records.append('BOARD start=0 target=5 money=10')
    records.append('CHART id=2 stop=2 chosen=5 buttons=1 cash=10 calls=2 at_cm=538942.73 file=02-Climb.png')
    if signals:records.append(DOWN[8:])
    records.append('SKIP stop=5 arrivals=5')
    if coil:records.append('UNSEAT restored=1')
    records.append('EXIT stop=5 money=10 at=(test)')
    records.append('CHART id=3 stop=5 chosen=0 buttons=16 cash=10 calls=5 at_cm=939329.30 file=03-Return.png')
    if coil:records.append('SEAT coil=1 attached=1 fitted=1')
    records.append('BOARD start=5 target=0 money=8')
    records.append('CHART id=4 stop=2 chosen=0 buttons=1 cash=8 calls=8 at_cm=390300.49 file=04-Descent.png')
    if signals:records.append(UP[8:])
    if coil:records.append('UNSEAT restored=1')
    records.append('EXIT stop=0 money=8 at=(fixture)')
    records.append('CHART_PASS frames=4 key=2 pad=2 panel=9 drag=1 blocked=2 arrivals=10 paid=4 money=8 restored=1')
    return raw+''.join(prefix+v+'\n' for v in records)


def main(pwsh):
    with TemporaryDirectory() as tmp:
        folder=Path(tmp)
        num=0
        log=folder/'fiction.log'
        for s,name in enumerate(['Select','Climb','Return','Descent'],1):
            image=Image.new('RGB',(640,360),(s,40,90))
            image.save(folder/f'{s:02}-{name}.png',compress_level=0)

        def check(raw,ok=False,coil=True,signals=True):
            nonlocal num
            log.write_text(raw,encoding='utf-8')
            flags=['-Mode','RouteMap','-LogPath',str(log),'-ViewFolder',str(folder)]
            if coil:flags+=['-Coil','-Stock','Polaris','-Pose','Train','-Glass','-Forest','-Finish','Snow']
            if signals:flags+=['-Signals']
            run=subprocess.run([pwsh,'-NoProfile','-NonInteractive','-File',str(HERE/'Check-R48Log.ps1'),*flags],
                               capture_output=True,text=True,timeout=30)
            if (run.returncode==0)!=ok:raise AssertionError(f'check {num} '+run.stdout+run.stderr)
            if ok:
                assert 'Four unique PNG' in run.stdout
                total=26 if signals else 25 if coil else 13
                assert f'matches all {total} expected events' in run.stdout,run.stdout[-300:]
            num+=1

        check(fixture(False,False),True,False,False)
        check(fixture(True,False),True,True,False)
        good=fixture(True,True)
        check(good,True)
        for key,replace in (('RELIEF pixels','NOTHING pixels'),('pixels=1024','pixels=100'),
                            ('cash=12','cash=11'),('chosen=5','chosen=2'),('buttons=16','buttons=1'),
                            ('538942.73','538942.70'),('calls=8','calls=10'),('key=2','key=0'),
                            ('pad=2','pad=0'),('panel=9','panel=8'),('blocked=2','blocked=1'),
                            ('drag=1','drag=0'),('restored=1','restored=0'),(DOWN,''),
                            ('file=04-Descent','file=03-Return'),('money=8','money=6')):
            assert key in good
            check(good.replace(key,replace,1))
        check(good+'EBM_R48_FAIL fixture')
        check(good+'EBM_R48_NO_RELIEF')
        check(good+'EBM_R48_RELIEF pixels=1024 metres=5500 stops=6')
        one=folder/'01-Select.png'
        one.unlink()
        check(good)
        one.write_bytes((folder/'03-Return.png').read_bytes())
        check(good)
        print('PASS',num,'synthetic map image, input and ticket checks. No UE claim.')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('--pwsh',required=True)
    main(parser.parse_args().pwsh)
