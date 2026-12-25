"""Clock Garden pedestrian gallery for the separate #108 geometry bake.

All positions are local metres in the original M02 frame. The tower, road,
halo, lamps and air corridors retain their own owners. The existing Unreal
character walks the connected surfaces. No moving platform or jump script.
"""
from math import asin, atan2, ceil, cos, degrees, hypot, pi, radians, sin, sqrt, tau
from typing import NamedTuple
from shapely import LineString, Point
from forms import Parts, add, mul, norm
from finish import ribbon, crown
from wards import ART
from clock_garden import (CENTRE, LAPS, TOP, RISE, SWEEP, APRON, SKY_Z,
                          RING_RADIUS, RING_WIDTH, TAXI_CRUISE)

# The shoulder on the final crescent is wider than the road. The new
# opening and the waiting bollard are wholly outside the traffic lanes.
ENTRY=37.7
RADIUS=44.05
HALF=1.60
BEND=12.
TURN=radians(37.5)
EXIT=TURN+asin(BEND/(BEND+RADIUS))
TURNS=3.+(pi-EXIT)/tau
LOOPS=ceil(TURNS*192)
DECK=366.25
GARDENS=(180,339,495)
COLOURS=('aqua','blossom','jade','lilac')
CHANNELS=('skybeam','iris','lagoon','reef')
INNER=RING_RADIUS-RING_WIDTH/2
MOUTH=INNER*sin(tau/240)
RADIAL=sqrt((RADIUS+BEND)**2-BEND**2)


def fade(x):
    v=max(0.,min(1.,x))
    return v*v*(3.-2.*v)


def radial(r,a,z):
    return CENTRE[0]+r*cos(a),CENTRE[1]+r*sin(a),z


class Row(NamedTuple):
    p:tuple
    n:tuple
    lo:float
    hi:float
    stage:int

    def at(self,side=0.,up=0.,along=0.):
        x,y,z=self.p
        nx,ny=self.n
        return x+nx*side+ny*along,y+ny*side-nx*along,z+up

    def edge(self,s,over=0.,up=0.):
        return self.at((self.hi if s>0 else self.lo)+over*s,up)

    def yaw(self):
        return degrees(atan2(-self.n[0],self.n[1]))


def gallery():
    # Continuous clockwise ramp with three genuinely flat resting areas.
    # The rail bows inward to make each garden, keeping the outer curve
    # within the #108 reserved 46 m cylinder below the aerial crossing.
    raw=[]
    distance=0.
    for i in range(LOOPS+1):
        phase=TURNS*i/LOOPS
        angle=pi-phase*tau
        t=min(1.,phase/.19)
        radius=ENTRY+(RADIUS-ENTRY)*fade(t)
        dr=(RADIUS-ENTRY)*6.*t*(1.-t)/(.19*tau)
        d=norm((dr*cos(angle)+radius*sin(angle),dr*sin(angle)-radius*cos(angle),0.))
        p=radial(radius,angle,0.)
        if i:
            step=hypot(p[0]-raw[-1][0][0],p[1]-raw[-1][0][1])
            near=min(abs(i-.5-q) for q in GARDENS)
            weight=fade((near-4.5)/5.)*fade(min(i-.5,LOOPS-i+.5)/9.)
            distance+=step*weight
        raw.append((p,(-d[1],d[0]),distance))
    for i,(p,n,run) in enumerate(raw):
        depth=6.3*fade((13.-min(abs(i-q) for q in GARDENS))/8.)
        z=TOP+(DECK-TOP)*run/distance
        yield Row((*p[:2],z),n,-HALF-depth,HALF,sum(i>=q for q in GARDENS))

    # A tangent turn off the last lap becomes a radial suspension bridge.
    # The centre of the bend lies one radius beyond the circular path.
    pivot=radial(RADIUS+BEND,EXIT,DECK)
    for i in range(1,25):
        t=i/24.
        a=EXIT+pi+t*(pi/2-(EXIT-TURN))
        n=(-cos(a),-sin(a))
        p=(pivot[0]+BEND*cos(a),pivot[1]+BEND*sin(a),DECK)
        h=HALF+1.55*fade(t)
        yield Row(p,n,-h,h,3)
    count=ceil((INNER+.12-RADIAL)/1.24)
    for i in range(1,count+1):
        yield bridge(RADIAL+(INNER+.12-RADIAL)*i/count)


