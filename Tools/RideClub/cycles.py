"""Ride Club R01. Original metric art. +X runs along the street, +Y is the axle.

Local dimensions are in centimetres. The game supplies frame, bar, crank, pedal
and axle transforms. Only make() converts the finished parts into metres.
"""
from math import cos,sin,tau,pi


def path(m,points,r,c,n=10):
    for a,b in zip(points,points[1:]):
        m.tube(a,b,r,c,n)


def band(m,f,rings,dye,n=40):
    # Closed radial profile revolved around the Y axle.
    loops=[[(r*cos(tau*i/n),y,-r*sin(tau*i/n)) for i in range(n)] for r,y in rings]
    for a,b in zip(loops,loops[1:]+loops[:1]):
        m.band(a,b,dye)


def strip(m,f,o,inner,mid,w,dye):
    a,b=mid-w/2,mid+w/2
    band(m,f,[(o,a),(o,b),(inner,b),(inner,a)],dye)


def wheel(f,r,w,dye,spokes,rough=False):
    m=f.Mesh()
    bead=r-w*1.65
    skin=r-(.52 if rough else 0.)
    band(m,f,[(skin-.62*w,-.95*w),(skin-.19*w,-.77*w),(skin,-.34*w),
              (skin,.34*w),(skin-.19*w,.77*w),(skin-.62*w,.95*w),
              (bead,w),(bead,-w)],'rubberride')
    strip(m,f,bead+.1,bead-.92,0,1.5*w,'carbon')
    for s in (-1,1):
        strip(m,f,bead+.61,bead-.19,s*w,.19,dye)
        strip(m,f,bead-.1,bead-.85,s*w*.76,.17,'alloy')
    for i in range(spokes):
        a=tau*i/spokes
        sign=1 if i%2 else -1
        top=a+sign*.23
        m.tube((1.7*cos(top),sign*w*.64,1.7*sin(top)),((bead-.36)*cos(a),0,(bead-.36)*sin(a)),
               (.55 if r<14 else .18),'rim' if i%3 else 'slate',6)
    m.tube((0,-w-1.,0),(0,w+1.,0),2.3,'joint',14)
    m.tube((0,-w-1.2,0),(0,w+1.2,0),1.3,dye,12)
    if r>14:
        strip(m,f,8.2,6.3,-w-1.5,.33,'alloy')
        for i in range(7):
            a=tau*i/7
            m.tube((0,-w-1.48,0),(6.81*cos(a),-w-1.48,6.81*sin(a)),.44,'rim',6)
        # A single spoke reflector makes slow rotation readable.
        for y in (-.73,.73):
            m.tube((bead-8.,y,0),(bead-1.9,y,0),.67,'apex',8)
    if rough:
        for i in range(54):
            a=tau*i/54
            m.tube(((skin-.1)*cos(a),-w*.68,(skin-.1)*sin(a)),
                   ((skin-.1)*cos(a+.021),w*.68,(skin-.1)*sin(a+.021)),.61,'asphalt',6)
    return m


def board(f):
    m=f.Mesh()
    # Cross sections of a pressed maple deck with upturned nose and tail.
    profiles=[(-42,3,13.4),(-40,8,12.5),(-36,11,10),(-30,12,8.4),
              (-17,11.6,8.2),(0,11.4,8.2),(17,11.6,8.2),(30,12,8.4),
              (36,11,10),(40,8,12.5),(42,3,13.4)]
    for (x,w,z),(xx,ww,zz) in zip(profiles,profiles[1:]):
        for i in range(6):
            lo=-1+i/3
            hi=lo+1/3
            def at(a,b,c,t,h):return (a,t*b,c+.65*t*t-h)
            top=[at(x,w,z,lo,0),at(xx,ww,zz,lo,0),at(xx,ww,zz,hi,0),at(x,w,z,hi,0)]
            m.face(top,'rubberride' if i in (1,2,3,4) else 'blueride')
            m.face([(a,b,c-1.34) for a,b,c in top[::-1]],'lagoon' if i%3 else 'ice')
        for sign in (-1,1):
            p=[(x,w*sign,z+.65),(xx,ww*sign,zz+.65),(xx,ww*sign,zz-.69),(x,w*sign,z-.69)]
            m.face(p if sign==1 else p[::-1],'oak')
    for x,w,z in (profiles[0],profiles[-1]):
        for i in range(6):
            a,b=-1+i/3,-1+(i+1)/3
            p=[(x,w*a,z+.65*a*a),(x,w*a,z+.65*a*a-1.34),
               (x,w*b,z+.65*b*b-1.34),(x,w*b,z+.65*b*b)]
            m.face(p if x>0 else p[::-1],'apex')
    for side in (-1,1):
        for x in (24.8,30.1):
            for y in (-3.1,3.1):
                m.tube((x*side,y,7.7),(x*side,y,8.61),.45,'rim',8)
        for i in range(3):
            m.box((side*(1.8+i*2.45),0,8.36),(.78,12,.18),'apex' if i==0 else 'seaglass',21*side)
    return m


