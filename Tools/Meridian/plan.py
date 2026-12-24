"""Author the local map used by mesh, atlas, traffic and gameplay exports.

Python 3.12 with Shapely 2.2. No Unreal project, native input or asset access.
"""
from pathlib import Path
from math import atan2, cos, sin, hypot, radians, degrees, floor, ceil
import json
import random

from shapely import LineString, Point, Polygon, box, unary_union, prepare
from shapely.affinity import rotate, scale, translate
from streets import WIDTH, DEPTH, JOIN, ACCESS, ROADS, AIR, QUARTERS, HUBS, PARKS, curve

ROOT=Path(__file__).resolve().parents[2]
ART=ROOT/'Art'/'Meridian'
TARGET=ART/'Meridian.json'
SEED=2526
AVENUE=3.70
STREET=3.25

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

def lines():
    out=[]
    for name,kind,loop,knots in ROADS:
        path=curve(knots,loop)
        half=AVENUE if kind=='avenue' else STREET
        out.append(dict(name=name,kind=kind,loop=loop,half=half,path=path,
                        length=round(LineString(path).length,1)))
    return out

def boundary():
    # Rounded peaty edge and a deep tidal cut on the far side. The access
    # road and parallel paths meet the old world through one surveyed neck.
    neck=[(0,-77),(20,-145),(38,-285),(101,-462),(196,-700),(481,-911),
          (824,-1008),(1186,-1005),(1612,-1040),(2115,-938),(2290,-747),
          (2475,-641),(2589,-425),(2640,-185),(2630,154),(2490,480),
          (2260,760),(1960,971),(1653,1007),(1167,1040),(678,979),
          (312,808),(141,563),(68,380),(19,105),(0,77)]
    return Polygon(neck).buffer(-24,quad_segs=5).buffer(24,quad_segs=5)

def gardens():
    result=[]
    for x,y,u,v,name in PARKS:
        g=scale(Point(x,y).buffer(1,quad_segs=12),xfact=u,yfact=v,origin=(x,y))
        result.append((name,g))
    return result

def airways():
    return [dict(name=name,height=h,path=curve(points,True,spacing=22))
            for name,h,points in AIR]

def hub_sites(roads,air):
    # Move a forecourt along its real frontage or choose the opposite side
    # if it would occupy a junction. Keep the chosen direction in all exports.
    street=[LineString(s['path']) for s in roads]
    hubs=[]
    for key,name,index,knot,side,h in HUBS:
        base=street[index]
        t=base.project(Point(ROADS[index][3][knot]))
        avoid=unary_union([s.buffer(12) for i,s in enumerate(street) if i!=index]+
                          [LineString(a['path']).buffer(32) for a in air if a['height']<h+28])
        for shift,sign in ((d,s) for d in (0,-16,16,-32,32,-48,48,-74,74,-98,98,-124,124)
                           for s in (side,-side)):
            if not (28<t+shift<base.length-28):
                continue
            anchor,yaw=frame(base,t+shift,sign)
            lot=rect(offset(anchor,yaw,34),yaw,54,51)
            if avoid.intersects(lot) or base.intersects(lot):
                continue
            city=offset(anchor,yaw,46)
            curb=offset(anchor,yaw,18)
            hubs.append(dict(id=key,name=name,road=roads[index]['name'],yaw=yaw,
                             entrance=anchor,centre=city,stop=curb,roof=h,
                             berth=offset(city,yaw,3),door=offset(city,yaw,-16)))
            break
        else:
            raise ValueError('No free street frontage for '+key)
    return hubs

def park_outline(p):
    return [[round(x,2),round(y,2)] for x,y in p.exterior.coords[:-1]]

def district(x,y):
    return min(QUARTERS,key=lambda p: (x-p[2])**2+(y-p[3])**2)[0]

def age(x):
    # A continuous envelope with overlap, rather than a wall of towers at a
    # postcode boundary. The fringe begins during the approach.
    t=max(0,min(1,(x+70)/2150))
    return t*t*(3-2*t)

