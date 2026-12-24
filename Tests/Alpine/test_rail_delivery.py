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
                      f'INTERLOCK moving=1 cameras=4 step={step}'])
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


def matrix_fixture():
    # Construct the same Euler tour independently of the C++ table.
    steps=[0]
    for start in range(5):
        for to in range(start+2,6):
            steps.extend((to,start))
        steps.append(start+1)
    steps.extend(range(4,-1,-1))
    assert len(set(zip(steps,steps[1:])))==30
    lines=['GEOMETRY fixed=33887 train=1176 batches=88 walkable=12',
           'GROUND vertices=249966 faces=498922','READY stops=6 length_m=9393.29 trial=1',
           'BOARD start=0 target=5 money=62','EXIT stop=0 money=64 at=(test)','REFUND balance=64']
    for order,(a,b) in enumerate(zip(steps,steps[1:]),1):
        balance=64-2*order
        lines += [f'BOARD start={a} target={b} money={balance}',f'SKIP stop={b} arrivals={order*7}']
        if order==1:lines.append('HOLD stop=2 blocked=1 held=1 released=1')
        lines += [f'EXIT stop={b} money={balance} at=(test)',
                  f'PAIR ordinal={order} from={a} to={b} balance={balance}']
    lines += ['BOARD start=0 target=5 money=2','EXIT stop=1 money=2 at=(test)',
              'EARLY stop=1 ticket=5 balance=2','BOARD start=1 target=0 money=0',
              'SKIP stop=0 arrivals=220','EXIT stop=0 money=0 at=(test)',
              'RECOVER stop=0 money=0','PROTECTION brake=1 held=10 returned=1 restarted=1 balance=0',
              'MATRIX_PASS pairs=30 refund=1 blocked=1 early=1 denied=1 paid=64 balance=0 restored=1 seconds=12.34']
    return '\n'.join('SYNTHETIC FIXTURE | EBM_R48_'+line for line in lines)+'\n'


def views_fixture(photos,coil=False):
    """Local parser fixtures only. No output can be confused with game art."""
    import struct
    import zlib

    def chunk(kind,body):
        return struct.pack('>I',len(body))+kind+body+struct.pack('>I',zlib.crc32(kind+body))

    frames=['Zermatt','Aisle','Seat','Findelbach','Cover','Riffelalp','Riffelberg',
            'Rotenboden','Ascent','Gornergrat']
    lines=['GEOMETRY fixed=33887 train=1176 batches=88 walkable=12',
           'GROUND vertices=249966 faces=498922','READY stops=6 length_m=9393.29 trial=1']
    if coil:lines+=['COIL active bones=47 clips=15','INITIAL stop=0 root_cm=280000 gap_cm=2.15',
                    'GROUNDED stop=0 stable=3 platform=1 coil=1']
    for i,(name,station,angle) in enumerate(zip(frames,[0,0,0,1,1,2,3,4,4,5],
                                             [-1,3,4 if coil else 1,0,3,1,2,2,0,-1]),1):
        if i==2:
            if coil:lines.append('SEAT coil=1 attached=1')
            lines.append('BOARD start=0 target=5 money=10')
        if i==10:
            if coil:lines.append('UNSEAT restored=1')
            lines.append('EXIT stop=5 money=10 at=(test)')
        filename=f'{i:02d}-{name}.png'
        lines.append(f'FRAME id={i} stop={station} view={angle} moving={int(i in (5,9))} file={filename}')
        header=struct.pack('>2I5B',640,360,8,2,0,0,0)
        pixels=b''.join(b'\0'+bytes((j%256,i,16))*640 for j in range(360))
        file=b'\x89PNG\r\n\x1a\n'+chunk(b'IHDR',header)+chunk(b'tEXt',b'Label\0SYNTHETIC TEST')
        file+=chunk(b'IDAT',zlib.compress(pixels,1))+chunk(b'IEND',b'')
        (photos/filename).write_bytes(file)
    lines.append('VIEWS_PASS frames=10 arrivals=5 paid=2 restored=1 seconds=18.70')
    return '\n'.join('SYNTHETIC FIXTURE | EBM_R48_'+line for line in lines)+'\n'


