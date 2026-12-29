"""Platform Zero. Original editable Q01 booth in centimetres, +X inward.

The sole collision source is the runtime's explicit query boxes. All YZ
inlays face towards the front, with their outward normal along -X.
"""
from math import sin,cos,tau,pi,radians


def ring(m,x,y,z,r,gauge,dye,n=36):
    for i in range(n):
        def pt(k):
            a=tau*k/n
            return (x,y+r*cos(a),z+r*sin(a))
        m.tube(pt(i),pt(i+1),gauge,dye,7)


def path(m,points,r,dye):
    for a,b in zip(points,points[1:]):m.tube(a,b,r,dye,7)


def shell(f):
    m=f.Mesh()
    # Narrow zinc-lined walls. Sand-coloured batten edges mark the exit.
    for s in (-1,1):
        m.box((212.,106.*s,229.),(424.,12.,458.),'enclosure')
        m.box((8.,91.*s,115.),(16.,18.,230.),'graphite')
        m.box((-.6,90.*s,117.),(2.,12.,225.),'brass')
        m.box((-1.9,89.*s,123.),(.85,3.2,171.),'honeyline')
        for band in [12.,205.,377.]:
            m.box((213.,100.*s,band),(412.,2.1,9.),'copper')
            m.box((213.,112.2*s,band),(412.,1.31,6.),'joint')
        for j in range(12):
            x=22.+34.6*j
            m.slab((x,99.*s,115.),(24.,4.,155.),1.9,'felt',3)
            m.box((x,112.6*s,224.),(3.77,1.5,434.),'graphite')
            if j%2==0:
                m.box((x,97.*s,152.),(4.2,.77,71.),'lamp')
        # Glow strips close to the floor, no raised step at the mouth.
        m.box((182.,79.*s,.95),(344.,4.,1.1),'amber')
        for j in range(6):
            x=52.+51.*j
            m.box((x,64.*s,.82),(27.,5.,.85),'brass',17*s)
    m.box((419.,0.,229.),(10.,200.,458.),'felt')
    m.box((212.,0.,453.),(424.,200.,10.),'graphite')
    m.box((8.,0.,339.),(16.,200.,218.),'enclosure')
    # Outer dark pocket receives the shutter behind this hood. Keep the
    # fixed sun/ribbon crest in front of the turning dials when raised.
    m.box((-11.5,0.,342.),(5.,201.,232.),'graphite')
    for k in range(15):
        m.box((-14.31,(k-7)*12.9,343.),(1.6,2.,204.),'enclosure')
    m.tube((-15.,0.,324.),(-16.,0.,324.),58.,'felt',40)
    for r,g,c in [(53.,2.77,'brass'),(47.,1.2,'honeyline'),(29.,3.35,'pearl')]:
        ring(m,-16.,0.,324.,r,g,c)
    for s in [-1,1]:
        path(m,[(-16.,s*7.,320.),(-16.,s*27.,341.),(-16.,s*45.,340.)],2.15,'brass')
        m.box((-13.,87.*s,342.),(4.,5.,222.),'brass')
        m.box((409.,s*88.,138.),(8.,11.,262.),'brass')
    for k in range(9):
        m.box((408.,(k-4)*17.,209.),(6.,3.,51.+k*3.),'joint')
    for z in (218.,224.):
        m.box((-3.,0.,z),(6.,169.,3.),'honeyline')
    return m


def shutter(f):
    m=f.Mesh()
    m.box((5.,0.,113.),(12.,164.,226.),'joint')
    for j in range(17):
        m.slab((-1.31,0.,7.+12.95*j),(1.33,159.,10.42),.57,'graphite')
    m.slab((-2.,0,119.),(3.3,156.,62.),1.43,'enclosure')
    for z in (9.,86.,152.,211.):
        m.box((-3.,0.,z),(2.12,161.,2.18),'brass')
    for j in (-49.,0.,49.):
        ring(m,-4.,j,119.,20.,1.18,'brass')
        path(m,[(-5.,j-5.,145.),(-5.,j,139.),(-5.,j+5.,145.)],1.57,'honeyline')
    for s in (-1,1):
        for j in range(5):
            m.box((-3.1,s*(7.6+11.6*j),47.),(1.92,5.18,21.),'ochre',0)
        for k in range(6):
            m.tube((-3.,s*76.,19.+k*38.),(-4.8,s*76.,19.+k*38.),1.81,'rim',6)
    return m


