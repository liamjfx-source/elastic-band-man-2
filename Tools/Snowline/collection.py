"""Snowline S01. Original paired equipment for the Classic Coil 12-part driver.

Draw in centimetres at the mounted size. Bake the inverse of each legacy
component scale into the source, preserving the latch and the basket contact.
The blade alone uses x across, y up and z forwards, with z=0 at its tail.
"""
from math import pi, tau, sin, cos, sqrt

# sRGB base, finish. Low values are soft goods, high values are metal.
SWATCH={
    'rubber':('101723',.06), 'grip':('1c2639',.12), 'felt':('394261',.04),
    'black':('151b2b',.41), 'navy':('193464',.53), 'frost':('dbf1fb',.62),
    'milk':('fbf7df',.51), 'wave':('0478df',.57), 'deep':('0234a4',.59),
    'sky':('4be5fe',.55), 'spark':('ff3b3b',.6), 'berry':('bb1342',.56),
    'sunrise':('ff9247',.53), 'gold':('ffce26',.47), 'edge':('b3c7db',.95),
    'bolt':('e2ebff',.99), 'plate':('556273',.83), 'twill':('2b3b56',.18)
}

SCALES={'Ski':(1,1,.95),'Binding':(.24,.125,.05),'Shell':(.39,.24,.13),
        'Cuff':(.23,.23,.28),'Buckle':(.045,.255,.025),'Pole':(.022,.022,1.09)}


def stroke(m,points,r,colour,n=8):
    for a,b in zip(points,points[1:]):
        m.tube(a,b,r,colour,n)


def ski(f,sign,col):
    m=f.Mesh()
    main,shadow,rim=col
    # Stainless wrap, separate black running base, wood-coloured thin core,
    # contrasting sidewall and a capped topsheet. The tip rises progressively.
    stations=[(0.,3.55,1.8),(.45,4.9,1.39),(1.5,5.41,1.1),(3.,5.66,.77),
              (7.,5.8,.21),(12.,5.78,.07),(20.,5.72,0.),(38.,5.29,.15),
              (59.,4.89,.35),(81.,4.68,.51),(99.,4.86,.39),(123.,5.37,.12),
              (137.,6.02,0.),(143.,6.27,.03),(148.,6.32,.28),(152.,6.2,.94),
              (156.,5.94,2.),(159.,5.27,3.32),(161.,4.47,4.32),(163.,3.25,5.55),
              (164.35,1.99,6.51),(165.,.63,7.05)]
    def profile(z):
        for a,b in zip(stations,stations[1:]):
            if a[0]<=z<=b[0]:
                t=(z-a[0])/(b[0]-a[0])
                return a[1]+(b[1]-a[1])*t,a[2]+(b[2]-a[2])*t
        raise ValueError('Outside the blade')
    def line(z,w,h,trim,base):
        return [(-w+trim,h+base,z),(w-trim,h+base,z)]
    def skin(low,high,cut1,cut2,paint):
        frames=[]
        for z,w,h in stations:
            frames.append(line(z,w,h,cut1,low)+line(z,w,h,cut2,high)[::-1])
        m.loft(frames,paint)
    skin(-1.82,-1.53,0.,0.,'edge')
    skin(-1.53,-1.31,.03,.05,'rubber')
    skin(-1.31,-.9,.05,.11,'milk')
    skin(-.9,.17,.11,.27,shadow)
    skin(.17,.61,.27,.42,main)
    def band(keys,colour,height=.68,under=False):
        # A graphic is a continuous ribbon conforming to the sidecut.
        # Split at every camber change so curved tips cannot swallow a stripe.
        for (a,x0,x1),(b,y0,y1) in zip(keys,keys[1:]):
            knots=[a]+[k[0] for k in stations if a<k[0]<b]+[b]
            def row(z):
                t=(z-a)/(b-a)
                w,h=profile(z)
                left,right=sorted(((x0+(y0-x0)*t)*sign,(x1+(y1-x1)*t)*sign))
                return [(u*(w-.45),h+height,z) for u in (left,right)]
            for low,high in zip(knots,knots[1:]):
                pair=row(low)+row(high)[::-1]
                m.face(pair if under else pair[::-1],colour)
    band([(1.,-.87,.87),(162.,-.87,.87)],'rubber',-1.85,True)
    band([(14.,-.65,-.49),(33.,-.51,-.24),(127.,.38,.61),(153.,.67,.76)],rim,-1.89,True)
    band([(2.,-.94,.83),(18.,-.77,.94),(50.,.36,.95),(80.,.47,.91),
          (116.,-.82,.71),(139.,-.94,-.33),(155.,-.92,-.76)],shadow)
    band([(5.,-.59,.43),(17.,-.27,.72),(42.,.56,.81),(66.,.72,.73)],'milk',.73)
    band([(4.,-.92,-.81),(24.,-.75,-.3),(41.,-.24,-.18)],rim,.75)
    band([(99.,.61,.67),(129.,-.35,.93),(139.,-.94,.39),(149.,-.90,-.51)],'frost',.74)
    band([(120.,.72,.91),(136.,-.4,.4),(146.,-.82,-.35),(153.,-.73,-.59)],rim,.79)
    for z in (26.,31.,36.,116.,121.):
        band([(z,-.79,-.48),(z+3.,-.24,.05)],'gold',.85)
    # A pair of flying chevrons and a sun form one continuous mountain mark.
    for z,paint in ((146.,'milk'),(150.,'gold')):
        for side in (-1,1):
            band([(z,side*.56,side*.81),(z+4.,side*.002,side*.20)],paint,.89)
    for x in (-.9,.9):
        band([(12.,x-.027,x+.027),(141.,x-.027,x+.027)],'edge',.69)
    for z in (54.,58.,62.,68.,75.,81.,87.,94.,100.,104.,108.):
        w,h=profile(z)
        m.box((0.,h+.77,z),(w*1.21,.2,.24),'black')
    # Model already measures 165 cm. Its original 0.95 length factor is
    # deliberately retained, including the binding datum at 77 cm.
    return m


