"""Author street-side plots, public sites and park reserves for Calderwick.

Shapely 2.2, Python 3.12. Output is a local, site-independent build source.
No private terrain, storefront binaries or assets from the player installation.
"""
from pathlib import Path
from math import atan2, cos, sin, hypot, radians, degrees, floor, ceil
from collections import defaultdict
import json
import random

from shapely import LineString, Point, Polygon, unary_union, prepare
from shapely.affinity import scale
from wards import (STREETS, SITES, VIEWS, WIDTH, DEPTH, EDGE, CONE, PARKS,
                   BASINS, BUILDINGS, APPROACH, curve)

ROOT=Path(__file__).resolve().parents[2]
ART=ROOT/'Art'/'Calderwick'
TARGET=ART/'Calderwick.json'
SEED=371025

def xy(p):
    return [round(p.x,2),round(p.y,2)]

def offset(pt, angle, x, y=0):
    a=radians(angle)
    return [round(pt[0]+x*cos(a)-y*sin(a),3), round(pt[1]+x*sin(a)+y*cos(a),3)]

def rect(origin, yaw, depth, span):
    return Polygon([offset(origin,yaw,k*depth/2,j*span/2)
                    for k,j in ((-1,-1),(1,-1),(1,1),(-1,1))])

def frame(line, t, side):
    a,b=line.interpolate(max(0,t-3)),line.interpolate(min(line.length,t+3))
    return xy(line.interpolate(t)), round(degrees(atan2(b.y-a.y,b.x-a.x))+side*90,3)


class Lots:
    """Small spatial index used while packing oriented plots along streets."""
    def __init__(self):
        self.cells={}
    def keys(self,shape):
        a,b,c,d=shape.bounds
        for i in range(floor(a/60),floor(c/60)+1):
            for j in range(floor(b/60),floor(d/60)+1):
                yield i,j
    def empty(self,shape):
        return not any(other.intersects(shape) for k in self.keys(shape)
                       for other in self.cells.get(k,()))
    def use(self,shape):
        for k in self.keys(shape):
            self.cells.setdefault(k,[]).append(shape)


def oval(name,x,y,rx,ry):
    return (name,scale(Point(x,y).buffer(1,quad_segs=24),xfact=rx,yfact=ry,origin=(x,y)))

def outline(p):
    return [[round(x,3),round(y,3)] for x,y in list(p.exterior.coords)[:-1]]

def ward(x,y):
    return min(VIEWS,key=lambda v:hypot(x-v[2],y-v[3]))[0]

def blocks():
    roads=[]
    for name,main,loop,controls in STREETS:
        way=curve(controls,bool(loop),spacing=10)
        roads.append(dict(name=name,kind='avenue' if main else 'street',loop=bool(loop),
                          half=3.7 if main else 3.25,path=way,length=round(LineString(way).length,2)))
    return roads

def civic(ways,open_land):
    taken=Lots()
    hubs=[]
    for key,label,ri,frac,side,z,activity in SITES:
        way=ways[ri]
        station=way.length*frac
        choices=[]
        for sign in (side,-side):
            for step in range(-65,66):
                pos=station+step*5.
                if pos<45 or pos>way.length-45:continue
                p,a=frame(way,pos,sign)
                # Every public square has a real sightline to the carriageway.
                # The Directorate has two complete wings and a high bridge.
                span=97 if key=='tower' else 67
                bounds=rect(offset(p,a,42),a,64,span)
                footprint=rect(offset(p,a,32),a,84,span+3)
                if not open_land.contains(bounds) or not taken.empty(footprint):continue
                if any(line.distance(footprint)<11 for j,line in enumerate(ways) if j!=ri):continue
                if way.distance(bounds)<7:continue
                choices.append((abs(step)*5+(22 if sign!=side else 0),p,a,bounds,footprint,span))
        if not choices:raise ValueError('Author a free frontage for '+key)
        _,p,a,b,keep,w=min(choices,key=lambda c:c[0])
        taken.use(keep)
        centre=offset(p,a,48)
        hubs.append(dict(id=key,name=label,entrance=p,yaw=a,centre=centre,
                         width=w,depth=64,door=offset(p,a,29),roof=z,role=activity,
                         road=STREETS[ri][0],reserved=outline(b)))
    return hubs