def dial(f,k):
    m=f.Mesh()
    m.tube((1.3,0.,0.),(-3.4,0.,0.),18.44,'felt',28,17.94)
    ring(m,-3.3,0.,0.,17.81,.63,'rim')
    # A positive UE roll brings each successive cluster to the fixed arrow.
    for j in range(3):
        for i in range(j+1):
            t=-j*tau/3+(i-.5*j)*.248
            y,z=14.41*sin(t),14.41*cos(t)
            m.tube((-3.,y,z),(-4.1,y,z),1.42,'honeyline',9)
    x=-4.3
    if k==0:
        ring(m,x,0.,0.,8.53,.96,'amber',22)
        for j in range(8):
            t=tau*j/8
            m.tube((x,0,0),(x,10.4*cos(t),10.4*sin(t)),.73,'brass',6)
        m.tube((-3.,0.,0.),(-5.,0.,0.),2.6,'amber',12)
    elif k==1:
        loop=[]
        for j in range(29):
            a=j*tau/28.
            y=9.*sin(a)**3
            z=.59*(13.*cos(a)-5.*cos(2*a)-2.*cos(3*a)-cos(4*a))+1.
            loop.append((x,y,z))
        path(m,loop,1.41,'ruby')
        path(m,[(x,-6,1),(x,-2,1),(x,0,4),(x,1,-1),(x,3,1),(x,5,1)],.53,'pearl')
    else:
        for s in [-1,1]:
            path(m,[(x,0.,8.),(x,s*4.,7.2),(x,s*5.7,4.),(x,s*6.,-3.),(x,s*8.5,-5.),
                    (x,0.,-5.)],1.23,'chime')
        m.tube((-3.6,0.,-7.4),(-5.,0.,-7.4),2.21,'chime',10)
        ring(m,x,0.,9.,1.78,.78,'chime',12)
    return m

def deck(f):
    m=f.Mesh()
    m.slab((0.,0.,51.),(61.,189.,102.),6.5,'enclosure')
    m.slab((0.,0.,103.),(62.,190.,6.),2.42,'brass')
    for s in (-1,1):
        m.slab((-30.7,49.*s,52.),(3.,86.,85.),1.22,'graphite')
        for z in [24.,52.,80.]:
            m.slab((-32.7,49.*s,z),(1.9,79.,22.),.9,'felt')
            m.slab((-34.8,49.*s,z),(3.2,35.,5.),1.47,'brass')
            m.box((-36.56,49.*s,z),(.4,17.,3.32),'ivory')
    m.slab((5.,0.,137.),(32.,138.,62.),6.82,'joint')
    m.slab((-11.,0.,138.),(2.7,131.,55.),1.22,'graphite')
    for j in range(5):
        m.slab((-21.,-15.+7.51*j,109.),(11.,5.9,5.),1.7,'lamp' if j==2 else 'ceramic')
    for s in (-1,1):
        m.tube((-11.8,s*54.,139.),(-19.,s*54.,139.),6.62,'brass',17,6.)
        m.tube((-19.,s*54.,139.),(-19.84,s*54.,139.),3.69,'honeyline',14)
        ring(m,-12.7,s*26.,139.,19.7,1.4,'rim',26)
        path(m,[(-15.,s*26.,124.),(-15.,s*15.,118.),(-15.,0.,118.)],.78,'copper')
        m.box((-14.,s*15.,118.),(6.,4.32,5.13),'alloy')
    return m


def reel(f):
    m=f.Mesh()
    m.tube((3.,0.,0.),(-1.,0.,0.),15.41,'enclosure',30)
    for i in range(6):
        angle=tau*i/6
        m.tube((-2.,0.,0.),(-2.,15.2*cos(angle),15.2*sin(angle)),1.31,'brass',7)
    ring(m,-2.,0.,0.,15.54,1.32,'brass',28)
    m.tube((1.,0.,0.),(-3.6,0.,0.),5.2,'rim',15)
    m.tube((-3.48,0.,0.),(-4.38,0.,0.),2.32,'honeyline',10)
    return m


def fold(f):
    m=f.Mesh()
    # Ridge, beak and swept wings. Both sides of each paper fold are visible.
    m.loft([f.ring(f.circle(a,b,8),z,x,0) for z,x,a,b in
            [(-4.,3.,6.,.6),(0.,0.,13.,3.),(3.,0.,6.,1.)]],'ivory')
    path(m,[(-6.,0.,1.),(-10.5,0.,7.35),(-14.73,0.,6.68)],1.88,'pearl')
    m.tube((-14.,0.,6.7),(-19.,0.,5.86),2.12,'brass',6,.33)
    for s in (-1,1):
        m.tube((-11.86,1.25*s,7.21),(-11.86,2.13*s,7.21),.48,'felt',7)
        for pts,col in (
            ([(-6.,0.,2.),(6.,s*19.,12.),(4.,s*8.,2.)],'ivory'),
            ([(6.,s*19.,12.),(14.,s*9.,4.),(4.,s*8.,2.)],'pearl'),
            ([(-6.,0.,2.),(4.,s*8.,2.),(12.,0.,.37)],'ceramic'),
            ([(3.,0.,0.),(17.,s*5.,4.),(14.,0.,0.)],'ivory')):
            m.face(pts,col)
            m.face(list(reversed(pts)),col)
        path(m,[(-5.8,0.,2.),(6.,s*19.,12.),(14.,s*9.,4.)],.3,'honeyline')
    return m


def make(f):
    f.PAINT.update(enclosure='435663',brass='d29b50',honeyline='ffd778',felt='1c3039',
                   ruby='ff8187',amber='ffb14d',chime='69ece0')
    f.GLOW.update(honeyline=.57,chime=.32,ruby=.24,amber=.29)
    models={'Vault':shell(f),'Shutter':shutter(f),'Deck':deck(f),
            'Spindle':reel(f),'Fold':fold(f)}
    for i,k in enumerate(('Wheel','Heart','Bell')):models[k]=dial(f,i)
    for m in models.values():m.points=[(.01*x,.01*y,.01*z) for x,y,z in m.points]
    return models