def bridge(r):
    t=max(0.,min(1.,(r-RADIAL)/(193.-RADIAL)))
    # Short easements at both ends. The roadway of the landing stays flat.
    k=.08
    grade=t*t/(2*k) if t<k else (1.-k)-(1.-t)**2/(2*k) if t>1.-k else t-k/2
    z=DECK+(SKY_Z+.009-DECK)*grade/(1.-k)
    h=3.15+(MOUTH-3.15)*fade((r-168.)/26.)
    return Row(radial(r,TURN,z),(-sin(TURN),cos(TURN)),-h,h,3)


def turnout(white,trim,last):
    # Match the nonlinear mapping at the very last #108 road section.
    u=lambda r:4.+(r-30.3-4.)/8.5
    a,b=u(ENTRY-HALF),u(ENTRY+HALF)
    for low,high in ((-5.,a),(b,5.)):
        white.face([last(low),last(high),last(high,1.32),last(low,1.32)],'titanium')
        trim.tube(last(low,1.34),last(high,1.34),.075,'honey',8)
    for x in (a,b):
        white.tube(last(x),last(x,1.35),.10,'satin',10)
    # One conspicuous soft-edged bollard. Two clear pedestrian openings.
    middle=u(ENTRY)
    white.tube(last(middle),last(middle,1.01),.115,'midnight',16,.085)
    trim.tube(last(middle,.71),last(middle,.92),.116,'honey',16)
    trim.tube(last(middle,1.),last(middle,1.06),.09,'snow',16,.06)


def inner_rail(mesh,centre,outer,inner,height,colour):
    # Preserve the existing 240-sided halo except for exactly two panels
    # 36 to 39 degrees. Close both cut ends against the incoming handrails.
    z=centre[2]
    profile=lambda r,h:[radial(r,tau*i/240,z+h) for i in range(26,265)]
    a,b=profile(outer,-height/2),profile(outer,height/2)
    c,d=profile(inner,-height/2),profile(inner,height/2)
    for lo,hi in ((a,b),(d,c),(b,d),(c,a)):
        mesh.band(lo,hi,colour,close=False)
    mesh.face([a[0],b[0],d[0],c[0]],colour)
    mesh.face([c[-1],d[-1],b[-1],a[-1]],colour)


def panel(mesh,a,b,s,u,v,w,x,colour):
    # Extruded longitudinal strip, one at each edge. Wind the faces
    # consistently for collision against either side of the parapet.
    p=[a.edge(s,u,v),b.edge(s,u,v),b.edge(s,w,x),a.edge(s,w,x)]
    mesh.face(p if s>0 else list(reversed(p)),colour)


def deck(parts,rows):
    stone,glass,trim,paint=(parts[k] for k in ('Structure','Glass','Detail','Marking'))
    for i,(a,b) in enumerate(zip(rows,rows[1:])):
        hue=COLOURS[a.stage]
        stone.face([a.edge(-1),b.edge(-1),b.edge(1),a.edge(1)],'bluefog' if i%9 else 'rail')
        stone.face([a.edge(1,0,-.46),b.edge(1,0,-.46),
                    b.edge(-1,0,-.46),a.edge(-1,0,-.46)],'porcelain')
        for s in (-1,1):
            panel(stone,a,b,s,0,0,0,-.46,'satin')
            panel(stone,a,b,s,-.16,0,-.16,.29,'porcelain')
            panel(stone,a,b,s,0,.29,0,0,'porcelain')
            panel(stone,a,b,s,-.16,.29,0,.29,'satin')
            # Glazed windbreak with a broad top rail and a thin LED edge.
            panel(glass,a,b,s,-.106,.285,-.106,1.184,'cold')
            panel(glass,a,b,s,-.064,1.184,-.064,.285,'reef')
            panel(stone,a,b,s,-.16,1.18,-.16,1.29,'satin')
            panel(stone,a,b,s,0,1.29,0,1.18,'midnight')
            panel(stone,a,b,s,-.16,1.29,0,1.29,'enamel')
            panel(stone,a,b,s,0,1.18,-.16,1.18,'satin')
            panel(trim,a,b,s,-.163,1.192,-.163,1.245,hue)
            panel(trim,a,b,s,.009,1.257,.009,1.203,'snow')
            panel(trim,a,b,s,.014,-.06,.014,-.28,hue)
            panel(trim,a,b,s,.011,-.31,.011,-.423,CHANNELS[a.stage])
            panel(paint,a,b,s,-.34,.012,-.27,.012,'daylamp')
            if i%3==0:
                stone.tube(a.edge(s,-.085,.28),a.edge(s,-.085,1.183),.061,'satin',8)
        if i%12 in (0,2):
            # Arrowheads lie on the actual slope of the deck.
            paint.face([a.at(-.29,.014),b.at(0,.014),a.at(.29,.014)],'snow')
            paint.face([a.at(-.18,.018),b.at(0,.018),a.at(.18,.018)],hue)

