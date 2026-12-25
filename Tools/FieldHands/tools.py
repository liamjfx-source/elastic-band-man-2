"""Five original hand props. Game axes in metres, origin at the grip."""
from math import cos, sin, sqrt, tau


def head(f,m,sections,col):
    # Cross sections follow the shaft-to-face direction.
    m.loft([[(x,y,z+t) for y,t in f.rounded(w,h,r,4)]
             for x,z,w,h,r in sections],col)


def grip(m,z,span,r=.022):
    m.tube((0,0,z-span/2),(0,0,z+span/2),r,'navy',16)
    for i in range(8):
        a=z-span*.426+i*span*.122
        m.hoop((0,0,a),r+.0015,r-.001,.006,'ocean' if i%3 else 'gold',16)


def axe(f):
    m=f.Mesh()
    shaft=[(-.094,.023,0.),(-.074,.022,0.),(0.,.017,0.),(.21,.018,0.),
           (.32,.016,.002),(.395,.02,0.),(.516,.022,0.)]
    m.loft([f.ring(f.circle(1.1*r,r,16),z,x,0) for z,r,x in shaft],
           ('oak','oak','timber','oak'))
    grip(m,0,.145)
    grip(m,.21,.14)
    m.tube((0,0,-.095),(0,0,-.069),.024,'copper',14,.025)
    m.hoop((0,0,.361),.022,.016,.028,'bronze',16)
    # A fluted cheek and a broad rounded edge, with a short counterweight.
    head(f,m,[(-.098,.467,.048,.06,.013),(-.086,.467,.056,.073,.016),
              (-.023,.466,.071,.077,.016),(.012,.463,.072,.095,.022),
              (.043,.464,.054,.084,.012),(.096,.466,.034,.124,.014),
              (.121,.467,.022,.147,.009)],'lake')
    head(f,m,[(.12,.467,.023,.147,.009),(.137,.468,.017,.15,.008),
              (.144,.468,.011,.144,.005)],'alloy')
    m.tube((0,0,.508),(0,0,.521),.024,'copper',12)
    for s in (-1,1):
        m.tube((0,.034*s,.469),(0,.04*s,.469),.021,'gold',12)
        m.tube((0,.039*s,.469),(0,.042*s,.469),.011,'slate',6)
        m.tube((-.076,.028*s,.468),(-.037,.035*s,.468),.004,'mint',8)
    return m


def sieve(f):
    m=f.Mesh()
    m.hoop((0,0,-.033),.172,.16,.056,'lagoon',40)
    m.hoop((0,0,-.005),.176,.156,.012,'gold',40)
    m.hoop((0,0,-.059),.171,.153,.009,'bronze',40)
    # Actual open weave, without an opaque disc or translucent material.
    for i in range(-9,10):
        y=.016*i
        x=sqrt(.161**2-y*y)
        m.box((0,y,-.052),(2*x,.0027,.0028),'alloy')
        m.box((y,0,-.055),(.0027,2*x,.0028),'rim')
    for s in (-1,1):
        for x in (-.062,.062):
            m.tube((x,s*.147,-.024),(x,s*.23,0),.009,'bronze',9)
        m.tube((-.078,.23*s,0),(.078,.23*s,0),.017,'navy',12)
        for x in (-.073,.063):
            m.tube((x,.23*s,0),(x+.011,.23*s,0),.019,'gold',12)
    for i in range(9):
        x=.085*cos(tau*i/9)
        y=.085*sin(tau*i/9)
        r=.017+.004*(i%3)
        m.loft([f.ring(f.circle(r*.9,r*.77,7),-.05,x,y),
                f.ring(f.circle(r,r*.88,7),-.039,x+.004,y),
                f.ring(f.circle(r*.66,r*.6,7),-.021,x+.002,y+.004)],
                ('stone','pearl','ash')[i%3])
    return m


def magnet(f):
    m=f.Mesh()
    m.tube((0,-.082,0),(0,.082,0),.019,'navy',16)
    for s in (-1,1):
        m.tube((0,.049*s,0),(0,.068*s,0),.022,'ochre',12)
        m.tube((0,.078*s,0),(.062,.078*s,0),.014,'rim',12)
        m.slab((.146,.078*s,0),(.174,.057,.059),.021,'red' if s>0 else 'sapphire')
        m.slab((.245,.078*s,0),(.049,.06,.062),.011,'skylark')
        m.box((.267,.078*s,0),(.01,.052,.051),'joint')
        for i in range(3):
            m.box((.12+.021*i,.078*s,.031),(.009,.039,.005),'gold')
        for face in (-1,1):
            m.tube((.189,.078*s,.028*face),(.189,.078*s,.033*face),.021,'ivory',14)
            m.box((.189,.078*s,.034*face),(.024,.005,.004),'carbon')
            if s>0:m.box((.189,.078*s,.034*face),(.005,.024,.004),'carbon')
    m.slab((.078,0,0),(.051,.209,.059),.021,'joint')
    m.slab((.078,0,.032),(.038,.079,.008),.009,'alloy')
    m.slab((.078,0,.037),(.02,.064,.006),.006,'ice')
    return m


def planks(f):
    m=f.Mesh()
    for i in range(2):
        z=.03+.045*i
        y=(-1+2*i)*.025
        m.slab((0,y,z),(.126,.736,.044),.007,'oak' if i else 'timber')
        for side in (-1,1):
            m.box((0,y+.369*side,z),(.114,.003,.037),'ochre')
            for k in range(4):
                m.box((-.02+.014*k,y+.371*side,z),(.003,.002,.03),'timber')
    for x in (-.047,-.038,.02,.041):
        m.box((x,.024,.098),(.003,.679,.002),'timber')
    for y in (-.265,.265):
        m.box((0,y,.054),(.134,.032,.096),'lagoon')
        m.box((0,y,.104),(.061,.039,.008),'alloy')
        m.box((0,y,.109),(.042,.012,.004),'gold')
    return m


def mallet(f):
    m=f.Mesh()
    m.tube((0,0,-.088),(0,0,.358),.018,'oak',14,.021)
    grip(m,0,.148)
    m.tube((0,0,-.102),(0,0,-.08),.021,'bronze',12,.024)
    m.tube((0,0,.201),(0,0,.258),.022,'lagoon',14)
    m.tube((-.075,0,.32),(.075,0,.32),.054,'bronze',16)
    for s in (-1,1):
        m.tube((s*.045,0,.32),(s*.077,0,.32),.059,'joint',16)
        m.tube((s*.076,0,.32),(s*.086,0,.32),.056,'lagoon',18,.051)
        m.tube((s*.039,0,.32),(s*.045,0,.32),.056,'gold',16)
        m.tube((0,s*.046,.32),(0,s*.056,.32),.019,'rim',8)
    return m


def make(f):
    return dict(WoodAxe=axe(f),RiverSieve=sieve(f),LoopMagnet=magnet(f),
                FreshTimber=planks(f),BenchMallet=mallet(f))