def truck(f):
    m=f.Mesh()
    m.slab((0,0,3.12),(9,8,1.12),1.1,'alloy')
    m.tube((0,-10.2,0),(0,10.2,0),.94,'joint',12)
    m.tube((1.6,0,2.96),(0,0,0),1.86,'rim',10)
    m.tube((-2.4,0,2.3),(-1.,0,-.43),1.4,'apex',10)
    return m


def roller(f):
    m=f.Mesh()
    band(m,f,[(3.12,-1.94),(3.4,-1.46),(3.4,1.46),(3.12,1.94),
              (1.23,1.94),(1.23,-1.94)],'apex',20)
    m.tube((0,-2.,0),(0,2.,0),1.25,'joint',12)
    for s in (-1,1):
        m.tube((1.56,1.96*s,0),(2.91,1.96*s,0),.26,'ivory',7)
    return m


def scooter(f):
    m=f.Mesh()
    m.slab((0,0,8.1),(61.,16.,3.15),4.4,'plumride')
    m.slab((0,0,10.),(58.,14.75,1.),3.75,'rubberride')
    for i in range(-4,5):
        m.box((i*5.,0.,10.53),(.6,12.,.16),'lilacride' if i==-4 else 'joint',13)
    for y in (-6.,6.):
        m.tube((-28,y,8.1),(-40,y,10),1.49,'plumride')
        m.tube((-29,y,7.2),(28,y,7.2),.53,'mint',8)
    path(m,[(-31,0,11),(-35,0,21.1),(-44,0,21.55),(-48,0,18.)],1.51,'joint')
    m.tube((-44,0,21.55),(-48,0,18.),1.68,'tail',8)
    m.tube((24,0,7.6),(38,0,33.),3.26,'plumride',12)
    m.tube((40,0,25),(38,0,39),3.56,'lilacride',14)
    return m

def bicycle(f,trail):
    m=f.Mesh()
    dye='pinebike' if trail else 'flareride'
    trim='seaglass' if trail else 'apex'
    a,r,seat,h,base=(56.,33.5,-20.,85.,36.) if trail else (49.,26.5,-19.,73.,31.)
    crank=(-5,0,base)
    saddle=(seat,0,h)
    collar=(seat+5,0,h-18.)
    neck=(a-6.,0.,68. if trail else 58.)
    m.tube(crank,saddle,1.74,'rim',12)
    m.tube(crank,collar,2.32,dye,14)
    m.tube(collar,neck,1.92,dye,12)
    m.tube(crank,neck,2.87 if trail else 2.31,dye,12)
    m.tube((a-4.,0,neck[2]-7.),(a-8.,0,neck[2]+7.),3.06,'carbon',12)
    m.tube((a-5.,0,neck[2]-3.),(a-7.,0,neck[2]+4.),3.4,trim,12)
    for side in (-1,1):
        axle=(-a,6.1*side,r)
        m.tube(axle,(-5.,4.*side,base),1.43,dye)
        m.tube(axle,(seat+5.,2.5*side,h-18.),1.22,'carbon')
        m.tube((-5.,4.*side,base),(neck[0],2.*side,neck[2]),.61,trim,7)
    m.tube((-5,-8,base),(-5,8,base),3.85,'graphite',12)
    for sign in (-1,1):
        path(m,[(-a,8.6,r+sign*3.2),(-5.,8.6,base+sign*8.)],.44,'rubberride',7)
    m.tube((-a,7.6,r),(-a,8.6,r),3.61,'joint',16)
    m.slab((seat-2.,0,h-2.7),(18.,14.4,4.4),5.,'carbon')
    m.slab((seat+6.,0,h-2.),(14.8,7.,3.6),2.9,'carbon')
    m.slab((seat-4.,0,h-.43),(12.9,12.65,.81),4.,trim)
    m.slab((seat-11.,0,h-3.),(1.,7.1,1.5),.4,'tail')
    if trail:
        for z in (0.,1.):
            m.tube((-12+z*6,0,57+z*7),(3+z*6,0,47+z*7),1.2,'joint')
        m.tube((-9,0,60.5),(6,0,50.5),2.76,'rim')
        for i in range(5):
            t=i*.155
            m.tube((-8+15*t,0,60-10*t),(-6.8+15*t,0,59.2-10*t),3.11,'apex')
    else:
        for sign in (-1,1):
            m.tube((-a,7*sign,r),(-a,13.7*sign,r),1.54,'slate',10)
    return m


