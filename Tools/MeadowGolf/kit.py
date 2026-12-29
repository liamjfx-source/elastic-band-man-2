"""G01. Game-native centimetre source, static practice pieces only."""
from math import cos,sin,pi,tau


def pearl(f,r,dimple):
    m=f.Mesh()
    sections=[]
    n=28 if dimple else 12
    k=14 if dimple else 7
    for i in range(k+1):
        phi=pi*(i+.1)/(k+.2)-pi*.5
        a=r*cos(phi)
        sections.append(f.ring(f.circle(a,a,n),r*sin(phi)))
    m.loft(sections,'ballwhite' if dimple else 'mint')
    if dimple:
        for i in range(1,k,2):
            phi=pi*i/k-pi*.5
            for j in range(10):
                ang=tau*(j+i*.23)/10
                def at(w):return (w*cos(ang)*cos(phi),w*sin(ang)*cos(phi),w*sin(phi))
                m.tube(at(r-.21),at(r+.03),.27,'dove',6,.19)
        m.hoop((0,0,0),r+.05,r-.33,.46,'apricotg',28)
    return m


def collar(f):
    m=f.Mesh()
    m.hoop((0,0,.16),31.,27.7,.43,'creamg',48)
    m.hoop((0,0,.44),29.5,28.1,.24,'mint',48)
    m.hoop((0,0,.22),27.69,20.1,.35,'deeplawn',48)
    m.tube((0,0,-.6),(0,0,.3),20.1,'carbon',48)
    for j in range(8):
        t=tau*j/8
        m.tube((26.3*cos(t),26.3*sin(t),.4),(30.3*cos(t),30.3*sin(t),.4),.42,'sun',6)
    return m


def wedge(f):
    m=f.Mesh()
    m.tube((0,0,-76.),(0,0,16.2),.86,'rim',12)
    m.tube((0,0,-18.),(0,0,16.),1.94,'gripg',14,2.15)
    for z in range(-17,17,3):
        m.tube((0,0,z),(0,0,z+.6),2.14,'lagoon',12)
    for z in (-18.,-.8,16.):
        m.tube((0,0,z),(0,0,z+1.07),2.35,'apricotg',14)
    m.tube((0,0,-34),(0,0,-18),1.12,'lagoon',12)
    m.tube((0,0,-76),(0,0,-70.),1.64,'carbon',12)
    m.loft([f.ring(f.rounded(x,y,1.1),z,ox,0.) for x,y,z,ox in
            [(4.,12.,-81.1,-1.4),(6.6,15.1,-79.6,-1.7),(6.2,16.,-76.6,-1.8),
             (4.,13.,-74.1,-2.2)]],'slate')
    m.slab((1.61,0,-78.1),(.46,14.2,4.38),.19,'rim')
    for z in (-79.,-78.,-77.):m.box((1.88,0,z),(.17,11.,.32),'joint')
    m.slab((-4.65,0,-78.11),(.91,9.,2.73),.41,'apricotg')
    return m


def make(f):
    f.PAINT.update(ballwhite='fffbe4',dove='c2dcde',creamg='fff4bc',
                   deeplawn='164c49',apricotg='ff6626',gripg='19273f')
    f.GLOW.update(ballwhite=.21,creamg=.11,apricotg=.18)
    art={'Pearl':pearl(f,5.6,True),'Bead':pearl(f,2.9,False),
         'Collar':collar(f),'Wedge':wedge(f)}
    for mesh in art.values():mesh.points=[(.01*x,.01*y,.01*z) for x,y,z in mesh.points]
    return art
