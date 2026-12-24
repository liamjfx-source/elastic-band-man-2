"""Verify a local R48 game viewport sequence and mux a silent indexed MJPEG AVI.

The route log has already passed the independent PowerShell event check.
This script processes only the six cuts and their per-frame position log.
One decoded frame at a time. No extra codecs, network or external processes.
"""
import argparse
import csv
import hashlib
from io import BytesIO
import math
from pathlib import Path
import re
import struct

from PIL import Image

RATE=24
SHOTS=6
LENGTH=96
FRAMES=SHOTS*LENGTH
START=(308.,615.,671.,686.5,1700.,1978.75)
TRACK=(155014.499,296015.773,324542.043,332437.707,802560.813,942562.224)
STOPS=(0,1,1,1,4,4)
CRUISE=509.3977
END=942594.231


def regular(file):
    info=file.lstat()
    if (file.is_symlink() or not file.is_file() or info.st_nlink!=1 or
            getattr(info,'st_file_attributes',0)&0x400):
        raise ValueError('Requires an independent local file')
    return file


def itinerary(path):
    if regular(path).stat().st_size>128000:raise ValueError('Unexpected route file size')
    with path.open(encoding='utf-8-sig',newline='') as f:rows=list(csv.reader(f))
    if len(rows)!=FRAMES:raise ValueError('Missing frame telemetry')
    for i,row in enumerate(rows):
        j,k=divmod(i,LENGTH)
        stamp=START[j]+k/RATE
        pos=TRACK[j]+CRUISE*k/RATE
        speed,doors,way,stop=CRUISE,0.,1,STOPS[j]
        if j==SHOTS-1:
            q=max(0.,(1980.9-stamp)/12.)
            pos=END-CRUISE*12.*q*q*q*(1.-.5*q)
            speed=CRUISE*q*q*(3.-2.*q)
            if stamp>=1980.9:
                u=min(1.,(stamp-1980.9)/1.6)
                doors=u*u*(3.-2.*u)
                way,stop=-1,5
        if (len(row)!=8 or row[:3]!=[str(i+1),str(j+1),str(stop)] or row[7]!=str(way)):
            raise ValueError(f'Unexpected sequence or direction at frame {i+1}')
        for measured,value,tolerance in zip(row[3:7],(stamp,pos,speed,doors),(.000002,.005,.0003,.000002)):
            number=float(measured)
            if not math.isfinite(number) or abs(number-value)>tolerance:
                raise ValueError(f'Unexpected train motion at frame {i+1}')


def chunk(key,data):
    return key+struct.pack('<I',len(data))+data+(b'\0' if len(data)%2 else b'')


def headers(width,height,count,largest):
    avih=struct.pack('<14I',round(1e6/RATE),largest*RATE,0,0x10,count,0,1,largest,width,height,0,0,0,0)
    strh=struct.pack('<4s4sIHHIIIIIIIIhhhh',b'vids',b'MJPG',0,0,0,0,1,RATE,0,count,largest,
                     0xffffffff,0,0,0,width,height)
    strf=struct.pack('<IiiHH4sIiiII',40,width,height,1,24,b'MJPG',width*height*3,0,0,0,0)
    stream=chunk(b'LIST',b'strl'+chunk(b'strh',strh)+chunk(b'strf',strf))
    return chunk(b'LIST',b'hdrl'+chunk(b'avih',avih)+stream)


def pixels(path,size):
    if not 256<=regular(path).stat().st_size<=24*1024*1024:raise ValueError('Invalid PNG length')
    with Image.open(path) as source:
        if source.format!='PNG' or source.size!=size or source.mode not in ('RGB','RGBA'):
            raise ValueError('Unexpected frame format')
        rgb=source.convert('RGB')
        signature=hashlib.sha256(rgb.tobytes()).digest()
        output=BytesIO()
        rgb.save(output,format='JPEG',quality=93,subsampling=0,progressive=False,optimize=False)
        return output.getvalue(),signature