def fixtures(parts,lights,rows,reduced):
    solid=parts['Structure']
    trim=parts['Detail']
    spacing=14 if reduced else 11
    for i in range(5,len(rows)-5,spacing):
        a=rows[i]
        if min(abs(i-k) for k in GARDENS)<8:
            continue
        # Keep all brackets on the high side of the parapet and the
        # protected lens at least 3 m above the actual walking surface.
        sides=(1,-1) if i>LOOPS+24 else (1,)
        for s in sides:
            p=a.edge(s,-.08,1.24)
            q=a.edge(s,-.08,3.18)
            e=a.edge(s,-1.26,3.18)
            solid.tube(p,q,.069,'satin',8,.055)
            solid.tube(q,e,.105,'midnight',8,.091)
            trim.tube(a.edge(s,-.24,3.104),a.edge(s,-1.23,3.104),.055,'daylamp',8)
            trim.tube(a.edge(s,-.08,2.74),a.edge(s,-.08,2.98),.072,COLOURS[a.stage],8)
            lights.add(a.edge(s,-.88,3.04),'street','cloud_walk','snow')
    # Rooftop entry fins mark the gap at both car and child height.
    for s in (-1,1):
        a=rows[0]
        shaft=a.edge(s,-.07,.1)
        solid.tube(shaft,a.edge(s,-.07,4.38),.123,'satin',12,.08)
        trim.tube(a.edge(s,-.07,1.47),a.edge(s,-.07,4.18),.133,'aqua',12,.10)
        for j in range(3):
            t=2.23+.52*j
            for m in (-1,1):
                trim.tube(a.at((HALF-.07)*s+m*.25,t,-.16),
                          a.at((HALF-.07)*s,t+.21,-.16),.059,'snow',8)


def supports(parts,rows,reduced):
    # Forks carry each turn back to the original spire. The existing
    # 254 m and 301 m collars take the side branches at those levels.
    shell=parts['Structure']
    trim=parts['Detail']
    for i in range(42,LOOPS-4,18):
        a=rows[i]
        z=a.p[2]
        x,y,_=a.p
        angle=atan2(y-CENTRE[1],x-CENTRE[0])
        anchor=radial(13.,angle,z-6.8)
        if 253.3<z<261.9:
            anchor=radial(41.8,angle,253.66)
        if 300.3<z<308.9:
            anchor=radial(29.8,angle,300.66)
        branch=a.at(-.8,-1.45)
        shell.tube(anchor,branch,.43,'porcelain',10,.295)
        shell.tube(a.edge(-1,0,-.38),a.edge(1,0,-.38),.239,'satin',9)
        for s in (-1,1):
            b=rows[i+3*s]
            shell.tube(branch,b.edge(1,-.3,-.4),.19,'titanium',8,.13)
        if not reduced:
            trim.tube(add(anchor,(0,0,-.36)),add(branch,(0,0,-.23)),.056,COLOURS[a.stage],6)

    # Two sets of tapered pylons flank the bridge. Keep the middle of the
    # crossing open to the hero, including a charged jump and high camera.
    for side in (-1,1):
        for r in (RADIAL,199.):
            a=bridge(r)
            shoe=a.edge(side,1.16,.58)
            shell.tube(a.edge(side,-.13,-.34),shoe,.259,'titanium',10,.186)
            shell.tube(a.edge(side,-.13,-.34),a.edge(side,1.16,-.34),.18,'satin',10)
            shell.tube(a.edge(side,1.16,-.34),shoe,.162,'satin',9)
            trim.tube(a.edge(side,1.16,.54),a.edge(side,1.16,.69),.182,'honey',12)
        for r,height in ((73.,23.5),(165.,20.)):
            foot=bridge(r)
            a=foot.edge(side,1.16,height)
            for direction in (-1,1):
                p=bridge(r+direction*4.1).edge(side,.16,-.23)
                shell.tube(p,a,.47,'porcelain',12,.235)
                trim.tube(add(p,mul((*foot.n,0),side*.45)),
                          add(a,mul((*foot.n,0),side*.22)),.052,'aqua',7)
            shell.tube(foot.edge(side,1.16,height-.51),
                       foot.edge(side,1.16,height+1.2),.36,'midnight',10,.17)
            trim.tube(foot.edge(side,1.16,height+.48),
                      foot.edge(side,1.16,height+1.2),.26,'snow',10,.18)
        for lo,hi,y0,y1,dip in ((RADIAL,73.,.58,23.5,1.4),
                               (73.,165.,23.5,20.,13.5),
                               (165.,199.,20.,.58,2.1)):
            cable=[]
            count=ceil((hi-lo)/1.04)
            for i in range(count+1):
                t=i/count
                p=bridge(lo+t*(hi-lo))
                h=y0+(y1-y0)*t-dip*4.*t*(1.-t)
                point=p.edge(side,1.16,h)
                cable.append(point)
                if i%6==0 and i and i<count-2:
                    shell.tube(p.edge(side,.08,-.3),point,.059,'titanium',7)
                    trim.tube(p.edge(side,.09,-.04),p.edge(side,.19,.77),.07,'lilac',7)
            ribbon(shell,cable,.147,'porcelain',9)
            if not reduced:
                ribbon(trim,[add(v,(0.,0.,.136)) for v in cable],.061,'skybeam',7)
    for r in range(57,200,6):
        a=bridge(r)
        shell.tube(a.edge(-1,.65,-.45),a.edge(1,.65,-.45),.23,'satin',9)
        trim.tube(a.edge(-1,.42,-.64),a.edge(1,.42,-.64),.063,'aqua',7)


