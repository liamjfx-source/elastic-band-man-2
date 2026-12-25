"""Footfall F01. Original adult commuters, +X forward, +Y right, Z up.

Model in centimetres. Pelvis is the coat origin. The neck origin is 52 cm
higher. Limb pieces extend along -Z, with soft overlaps at the hinges.
"""
from math import cos,sin,pi,tau

PAINT={
    'denim':'25365b','panel':'34415a','shoe':'192234','sole':'e6e8eb','steel':'798aa4',
    'white':'fffaea','zip':'bcd0de','visor':'1c3043','cheek':'c17462','lip':'8e433c',
    'jet':'1b1822','auburn':'663427','coffee':'423132','snowgrey':'d1c9b8',
    'honey':'c88053','umber':'8e523e','sand':'e6ac7c','blush':'f2c3a4',
    'moss':'0d655f','poppy':'c63244','violet':'684ba9','linen':'d8c9ac',
    'light':'88ebff','minted':'abf1bd','berry':'ff968f','saffron':'ffc748'
}
GLOW={'light':.16,'minted':.12,'saffron':.04}
COATS=[('moss','minted'),('poppy','saffron'),('violet','light'),('linen','berry')]
HEADS=[('honey','jet'),('umber','coffee'),('sand','snowgrey'),('blush','auburn')]


def oval(f,m,p,size,c,n=12,v=7):
    x,y,z=p
    a,b,h=size
    m.loft([f.ring(f.circle(a*cos(k),b*cos(k),n),z+h*sin(k),x,y)
            for k in [-1.526+j*3.052/v for j in range(v+1)]],c)


def section(f,z,x,d,w,n=14):
    return f.ring(f.circle(d,w,n),z,x,0)


def head(f,k):
    m=f.Mesh()
    skin,hair=HEADS[k]
    m.tube((.4,0,-1.43),(1.13,0,8.1),5.58,skin,12,5.66)
    frames=[(4.36,4.5,3.11,3.6),(5.35,3.4,5.25,5.31),(7.89,1.75,7.82,6.62),
            (11.75,1.11,9.04,7.97),(15.08,.76,9.,8.07),(19.46,.27,9.01,8.21),
            (23.32,-.23,8.26,7.52),(25.87,-.46,6.55,5.78),(27.34,-.49,3.46,2.84)]
    m.loft([section(f,*p,20) for p in frames],skin)
    for s in (-1,1):
        oval(f,m,(0,s*7.83,12.91),(1.94,1.11,2.78),skin,9,5)
        oval(f,m,(9.11,s*3.21,14.26),(.64,1.43,.93),'white',10,5)
        oval(f,m,(9.64,s*3.11,14.29),(.47,.73,.86),'jet',9,5)
        m.tube((9.75,s*1.89,16.68),(8.25,s*5.,16.57+.14*k),.32,hair,6)
        m.tube((9.91,0,8.91),(9.63,s*1.86,9.38),.21,'lip',7)
        if k==1 or k==2:
            # Fine circular spectacles.
            for i in range(12):
                def lens(t):return (10.28-.32*s*cos(t),s*3.22+2.84*cos(t),14.21+2.23*sin(t))
                m.tube(lens(i*pi/6),lens((i+1)*pi/6),.174,'visor',5)
            m.tube((9.9,s*6.,14.22),(0.,s*8.44,15.1),.17,'visor',5)
    if k in (1,2):m.tube((10.32,-.65,14.26),(10.32,.65,14.26),.18,'visor',6)
    m.tube((9.37,0,14.1),(10.56,0,11.92),.51,skin,8,1.04)
    # Hair follows the crown and sweeps down towards the back of the neck.
    def ring(z,d,w,slope,tilt=0):
        return [(-.91+x,y,z+x*slope+y*tilt) for x,y in f.circle(d,w,18)]
    m.loft([ring(13.9,9.45,8.55,.64,.16 if k==3 else -.06),ring(19.,10.37,9.02,.32),
            ring(24.,9.33,8.4,.11),ring(27.3,6.1,6.13,.03),ring(28.7,2.,2.,0.)],hair)
    if k==0:
        m.tube((-.4,0,20.),(-.32,0,22.51),10.3,'moss',16,10.02)
        m.slab((8.71,0.,20.49),(12.91,17.6,1.05),4.6,'moss')
        m.slab((9.66,0.,20.22),(12.1,16.88,.52),4.36,'minted')
        oval(f,m,(-.5,0,21.22),(10.17,9.54,8.94),'moss',16,9)
        m.tube((9.61,0,23.6),(10.,0,23.6),1.54,'minted',8)
    if k==1:
        for j in range(9):
            a=j*tau/9
            oval(f,m,(-1.+6.9*cos(a),6.7*sin(a),24.+sin(a*3)),(3.86,3.62,4.),hair,9,5)
        oval(f,m,(-1.,0,26.64),(7.55,6.9,4.22),hair,12)
    if k==2:
        oval(f,m,(-6.23,0,12.5),(4.5,7.84,6.48),hair,14,7)
        for i in range(4):
            m.tube((5.61,5.-i*2.,24.17),(-1.11,7.93-i*.94,26.32),1.63,'white',8)
    if k==3:
        m.tube((-9.32,0,18.06),(-13.,0,16.9),3.52,'saffron',12)
        oval(f,m,(-13.27,0,13.49),(4.73,5.09,9.05),hair)
        for s in (-1,1):oval(f,m,(.53,8.05*s,17.85),(4.03,1.6,7.21),hair)
    return m


