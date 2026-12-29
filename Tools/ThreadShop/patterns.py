"""W01. Original cut patterns in metres, native +X forward. No hero asset reads."""
from math import sin,cos,tau


def course(f,z,r,back=0,n=32,flute=0):
    return [(back+r*cos(a)*(1+flute*cos(16*a)),1.044*r*sin(a)*(1+flute*cos(16*a)),z)
            for a in (j*tau/n for j in range(n))]


def seam(m,path,r,shade):
    for a,b in zip(path,path[1:]):
        m.tube(a,b,r,shade,5)


def pebble(f,m,centre,size,colour,n=16):
    x,y,z=centre
    rx,ry,rz=size
    m.loft([f.ring(f.circle(rx,ry,n),z+rz*d,x,y,k) for d,k in
            ((-.95,.25),(-.63,.78),(0,1),(.62,.79),(.96,.24))],colour)


def dawn(f):
    m=f.Mesh()
    rows=[(.149,.171,0),(.17,.17,-.004),(.194,.143,-.014),
          (.221,.094,-.018),(.231,.045,-.019),(.233,.015,-.019)]
    shades=tuple(('swift','swift','swift','swift','red','red','red','red')*4)
    levels=[course(f,*row) for row in rows]
    m.loft(levels,shades)
    for j in range(0,32,4):
        seam(m,[q[j] for q in levels],.0021,'ochre')
    m.hoop((-.019,0,.235),.019,.006,.012,'gold',16)
    # A curved peak made from matching lower and upper strips.
    rim=[]
    for j in range(25):
        t=tau*(j-12)/64
        rim.append(((.158*cos(t),.163*sin(t),.16+.008*cos(t)),
                    (.213*cos(t)+.062,.184*sin(t),.15+.016*cos(t))))
    def point(j,row,level):
        x,y,z=rim[j][row]
        return (x,y,z+level*.009)
    for i in range(24):
        m.face([point(i,0,1),point(i,1,1),point(i+1,1,1),point(i+1,0,1)],'swift')
        m.face([point(i,0,0),point(i+1,0,0),point(i+1,1,0),point(i,1,0)],'red')
        m.face([point(i,1,0),point(i+1,1,0),point(i+1,1,1),point(i,1,1)],'gold')
        m.face([point(i+1,0,0),point(i,0,0),point(i,0,1),point(i+1,0,1)],'red')
    m.face([point(0,0,0),point(0,1,0),point(0,1,1),point(0,0,1)],'gold')
    m.face([point(24,1,0),point(24,0,0),point(24,0,1),point(24,1,1)],'gold')
    # Gold half-disc and inlaid sun rays are readable from behind.
    m.tube((-.169,0,.186),(-.18,0,.186),.026,'gold',18)
    for j in range(5):
        a=j*tau/8
        m.tube((-.17,.032*cos(a),.186+.032*sin(a)),
               (-.168,.046*cos(a),.186+.046*sin(a)),.0032,'paint',6)
    return m


def fern(f):
    m=f.Mesh()
    m.loft([course(f,z,r) for z,r in ((.15,.177),(.211,.146),(.236,.134),(.242,.113))],'fern')
    m.loft([course(f,z,r) for z,r in ((.171,.17),(.199,.157))],'cedar')
    for j in range(20):
        a=tau*j/20
        b=a+.086
        m.tube((.162*cos(a),.17*sin(a),.186),(.16*cos(b),.168*sin(b),.19),.0024,'oak',5)
    # Upturned hem lifted at the front to clear the permanent mouth.
    def roll(r,z):
        return [(r*cos(a),1.033*r*sin(a),z+.012*cos(a)+.004*sin(3*a)) for a in
                (tau*j/40 for j in range(40))]
    rows=[roll(.158,.166),roll(.196,.161),roll(.221,.169),roll(.229,.18),
          roll(.226,.186),roll(.219,.186),roll(.211,.18),roll(.196,.175),roll(.158,.177)]
    for j in range(len(rows)-1):
        m.band(rows[j],rows[j+1],'ochre' if j in (3,4) else 'sage')
    m.band(rows[-1],rows[0],'cedar')
    for sign in (-1,1):
        a=(-.161,0,.184)
        b=(-.147,.075*sign,.231)
        c=(-.163,.034*sign,.21)
        m.tube(a,c,.006,'orchard',8,.017)
        m.tube(c,b,.017,'orchard',8,.0017)
        m.tube((-.168,0,.184),(-.161,.054*sign,.227),.0024,'lime',6)
    return m


