"""Bobbin, the Woodland spool sorter. Metric joint-space parts. +X forward."""
from math import cos,sin,tau


def lathe(f,m,rows,colours,n=22,at=(0,0)):
    m.loft([f.ring(f.circle(r,r,n),z,*at) for z,r in rows],colours)


def pill(f,m,p,size,paint,n=14):
    x,y,z=p
    a,b,c=size
    m.loft([f.ring(f.circle(a,b,n),z+q*c,x,y,k) for q,k in
        ((-.978,.24),(-.77,.655),(-.42,.91),(0,1),(.42,.91),(.77,.655),(.978,.24))],paint)


def cord(f,m,path,r,colour,n=7):
    rings=[]
    prev=None
    for i,p in enumerate(path):
        d=f.norm(f.sub(path[min(i+1,len(path)-1)],path[max(0,i-1)]))
        if prev is None:
            prev=(0,0,1) if abs(d[2])<.93 else (1,0,0)
        u=f.norm(f.cross(d,prev))
        v=f.cross(d,u)
        rings.append([f.add(p,f.add(f.mul(u,x),f.mul(v,y))) for x,y in f.circle(r,r,n)])
        prev=v
    m.loft(rings,colour)


def drum(f):
    m=f.Mesh()
    lathe(f,m,[(-.253,.151),(-.207,.228),(.174,.224),(.215,.196),(.256,.123)],'graphite')
    # Tangled rubber core under thick turned enamel flanges.
    for k,paint in enumerate(('swift','red','ochre')):
        pts=[]
        for j in range(57):
            a=tau*(j/28+k/3)
            r=.23+.006*sin(a*5+k)
            pts.append((r*cos(a),r*sin(a),-.164+.29*j/56+.024*k))
        cord(f,m,pts,.028,paint,6)
    for sign in (-1,1):
        rows=[(-.045,.239),(-.033,.286),(-.021,.297),(.009,.297),(.024,.279),(.038,.215)]
        lathe(f,m,[(z+sign*.211,r) for z,r in rows],'red')
        m.hoop((0,0,sign*.211+.001),.302,.28,.019,'ochre',28)
        for j in range(8):
            a=tau*j/8
            m.tube((.262*cos(a),.262*sin(a),sign*.205),
                   (.262*cos(a),.262*sin(a),sign*.239),.016,'bronze',8)
        m.tube((0,.19*sign,.122),(0,sign*.318,.122),.104,'slate',14)
        m.tube((0,sign*.312,.122),(0,sign*.335,.122),.082,'bronze',14)
    # Dial with a mechanical needle. Behind it a brass winding key faces
    # the player who circles around the experiment.
    for x0,x1,r,paint in ((.199,.252,.171,'graphite'),(.251,.268,.158,'gold'),
                          (.265,.277,.139,'navy')):
        m.tube((x0,0,0),(x1,0,0),r,paint,28)
    for j in range(13):
        a=(j-6)*.213
        m.tube((.279,.097*sin(a),.097*cos(a)),
               (.279,.126*sin(a),.126*cos(a)),.006,'paint' if j<10 else 'sun',5)
    m.tube((-.212,0,0),(-.32,0,0),.043,'bronze',10)
    for s in (-1,1):
        pts=[(-.314,.068*s+.076*cos(tau*j/18),.071*sin(tau*j/18)) for j in range(19)]
        cord(f,m,pts,.017,'gold')
    return m


def mask(f):
    m=f.Mesh()
    m.tube((0,0,-.263),(0,0,-.129),.115,'joint',12)
    levels=[(-.191,.192),(-.151,.264),(-.107,.296),(.082,.297),
            (.155,.253),(.202,.169),(.212,.091)]
    m.loft([f.ring(f.circle(r,r*1.11,26),z) for z,r in levels],'red')
    m.slab((.164,0,.009),(.233,.515,.253),.109,'bronze',6)
    m.slab((.182,0,.008),(.211,.481,.223),.102,'carbon',6)
    for side in (-1,1):
        # Hearing diaphragms, ribbed pegs and flush contact strips.
        for a,b,r,shade in ((.267,.322,.136,'graphite'),(.32,.356,.105,'ivory'),
                            (.356,.381,.076,'bronze'),(.38,.39,.039,'lagoon')):
            m.tube((-.013,a*side,.005),(-.013,b*side,.005),r,shade,14)
        for i in range(3):
            m.box((-.234,.165*side,.042-i*.041),(.068,.078,.018),'joint',side*-32)
    m.slab((.092,0,.146),(.462,.538,.047),.12,'swift')
    m.slab((.278,0,.142),(.102,.414,.028),.051,'gold')
    m.tube((-.04,0,.191),(-.04,0,.265),.083,'navy',16)
    m.hoop((-.04,0,.25),.093,.067,.024,'gold',16)
    return m


