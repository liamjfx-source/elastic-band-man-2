"""MX01. Original short-wheelbase electric motocross and fabric markers.
Model in centimetres around the dirt, then return metre meshes to the shared baker.
"""
from math import sin,cos,tau


def path(m,pts,r,c,n=12):
    for a,b in zip(pts,pts[1:]):m.tube(a,b,r,c,n)


def case(f,m,levels,paint):
    m.loft([f.ring(f.rounded(x,y,r),z,c,0.) for z,c,x,y,r in levels],paint)


def machine(f):
    m=f.Mesh()
    # Battery case, cooling fins, motor and two aluminium spars.
    case(f,m,[(27,0,18,15,4),(35,1,37,21,5),(52,4,35,21,5),(65,8,23,16,4)],'graphite')
    for s in (-1.,1.):
        m.tube((0,10*s,39),(0,13.35*s,39),9.55,'joint',20)
        m.tube((0,13*s,39),(0,13.82*s,39),7.18,'rim',16)
        m.tube((0,13.7*s,39),(0,14.1*s,39),4.87,'indigo',14)
        path(m,[(-38,6*s,73),(-17,9*s,57),(-11,10*s,36),(18,11*s,39),(30,8*s,67),(49,3*s,81)],2.42,'alloy')
        path(m,[(-18,9*s,72),(-6,10*s,59),(23,10*s,59),(42,5*s,73)],1.73,'mxcoral')
        for j in range(5):
            m.slab((12,11.*s,48+j*2.3),(13.,3.45,.92),.52,'rim')
        m.slab((-8.,18*s,27.5),(12.,11.7,1.9),1.6,'carbon')
        m.tube((-7.,8.*s,28.),(-7.,18.*s,28.),1.43,'joint')
        for j in range(4):m.box((-12.+j*2.75,18*s,28.66),(.83,10.,.48),'alloy')
    case(f,m,[(54,1,30,18,4),(65,5,52,24,5),(77,11,54,25,6),(82,23,25,15,4)],'mxblue')
    case(f,m,[(64,-21,31,14,5),(72,-31,57,18,4),(76,-31,56,18,5)],'mxcoral')
    case(f,m,[(75,-15,57,18,4),(80,-14,57,20,4),(83,-14,53,19,5)],'carbon')
    for x in range(-35,12,4):m.slab((x,0,83.13),(1.,15.2,.55),.47,'joint')
    # Tapered rear ducktail and flush number panels.
    case(f,m,[(71,-52,39,14,6),(76,-61,48,18,6),(80,-70,38,15,5)],'mxblue')
    m.slab((-84,0,76),(4.,9.7,2.),1.2,'tail')
    for s in (-1,1):
        m.slab((-29.,10.3*s,70.),(22.,1.6,8.4),.65,'creamx')
        m.box((-31.,11.3*s,70.),(8.,.5,4.2),'mxcoral')
        path(m,[(4.,12.3*s,65.),(20.,12.6*s,70.),(29.,11.9*s,77.)],1.35,'creamx')
        path(m,[(7.,12.1*s,62.),(23.,12.45*s,67.)],1.06,'apex')
    m.tube((29,0,74),(53,0,82),3.8,'joint')
    return m


def bars(f):
    m=f.Mesh()
    path(m,[(-10.,0,78.),(-12.,0,93.),(-20.,0,100.),(-22.,0,108.)],2.66,'rim')
    path(m,[(-10.,-6.,79.),(-10.,6.,79.)],2.9,'joint')
    # Open front mudguard behind the bright lamp.
    case(f,m,[(73.,1.,32,13,4),(76.,5.,45,17,5),(78.,9.,37,18,5)],'mxcoral')
    m.slab((-7.,0,90.),(8.,25.,21.),3.4,'mxblue')
    m.slab((-2.6,0,91.),(1.4,20.,12.),.6,'creamx')
    m.slab((-1.71,0,87.),(.73,16.,3.),.33,'ice')
    for s in (-1,1):
        path(m,[(-22.,0.,108.),(-21.,13.*s,106.),(-22.,21.*s,108.),(-22.,34.*s,108.)],1.46,'alloy')
        m.tube((-22.,21.*s,108.),(-22.,33.*s,108.),2.11,'carbon')
        for y in (20.5,32.8):m.tube((-22.,y*s,108.),(-22.,(y+1.18)*s,108.),2.52,'apex')
        path(m,[(-20.,17.*s,107.),(-15.,21.*s,105.),(-14.,32.*s,105.),(-19.,35.*s,107.)],1.63,'mxcoral')
        path(m,[(-22.,17.*s,106.),(-17.,14.*s,94.),(-13.,8.*s,91.)],.48,'carbon',7)
    return m


def link(f,front):
    m=f.Mesh()
    if front:
        m.tube((0,0,0),(0,0,40),1.82,'rim')
        m.tube((0,0,0),(0,0,19),2.75,'apex')
        m.tube((0,0,22.),(0,0,39),2.46,'carbon')
        for j in range(4):m.tube((0,0,23.+j*3.),(0,0,24.+j*3.),2.76,'joint')
    else:
        m.tube((0,0,0),(0,0,40),2.91,'alloy',10,1.83)
        m.tube((0,0,10),(0,0,30),2.58,'mxblue',10,2.11)
    m.tube((0,-2.,40),(0,2.,40),2.55,'joint')
    return m


def banner(f,start):
    m=f.Mesh()
    m.tube((0,0,-3),(0,0,201),2.38,'rim')
    m.tube((0,0,-4),(0,0,52.),9.,'mxcoral' if start else 'mxblue')
    for z in (18,45):m.tube((0,0,z),(0,0,z+4),9.4,'ivory')
    for j in range(8):
        for k in range(3):
            z=190.-16*j
            y=-16.+16*k
            c=('carbon' if (j+k)%2 else 'creamx') if start else (
                'mxblue' if (j-k)%4 else 'mint')
            m.box((2.4,y,z),(1.89,16.,16.),c)
    m.tube((0,0,201),(0,0,205),4.6,'sun')
    return m


def turn(f):
    m=f.Mesh()
    # Chevron appears from behind. A second horizontal shape gives the same
    # direction cue to overhead cameras looking down onto the circuit.
    for y in (-31.,31.):
        m.tube((-4.,y,23.),(-4.,0.,-10.),5.5,'carbon',9)
        m.tube((-7.,y,23.),(-7.,0.,-10.),4.3,'mint',9)
        m.tube((-33.,y,14.),(12.,0.,14.),4.25,'sun',9)
    return m


def make(f,cycles):
    f.PAINT.update(mxblue='1764b4',mxcoral='ff5637',creamx='fff5d3',
                   rubberride='121c27',apex='ffbe4d')
    f.GLOW.update(mxcoral=.12,apex=.18)
    parts={'Machine':machine(f),'Bar':bars(f),'Knobby':cycles.wheel(f,33.,4.15,'mxcoral',24,True),
           'Swingarm':link(f,False),'Stanchion':link(f,True),
           'Flag':banner(f,False),'Start':banner(f,True),'Turn':turn(f)}
    for m in parts.values():m.points=[(x*.01,y*.01,z*.01) for x,y,z in m.points]
    return parts