def berry(f):
    m=f.Mesh()
    rows=[(.15,.170,0),(.187,.164,0),(.213,.135,-.01),(.236,.101,-.024),
          (.255,.064,-.046),(.263,.026,-.065)]
    m.loft([course(f,z,r,d,48,.024) for z,r,d in rows],'plum')
    for j in range(22):
        a=j*tau/22
        b=a+.091
        c=a+.182
        seam(m,[(.166*cos(a),.174*sin(a),.184),
                (.142*cos(b)-.011,.148*sin(b),.212),
                (.108*cos(c)-.025,.111*sin(c),.234)],
                .0044,'rose' if j%3 else 'paint')
    m.loft([course(f,z,r,0,48,.015) for z,r in
        ((.146,.17),(.153,.179),(.181,.176),(.187,.17))],'rose')
    for j in range(24):
        a=tau*j/24
        m.tube((.18*cos(a),.187*sin(a),.154),(.177*cos(a),.184*sin(a),.179),
               .0037,'plum' if j%2 else 'paint',5)
    pebble(f,m,(-.071,0,.288),(.051,.051,.047),'paint')
    for j in range(9):
        a=tau*j/9
        pebble(f,m,(-.071+.039*cos(a),.038*sin(a),.289+.013*sin(3*a)),
               (.019,.019,.021),'rose' if j%3==1 else 'ivory',8)
    return m


def belt(f,main,trim):
    m=f.Mesh()
    m.hoop((0,0,0),.116,.091,.051,main,32)
    for z in (-.022,.022):m.hoop((0,0,z),.117,.095,.006,trim,32)
    m.slab((.113,0,.001),(.018,.071,.063),.008,'bronze')
    m.box((.122,0,0),(.01,.056,.037),main)
    m.box((.128,0,.002),(.013,.038,.013),trim)
    for j in (-1,1):
        for a in (.56*j,1.69*j):
            m.box((.114*cos(a),.114*sin(a),.002),(.011,.023,.059),trim,a*360/tau)
    return m


def radio(f):
    m=belt(f,'navy','sky')
    m.slab((-.123,0,-.014),(.069,.154,.126),.021,'sapphire')
    m.box((-.16,0,-.018),(.012,.134,.103),'graphite')
    for j in range(7):
        m.box((-.168,.033,.007-.008*j),(.009,.055,.004),'rim')
    m.tube((-.167,-.032,-.024),(-.18,-.032,-.024),.028,'paint',16)
    m.tube((-.179,-.032,-.024),(-.185,-.032,-.024),.022,'lagoon',16)
    m.box((-.189,-.032,-.01),(.006,.006,.017),'ice')
    m.box((-.168,-.02,.02),(.009,.072,.009),'ice')
    m.box((-.172,-.044,.02),(.009,.013,.018),'swift')
    m.tube((-.127,-.044,.047),(-.127,-.044,.062),.017,'joint')
    return m


def acorn(f):
    m=belt(f,'charbrick','oak')
    pebble(f,m,(-.112,0,-.027),(.061,.085,.074),'timber',20)
    m.slab((-.114,0,.014),(.099,.169,.045),.044,'oak')
    m.slab((-.164,0,-.026),(.017,.023,.094),.007,'charbrick')
    m.tube((-.172,0,-.052),(-.187,0,-.052),.015,'gold',12)
    for s in (-1,1):
        m.tube((-.17,.009*s,-.034),(-.164,.032*s,-.013),.007,'sage',8,.013)
        m.tube((-.164,.032*s,-.013),(-.157,.064*s,-.002),.013,'fern',8,.002)
    return m


def orbit(f):
    m=belt(f,'slate','mint')
    m.slab((-.12,0,-.012),(.068,.182,.128),.026,'pearl')
    m.slab((-.151,0,-.012),(.027,.166,.117),.012,'navy')
    for j,shade in enumerate(('sky','ice','mint')):
        loop=[]
        a=j*tau/6
        for i in range(21):
            u=tau*i/20
            y,z=.063*cos(u),.022*sin(u)
            loop.append((-.17-.011*sin(u),y*cos(a)-z*sin(a),-.011+y*sin(a)+z*cos(a)))
        seam(m,loop,.0032,shade)
    pebble(f,m,(-.177,0,-.011),(.017,.019,.019),'gold')
    return m


def charm(f):
    m=f.Mesh()
    m.tube((0,0,0),(-.023,.019,-.047),.004,'bronze',7)
    m.tube((-.023,.019,-.047),(-.025,.019,-.063),.013,'gold',10,.018)
    m.tube((-.025,.019,-.063),(-.025,.019,-.068),.019,'bronze',10)
    pebble(f,m,(-.025,.019,-.069),(.007,.007,.007),'mint',8)
    return m


def make(f):
    return {key:fn(f) for key,fn in (('Dawn',dawn),('Fern',fern),('Berry',berry),
        ('Radio',radio),('Acorn',acorn),('Orbit',orbit),('Charm',charm))}

