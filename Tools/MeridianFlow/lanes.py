"""Cut the five two-way rings from the #104 public street survey, in cm."""
from pathlib import Path
from math import hypot, radians, cos, sin
from hashlib import sha256
import sys, json

SURVEY = '34b46c8bc6a7a4bc22c1130d5e1bf0c4dc2d60d9b40f9ccb138459422a7b696d'


def cross(a,b):
    return a[0]*b[1]-a[1]*b[0]


def sub(a,b):
    return a[0]-b[0],a[1]-b[1]


def intersections(a,b):
    for p,q in zip(a,a[1:]):
        d=sub(q,p)
        for r,s in zip(b,b[1:]):
            if max(p[0],q[0]) < min(r[0],s[0]) or min(p[0],q[0]) > max(r[0],s[0]):
                continue
            e=sub(s,r)
            den=cross(d,e)
            if abs(den)<1e-7: continue
            t,u=cross(sub(r,p),e)/den,cross(sub(r,p),d)/den
            if -1e-6<=t<=1.000001 and -1e-6<=u<=1.000001:
                yield p[0]+t*d[0],p[1]+t*d[1]


def cm(p):
    return '{'+str(round(100*p[0]))+','+str(round(100*p[1]))+'}'


def build(source):
    data=source.read_bytes()
    if sha256(data).hexdigest()!=SURVEY:
        raise ValueError('Reconcile the new street survey before cutting lanes')
    city=json.loads(data)
    rings=[r for r in city['roads'] if r['loop']]
    out=['// From #104 Art/Meridian/Meridian.json by Tools/MeridianFlow/lanes.py.',
         '// Relative centimetres, +X along the city, +Y right.',
         'static constexpr FPoint Courts[] = {'+','.join(cm(h['stop']) for h in city['hubs'])+'};']
    zones=[]
    def mark(point,mask,walk=False):
        for j,z in enumerate(zones):
            if hypot(*sub(point,z[0])) < 6:
                zones[j]=(z[0],z[1]|mask,z[2] or walk)
                return
        zones.append((point,mask,walk))
    items=[]
    for i,r in enumerate(rings):
        pts=r['path'][:-1]
        out.append('// '+r['name'])
        out.append(f'static constexpr FPoint Ring{i}[] = {{')
        for j in range(0,len(pts),6):
            out.append('    '+','.join(cm(pt) for pt in pts[j:j+6])+',')
        out.append('};')
        items.append('    {Ring%d,UE_ARRAY_COUNT(Ring%d),%.2f},'%(i,i,50*r['half']))
        for other in city['roads']:
            if r==other: continue
            mask=1<<i
            if other['loop']:
                k=rings.index(other)
                if k<i: continue
                mask|=1<<k
            for point in intersections(r['path'],other['path']):
                mark(point,mask)
        for h in city['hubs']:
            if r['name']!=h['road']: continue
            a=radians(h['yaw'])
            x,y=h['entrance']
            for d in [-15.2,15.2]:
                mark((x-d*sin(a),y+d*cos(a)),1<<i,True)
    out.extend(['static constexpr FRing Rings[] = {',*items,'};','static constexpr FZone Junctions[] = {'])
    for point,mask,walk in zones:
        out.append('    {'+cm(point)+','+str(mask)+','+('true' if walk else 'false')+'},')
    out.append('};')
    return '\n'.join(out)+'\n'


if __name__=='__main__':
    path=Path(sys.argv[1])/'Art/Meridian/Meridian.json'
    with Path(sys.argv[2]).open('x',encoding='utf-8',newline='\n') as file:
        file.write(build(path))