def binding(f,sign,col):
    m=f.Mesh()
    main,dark,bright=col
    # Origin is four centimetres above the deck. Heel and forefoot have
    # distinct jaws, rails, brakes and a short release lever.
    m.slab((0,0,-2.42),(38.,7.15,1.17),1.15,'black')
    for side in (-1,1):
        y=side*2.88
        m.slab((0,y,-1.88),(35.,.92,.51),.31,'edge',2)
        m.tube((-7,y,-1.65),(-13.,side*6.1,-1.48),.27,'plate')
        m.tube((-13.,side*6.1,-1.48),(-19.,side*6.1,-1.84),.39,'black')
        m.slab((-18.,side*6.1,-1.68),(4.,.93,.74),.4,main)
    for x in [-13.,15.]:
        m.slab((x,0,-1.56),(7.,10.6,1.),1.18,'grip')
        m.slab((x,0,-.92),(5.75,8.9,.34),.9,'edge')
    m.slab((-17.55,0,.67),(6.,8.81,4.2),1.47,dark)
    m.slab((-17.83,0,3.11),(5.33,8.19,1.04),1.45,main)
    for side in (-1,1):
        m.slab((21.26,side*3.21,.15),(6.65,4.18,3.8),1.47,'plate')
        m.slab((20.52,side*3.65,2.39),(5.75,3.48,1.72),1.06,main)
        m.tube((21.,side*3.55,3.24),(21.,side*3.55,3.54),.74,'bolt',10)
        m.tube((-17.,side*4.15,1.48),(-17.,side*4.82,1.48),.82,'bolt',10)
    m.slab((22.46,0,1.8),(6.55,5.36,3.51),1.5,'black')
    m.slab((23.33,0,3.7),(3.41,3.33,.43),.62,'gold')
    for y in (-2.35,2.35):
        m.tube((-17.5,y,2.85),(-22.76,y,6.14),.61,'edge',8)
    m.slab((-23.,0,6.15),(3.03,7.84,1.45),.87,bright)
    for x in (-23.9,-23.,-22.1):
        m.box((x,0,6.89),(.21,6.42,.18),'grip')
    return m