def shelters(parts,lights,rows,reduced):
    shell=parts['Structure']
    trim=parts['Detail']
    for j,i in enumerate(GARDENS):
        a=rows[i]
        hue=COLOURS[j+1]
        yaw=a.yaw()
        # A sheltered side bay about 12 m long. The main climbing line
        # stays at least as wide as it is between bays.
        for f in (-4.22,4.22):
            for v in (-6.18,-2.26):
                shell.tube(a.at(v,0,f),a.at(v,3.74,f),.112,'satin',12,.08)
                trim.tube(a.at(v,1.22,f),a.at(v,1.91,f),.12,hue,12)
        for side in (-1,1):
            r=-4.22+side*1.96
            shell.box(a.at(r,3.76),(9.52,.18,.24),'satin',yaw)
            trim.box(a.at(r,3.621),(9.31,.128,.05),'daylamp',yaw)
        # Segmented, double-curved folded canopy with a central skylight.
        for u,v in ((-6.59,-4.6),(-4.6,-3.86),(-3.86,-1.92)):
            top=parts['Glass'] if u==-4.6 else shell
            def edge(x,y):
                return a.at(x,3.885+.51*(1.-((x+4.22)/2.42)**2)+.18*(y/4.68)**2,y)
            for k in range(10):
                f=-4.68+k*.936
                g=f+.936
                upper=[edge(u,f),edge(u,g),edge(v,g),edge(v,f)]
                if top is shell:
                    lower=[add(point,(0.,0.,-.105)) for point in upper]
                    top.face(upper,'porcelain')
                    top.face(list(reversed(lower)),'enamel')
                    for ix in range(4):
                        if ix==1 and k!=9 or ix==3 and k!=0:
                            continue
                        nx=(ix+1)%4
                        top.face([lower[ix],lower[nx],upper[nx],upper[ix]],'satin')
                else:
                    top.face(upper,'reef')
                if k%2==0:
                    trim.tube(edge(u,f),edge(v,f),.045,'satin',7)
        for f in (-4.6,4.6):
            trim.tube(a.at(-6.46,3.87,f),a.at(-2.02,3.87,f),.078,hue,8)
        lights.add(a.at(-4.18,3.57),'street','cloud_rest','butter')
        # Three resting gardens with different silhouettes and countable
        # gate symbols. Planting is on the inside, away from the city view.
        for s in (-1,1):
            for p in range(1 if reduced else 2):
                f=s*(3.02-p*1.29)
                shell.tube(a.at(-6.46,0,f),a.at(-6.46,.67,f),.56,'porcelain',12,.61)
                trim.tube(a.at(-6.46,.63,f),a.at(-6.46,.71,f),.576,'juniper',12)
                crown(trim,a.at(-6.46,.689,f),.61+.12*((j+p)%3),('petal','tea','spring')[j],p+j)
            # Raised stripe at the bench ends helps distinguish the seat.
            shell.box(a.at(-5.47,.23,s*1.19),(.19,.59,.46),'titanium',yaw)
            trim.box(a.at(-5.47,.476,s*1.19),(.22,.62,.065),hue,yaw)
        for v in (-5.72,-5.54,-5.36,-5.18):
            shell.box(a.at(v,.486),(2.51,.154,.095),'oak',yaw)
        for h in (.65,.83):
            shell.box(a.at(-5.82,h),(2.48,.095,.16),'timber',yaw)
        for q in range(j+1):
            m=(q-j*.5)*.48
            trim.tube(a.at(-2.08,3.76,m),a.at(-2.08,4.53,m),.08,hue,9)
            trim.tube(a.at(-2.08,4.52,m),a.at(-2.08,4.7,m),.107,'snow',9)