def check(surface,pwsh,temp,polaris,scenic=False):
    archive=rail.package(surface,temp/'distribution one',polaris,scenic)
    other=rail.package(surface,temp/'distribution two',polaris,scenic)
    assert archive.read_bytes()==other.read_bytes()
    extracted=temp/'R48 path with spaces'
    with ZipFile(archive) as z:
        assert len(z.namelist())==len(set(z.namelist()))
        assert all(m.create_system==3 and m.external_attr==0o100644<<16 for m in z.infolist())
        for name in z.namelist():
            assert name.startswith(rail.FOLDER+'/') and '..' not in name and '\\' not in name
        z.extractall(extracted)
    root=extracted/rail.FOLDER
    manifest=root/'R48-FILES.json'
    raw=manifest.read_bytes()
    data=json.loads(raw)
    assert data['engine']=='5.9'
    plugins=json.loads((root/'ElasticBandManV2.uproject').read_bytes())['Plugins']
    assert {p['Name']:p['Enabled'] for p in plugins}=={
        'ProceduralMeshComponent':True,'AndroidFileServer':False}
    assert (root/'Run-R48.ps1').read_text().count("'-DisablePlugins=AndroidFileServer'")==2
    for name in ['Source/X.cpp','Rules.Build.cs','Tool.py','Run-R48.ps1','Schema.json','NOTES.md']:
        a=rail.canonical(name,b'line\r\nmore\r\n')
        b=rail.canonical(name,b'line\nmore\n')
        assert a==b and rail.canonical(name,a)==a
    for name in ['R48Ground.r48','POLARIS.r48v','R48Forest.r48f']:
        assert rail.canonical(name,b'\x00\r\n\xff')==b'\x00\r\n\xff'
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
    launch('Run-R48.ps1',['-Mode','Verify','-Stock','Light','-Finish','PBR'],False,'PBR requires')
    launch('Run-R48.ps1',['-Mode','Verify','-Signals'],False,'Cab signals require POLARIS')
    for mode in ('Verify','Timetable','RoundTrip','Controls','Matrix','Ramps'):
        launch('Run-R48.ps1',['-Mode',mode,'-Fast5'],False,'Fast5 is for manual')
    launch('Run-R48.ps1',['-Mode','Verify','-WalkMap'],False,'WalkMap requires')
    launch('Run-R48.ps1',['-Mode','Platforms','-WalkMap'],False,'WalkMap requires')
    launch('Run-R48.ps1',['-Mode','CabViews','-Stock','Light'],False,'Cab signals require POLARIS')
    if polaris:
        launch('Run-R48.ps1',['-Mode','Verify','-Finish','PBR','-Signals'],True,'verification passed')
        launch('Run-R48.ps1',['-Mode','Verify','-Finish','PBR'],True,'verification passed')
        launch('Run-R48.ps1',['-Mode','Verify','-Finish','Snow','-Scenery','Open'],False,'Snow requires')
    if scenic:
        launch('Run-R48.ps1',['-Mode','Verify','-Finish','Snow'],True,'Scenery Woodland.')
        assert archive.name=='R48-Scenic-Trial.zip'
        preflight(True,'Scenery Woodland.')
        launch('Run-R48.ps1',['-Mode','Verify','-Stock','Light'],True,'Scenery Open.')
        launch('Run-R48.ps1',['-Mode','Verify','-Scenery','Open'],True,'Stock Polaris. Scenery Open.')
        launch('Run-R48.ps1',['-Mode','Verify','-Stock','Light','-Scenery','Woodland'],False,'Woodland requires')
        forest=root/'Content/RailTrial/R48Forest.r48f'
        payload=forest.read_bytes()
        assert hashlib.sha256(payload).hexdigest()=='d63158116dd4a31742eedc7e31f22fcb84e3b309c22dbb6bff608e46f050b9d5'
        forest.write_bytes(payload[:-1])
        preflight(False,'Changed or incomplete')
        forest.write_bytes(payload)
        receipt=json.loads(raw)
        receipt['files']=[r for r in receipt['files'] if not r['path'].endswith('R48Forest.h')]
        manifest.write_text(json.dumps(receipt))
        preflight(False,'Incomplete forest')
        manifest.write_bytes(raw)
        assert 'EBM_RAIL_FOREST=1' in (root/rail.MODULE/'ElasticBandManV2.Build.cs').read_text()
    else:
        assert not (root/'Content/RailTrial/R48Forest.r48f').exists()
        assert 'EBM_RAIL_FOREST' not in (root/rail.MODULE/'ElasticBandManV2.Build.cs').read_text()
        launch('Run-R48.ps1',['-Mode','Verify','-Scenery','Woodland'],False,'Woodland requires')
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
        run(text.replace('cameras=4','cameras=2'),False,'Failed R48 event')
        if mode=='RoundTrip':
            run(text.replace('OPEN stop=3','OPEN stop=2'),False,'Failed R48 event')
            run(text.replace('speed=0.000','speed=0.550'),False,'Failed R48 event')
        if polaris:
            for glass in (False,True):
                expected='faces=329224 glass=1 paint=1' if glass else 'faces=322952 glass=0 paint=0'
                events='SYNTHETIC FIXTURE | EBM_R48_CABIN setup=Aisle lights=8 intervals=5\n'
                events+=f'SYNTHETIC FIXTURE | EBM_R48_STOCK unit=3091 groups=27 {expected}\n'
                events+=text.replace('train=1176','train=0')
                args=['-LogPath',str(log),'-Mode',mode,'-Stock','Polaris']
                if glass:args.append('-Glass')
                log.write_text(events)
                launch('Check-R48Log.ps1',args,True,'log sequence matches')
                surface='EBM_R48_SURFACE setup=PBR palette=63\n'
                if mode=='Smoke' and glass:
                    log.write_text(surface+events)
                    launch('Check-R48Log.ps1',args+['-Finish','PBR'],True,'log sequence matches')
                    launch('Check-R48Log.ps1',args,False,'Wrong event count')
                    log.write_text(surface.replace('63','62')+events)
                    launch('Check-R48Log.ps1',args+['-Finish','PBR'],False,'Failed R48 event')
                    log.write_text(events)
                    launch('Check-R48Log.ps1',args+['-Finish','PBR'],False,'Wrong event count')
                if scenic:
                    launch('Check-R48Log.ps1',args+['-Forest'],False,'Wrong event count')
                    slope=f'EBM_R48_SLOPE blend={int(glass)} vertices=249966 skylights=1 gain=142'
                    wooded=events.replace('EBM_R48_GROUND','EBM_R48_FOREST instances=13313 variants=6 proxies=13313\n'+slope+'\nEBM_R48_GROUND')
                    log.write_text(wooded)
                    launch('Check-R48Log.ps1',args+['-Forest'],True,'log sequence matches')
                    launch('Check-R48Log.ps1',args,False,'Wrong event count')
                    if mode=='Smoke' and glass:
                        reflected='EBM_R48_REFLECT lower=14,16,18 skylights=1\n'
                        snow=surface+wooded.replace(slope,reflected+slope)
                        checks=args+['-Forest','-Finish','Snow']
                        log.write_text(snow)
                        launch('Check-R48Log.ps1',checks,True,'log sequence matches')
                        launch('Check-R48Log.ps1',args+['-Forest','-Finish','PBR'],False,'Wrong event count')
                        log.write_text(snow.replace('14,16,18','14,14,18'))
                        launch('Check-R48Log.ps1',checks,False,'Failed R48 event')
                    log.write_text(wooded.replace('skylights=1','skylights=0'))
                    launch('Check-R48Log.ps1',args+['-Forest'],False,'Failed R48 event')
                    log.write_text(wooded.replace(f'blend={int(glass)}',f'blend={int(not glass)}'))
                    launch('Check-R48Log.ps1',args+['-Forest'],False,'Failed R48 event')
                    log.write_text(wooded.replace('proxies=13313','proxies=13312'))
                    launch('Check-R48Log.ps1',args+['-Forest'],False,'Failed R48 event')
                log.write_text(events.replace('Aisle lights=8','Original lights=6'))
                launch('Check-R48Log.ps1',args,False,'Failed R48 event')
                launch('Check-R48Log.ps1',args+['-Cabin','Original'],True,'log sequence matches')
                log.write_text(events.replace('groups=27','groups=25'))
                launch('Check-R48Log.ps1',args,False,'Failed R48 event')
                log.write_text(text)
                launch('Check-R48Log.ps1',args,False,'Wrong event count')
    launch('Run-R48.ps1',['-Mode','Verify','-Stock','Light','-Cabin','Original'],
           False,'Cabin comparison needs POLARIS')
    photos=temp/'Views with spaces'
    photos.mkdir()
    args=['-LogPath',str(log),'-Mode','Views','-Stock','Light','-ViewFolder',str(photos)]
    log.write_text(views_fixture(photos,True))
    launch('Check-R48Log.ps1',args+['-Coil'],True,'Ten unique PNG')
    series=views_fixture(photos)
    log.write_text(series.replace('id=3 stop=0 view=1','id=3 stop=0 view=3'))
    launch('Check-R48Log.ps1',args,False,'Failed R48 event')
    log.write_text(series)
    launch('Check-R48Log.ps1',args,True,'Ten unique PNG')
    frame=photos/'05-Cover.png'
    frame.write_bytes((photos/'02-Aisle.png').read_bytes())
    launch('Check-R48Log.ps1',args,False,'Duplicate image')
    frame.write_bytes(frame.read_bytes()[:-12])
    launch('Check-R48Log.ps1',args,False,'Malformed PNG')
    frame.unlink()
    launch('Check-R48Log.ps1',args,False,'Expected exactly ten')
    matrix=matrix_fixture()
    args=['-LogPath',str(log),'-Mode','Matrix','-Stock','Light']
    log.write_text(matrix)
    launch('Check-R48Log.ps1',args,True,'log sequence matches')
    for old,new in [('PAIR ordinal=8','PAIR ordinal=7'),('held=1','held=0'),
                    ('REFUND balance=64','REFUND balance=62'),('ticket=5','ticket=4'),
                    ('RECOVER stop=0','RECOVER stop=3'),('restarted=1','restarted=0')]:
        log.write_text(matrix.replace(old,new))
        launch('Check-R48Log.ps1',args,False,'Failed R48 event')
    log.write_text(matrix.replace('arrivals=14','arrivals=1'))
    launch('Check-R48Log.ps1',args,False,'did not advance')
    print(f'PASS two identical ZIPs, {calls} PowerShell parser/preflight checks. No UE launch.')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('surface',type=Path)
    cli.add_argument('--pwsh',default='pwsh')
    cli.add_argument('--polaris',action='store_true')
    cli.add_argument('--scenic',action='store_true')
    args=cli.parse_args()
    with TemporaryDirectory(prefix='R48-delivery-') as folder:
        check(args.surface,args.pwsh,Path(folder),args.polaris,args.scenic)