def shell(f,sign,col):
    m=f.Mesh()
    main,dark,bright=col
    # Continuous heel, instep and toe, lofted across the foot.
    cross=[(-18.52,3.61,-2.5,4.25),(-17.87,6.88,-2.78,7.43),
           (-15.76,8.52,-2.86,9.09),(-12.27,9.41,-2.98,10.3),
           (-7.22,9.95,-2.95,10.53),(-2.07,10.29,-2.8,9.2),
           (2.32,10.53,-2.91,7.44),(6.98,10.33,-2.87,5.74),
           (12.17,9.57,-2.81,4.8),(16.4,8.35,-2.66,4.1),
           (18.13,6.17,-2.19,2.93),(19.36,3.57,-1.86,1.71)]
    def frame(x,w,base,top):
        profile=[(-.73,.0),(.73,.0),(.94,.12),(1.,.39),(.93,.61),(.76,.82),
                 (.51,.94),(.25,.99),(0.,1.),(-.25,.99),(-.51,.94),(-.76,.82),
                 (-.93,.61),(-1.,.39),(-.94,.12)]
        return [(x,w*u,base+(top-base)*v) for u,v in profile]
    m.loft([frame(*s) for s in cross],'frost')
    for z,w,d,h,key in [(-3.14,.99,.995,1.76,'rubber'),(-2.04,1.02,1.001,.62,dark),
                         (-1.54,1.01,1.,.44,main)]:
        sections=[]
        for x,width,_,_ in cross:
            r=width*w
            sections.append([(x*d,y,k) for y,k in
                [(-r,z-h*.5),(r,z-h*.5),(r,z+h*.5),(-r,z+h*.5)]])
        m.loft(sections,key)
    for i,x in enumerate((-16.,-13.,-10.,-7.,1.,4.,7.,10.,13.,16.)):
        w=(13.8 if abs(x)>14 else 17.)
        m.slab((x,0,-4.13),(1.9,w,.58),.7,'grip',2)
    for side in (-1,1):
        stroke(m,[(-15.,side*8.95,4.2),(-11.,side*9.75,1.64),(-2.,side*10.62,.5),
                  (4.4,side*10.46,.42),(12.,side*9.47,1.67)],.59,main)
        stroke(m,[(-10.,side*9.37,4.7),(-5.,side*10.09,1.7),(-.44,side*10.34,1.5)],.42,bright)
    for x,w,h in ((1.,10.5,7.93),(8.5,10.24,5.58)):
        strap=[(x,w*cos(t),h*sin(t)) for t in [i*pi/12 for i in range(13)]]
        stroke(m,strap,.83,'black',8)
        stroke(m,[(a,b,c+.47) for a,b,c in strap[1:-1]],.54,main,7)
        m.slab((x,sign*1.39,h+.76),(3.5,5.44,.98),.72,'plate')
        m.slab((x,sign*1.58,h+1.29),(2.99,4.81,.56),.66,'gold')
        for y in (-.34,1.11,2.48):
            m.box((x,y*sign,h+1.57),(1.8,.23,.16),'navy')
    # Contrast toe guard and front marker.
    m.slab((17.1,0,2.54),(3.14,12.26,1.23),1.51,dark)
    m.slab((17.11,0,3.27),(2.18,7.39,.43),.76,bright)
    return m

def cuff(f,sign,col):
    m=f.Mesh()
    main,dark,bright=col
    # A forward lean through the shin, an open boot shaft, double collar
    # and a separate folded tongue. The leg remains visible from above.
    def loop(x,w,d,z,slope=0):
        return [(x+a,b,z-a*slope) for a,b in f.circle(d,w,24)]
    series=[(-.54,8.55,9.31,-10.,0),(-.59,10.15,10.63,-6.3,.04),
            (-.17,10.24,10.31,-2.4,.06),(.33,9.46,9.39,1.35,.067),
            (.68,9.91,9.3,7.3,.085),(1.35,10.21,9.55,10.25,.092),
            (1.49,10.34,9.74,11.33,.118)]
    outside=[loop(*row) for row in series]
    for a,b,tone in zip(outside,outside[1:],('black',dark,main,main,'navy',bright)):
        m.band(a,b,tone)
    mouth=loop(1.54,10.07,9.53,12.91,.12)
    lip=loop(1.41,8.74,8.32,13.67,.12)
    lining=loop(1.3,7.9,7.58,13.25,.12)
    inner=loop(.14,7.19,7.18,-2.1)
    for a,b,key in ((outside[-1],mouth,'grip'),(mouth,lip,'felt'),(lip,lining,'navy'),
                    (lining,inner,'rubber'),(inner,outside[0],'black')):
        m.band(a,b,key)
    # Reinforced heel and quilted tongue in front of the ankle.
    stroke(m,[(-10.3,0,-6.71),(-10.02,0,-2.63),(-9.53,0,5.24),(-8.39,0,10.58)],1.3,'black',9)
    for z in (-3.,-.25,2.5,5.25,8.):
        m.tube((-10.+.09*z,-3.52,z),(-10.+.09*z,3.52,z),.41,'edge',8)
    m.slab((9.49,0,5.24),(3.64,8.31,14.26),1.68,'black')
    m.slab((10.92,0,4.6),(1.95,6.48,13.54),.85,dark)
    for z in (1.,3.,8.73,10.17):
        m.slab((11.93,0,z),(.5,6.,.57),.22,'frost',2)
    for side in (-1,1):
        y=side*9.94
        for size,offset,key in ((2.49,0,'black'),(1.95,.5,'edge'),(1.29,1.02,'gold'),(.66,1.66,'plate')):
            m.tube((-.41,y+side*offset,-4.56),(-.41,y+side*(offset+.68),-4.56),size,key,12)
        stroke(m,[(-4.69,y*.94,9.03),(-.35,y*1.01,3.65),(3.04,y*.974,8.68)],.57,'frost')
        stroke(m,[(-7.19,y*.84,4.75),(-3.,y,1.4),(-1.,y,1.81)],.35,bright)
    # Rear fabric pull loop and snap, visible in the chase camera.
    stroke(m,[(-6.45,sign*1.93,11.13),(-6.46,sign*1.83,15.44),
              (-8.3,0,16.21),(-8.47,-sign*2.08,12.05)],.78,'twill')
    m.tube((-8.52,0,13.95),(-8.71,0,13.95),.65,'gold')
    return m