def build(city,lights,reduced):
    """Run only as part of a newly requested #108 bake with stable data."""
    if (CENTRE!=(1943.,90.) or TOP!=225.5 or LAPS!=22 or RISE!=10.25 or
        SWEEP!=112 or APRON!=28 or SKY_Z!=381. or INNER!=202. or TAXI_CRUISE!=438.):
        raise ValueError('Reconcile changed Clock Garden geometry before opening a guard')
    rows=list(gallery())
    # The city bake already protects the main cylinder and landing pads.
    # Protect the new radial span from higher ambient traffic and columns.
    corridor=LineString([p.p[:2] for p in rows[LOOPS:]])
    for h in city['hubs']:
        for key in ('stop','berth','centre'):
            if corridor.distance(Point(h[key][:2]))<26.:
                raise ValueError('Protected station column '+h['id'])
    if any(air['height']>352. for air in city['air']) or any(b['height']>332. for b in city['buildings']):
        raise ValueError('Reconcile upper clearance with the current city plan')
    parts=Parts()
    deck(parts,rows)
    fixtures(parts,lights,rows,reduced)
    supports(parts,rows,reduced)
    shelters(parts,lights,rows,reduced)
    signs(parts,rows)
    marks=[0,*GARDENS,LOOPS,len(rows)-1]
    names=['Spiral turnout','Orchard','Tea terrace','Fern house','East crossing','Clock Garden']
    guide={
        'schema':1,'units':'local metres','entry':'pedestrian',
        'centres':[[round(v,4) for v in r.p] for r in rows],
        'marks':[dict(name=name,index=i) for name,i in zip(names,marks)],
        'road':False,'landing':False,'teleport':False}
    return parts,guide

# Drawn digits and short directional arrows are readable without relying
# on colour. Each side gives the height still to climb or descend.
LINES=(((2,1),(8,1)),((8,1),(8,5)),((8,5),(8,9)),((2,9),(8,9)),
       ((2,5),(2,9)),((2,1),(2,5)),((2,5),(8,5)))
DIGITS=('012345','12','01643','01623','5612','05623','056234','012','0123456','012356')
UNIT=(((1,9),(1,3),(4,3),(5,4),(6,3),(9,3),(9,9)),((5,4),(5,9)))
UP=(((1,5),(5,1),(9,5)),((5,1),(5,9)))


def signs(parts,rows):
    shell,trim=parts['Structure'],parts['Detail']
    for i in (0,*GARDENS,LOOPS,len(rows)-14):
        a=rows[i]
        # Move a panel into the inner recess on the three flat side bays.
        if i in GARDENS:
            u=-3.73
            z=2.78
            for f in (-.81,.81):
                shell.tube(a.at(u+f,3.22),a.at(u+f,3.92),.042,'titanium',8)
        else:
            u=0.
            z=4.13 if i==0 else 3.81
            for side in (-1,1):
                r=a.edge(side,-.085,1.29)
                q=a.edge(side,-.085,z)
                shell.tube(r,q,.087,'satin',10,.074)
                shell.tube(q,a.at(side*1.18,z),.087,'satin',10)
        shell.box(a.at(u,z),(.142,2.53,.757),'midnight',a.yaw())
        trim.box(a.at(u,z+.397),(.149,2.56,.065),'aqua',a.yaw())
        trim.box(a.at(u,z-.397),(.149,2.56,.065),'daylamp',a.yaw())
        for direction in (1,-1):
            vertical=(SKY_Z-a.p[2]) if direction==1 else (a.p[2]-TOP)
            value=str(max(0,round(vertical)))
            logo=ART['ring'] if direction==1 else ART['wheel']
            arrow=[[(x,y if direction==1 else 10-y) for x,y in path] for path in UP]
            symbols=[logo,arrow]+[[LINES[int(k)] for k in DIGITS[int(d)]] for d in value]+[UNIT]
            for j,shape in enumerate(symbols):
                shift=(j-(len(symbols)-1)/2)*.388
                hue='jade' if j==0 else 'honey' if j==1 else 'snow'
                for path in shape:
                    for (x,y),(xx,yy) in zip(path,path[1:]):
                        def point(h,v):
                            return a.at(u+direction*(shift+(h-5.)*.039),
                                        z+(5.-v)*.048,-direction*.098)
                        trim.tube(point(x,y),point(xx,yy),.022,hue,7)