def mux(folder,out,size):
    width,height=size
    if not (640<=width<=2560 and 360<=height<=1440):raise ValueError('Unrecognised game resolution')
    itinerary(folder/'Journey.csv')
    names=[f'Ride-{i:04}.png' for i in range(1,FRAMES+1)]
    if {p.name for p in folder.iterdir() if p.suffix.lower()=='.png'}!=set(names):
        raise ValueError('Incomplete or extra frames')
    distinct=[set() for _ in range(SHOTS)]
    index=[]
    largest=0
    with out.open('xb') as avi:
        avi.write(b'RIFF\0\0\0\0AVI ')
        avi.write(headers(width,height,FRAMES,0))
        avi.write(b'LIST\0\0\0\0')
        movi=avi.tell()
        avi.write(b'movi')
        for i,name in enumerate(names):
            data,identity=pixels(folder/name,size)
            distinct[i//LENGTH].add(identity)
            if not data.startswith(b'\xff\xd8') or not data.endswith(b'\xff\xd9'):
                raise ValueError('Truncated JPEG')
            if avi.tell()+len(data)>2_000_000_000:raise ValueError('Classic AVI capacity exceeded')
            largest=max(largest,len(data))
            index.append(struct.pack('<4sIII',b'00dc',16,avi.tell()-movi,len(data)))
            avi.write(chunk(b'00dc',data))
        for i,seen in enumerate(distinct):
            # The last 6 frames are allowed to share the final held stop.
            if len(seen)<(80 if i==SHOTS-1 else 94):
                raise ValueError(f'Too few different images in shot {i+1}')
        movi_size=avi.tell()-movi
        avi.write(chunk(b'idx1',b''.join(index)))
        riff_size=avi.tell()-8
        avi.seek(movi-4)
        avi.write(struct.pack('<I',movi_size))
        avi.seek(4)
        avi.write(struct.pack('<I',riff_size))
        avi.seek(12)
        avi.write(headers(width,height,FRAMES,largest))
    with regular(out).open('rb') as stream:
        if stream.read(12)!=b'RIFF'+struct.pack('<I',out.stat().st_size-8)+b'AVI ':
            raise ValueError('Incomplete RIFF output')
        stream.seek(movi+movi_size)
        if stream.read()!=chunk(b'idx1',b''.join(index)):raise ValueError('Missing index')
        for row in index:
            _,_,offset,amount=struct.unpack('<4sIII',row)
            stream.seek(movi+offset)
            if stream.read(8)!=b'00dc'+struct.pack('<I',amount):raise ValueError('Bad frame offset')
            with Image.open(BytesIO(stream.read(amount))) as check:
                check.load()
                if check.size!=size:raise ValueError('Encoded dimensions changed')
        stream.seek(0)
        digest=hashlib.file_digest(stream,'sha256').hexdigest()
    return [len(d) for d in distinct],digest


def local(identifier):
    if not re.fullmatch(r'[0-9A-F]{32}',identifier):raise ValueError('Expected launcher capture ID')
    base=Path(__file__).resolve().parent
    regular(base/'R48-FILES.json')
    for part in ['Saved','R48','Views',identifier]:
        base=base/part
        if base.is_symlink() or getattr(base.lstat(),'st_file_attributes',0)&0x400 or not base.is_dir():
            raise ValueError('Expected a local capture directory')
    return base


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('capture')
    args=cli.parse_args()
    folder=local(args.capture)
    with Image.open(regular(folder/'Ride-0001.png')) as first:resolution=first.size
    target=folder/'Gornergrat-R48.avi'
    counts,digest=mux(folder,target,resolution)
    print('R48 MOVIE frames=576 fps=24 seconds=24 audio=0 resolution=%dx%d'%resolution)
    print('Distinct decoded frames per shot',counts)
    print('Local file',target,'SHA256',digest)
