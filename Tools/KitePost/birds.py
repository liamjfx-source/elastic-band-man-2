"""K01. An enamel postal swift, hinged fan wings, mailbox and Starling kite.
Source dimensions in centimetres. The bird faces local -X towards the door.
"""
from math import cos,sin,tau,pi

PAINT={'shell':'fffae3','beak':'ffc627','night':'0d2544','band':'084bb1',
       'pulse':'80edff','zip':'ff6976','wing':'11a8d7','gilt':'eaa333','thread':'fdfa9c'}
GLOW={'pulse':.46,'zip':.29,'thread':.18}


def bead(f,m,p,r,c,n=18,slices=10):
    m.loft([f.ring(f.circle(r[0]*cos(a),r[1]*cos(a),n),p[2]+r[2]*sin(a),p[0],p[1])
           for a in [(-.495+.99*i/slices)*pi for i in range(slices+1)]],c)


def swift(f):
    m=f.Mesh()
    bead(f,m,(1,0,-.85),(16.,11.63,10.6),'shell',22,12)
    bead(f,m,(-6.7,0,4.81),(11.5,12.1,10.27),'band',20,12)
    bead(f,m,(-11.1,0,4.25),(8.08,11.89,8.73),'night',24,12)
    for s in (-1,1):
        y=s*5.59
        bead(f,m,(-18.04,y,5.2),(1.24,1.33,3.16),'pulse',12,7)
        m.tube((-5.,s*9.,4.9),(-5.,s*12.69,4.9),3.67,'gilt',16)
        m.tube((-5.,s*12.64,4.9),(-5.,s*13.45,4.9),2.52,'night',16)
        m.tube((-5.,s*13.44,4.9),(-5.,s*13.65,4.9),1.78,'pulse',16)
        m.tube((8.,s*4.38,4.81),(23.,s*7.31,11.21),3.33,'band',9,.44)
        m.tube((10.,s*5.86,4.76),(22.,s*8.37,10.88),1.01,'gilt',8,.14)
        m.tube((1.3,s*4.,-10.),(.18,s*4.2,-13.2),1.07,'night',8)
        m.slab((-1.65,s*4.,-13.7),(6.3,3.17,1.26),1.13,'gilt')
    m.tube((-16.7,0,1.23),(-24.,0,-.15),3.05,'beak',6,.37)
    m.tube((-8.11,0,13.91),(-2.73,0,19.61),1.91,'beak',9,.41)
    m.tube((-5.58,0,13.84),(3.11,0,17.92),1.51,'shell',9,.54)
    m.slab((6.,0,9.41),(7.5,10.41,1.7),.65,'night')
    for i in range(3):
        m.slab((3.91+2.1*i,0,10.37),(.87,7.51,.46),.39,'pulse')
    m.hoop((2.,0,-9.67),5.21,4.15,.6,'pulse',24)
    return m


def wing(f,s):
    m=f.Mesh()
    m.tube((0.,-1.52,0.),(0.,1.52,0.),3.13,'gilt',14)
    m.tube((0.,s*1.2,0.),(1.37,s*11.3,3.86),2.61,'night',12,1.42)
    for k in range(5):
        # Long leading edge and five overlapping, tapered mechanical feathers.
        dx=-6.+3.61*k
        length=26.1-2.33*k
        path=[(dx*.17,1.,0.,1.91),(dx*.73,8.,3.,2.94),(dx+4.,length*.78,4.21,2.31),
              (dx+8.41,length,3.71,.47)]
        def panel(x,y,z,w):
            pts=[(x-w,s*y,z-.63),(x-w,s*y,z+.43),(x+w,s*y,z+.43),(x+w,s*y,z-.63)]
            return pts if s>0 else pts[::-1]
        m.loft([panel(x,y,z-k*.38,w) for x,y,z,w in path],('shell','wing','band','wing','gilt')[k])
        a,b=path[-2:]
        m.tube((a[0],s*a[1],a[2]+.51-k*.38),(b[0],s*b[1],b[2]+.45-k*.38),.37,'pulse',6,.18)
    return m


