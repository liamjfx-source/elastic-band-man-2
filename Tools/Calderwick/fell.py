"""Crown Fell. A connected crater, cooling lava beds and a rim inspection path.

The same radial cells that produce visible glowing rock describe the heat
volumes. No damage is broadcast to the whole mountain or the underground city.
"""
from math import radians,degrees,hypot,sin,cos,tau,pi,atan2
from random import Random
from forms import Mesh, Parts, debris
from wards import CONE

X,Y,R=CONE
BOWL=245.
RIM=278.
WELLS=(2.64,3.58,1.19)
def clamp(t):return min(1.,max(0.,t))
def ease(t):
    t=clamp(t)
    return t*t*(3-2*t)

def angle(r,b):
    return b+.123*sin((r-57)*.46/17.)+.019*sin(r/12.+b)

def bank(r):
    return 1.-clamp((r-67)/(R-67))

def grade(r):
    if r<44:return BOWL
    if r<67:return BOWL+(RIM-BOWL)*ease((r-44)/23)
    t=bank(r)
    return RIM*(.59*t**1.24+.41*t**2.08)

def level(r,a):
    if r<=44:return BOWL
    if r>=R:return -.03
    s=ease((r-44)/23)*ease((R-r)/95)
    # Creases become deeper on the flanks. Keep a surveyed upper bound so
    # the maintenance trestle can cross them without cutting through rock.
    ripple=3.*sin(a*9.+r/53)+2.*cos(a*19.+r/28)+sin(a*39.-r/19)+.55*cos(87*a+r/4.)
    depth=sin(min(1.,bank(r))*pi)
    ribs=7.*sin(5*a+r/111)+2.6*cos(34*a-r/37)+1.4*sin(90*a+r/10.)
    return grade(r)+s*(ripple+depth*ribs)-.03*(1.-s)

def pos(r,a,z=None):
    return (X+r*cos(a),Y+r*sin(a),level(r,a) if z is None else z)

def lava():
    beds=[dict(at=[X,Y,BOWL],radius=43.98)]
    for i,a in enumerate(WELLS):
        for d in range(44,378-8*i,2):
            p=pos(d,angle(d,a))
            beds.append(dict(at=[round(x,3) for x in p],radius=round(5.55-2.65*d/R,2)))
    return beds

def crater():
    return [X,Y,BOWL+3.]

def causeway(t):
    # More than two circuits. A broad constant margin clears every ridge,
    # leaving the narrowest part of the climb below a normal walkable grade.
    r=R-331*t
    a=pi+tau*2.35*t
    z=grade(r)+(.18+ease((R-r)/76)*19.)*ease(t/.024)+.015
    return pos(r,a,z),a

def rim():
    return list(causeway(1.)[0])

def rock(parts):
    # Every section has explicit points at both edges of each lava river.
    # Intervals are sorted around a cut where no river crosses zero.
    m=parts['Rock']
    flow=parts['Lava']
    rng=Random(479)
    n=44
    prev=None
    for j in range(179):
        r=44+j if j<=23 else 67+(R-67)*(j-23)/155
        knots=[0.]
        for a in sorted(WELLS):
            middle=angle(r,a)
            half=(5.55-2.65*r/R)/r
            knots.extend([middle-half,middle,middle+half])
        knots.append(tau)
        profile=[];paints=[]
        for k,(left,right) in enumerate(zip(knots,knots[1:])):
            count=(n if k in (0,3,6) else n*2 if k==9 else 2)
            for step in range(count):
                a=left+(right-left)*step/count
                v=pos(r,a)
                profile.append(v)
                if k%3 in (1,2) and r<378-8*WELLS.index(sorted(WELLS)[k//3]):
                    col='ember' if (k%3==1)==(step==1) else 'lava'
                    paints.append((flow,'core' if rng.random()<.06 else col))
                else:
                    col=('soot','clinker','basalt','pumice') if r<120 else ('basalt','ash','pumice','clinker')
                    paints.append((m,col[int(2.3+sin(a*7+r*.01)+rng.uniform(-.65,.65))%4]))
        if prev:
            for i,(mat,col) in enumerate(paints):
                k=(i+1)%len(profile)
                mat.face([prev[i],profile[i],profile[k],prev[k]],col)
        else:
            for i,p in enumerate(profile):
                q=profile[(i+1)%len(profile)]
                flow.face([(X,Y,BOWL),p,q],rng.choice(('lava','lava','ember')))
        prev=profile
    # Chipped basalt scenery is embedded, away from the trestle's feet.
    for i in range(425):
        r=rng.uniform(88,380);a=rng.uniform(0,tau)
        if min(abs(atan2(sin(a-angle(r,q)),cos(a-angle(r,q))))*r for q in WELLS)<12:continue
        root=pos(r,a)
        size=rng.uniform(.64,3.9)
        debris(parts['Detail'],root,(size*.9,size,1.19*size),i+782,('basalt','soot','clinker'))

def trail(parts):
    deck=parts['Structure']
    rail=parts['Structure']
    lights=parts['Detail']
    prev=None
    n=1250
    for i in range(n+1):
        t=i/n
        (x,y,z),a=causeway(t)
        dx,dy=cos(a),sin(a)
        p=(x-2.2*dx,y-2.2*dy,z)
        q=(x+2.2*dx,y+2.2*dy,z)
        if prev:
            u,v=prev
            deck.face([u,v,q,p],'iron')
            for start,end in [(u,p),(q,v)]:
                deck.face([start,end,(*end[:2],end[2]-.27),(*start[:2],start[2]-.27)],'lead')
                if i>4:
                    rail.tube((*start[:2],start[2]+1.08),(*end[:2],end[2]+1.08),.063,'zinc',5)
            deck.face([(*v[:2],v[2]-.27),(*u[:2],u[2]-.27),(*p[:2],p[2]-.27),(*q[:2],q[2]-.27)],'rail')
        if i%3==0 or i==n:
            for j,(sx,sy,sz) in enumerate((p,q)):
                d=hypot(sx-X,sy-Y)
                base=level(d,a)-.52
                rail.tube((sx,sy,base),(sx,sy,sz+1.08),.089,'iron',6)
                if i%12==0:
                    lights.tube((sx,sy,sz+1.08),(sx,sy,sz+1.26),.094,'amber' if j else 'exit',7)
        prev=p,q
    # Summit cap leaves an open viewing area along the centreline.
    (x,y,z),a=causeway(1.)
    for j in (-1,1):
        px=x+1.88*j*cos(a);py=y+1.88*j*sin(a)
        rail.tube((px,py,z-.12),(px,py,z+2.12),.094,'lead',8)
        lights.tube((px,py,z+1.76),(px,py,z+2.13),.102,'alarm',8)
    rail.tube((*prev[0][:2],z+1.08),(*prev[1][:2],z+1.08),.077,'iron',8)

def geometry():
    out=Parts()
    rock(out)
    trail(out)
    yield 'CrownFell',(X,Y,135),out
