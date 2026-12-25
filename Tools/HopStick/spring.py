"""P01 pogo. Centimetres, +X forward, twin 24 cm treads.

The ferrule touches the world. The spring lives from z=2 to the sliding
collar at 6..14 cm. The frame, pegs and grips move as one unit from it.
"""
from math import cos,sin,pi,tau


def path(m,points,r,dye):
    for a,b in zip(points,points[1:]):m.tube(a,b,r,dye,10)


def toe(f):
    m=f.Mesh()
    m.loft([f.ring(f.circle(r,r,16),z) for z,r in
            [(0.,2.46),(.52,3.21),(1.68,3.56),(2.13,3.21)]],'grip')
    m.tube((0,0,1.63),(0,0,2.36),3.14,'limehop',16)
    m.tube((0,0,2.21),(0,0,17.3),1.34,'rim',12)
    for j in range(11):
        a=tau*j/11
        m.tube((2.87*cos(a),2.87*sin(a),.37),(3.38*cos(a),3.38*sin(a),1.49),.26,'joint',6)
    return m


def spring(f):
    m=f.Mesh()
    n=72
    # Continuous three-and-a-half turn helix. Circumference follows the
    # piston, while axial pitch changes with the actual preload.
    sections=[]
    for i in range(n+1):
        t=i/n
        a=t*tau*3.5
        sections.append([((2.42+.52*cos(b))*cos(a),(2.42+.52*cos(b))*sin(a),
                          .41+11.23*t+.52*sin(b)) for b in (j*tau/8 for j in range(8))])
    m.loft([list(reversed(section)) for section in sections],'apricot')
    for z in (.32,11.69):m.hoop((0.,0.,z),3.,1.53,.6,'brasshop',18)
    return m


def frame(f):
    m=f.Mesh()
    m.tube((0,0,0),(0,0,16.),3.17,'azurehop',16,2.4)
    for z in [1.52,12.5]:m.tube((0,0,z),(0,0,z+1.1),3.19 if z<2 else 2.82,'ivory',14)
    path(m,[(0,0,12.),(2.72,0,33.),(5.62,0,67.),(6.,0.,99.)],1.74,'rim')
    m.tube((2.02,0.,27.),(5.85,0.,70.),2.58,'azurehop',16,2.32)
    for j in range(5):
        z=41.+4.22*j
        m.tube((3.32+j*.33,0,z),(3.49+j*.33,0,z+1.17),2.68,'limehop' if j%2==0 else 'ivory',14)
    m.tube((5.82,0.,77.),(6.,0.,97.),2.83,'grip',14)
    m.tube((6.,-25.8,99.),(6.,25.8,99.),1.74,'azurehop',14)
    m.slab((6.,0.,99.),(7.6,13.41,8.15),2.34,'apricot')
    m.tube((9.6,0.,99.),(10.37,0.,99.),2.44,'limehop',10)
    m.tube((10.38,0.,99.),(10.62,0.,99.),1.19,'ivory',8)
    for sign in (-1,1):
        y=sign*12.
        # Boot ankle at x -11, z +8 relative to the tread.
        path(m,[(0,0,3.),(-3.,sign*6.,-2.),(-11.,y,-2.)],1.42,'joint')
        m.slab((-5.,y,-1.61),(25.,12.18,2.51),3.67,'azurehop')
        m.slab((-5.,y,-.53),(23.81,11.4,.84),3.31,'grip')
        for k in range(6):m.slab((-14.5+3.63*k,y,-.01),(.87,9.71,.25),.39,'joint')
        m.slab((-4.,y+sign*6.05,-1.3),(16.,.37,.84),.16,'limehop')
        m.tube((6.,sign*8.35,99.),(6.,sign*24.43,99.),2.06,'grip',14)
        for k in [8.36,24.41]:
            m.tube((6.,sign*k,99.),(6.,sign*(k+.74),99.),2.43,'apricot',14)
        for j in range(9):
            d=9.54+1.66*j
            m.tube((6.,sign*d,99.),(6.,sign*(d+.65),99.),2.16,'joint',14)
        m.tube((6.,sign*25.6,99.),(6.,sign*26.37,99.),1.74,'limehop',12)
    return m


def stream(f):
    m=f.Mesh()
    m.tube((1.,-.86,0.),(1.,.86,0.),2.6,'brasshop',12)
    m.loft([f.ring(f.rounded(d,1.11,.3),z,x,0.) for x,z,d in
            [(-14.82,-18.11,1.),(-12.,-16.,5.42),(-8.,-12.,4.1),(-4.,-7.,3.39),(.7,0.,2.96)]],
           ('citronhop','apricot','citronhop','ivory'))
    m.tube((-10.36,0.,-14.02),(-7.,0.,-9.01),.78,'ivory',6)
    return m


def make(f):
    f.PAINT.update(azurehop='0577c6',grip='172c3a',apricot='ff6d36',limehop='8bfab0',
                   brasshop='d2a146',citronhop='ffcb42')
    f.GLOW.update(limehop=.14,citronhop=.11)
    kit={'Toe':toe(f),'Helix':spring(f),'Frame':frame(f),'Stream':stream(f)}
    for m in kit.values():m.points=[(.01*x,.01*y,.01*z) for x,y,z in m.points]
    return kit