# Familiar businesses first. Security and secret purposes are separate
# assignments, so a district includes genuine everyday uses and housing.
TYPES={
 'gate':('repair','terrace','pub','chemist','arcade','warehouse'),
 'brick':('terrace','terrace','pub','flats','bakery','corner','shop'),
 'cross':('bakery','arcade','cinema','flats','shop','bank','chemist'),
 'infirmary':('ward','lab','flats','terrace','flats','chemist','archive'),
 'glass':('flats','studio','shop','pub','studio','lab','bank'),
 'crown':('bank','bank','archive','cinema','shop','arcade','studio'),
 'station':('flats','flats','pub','bakery','warehouse','corner','flats'),
 'heath':('lab','ward','studio','archive','terrace','corner','flats'),
 'ministry':('ministry','studio','ministry','bank','lab','archive','flats'),
 'canal':('warehouse','repair','warehouse','pub','lab','flats','bank'),
 'forge':('furnace','warehouse','ruin','repair','furnace','terrace','lab'),
 'rim':('repair','warehouse','ruin','furnace','lab','ward','flats'),
}
STOREYS={'repair':(1,2),'terrace':(2,3),'pub':(2,3),'chemist':(2,4),'arcade':(2,4),
 'warehouse':(1,3),'flats':(4,10),'bakery':(2,3),'corner':(2,4),'shop':(2,5),
 'cinema':(2,4),'bank':(3,6),'lab':(3,10),'ward':(2,6),'studio':(5,14),
 'archive':(3,6),'ministry':(9,30),'furnace':(2,4),'ruin':(1,3)}

def plots(roads,ways,hubs,land):
    reserves=[w.buffer(r['half']+6.35) for w,r in zip(ways,roads)]
    for h in hubs:
        reserves.append(rect(offset(h['entrance'],h['yaw'],36),h['yaw'],78,h['width']+4))
    free=land.difference(unary_union(reserves))
    prepare(free)
    occupied=Lots()
    rng=random.Random(SEED)
    sites=defaultdict(list)
    # Pack on both sides. Access strips reserve the door path to the pavement,
    # even on the inside bend of a lane and around a civic plaza.
    for i,way in enumerate(ways):
        for side in (-1,1):
            t=rng.uniform(13,20)
            while t<way.length-10:
                p,a=frame(way,t,side)
                dist=roads[i]['half']+rng.uniform(8.8,11.8)
                deep=round(rng.uniform(13.2,23.8),2)
                width=round(rng.uniform(12.8,23.6),2)
                q=offset(p,a,dist+deep/2)
                safe=rect(q,a,deep+2.55,width+2.6)
                if not free.contains(safe) or not occupied.empty(safe):
                    t+=4
                    continue
                door=offset(q,a,-deep/2)
                approach=LineString([offset(p,a,9),door]).buffer(1.8)
                if not occupied.empty(approach):
                    t+=4
                    continue
                occupied.use(safe)
                occupied.use(approach)
                k=ward(*q)
                typ=rng.choice(TYPES[k])
                num=rng.randint(*STOREYS[typ])
                if k=='ministry' and typ=='studio':num+=rng.randint(4,9)
                height=round(4.8+(num-1)*3.4,3)
                sites[(i,side)].append(dict(ward=k,at=q,road=i,yaw=a,depth=deep,width=width,
                                floors=num,height=height,style=typ,variant=rng.randrange(16),
                                door=door,kerb=p))
                t+=width+rng.uniform(2.7,6.4)
    count=BUILDINGS-len(hubs)
    # Select equivalent fractions of each bank. Leave genuine gaps for small
    # back courts, cut-throughs and street furniture instead of empty outskirts.
    total=sum(len(v) for v in sites.values())
    if total<count:raise ValueError(f'Insufficient viable frontages ({total})')
    out=[]
    passed=0
    for bank in sites.values():
        passed+=len(bank)
        n=round(passed*count/total)-len(out)
        for j in range(n):
            row=bank[int((j+.5)*len(bank)/n)]
            out.append(dict(id='C%04d'%(len(out)+1),**row))
    return out

def layout():
    roads=blocks()
    ways=[LineString(r['path']) for r in roads]
    boundary=Polygon(EDGE).buffer(-18,quad_segs=4).buffer(18,quad_segs=4)
    volcano=Point(*CONE[:2]).buffer(CONE[2]+10,quad_segs=48)
    parks=[oval(*t) for t in PARKS]
    pools=[oval(*t) for t in BASINS]
    land=boundary.buffer(-8).difference(unary_union([p for _,p in parks+pools]+[volcano]))
    prepare(land)
    hubs=civic(ways,land)
    buildings=plots(roads,ways,hubs,land)
    return dict(schema=1,units='local metres, X along boulevard extension, Y right, Z up',
        envelope=[WIDTH,DEPTH],outline=outline(boundary),approach=curve(APPROACH,spacing=7),
        quarters=VIEWS,roads=roads,hubs=hubs,buildings=buildings,cone=CONE,
        parks=[dict(name=k,outline=outline(p)) for k,p in parks],
        basins=[dict(name=k,outline=outline(p)) for k,p in pools])

if __name__=='__main__':
    data=layout()
    ART.mkdir(parents=True,exist_ok=True)
    TARGET.write_text(json.dumps(data,separators=(',',':'),ensure_ascii=False)+'\n',encoding='utf8')
    print(f"Authored {len(data['buildings'])} plots and {len(data['hubs'])} civic landmarks, "
          f"{sum(r['length'] for r in data['roads'])/1000:.2f} km of streets")
