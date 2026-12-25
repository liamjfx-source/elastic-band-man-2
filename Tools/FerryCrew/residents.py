"""Original Ferry Crew C01. +X forward, +Y right, +Z up, measures in cm.

Footfall F01 supplies the base face/coat cuts, boots and sleeves. The glass,
jig and chart each use the middle of the curled right hand as their pivot.
"""
from math import cos,sin,pi,tau


def path(m,nodes,r,colour):
    for a,b in zip(nodes,nodes[1:]):m.tube(a,b,r,colour,8)


def tailor(m,tints):
    m.colours=[tints.get(key,key) for key in m.colours]
    return m


def nell(f,p):
    h=p.head(f,1)
    # Turban tied behind her curls, two glass beads and an enamel gull.
    h.tube((-.45,0.,19.8),(-.45,0.,23.15),10.63,'tide',20,10.81)
    h.hoop((-.45,0.,20.29),10.83,9.37,.55,'jade',24)
    for sign in [-1,1]:
        p.oval(f,h,(-9.46,sign*3.21,21.),(3.55,4.7,3.26),'tide')
        h.tube((0,8.55*sign,12.),(0,8.97*sign,9.),.21,'gold')
        p.oval(f,h,(0,9.*sign,8.86),(.86,.87,1.4),'jade',8,5)
        path(h,[(10.43,0,21.),(10.36,sign*1.3,22.),(10.,sign*2.71,21.84)],.26,'ivory')
    c=tailor(p.torso(f,3),{'linen':'mist','berry':'jade','poppy':'tide'})
    # Wrap apron, two leather ties and coloured glass samples in the pocket.
    for s in [-1,1]:
        path(c,[(-4,11*s,45),(6.5,s*10,45),(11.5,s*8.,36.)],1.16,'tide')
    c.loft([f.ring(f.rounded(d,w,2.),z,x,0)
            for x,d,w,z in [(10.3,8.9,27.,-18.),(10.71,7.44,26.,4.),(10.5,6.,23.,18.),
                            (11.5,6.,21.,33.),(11.,5.87,19.6,37.)]],'tide')
    c.slab((14.8,0.,4.),(2.83,20.88,12.),1.,'deep')
    for j,col in enumerate(('jade','lamp','pink')):
        c.slab((14.9,j*5.-5.,11.),(1.5,3.36,4.8),.54,col)
        c.tube((14.51,j*5.-5.,11.),(15.71,j*5.-5.,11.),.49,'ivory',7)
    c.box((16.29,0.,8.),(.53,21.,1.15),'jade')
    return h,c


def tom(f,p):
    h=p.head(f,2)
    # Rolled wool watch cap. Rim follows the eyebrows above the wire frames.
    h.loft([f.ring(f.circle(r,r*.96,18),z,x,0) for x,r,z in
            [(0,10.4,19.44),(-.8,11.16,23.),(-1.62,10.53,26.),(-2.6,8.3,30.),(-3.,5.,32.2),(-3.,1.7,33.)]],'rust')
    h.hoop((-.31,0,21.71),11.43,9.64,4.14,'marigold',24)
    for j in range(26):
        x,y=f.circle(11.44,11.44,26)[j]
        h.tube((x-.3,y,19.81),(x-.3,y,23.51),.23,'gold',5)
    for s in [-1,1]:
        h.tube((9.67,s*.36,10.75),(8.55,s*4.19,9.33),.77,'snowgrey',10,1.16)
        h.tube((1.21,s*7.43,15.1),(3.61,s*7.03,9.43),1.29,'snowgrey',8)
    c=tailor(p.torso(f,1),{'poppy':'sapphire','saffron':'marigold','bandF':'rust'})
    c.tube((0,0,50.),(0,0,54.5),10.64,'rust',14,10.)
    c.loft([p.section(f,z,0,13.24,17.48) for z in (3.,9.)],'hide')
    c.slab((13.41,0.,6.),(2.1,9.,6.5),.82,'gold')
    for s in [-1,1]:
        c.slab((3.,s*16.,4.52),(15.,9.,13.45),3.6,'hide')
        c.slab((3.,s*16.,9.52),(15.51,9.52,3.55),3.6,'oak')
        c.tube((10.,s*16.,9.41),(11.19,s*16.,9.41),.75,'marigold',8)
    # Carpenter pencils and the end of a folding measure.
    for j in range(3):
        c.box((2.+j*3.,15.,14.4),(1.75,1.41,8.+2*j),('lamp','rust','gold')[j])
    return h,c


