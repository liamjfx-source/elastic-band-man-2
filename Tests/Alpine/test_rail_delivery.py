"""Test ZIP reproducibility, delivery preflight and the log parser in a temp tree.

The parser's labelled fixtures are unit tests only. No Unreal runtime is
launched, and no prebuilt logs are distributed with the project.
"""
import argparse
import hashlib
import json
from pathlib import Path
import subprocess
import sys
from tempfile import TemporaryDirectory
from zipfile import ZipFile

ROOT=Path(__file__).resolve().parents[2]
sys.path.insert(0,str(ROOT/'Tools/Alpine'))
import package_rail as rail


def fixture(mode):
    # Independent, hand-written event contract, including the two reversals.
    lines=['GEOMETRY fixed=33887 train=1176 batches=88 walkable=12',
           'GROUND vertices=249966 faces=498922','READY stops=6 length_m=9393.29 trial=1']
    smoke=mode=='Smoke'
    for src,dst,cash,step,first in [(0,5,10,1,0),(5,0,8,3,5)]:
        lines.extend([f'BOARD start={src} target={dst} money={cash}',
                      f'INTERLOCK moving=1 cameras=3 step={step}'])
        if smoke:
            lines.append(f'SKIP stop={dst} arrivals={first+5}')
        else:
            order=[1,2,3,4,5] if dst else [4,3,2,1,0]
            for arrival,stop in enumerate(order,first+1):
                lines.append(f'OPEN stop={stop} arrivals={arrival} z_cm=-471.0 speed=0.000')
        lines.append(f'EXIT stop={dst} money={cash} at=(test)')
    kind='skip' if smoke else 'accelerated'
    lines.append(f'PASS mode={kind} stops=6 arrivals=10 paid=4 restored=1 seconds=8.90')
    return '\n'.join('SYNTHETIC FIXTURE | EBM_R48_'+line for line in lines)+'\n'


def check(surface,pwsh,temp,polaris):
    archive=rail.package(surface,temp/'distribution one',polaris)
    other=rail.package(surface,temp/'distribution two',polaris)
    assert archive.read_bytes()==other.read_bytes()
    extracted=temp/'R48 path with spaces'
    with ZipFile(archive) as z:
        assert len(z.namelist())==len(set(z.namelist()))
        for name in z.namelist():
            assert name.startswith(rail.FOLDER+'/') and '..' not in name and '\\' not in name
        z.extractall(extracted)
    root=extracted/rail.FOLDER
    manifest=root/'R48-FILES.json'
    raw=manifest.read_bytes()
    data=json.loads(raw)
    assert data['engine']=='5.9'
    assert {p.relative_to(root).as_posix() for p in root.rglob('*') if p.is_file()}==(
        {r['path'] for r in data['files']}|{manifest.name})
    for item in data['files']:
        content=(root/item['path']).read_bytes()
        assert len(content)==item['bytes']
        assert hashlib.sha256(content).hexdigest()==item['sha256']
    calls=0

    def launch(script,args,ok,match):
        nonlocal calls
        res=subprocess.run([pwsh,'-NonInteractive','-NoProfile','-File',str(root/script),*args],
                           capture_output=True,text=True,timeout=45)
        detail=res.stdout+res.stderr
        if (res.returncode==0)!=ok or match not in detail:
            raise AssertionError(f'{script} {args} {res.returncode}\n{detail}')
        calls+=1

    def preflight(ok,match):
        launch('Run-R48.ps1',['-Mode','Verify'],ok,match)

    preflight(True,'verification passed')
    if polaris:
        launch('Run-R48.ps1',['-Mode','Verify','-Stock','Polaris'],True,'Stock Polaris.')
        launch('Run-R48.ps1',['-Mode','Verify','-Stock','Light'],True,'Stock Light.')
        stock=root/'Content/RailTrial/POLARIS.r48v'
        model=stock.read_bytes()
        assert len(model)==12658860
        stock.write_bytes(model[:-1])
        preflight(False,'Changed or incomplete')
        stock.write_bytes(model)
    else:
        launch('Run-R48.ps1',['-Mode','Verify','-Stock','Polaris'],False,'no POLARIS model')
    name=root/'Source/ElasticBandManV2/AlpineRail/RailProfile.inl'
    source=name.read_bytes()
    name.write_bytes(bytes([source[0]^1])+source[1:])
    preflight(False,'Changed or incomplete')
    name.write_bytes(source)
    for op in ['duplicate','path','omitted']:
        receipt=json.loads(raw)
        entries=receipt['files']
        if op=='duplicate': entries.append(entries[1])
        if op=='path': entries[1]['path']='../Game.ini'
        if op=='omitted': entries[:]=[r for r in entries if r['path']!='Check-R48Log.ps1']
        manifest.write_text(json.dumps(receipt))
        preflight(False,'Missing required' if op=='omitted' else 'Unsafe or duplicate')
    manifest.write_bytes(raw)
    preflight(True,'verification passed')
    log=temp/'SYNTHETIC FIXTURE.txt'
    for mode in ['Smoke','RoundTrip']:
        text=fixture(mode)
        def run(content,ok,pattern):
            log.write_text(content)
            launch('Check-R48Log.ps1',['-LogPath',str(log),'-Mode',mode],ok,pattern)
        run(text,True,'log sequence matches')
        run(text+'EBM_R48_FAIL\n',False,'Native failure')
        run(text+text,False,'Wrong event count')
        run(text.replace('money=10','money=12'),False,'Failed R48 event')
        run(text.replace('cameras=3','cameras=2'),False,'Failed R48 event')
        if mode=='RoundTrip':
            run(text.replace('OPEN stop=3','OPEN stop=2'),False,'Failed R48 event')
            run(text.replace('speed=0.000','speed=0.550'),False,'Failed R48 event')
        if polaris:
            for glass in (False,True):
                expected='faces=329224 glass=1 paint=1' if glass else 'faces=322952 glass=0 paint=0'
                events=f'SYNTHETIC FIXTURE | EBM_R48_STOCK unit=3091 groups=27 {expected}\n'
                events+=text.replace('train=1176','train=0')
                args=['-LogPath',str(log),'-Mode',mode,'-Stock','Polaris']
                if glass:args.append('-Glass')
                log.write_text(events)
                launch('Check-R48Log.ps1',args,True,'log sequence matches')
                log.write_text(events.replace('groups=27','groups=25'))
                launch('Check-R48Log.ps1',args,False,'Failed R48 event')
                log.write_text(text)
                launch('Check-R48Log.ps1',args,False,'Wrong event count')
    print(f'PASS two identical ZIPs, {calls} PowerShell parser/preflight checks. No UE launch.')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('surface',type=Path)
    cli.add_argument('--pwsh',default='pwsh')
    cli.add_argument('--polaris',action='store_true')
    args=cli.parse_args()
    with TemporaryDirectory(prefix='R48-delivery-') as folder:
        check(args.surface,args.pwsh,Path(folder),args.polaris)