def box(f):
    m=f.Mesh()
    m.slab((0,0,1.03),(34.,50.,2.06),5.5,'plateK')
    m.slab((0,0,11.),(31.,47.,19.),4.61,'band')
    m.slab((0,0,19.06),(33.,49.,4.21),5.32,'shell')
    m.slab((0,0,21.21),(26.,42.,1.12),4.36,'night')
    m.hoop((0,0,21.89),9.72,8.56,.63,'pulse',24)
    m.slab((-15.58,0,12.69),(1.57,37.,7.11),.64,'beak')
    m.slab((-16.49,0,12.72),(.71,34.,4.61),.31,'night',2)
    m.slab((-16.87,0,10.61),(.61,32.,.56),.24,'pulse',2)
    for side in (-1,1):
        m.tube((-15.86,side*16.,6.06),(-16.,0,3.5),.38,'pulse',6)
    for i in range(3):
        m.tube((-15.61,-11.+i*3.43,17.12),(-16.45,-11.+i*3.43,17.12),.97,
               ('zip','thread','pulse')[i],10)
    return m


def kite(f):
    m=f.Mesh()
    nodes=[(0,0,31.),(0,22.,6.),(0,0,-35.),(0,-22.,6.)]
    centre=(-6.,0,3.)
    for i,a in enumerate(nodes):
        b=nodes[(i+1)%4]
        m.face([a,b,centre],('thread','gilt','beak','shell')[i])
        m.face([b,a,(1.,0,3.)],'gilt')
        m.tube(a,b,.64,'beak',7)
        m.tube(a,centre,.38,'night',7)
    for s in (-1,1):
        m.tube((-4.,s*9.,10.),(-8.,0,-1.),.71,'band',8)
    bead(f,m,(-7.,0,1.),(1.55,2.26,2.26),'pulse',12,7)
    tip=nodes[2]
    for n in range(7):
        t=(2.*sin(n*.8),5.*sin(n*1.36),-40.-n*5.)
        m.tube(tip,t,.35,'thread',6)
        if n%2==0:
            for s in (-1,1):
                m.tube(t,(t[0],t[1]+s*4.3,t[2]+1.3),.33,'zip' if n%4 else 'wing',5,1.76)
        tip=t
    return m


PAINT['plateK']='446183'


def satchel(f):
    m=f.Mesh()
    m.slab((0.,0.,0.),(9.3,29.,24.),3.45,'night')
    m.slab((-1.53,0.,.28),(8.1,28.41,21.81),3.01,'band')
    m.slab((-5.51,0.,-.52),(2.31,22.09,14.73),.97,'shell')
    for s in (-1,1):
        m.tube((-6.92,10.5*s,6.14),(-6.97,0.,-2.1),.53,'wing',7)
        m.tube((-6.79,10.16*s,-7.46),(-6.82,3.16*s,.14),.38,'gilt',7)
        m.slab((-5.1,s*12.4,.39),(2.03,2.21,19.94),.61,'gilt')
        m.tube((3.27,s*9.42,-8.1),(7.71,s*10.71,9.41),1.34,'night',8)
        m.tube((2.86,s*9.61,9.23),(7.68,s*10.82,9.44),1.13,'wing',8)
    m.tube((-7.,0.,-1.22),(-7.89,0.,-1.22),2.11,'zip',12)
    m.tube((-7.89,0.,-1.22),(-8.12,0.,-1.22),.83,'thread',10)
    return m


def make(f):
    out={'Bird':swift(f),'Left':wing(f,-1),'Right':wing(f,1),'Box':box(f),'Starling':kite(f),'Satchel':satchel(f)}
    for m in out.values():
        m.points=[(x*.01,y*.01,z*.01) for x,y,z in m.points]
    return out