def rui(f,p):
    h=tailor(p.head(f,3),{'auburn':'jet','saffron':'pink','blush':'sand'})
    # A crescent hair clip over the ear and ribbon on the ponytail.
    for sign in [-1,1]:
        a=[(6.2+2.2*cos(t),8.12*sign,19.35+2.2*sin(t)) for t in [1.21+j*.37 for j in range(12)]]
        path(h,a,.49,'pink')
        p.oval(f,h,(-12.44,sign*4.22,18.),(1.8,3.63,2.99),'pink')
    c=tailor(p.torso(f,0),{'moss':'plum','minted':'pink'})
    # Stethoscope, travel satchel with a heart and a penlight.
    for s in [-1,1]:
        path(c,[(0.,8.6*s,53.),(8.,11.*s,46.),(12.6,8.*s,39.),(13.52,5.*s,31.),(13.33,0.,27.)],.63,'deep')
    path(c,[(13.33,0.,27.),(13.,-2.,23.),(11.49,-6.,21.)],.8,'steel')
    c.tube((11.,-6.,21.),(13.1,-6.,21.),2.36,'rim',12)
    c.tube((13.1,-6.,21.),(13.53,-6.,21.),1.73,'ivory',12)
    for s in [-1,1]:
        p.oval(f,c,(-23.78,s*2.,24.86),(.65,2.8,2.8),'pink',9,6)
        path(c,[(-23.78,s*3.3,24.),(-23.78,0.,20.79)],1.53,'pink')
    c.tube((11.85,8.,32.),(11.47,8.,40.),.76,'jade',8)
    c.tube((11.42,8.,39.93),(11.42,8.,40.67),.82,'lamp',8)
    return h,c

def window(f):
    m=f.Mesh()
    m.tube((0,0,-6.),(0,0,9.),1.32,'hide',10)
    m.tube((0,0,5.),(0,0,7.),2.,'gold',8)
    # Eight individually leaded pieces in the old ferry's sunburst pattern.
    for i in range(8):
        a=i*pi/4
        b=a+pi/4
        x,y=7.93*cos(a),15.+7.93*sin(a)
        u,v=7.93*cos(b),15.+7.93*sin(b)
        rim=[(x,y),(u,v),(0.,15.)]
        # Looking from +X, the YZ cross product faces the viewer.
        m.loft([[(d,k,j) for k,j in rim] for d in [-.6,.6]],('jade','lagoon','mint','lagoon')[i%4])
        m.tube((0,x,y),(0,u,v),.77,'gold',8)
        m.tube((0,x,y),(0,0,15.),.71,'deep',7)
    m.tube((-1.,0,15.),(1.,0,15.),2.41,'lamp',10)
    return m


def spanner(f):
    m=f.Mesh()
    m.slab((0.,0.,4.51),(1.81,3.6,29.),.8,'rim')
    m.slab((0.,0.,-.68),(2.84,4.29,13.7),1.23,'rust')
    for s in (-1,1):
        path(m,[(0.,0.,16.),(0.,s*3.63,18.),(0.,s*4.54,21.),(0.,s*3.35,24.)],1.56,'alloy')
    for i in range(12):
        def at(a):return (0,3.2*cos(a),-10.+3.2*sin(a))
        m.tube(at(i*pi/6),at((i+1)*pi/6),1.19,'alloy',7)
    return m


def chart(f):
    m=f.Mesh()
    m.slab((0.,-5.7,8.),(1.41,19.,22.3),.6,'hide')
    for s in [-1,1]:
        m.box((.76*s,-5.7,8.),(.23,17.58,20.83),'ivory')
        for j in range(2):m.box((.91*s,-9.4+6.22*j,8.91),(.21,.23,18.6),'chalk')
        path(m,[(s,-14.,3.),(s,-10.,6.),(s,-8.2,11.),(s,-3.,12.),(s,3.,17.)],.82,'sky')
        path(m,[(s,-12.,2.),(s,-8.,6.),(s,-2.,10.),(s,-5.,16.)],.42,'plum')
        for y,z in ((-12.,2.),(-5.,16.)):
            m.tube((s,y,z),(1.49*s,y,z),1.22,'pink',8)
    m.slab((0.,-5.73,18.39),(3.27,8.04,2.43),.85,'steel')
    return m


def fist(f,p):
    m=f.Mesh()
    p.oval(f,m,(-1.,.78,0.),(3.61,4.11,5.51),'shoe',12,6)
    for i in range(4):
        z=i*2.21-3.2
        path(m,[(.4,3.42,z),(2.72,2.54,z),(2.9,-1.58,z),(1.,-2.47,z)],1.24,'panel')
    path(m,[(-2.,-2.27,1.),(1.,-3.09,2.54),(2.85,-2.53,2.04)],1.6,'shoe')
    return m


def make(f,p):
    f.PAINT.update(p.PAINT)
    f.GLOW.update(p.GLOW)
    f.PAINT.update(tide='106e76',deep='113644',jade='58eacb',marigold='f39e33',
                   pink='ff87b0',hide='78412c',rust='b64129')
    f.GLOW.update(jade=.17,pink=.07)
    pieces={'Window':window(f),'Spanner':spanner(f),'Chart':chart(f),'Grip':fist(f,p),
            'Boot':p.shoe(f),'Wave':p.glove(f)}
    pieces.update({key:p.limb(f,key) for key in ('Thigh','Shin','Sleeve','Forearm')})
    for who,cut in (('Nell',nell),('Tom',tom),('Rui',rui)):
        pieces[who+'Head'],pieces[who+'Coat']=cut(f,p)
    for m in pieces.values():
        m.points=[(.01*x,.01*y,.01*z) for x,y,z in m.points]
    return pieces