def buckle(f,sign,col):
    # This complete arm turns as a single piece around the existing animated
    # catch pivot. Keep its depth small enough to show the open/closed poses.
    m=f.Mesh()
    main,dark,bright=col
    for side in (-1,1):
        m.slab((.2,side*9.76,0),(4.36,4.83,2.13),.94,'plate')
        m.tube((.36,side*8.96,0),(.36,side*12.43,0),1.27,'edge',12)
        m.tube((.36,side*12.22,0),(.36,side*12.72,0),.89,'black',8)
        stroke(m,[(1.23,side*10.23,0),(3.6,side*7.53,0),(3.92,side*2.38,0)],.92,dark)
        stroke(m,[(1.29,side*10.31,.46),(3.76,side*7.44,.46),(4.02,side*2.39,.46)],.46,bright)
    m.slab((3.81,0,0),(2.52,9.83,3.41),1.12,main)
    m.slab((5.21,.63*sign,.12),(1.32,6.11,2.62),.55,'gold')
    for y in (-1.,.11,1.22,2.33):
        m.tube((5.92,y*sign,-.57),(5.92,y*sign,.91),.16,'black',6)
    return m


def pole(f,sign,col):
    m=f.Mesh()
    main,dark,bright=col
    # +49.5 is the grip centre, +54.5 the cap, -54.5 the planting point.
    m.tube((0,0,-51.),(0,0,43.),.61,'plate',12,1.01)
    m.tube((0,0,-33.),(0,0,27.),.78,main,12,1.03)
    for z in (-30.,-28.7,5.1,7.2,9.3,23.,25.):
        m.tube((0,0,z),(0,0,z+.97),1.06,'milk' if z<15. else 'gold',12)
    for side in (-1,1):
        stroke(m,[(.01,side*.94,12.),(.23,side*.95,18.),(.52,side*.81,21.)],.18,bright,6)
    m.tube((0,0,-54.5),(0,0,-51.47),.16,'bolt',10,.58)
    m.tube((0,0,-51.47),(0,0,-48.91),.6,'black',10,.91)
    # Stagger the two open-spoke baskets so they nest in the carry pose.
    z=-46.3+sign*1.83
    m.hoop((0,0,z),4.42,3.67,.61,'black',22)
    m.hoop((0,0,z+.16),4.51,4.14,.3,bright,22)
    m.tube((0,0,z-1.),(0,0,z+1.15),1.19,dark,10)
    for i in range(6):
        a=tau*i/6.
        m.tube((.93*cos(a),.93*sin(a),z+.38),(4.*cos(a),4.*sin(a),z),.33,'grip',6)
    rings=[(40.,1.03),(41.4,1.7),(42.54,2.09),(43.71,1.51),(46.,1.65),
           (49.,1.52),(51.21,1.61),(52.16,1.93),(53.57,2.02),(54.24,1.35)]
    m.loft([f.ring(f.circle(r,.97*r,14),z) for z,r in rings],'grip')
    for i in range(6):
        m.hoop((0,0,43.96+i*1.32),1.71,1.32,.39,'felt',14)
    m.tube((0,0,52.69),(0,0,53.73),2.074,main,14,1.94)
    m.tube((0,0,53.68),(0,0,54.5),1.88,'gold',14,1.12)
    stroke(m,[(sign*1.37,.19,52.94),(sign*4.27,.45,52.32),(sign*5.14,.65,49.4),
              (sign*4.69,.66,45.48),(sign*2.95,.45,44.26),(sign*1.4,.39,45.51)],.51,'twill',7)
    return m


def make(f):
    result={}
    for sign,side,colours in [(-1,'L',('wave','deep','sky')),(1,'R',('spark','berry','sunrise'))]:
        for kind,draw in [('Ski',ski),('Binding',binding),('Shell',shell),('Cuff',cuff),
                          ('Buckle',buckle),('Pole',pole)]:
            mesh=draw(f,sign,colours)
            # Geometry Script reads centimetres directly. Preserve tail pivot
            # and legacy ski-length multiplier. The shaft scales to actual reach.
            sx,sy,sz=(1.,1.,1.) if kind=='Ski' else SCALES[kind]
            mesh.points=[(x/sx,y/sy,z/sz) for x,y,z in mesh.points]
            mesh.uv=[(a/10.,b/10.) for a,b in mesh.uv]
            result[side+'_'+kind]=mesh
    return result