def architecture(rng,x,y,limit):
    k=age(x)
    level=max(0,min(1,k+rng.uniform(-.115,.115)))
    neighbourhood=district(x,y)
    styles=('gable','sawtooth') if level<.13 else (
            ('sawtooth','courtyard','solar') if level<.34 else (
            ('solar','terrace','conservatory') if level<.57 else (
            ('terrace','fin','lantern') if level<.8 else
            ('spire','sail','lantern','fin'))))
    kind=rng.choice(styles)
    if neighbourhood in ('canopy','water') and rng.random()<.43:
        kind=rng.choice(('terrace','conservatory'))
    weight=.55+.45*max(0,1-abs(y)/950)
    height=(6.7+rng.random()*4+weight*(k**1.7)*rng.uniform(32,245))
    if kind=='spire': height*=1.36
    if kind in ('sawtooth','gable'): height=min(height,14)
    if kind in ('courtyard','solar'): height=min(height,32)
    if kind=='conservatory': height=min(height,68)
    # Keep full roof fins, plant and rooftop access clear of the nearest route.
    h=round(max(6,min(limit,height))/3.4)*3.4
    return kind,round(h,2),neighbourhood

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

def frontages(roads,air,hubs,parks):
    rng=random.Random(SEED)
    ground=boundary().buffer(-12)
    reserve=unary_union(
        [LineString(r['path']).buffer(10.5 if r['kind']=='avenue' else 8) for r in roads]+
        [rect(offset(h['entrance'],h['yaw'],32),h['yaw'],68,58) for h in hubs]+
        [poly.buffer(3) for _,poly in parks])
    buildable=ground.difference(reserve)
    prepare(buildable)
    ceilings=[(LineString(a['path']).buffer(29),a['height']-24) for a in air]
    lots=Lots()
    output=[]
    for r in roads:
        way=LineString(r['path'])
        for sign in (-1,1):
            t=rng.uniform(13,27)
            while t<way.length-12:
                p,yaw=frame(way,t,sign)
                style=age(p[0])
                span=rng.uniform(15,28)+style*12
                deep=rng.uniform(15,25)+style*10
                setback=(14.1 if r['kind']=='avenue' else 11.4)+rng.uniform(.25,4)
                q=offset(p,yaw,setback+deep/2)
                whole=rect(q,yaw,deep+3,span+3)
                if not buildable.contains(whole) or not lots.empty(whole):
                    t+=7
                    continue
                limit=min((v for area,v in ceilings if area.intersects(whole)),default=331)
                kind,height,ward=architecture(rng,*q,limit)
                # Long courts get two entrances in the public podium. Reserve
                # a level strip to the kerb for every occupied frontage.
                lots.use(whole)
                output.append(dict(id='M%04d'%(len(output)+1),ward=ward,
                                   at=q,yaw=yaw,depth=round(deep,2),width=round(span,2),
                                   height=height,style=kind,variant=rng.randrange(8),
                                   door=offset(q,yaw,-deep/2),kerb=p))
                t+=span+rng.uniform(3.5,10.5)
    return output

def layout():
    roads=lines()
    air=airways()
    hubs=hub_sites(roads,air)
    parks=gardens()
    plots=frontages(roads,air,hubs,parks)
    # The city file deliberately has no deployable absolute transform.
    access=[(round(JOIN[1]-y,3),round(x-JOIN[0],3)) for x,y in ACCESS]
    return dict(schema=1,units='local metres, X towards core, Y right, Z up',
                envelope=[WIDTH,DEPTH],outline=park_outline(boundary()),
                approach=curve(access,False,spacing=8),quarters=QUARTERS,
                roads=roads,air=air,hubs=hubs,buildings=plots,
                parks=[dict(name=name,outline=park_outline(p)) for name,p in parks])

if __name__=='__main__':
    ART.mkdir(parents=True,exist_ok=True)
    data=layout()
    TARGET.write_text(json.dumps(data,separators=(',',':'),ensure_ascii=False)+'\n',encoding='utf8')
    print(TARGET.name,len(data['buildings']),'street plots,',
          round(sum(x['length'] for x in data['roads'])/1000,2),'km of centreline')
