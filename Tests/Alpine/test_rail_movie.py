"""Test the local recorder with the real portable CSV and labelled test frames only."""
import argparse
import csv
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import sys
from tempfile import TemporaryDirectory

from PIL import Image, ImageDraw

from test_rail_controls_log import HERE, example
sys.path.insert(0,str(HERE))
import ride_movie as movie  # noqa: E402


def reject(func,*args,kind=ValueError):
    try:
        func(*args)
    except kind:
        return
    raise AssertionError('Expected invalid data to be refused')


def test_table(data,file):
    rows=list(csv.reader(data.open(encoding='utf-8')))
    movie.itinerary(data)
    for bad in (rows[1:],rows+rows[-1:],rows[:2]+rows[1:575],rows[::-1]):
        with file.open('w',newline='') as f:csv.writer(f).writerows(bad)
        reject(movie.itinerary,file)
    changes=((0,0,'0'),(90,1,'3'),(575,2,'4'),(77,3,'inf'),(143,3,'620'),
             (100,4,'nan'),(190,4,'0'),(0,5,'0'),(520,5,'509'),(523,6,'.1'),
             (556,6,'0'),(575,6,'0'),(575,7,'1'),(77,7,'-1'))
    for i,j,v in changes:
        bad=[r.copy() for r in rows]
        bad[i][j]=v
        with file.open('w',newline='') as f:csv.writer(f).writerows(bad)
        reject(movie.itinerary,file)
    shutil.copyfile(data,file)
    return rows


def test_log(pwsh,folder,rows):
    path=folder.parent/'fixture.log'
    prefix='SYNTHETIC TEST ONLY | EBM_R48_'
    intro=example(True)[0].split(prefix+'INPUT step=1')[0]
    initial='CAB_SWAP leading=0 trailing=1 white=1 red=1 beams=2'
    swap='CAB_SWAP leading=1 trailing=0 white=1 red=1 beams=2'
    num=0

    def check(raw,signals,ok=False):
        nonlocal num
        path.write_text(raw,encoding='utf-8')
        args=['-Mode','Film','-LogPath',str(path),'-ViewFolder',str(folder),'-Stock','Polaris',
              '-Coil','-Forest','-Glass','-Finish','Snow','-Pose','Train']
        if signals:args.append('-Signals')
        r=subprocess.run([pwsh,'-NoProfile','-NonInteractive','-File',str(HERE/'Check-R48Log.ps1'),
                          *args],text=True,capture_output=True,timeout=30)
        if (r.returncode==0)!=ok:raise AssertionError(f'{num}: '+r.stdout+r.stderr)
        if ok:assert 'All six shots found' in r.stdout
        num+=1

    for signals in (False,True):
        raw=intro
        if signals:
            raw=raw.replace(prefix+'CABIN',prefix+initial+'\n'+prefix+
                            'SIGNALS covers=1416 ends=2 active=2 palette=65\n'+prefix+'CABIN')
        events=['SEAT coil=1 attached=1 fitted=1','BOARD start=0 target=5 money=10']
        for i,scene in enumerate(['Bridge','Gallery','Passenger','Forest','Ridge','Summit']):
            if i==5 and signals:events.append(swap)
            view=[2,5 if signals else 3,4,2,0,2][i]
            a,b=rows[i*96],rows[i*96+95]
            events.append(f'REEL shot={i+1} scene={scene} camera={view} count=96 '
                          f'start_cm={float(a[4]):.2f} end_cm={float(b[4]):.2f} station={b[2]}')
        events+=['UNSEAT restored=1','EXIT stop=5 money=10 at=(fixture)',
                 'FILM_PASS shots=6 frames=576 fps=24 calls=5 paid=2 restored=1']
        raw+=''.join(prefix+e+'\n' for e in events)
        check(raw,signals,True)
    for key,val in ((swap,''),('camera=5','camera=3'),('shot=3','shot=4'),('money=10','money=8'),
                    ('count=96','count=95'),('frames=576','frames=577'),('restored=1','restored=0'),
                    ('start_cm=155014','start_cm=155015'),('end_cm=942594','end_cm=942593')):
        assert key in raw
        check(raw.replace(key,val,1),True)
    check(raw,False)
    check(raw+prefix+'FAIL late',True)
    check(raw.replace(prefix+swap+'\n','').replace(prefix+'REEL shot=2',prefix+swap+'\n'+prefix+'REEL shot=2'),True)
    for name in ('Journey.csv','Ride-0023.png'):
        saved=(folder/name).rename(folder/'hold.tmp')
        check(raw,True)
        saved.rename(folder/name)
    print('PowerShell Film event and output checks',num)


def main(args):
    with TemporaryDirectory() as temp:
        base=Path(temp)
        key='C13F'*8
        folder=base/'Saved'/'R48'/'Views'/key
        folder.mkdir(parents=True)
        (base/'R48-FILES.json').write_text('{}',encoding='utf-8')
        script=base/'ride_movie.py'
        shutil.copyfile(HERE/script.name,script)
        rows=test_table(args.csv,folder/'Journey.csv')
        size=(640,360)
        for i in range(1,577):
            im=Image.new('RGB' if i%2 else 'RGBA',size,(i%251,26,70))
            ImageDraw.Draw(im).text((i,30),'SYNTHETIC',fill='white')
            ImageDraw.Draw(im).text((20,105),f'SYNTHETIC TEST FRAME {i}',fill='yellow')
            im.save(folder/f'Ride-{i:04}.png')
        output=folder/'Gornergrat-R48.avi'
        command=[sys.executable,'-B',str(script),key]
        run=subprocess.run(command,text=True,capture_output=True,timeout=90)
        assert run.returncode==0,run.stderr
        assert 'frames=576 fps=24 seconds=24 audio=0 resolution=640x360' in run.stdout
        assert '[96, 96, 96, 96, 96, 96]' in run.stdout
        digest=hashlib.sha256(output.read_bytes()).hexdigest()
        assert digest in run.stdout
        reject(movie.mux,folder,output,size,kind=FileExistsError)
        assert hashlib.sha256(output.read_bytes()).hexdigest()==digest
        for arg in (key.lower(),'../'+key,key[1:]):reject(movie.local,arg)
        if args.decode:
            result=subprocess.check_output(['ffprobe','-v','error','-count_frames','-show_entries',
                'stream=codec_name,width,height,avg_frame_rate,nb_read_frames','-of','json',str(output)])
            assert json.loads(result)['streams']==[dict(codec_name='mjpeg',width=640,height=360,
                   avg_frame_rate='24/1',nb_read_frames='576')]
            subprocess.run(['ffmpeg','-v','error','-xerror','-i',str(output),'-f','null','-'],check=True)
            print('Independent FFmpeg decode verified all 576 synthetic frames')
        if args.pwsh:test_log(args.pwsh,folder,rows)
        other=base/'invalid.avi'
        reject(movie.mux,folder,other,(640,10))
        saved=(folder/'Ride-0002.png').rename(folder/'new.png')
        reject(movie.mux,folder,other,size)
        saved=saved.rename(folder/'missing.tmp')
        reject(movie.mux,folder,other,size)
        saved.rename(folder/'Ride-0002.png')
        reject(movie.pixels,folder/'Ride-0001.png',(641,360))
        for i in (2,3,4):shutil.copyfile(folder/'Ride-0001.png',folder/f'Ride-{i:04}.png')
        reject(movie.mux,folder,other,size)
        print('Motion, index, path, repeat, dimensions and exclusive output checks passed. No game footage.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('csv',type=Path)
    parser.add_argument('--pwsh')
    parser.add_argument('--decode',action='store_true')
    main(parser.parse_args())
