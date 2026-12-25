"""Extract straight walks from #104 civil.rule_bank's 3.2 m pavement strip.

Use only the public plan. The in-game ray confirms the real walk surface.
Coordinate space is Meridian local XY in metres, positive Y to the right.
"""
from collections import defaultdict
from hashlib import sha256
from pathlib import Path
from math import hypot,ceil,floor
import sys,json

SURVEY='34b46c8bc6a7a4bc22c1130d5e1bf0c4dc2d60d9b40f9ccb138459422a7b696d'
SIDE=4.05


def dist(p,q):
    return hypot(p[0]-q[0],p[1]-q[1])


def segment(p,a,b):
    dx,dy=b[0]-a[0],b[1]-a[1]
    k=max(0,min(1,((p[0]-a[0])*dx+(p[1]-a[1])*dy)/max(1e-9,dx*dx+dy*dy)))
    return hypot(p[0]-a[0]-k*dx,p[1]-a[1]-k*dy)


def cut(city):
    cells=defaultdict(list)
    for i,r in enumerate(city['roads']):
        for a,b in zip(r['path'],r['path'][1:]):
            if dist(a,b)<.1:continue
            for x in range(floor((min(a[0],b[0])-16)/24),floor((max(a[0],b[0])+16)/24)+1):
                for y in range(floor((min(a[1],b[1])-16)/24),floor((max(a[1],b[1])+16)/24)+1):
                    cells[x,y].append((i,a,b,r['half']))

    def route(p,q,side,own,half):
        d=dist(p,q)
        if not 8.<d<42.:return
        x,y=(q[0]-p[0])/d,(q[1]-p[1])/d
        def at(t):
            return p[0]-y*side*(half+SIDE)+x*t,p[1]+x*side*(half+SIDE)+y*t
        a,b=at(1.36),at(d-1.36)
        # Sample the full chord, including the nearest point on adjacent
        # segments. Keep lamp and furniture strips clear even on a curve.
        length=ceil(d)
        for k in range(length+1):
            u,v=at(1.36+(d-2.72)*k/length)
            if u<85.:return  # preserve the approach and first bend
            closest=1000.
            for j,c,e,h in cells[floor(u/24),floor(v/24)]:
                delta=segment((u,v),c,e)-h
                if j==own:closest=min(closest,delta)
                elif delta<6.6:return
            if not 3.78<=closest<=4.30:return
            if any(dist((u,v),h['entrance'])<36. for h in city['hubs']):return
            if dist((u,v),(1943.,90.))<88.:return
        return a,b

    rows=[]
    for i,r in enumerate(city['roads']):
        pts=r['path']
        for side in (-1,1):
            start=0
            while start<len(pts)-1:
                end=start+1
                for k in range(min(len(pts)-1,start+3),start,-1):
                    result=route(pts[start],pts[k],side,i,r['half'])
                    if result:
                        a,b=result
                        rows.append(tuple(round(v*100) for v in (*a,*b))+(side,))
                        end=k
                        break
                start=end
    return rows


def build(root,path):
    raw=(root/'Art/Meridian/Meridian.json').read_bytes()
    if sha256(raw).hexdigest()!=SURVEY:raise ValueError('Changed street survey')
    lanes=cut(json.loads(raw))
    with path.open('x',encoding='ascii',newline='\n') as out:
        out.write('// Local cm from the #104 pavement survey. Last value faces the shops.\n')
        out.write('static constexpr FWalk Pavements[]={\n')
        for row in lanes:out.write('    {'+','.join(map(str,row))+'},\n')
        out.write('};\n')


if __name__=='__main__':
    build(Path(sys.argv[1]),Path(sys.argv[2]))