def torso(f,k):
    m=f.Mesh()
    dye,trim=COATS[k]
    width=(1.,.92,1.02,.94)[k]
    lower=-8. if k!=3 else -14.
    profile=[(lower,0.,12.65,17.86),(-1.1,.23,12.67,17.6),(8.,0.,11.93,16.1),
             (17.,.53,11.08,15.85),(31.,.61,12.75,17.61),(41.,.63,12.17,19.47),
             (46.,0.,10.01,19.31),(49.33,0.,8.35,12.96),(50.21,0.,6.5,7.9)]
    m.loft([section(f,z,x,d,w*width) for z,x,d,w in profile],dye)
    for i in range(1,len(profile)):
        a,b=profile[i-1],profile[i]
        m.tube((a[1]+a[2],0,a[0]),(b[1]+b[2],0,b[0]),.45,'zip',6)
    for s in (-1,1):
        m.tube((9.,s*12.6*width,6.),(11.5,s*6.1*width,15.4),.53,trim,7)
        m.tube((7.4,s*15.*width,42.),(6.2,s*7.4*width,48.),.94,'panel',7)
        m.tube((11.34,s*7.8*width,31.33),(9.1,s*12.96*width,32.43),.56,trim,6)
        oval(f,m,(0,s*18.02*width,41.4),(8.31,7.4,7.48),dye,12,6)
    m.tube((0,0,47.6),(0,0,52.7),9.48,'panel',16,8.37)
    m.tube((0,0,51.43),(0,0,53.12),8.86,trim,16,8.64)
    if k in (0,2):
        m.slab((-14.94,0,27.),(14.72,28.18,29.7),5.55,'shoe')
        m.slab((-20.1,0,25.),(6.06,25.31,23.16),2.75,dye)
        m.slab((-23.37,0,29.2),(1.57,21.34,2.47),.72,trim)
        for s in (-1,1):
            m.tube((-15.,s*8.,38.),(.3,s*12.,47.4),1.71,'panel',8)
    elif k==1:
        m.slab((12.67,5.4,37.3),(1.13,6.64,7.27),.5,'white')
        m.slab((13.39,5.4,37.1),(.49,4.08,3.08),.18,'bandF')
        m.tube((-12.,-7.,39.),(-12.,7.,39.),1.37,trim,9)
    else:
        m.tube((7.7,-13.,45.),(9.1,14.,12.),1.8,'shoe',8)
        m.slab((-10.,13.,10.),(10.,13.,16.),3.2,'poppy')
        m.slab((-14.92,13.,14.),(1.92,14.5,3.01),.86,'berry')
    return m

def limb(f,part):
    m=f.Mesh()
    # Lengths in reference pose. The animated two-link solve uses a matching
    # segment scale, leaving the shoe and glove free to pitch at contact.
    sizes={'Thigh':(43.5,9.9,7.41),'Shin':(44.5,7.6,4.94),
           'Sleeve':(30.,6.94,5.32),'Forearm':(25.,5.42,3.78)}
    length,a,b=sizes[part]
    tone='denim' if part in ('Thigh','Shin') else 'panel'
    rows=[(-length-2.1,b*.8),(-length+.2,b),(-length*.6,b*.42+a*.52),
          (-length*.25,a),(-.76,a*.97),(1.37,a*.74)]
    m.loft([section(f,z,0,r,r*.95,10) for z,r in rows],tone)
    if part=='Shin':
        m.tube((0,0,-43.),(0,0,-40.),5.27,'shoe',10)
        m.tube((0.,0.,-38.7),(0.,0.,-37.41),5.32,'zip',10)
    elif part=='Thigh':
        m.tube((0,0,-25.),(0,0,-23.7),8.63,'panel',10)
    elif part=='Sleeve':
        m.tube((0,0,-15.67),(0,0,-11.71),6.81,'shoe',10)
        m.tube((0,0,-15.52),(0,0,-14.83),6.94,'light',10)
    else:
        m.tube((0,0,-24.),(0,0,-19.48),4.61,'shoe',10)
        m.tube((0,0,-23.67),(0,0,-22.7),4.78,'light',10)
    return m


def glove(f):
    m=f.Mesh()
    oval(f,m,(.26,0,-4.11),(4.27,2.86,6.4),'shoe',10,5)
    for k in range(4):
        x=k*1.81-2.57
        m.tube((x,0,-5.13),(x+.7,.05,-12.63+abs(k-1.5)),.93,'shoe',7,.74)
    m.tube((2.42,0,-3.),(5.28,0,-7.74),1.43,'panel',8)
    return m


def shoe(f):
    m=f.Mesh()
    m.slab((5.62,0,-6.71),(25.56,11.81,2.57),4.81,'sole',3)
    m.slab((5.62,0,-5.17),(25.49,11.52,1.93),4.84,'steel',3)
    path=[(-4.9,5.57,12.5,5.67),(-1.91,5.13,11.83,5.41),
          (1.06,2.42,9.04,5.56),(4.38,0.,6.12,5.31),(5.3,-.31,4.25,4.52)]
    m.loft([section(f,z,x,d,w) for z,x,d,w in path],'shoe')
    for side in (-1,1):
        m.tube((1.,side*5.41,-2.41),(11.,side*5.,-3.1),.51,'zip',6)
    for k in range(3):
        m.tube((5.+k*2.,-3.1,2.42-k*.53),(5.+k*2.,3.1,2.42-k*.53),.46,'white',6)
    return m


PAINT['bandF']='1276b3'


def make(f):
    pieces={'Head'+str(i):head(f,i) for i in range(4)}
    pieces.update({'Coat'+str(i):torso(f,i) for i in range(4)})
    pieces.update({name:limb(f,name) for name in ('Thigh','Shin','Sleeve','Forearm')})
    pieces.update({'Glove':glove(f),'Shoe':shoe(f)})
    for m in pieces.values():m.points=[(x*.01,y*.01,z*.01) for x,y,z in m.points]
    return pieces