def iris(f):
    m=f.Mesh()
    # Single oval status lamp, with asymmetric reflected dots.
    pill(f,m,(0,0,0),(.021,.141,.081),'lagoon',20)
    pill(f,m,(.018,0,0),(.013,.102,.058),'ice',20)
    pill(f,m,(.026,0,0),(.009,.048,.045),'navy',16)
    pill(f,m,(.036,.018,.018),(.005,.013,.014),'pearl',10)
    return m


def leaf(f):
    m=f.Mesh()
    m.tube((0,0,-.025),(0,0,.086),.029,'bronze',10)
    for sign in (-1,1):
        pts=[]
        for t in (0,.2,.45,.71,.89,.99):
            r=.006+.079*sin(t*tau*.5)
            x=sign*t*.257
            z=.081+t*.053+.044*sin(t*tau*.5)
            # Closed, cambered leaf section normal to its span.
            pts.append([(x,sign*a,z+b+a*sign*.49) for a,b in f.circle(r,r*.22,8)])
        m.loft(pts,('fern','sage','orchard','lime','orchard','sage','fern','cedar'))
        cord(f,m,[(x,0,z+.018) for x,_,z in (row[2] for row in pts)],.006,'gold',5)
    pill(f,m,(0,0,.092),(.046,.046,.042),'sun',12)
    return m


def gauge(f):
    m=f.Mesh()
    m.tube((0,0,-.034),(0,0,.101),.014,'swift',7,.007)
    m.tube((0,0,0),(.019,0,0),.027,'copper',12)
    m.tube((.019,0,0),(.023,0,0),.014,'lamp',9)
    return m


def spring(f):
    m=f.Mesh()
    m.tube((0,0,0),(1,0,0),.026,'graphite',10)
    for k,colour in enumerate(('lagoon','ice')):
        strand=[(t/84,.049*sin(tau*t/12+k*tau/2),.049*cos(tau*t/12+k*tau/2)) for t in range(85)]
        cord(f,m,strand,.015 if k==0 else .007,colour,6)
    for x in (0,.894):
        m.tube((x,0,0),(x+.106,0,0),.069,'slate',10)
        m.tube((x+.026,0,0),(x+.066,0,0),.073,'gold',10)
    return m


def glove(f):
    m=f.Mesh()
    m.tube((-.106,0,0),(-.03,0,0),.111,'navy',14)
    m.tube((-.096,0,0),(-.073,0,0),.114,'gold',14)
    pill(f,m,(.035,0,0),(.141,.125,.136),'red',16)
    pill(f,m,(.139,0,0),(.052,.109,.11),'swift',14)
    for j in (-1,0,1):
        z=j*.038
        m.tube((.18+j*j*-.003,-.053,z),(.18+j*j*-.003,.053,z),.008,'paint',6)
    return m


def strut(f,shin):
    m=f.Mesh()
    m.tube((0,0,0),(1,0,0),.052,'alloy',10)
    m.tube((.08,0,0),(.72,0,0),.081 if shin else .067,'lagoon' if shin else 'slate',12)
    for t in (.14,.63):
        m.tube((t,0,0),(t+.056,0,0),.085 if shin else .072,'bronze',10)
    # These joints are aligned to X and scale with the link length.
    if not shin:
        m.tube((.823,0,0),(1.136,0,0),.093,'joint',14)
        m.tube((.919,0,0),(1.018,0,0),.096,'gold',14)
    return m


def pad(f):
    m=f.Mesh()
    m.slab((.029,0,.028),(.399,.241,.049),.088,'graphite')
    m.slab((.029,0,.062),(.384,.236,.033),.082,'ochre')
    m.slab((.017,0,.101),(.329,.213,.081),.078,'red')
    pill(f,m,(-.034,0,.138),(.109,.104,.059),'slate',12)
    m.box((.176,0,.098),(.032,.117,.021),'lamp')
    for j in range(4):
        m.slab((-.11+j*.089,0,.009),(.064,.202,.018),.025,'carbon',2)
    return m


def make(f):
    return dict(Drum=drum(f),Mask=mask(f),Iris=iris(f),Leaf=leaf(f),Gauge=gauge(f),
        Spring=spring(f),Glove=glove(f),Piston=strut(f,False),Heel=strut(f,True),Pad=pad(f))