def fork(f,i):
    m=f.Mesh()
    r,gx,gy,z,dye,trim=[(10,-11,21,107,'plumride','lilacride'),
                         (26.5,-14,25,96,'flareride','apex'),
                         (33.5,-19,29,105,'pinebike','seaglass')][i]
    crown=26. if i==0 else 59. if i==1 else 72.
    for side in (-1,1):
        y=(4.3 if i==0 else 5.6)*side
        m.tube((0.,y,r),(-5.,y,crown-3.),1.77,'joint' if i==2 else dye)
        if i==2:
            m.tube((0.,y,r),(-3.,y,crown-17.),2.47,'apex')
            m.tube((-3.,y,crown-17.),(-5.,y,crown-3.),1.92,'alloy')
    m.tube((-5.,-6.,crown-3.),(-5.,6.,crown-3.),2.,dye)
    if i==0:
        path(m,[(-5.,0.,crown-3.),(0,0,crown),(-4.,0,50.),(gx,0,z)],1.99,dye)
        m.tube((-4,0,50.),(gx,0,z),1.54,'alloy')
        m.tube((-4,0,50.),(-4.6,0,54.3),2.8,'carbon')
    else:
        path(m,[(-5.,0.,crown-3.),(-10.,0,crown+15.),(gx,0,z-7.)],2.05,'graphite')
    for side in (-1,1):
        start=z-7 if i else z
        bar=[(gx,0,start),(gx,side*8,start),(gx,side*(gy-7),z),(gx,side*(gy+6),z)]
        path(m,bar,1.32,'rim')
        m.tube((gx,side*(gy-6),z),(gx,side*(gy+6),z),1.89,'rubberride',12)
        for edge in (-6,6):
            m.tube((gx,side*(gy+edge),z),(gx,side*(gy+edge+.81),z),2.18,trim,10)
        m.tube((gx,side*(gy-7.2),z),(gx+3.4,side*gy,z-1.3),.69,'joint',8)
    if i==1:m.tube((gx,-15.,z-3.4),(gx,15.,z-3.4),1.01,'flareride')
    at=z-8 if i else z-5
    m.slab((gx+2.,0,at),(5.,8.,5.),1.86,'graphite')
    m.slab((gx+4.6,0,at),(1.,6.,3.7),.48,'ice')
    return m


def crank(f):
    m=f.Mesh()
    m.tube((0,-10.,0),(0,10.,0),2.4,'rim',14)
    strip(m,f,8.6,6.8,8.6,1.2,'joint')
    for j in range(5):
        a=tau*j/5
        m.tube((0,8.6,0),(7.8*cos(a),8.6,7.8*sin(a)),.82,'alloy',8)
    for s in (-1,1):
        m.tube((0,s*10.,0),(-s*15.5,s*10.,0),1.49,'rim',10)
        m.tube((-s*15.5,s*10.,0),(-s*15.5,s*15.,0),1.03,'joint')
    return m


def pedal(f):
    m=f.Mesh()
    m.slab((0,0,0),(10.35,9.5,1.33),1.37,'carbon')
    for j in range(-2,3):m.box((j*1.92,0,.67),(.77,8.,.42),'joint')
    for s in (-1,1):m.slab((s*5.,0,0),(.53,6.2,.85),.26,'apex')
    return m


def make(f):
    f.PAINT.update(blueride='2265d1',rubberride='18202b',apex='ffbc40',seaglass='9af6d7',
                   flareride='ed5823',pinebike='20806a',plumride='733aa9',lilacride='dfbcfd')
    f.GLOW.update(apex=.105,seaglass=.145)
    parts={'Deck':board(f),'Truck':truck(f),'Roller':roller(f),'Step':scooter(f),
           'Stem':fork(f,0),'Disk':wheel(f,10,1.6,'lilacride',7),
           'Jump':bicycle(f,False),'ShortFork':fork(f,1),'Rim':wheel(f,26.5,2.53,'apex',18),
           'Trail':bicycle(f,True),'LongFork':fork(f,2),'Tyre':wheel(f,33.5,3.,'seaglass',22,True),
           'Crank':crank(f),'Pedal':pedal(f)}
    for mesh in parts.values():mesh.points=[(.01*x,.01*y,.01*z) for x,y,z in mesh.points]
    return parts
