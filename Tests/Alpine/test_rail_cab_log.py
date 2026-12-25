"""Check the CabViews event contract against deliberately synthetic input."""
import argparse
from pathlib import Path
import re
import subprocess
from tempfile import TemporaryDirectory
from test_rail_delivery import views_fixture

SOURCE=Path(__file__).resolve().parents[2]/'Tools/Alpine/NativeTrial'
UP='EBM_R48_CAB_SWAP leading=0 trailing=1 white=1 red=1 beams=2'
DOWN='EBM_R48_CAB_SWAP leading=1 trailing=0 white=1 red=1 beams=2'


def sample(folder):
    fragment=views_fixture(folder,True).replace('train=1176','train=0')
    fragment=fragment.replace('SEAT coil=1 attached=1','SEAT coil=1 attached=1 fitted=1')
    raw='\n'.join('SYNTHETIC TEST | EBM_R48_'+s for s in (
        'SURFACE setup=PBR palette=63',UP[len('EBM_R48_'):],
        'SIGNALS covers=1416 ends=2 active=2 palette=65','CABIN setup=Aisle lights=8 intervals=5',
        'STOCK unit=3091 groups=27 faces=329224 glass=1 paint=1'))+'\n'
    raw+=fragment
    block=(SOURCE/'R48ViewTour.h').read_text().split('Shot Lamps[]=')[1].split('};')[0]
    frames=re.findall(r'\{"([0-9a-zA-Z-]+)",(\d+),([^,]+),([0-9.]+),',block)
    assert len(frames)==10
    for n,(stem,station,kind,after) in enumerate(frames,1):
        name=f'{stem}.png'
        before=next(folder.glob(f'{n:02}-*.png'))
        before.rename(folder/name)
        angle={'-1':-1,'Windscreen':5,'Uphill':6,'Valley':7}[kind]
        token=f'EBM_R48_FRAME id={n} '
        mark=f'{token}stop={station} view={angle} moving={int(float(after)>0.)} file={name}'
        if 4<=n<=6:
            value='1.000 ev=-0.700 bloom=0.120 contrast=1.095' if n==5 else '0.000'
            mark=f'EBM_R48_OPTICS id={n} weight={value}\nSYNTHETIC TEST | '+mark
        if n==8:mark=DOWN+'\nSYNTHETIC TEST | '+mark
        raw=re.sub(token+r'[^\n]+',mark,raw)
    return raw


def main(pwsh):
    with TemporaryDirectory() as base:
        root=Path(base)
        folder=root/'Images'
        folder.mkdir()
        raw=sample(folder)
        filename=root/'fixture.log'
        checks=0

        def check(content,passed,mode='CabViews'):
            nonlocal checks
            filename.write_text(content)
            args=['-Mode',mode,'-ViewFolder',str(folder),'-LogPath',str(filename),'-Stock','Polaris',
                  '-Pose','Train','-Finish','PBR','-Coil','-Glass']
            result=subprocess.run([pwsh,'-NoProfile','-NonInteractive','-File',str(SOURCE/'Check-R48Log.ps1'),
                                   *args],capture_output=True,text=True,timeout=30)
            if (result.returncode==0)!=passed:raise AssertionError(result.stdout+result.stderr+str(checks))
            if passed:assert 'Ten unique PNG' in result.stdout and 'including start 2' in result.stdout
            checks+=1

        check(raw,True)
        check(raw,False,'Views')
        for a,b in ((UP,DOWN),(DOWN,UP),(DOWN,''),('red=1','red=0'),('covers=1416','covers=708'),
                    ('active=2','active=4'),('palette=65','palette=63'),('view=5','view=2'),
                    ('weight=0.000','weight=1.000'),('ev=-0.700','ev=0.700'),
                    ('contrast=1.095','contrast=1.000'),('bloom=0.120','bloom=1.200'),
                    ('id=6 weight','id=5 weight'),
                    ('id=8 stop=5','id=8 stop=4'),('moving=1','moving=0'),
                    ('08-Reversed.png','08-Unknown.png'),('restored=1','restored=0')):
            assert a in raw,a
            check(raw.replace(a,b,1),False)
        check(raw.replace(DOWN,'').replace('EBM_R48_FRAME id=7',DOWN+'\nEBM_R48_FRAME id=7'),False)
        check(raw+DOWN,False)
        check(raw+'EBM_R48_FAIL bad direction',False)
        print('PASS',checks,'cab event and synthetic image checks. No engine claim.')


if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('--pwsh',default='pwsh')
    main(p.parse_args().pwsh)
