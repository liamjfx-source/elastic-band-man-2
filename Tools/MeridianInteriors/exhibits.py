"""Six different window-scale reliefs and suspended installation pieces.

Reliefs use the wall as the YZ plane. X is negative towards the visitor.
The mobile components hang inside the central track, clear of the four
existing P02 ceiling lights. No moving parts or extra light components.
"""
from math import sin, cos, pi, tau, hypot
from forms import Mesh, add, sub, mul
from lamp_street import ink
from finish import ribbon
from starling import model, pose, plaque, enamel, silk, crystal


def stroke(m, x, coords, r, tone):
    ribbon(m,[(x,y,z) for y,z in coords],r,tone,5)


def wheel(m, x, y, z, radius, tone, spokes, teeth=False):
    enamel(m,x,y,z,radius,.064*radius,tone,36)
    enamel(m,x,y,z,radius*.81,.029*radius,'bone',32)
    for i in range(spokes):
        a=tau*i/spokes
        uy,uz=cos(a)*radius,sin(a)*radius
        m.tube((x,y,z),(x,y+uy*.96,z+uz*.96),.029*radius,tone,6)
    m.tube((x+.015,y,z),(x-.021,y,z),radius*.194,tone,16)
    m.tube((x-.022,y,z),(x-.038,y,z),radius*.113,'inkLine',12)
    if teeth:
        for i in range(spokes*3):
            a=tau*i/(spokes*3)
            c,s=radius*cos(a),radius*sin(a)
            m.tube((x,y+.972*c,z+.972*s),(x,y+1.081*c,z+1.081*s),.064*radius,tone,5)


def wind(m,p):
    # Brass take-up and pay-off wheels. The accent yarn visibly changes
    # direction at each ceramic guide before reaching the take-up spool.
    wheel(m,-.145,-1.63,1.44,.86,'brass',8)
    wheel(m,-.145,1.63,1.44,.86,'brass',8)
    for i in (-1,1):
        wheel(m,-.127,i*.71,.881,.291,'brightCopper',7,True)
        for j in range(4):
            y=i*(1.63+.63*cos(j*pi/2))
            z=1.44+.63*sin(j*pi/2)
            enamel(m,-.188,y,z,.072,.012,'honey',10)
    for j in range(3):
        thread=[(-1.63,2.12-j*.052),(-.62,1.41-j*.054),(-.11,1.96-j*.054),
                (.42,1.36-j*.054),(1.63,2.12-j*.052)]
        stroke(m,-.222,thread,.016,(p.neon,p.second,'bone')[j])
        if j==1:
            for y,z in thread[1:-1]:
                enamel(m,-.215,y,z,.108,.027,'cotton',16)
    plaque(m,-.159,0,.66,.67,.36,.045,.091,'brass')
    ink(m,-.188,0,.66,'01',.45,.21,'inkLine')


def wings(m,p):
    # A continuous paper-fold diagram. Each station adds a fold.
    for i in range(3):
        y=(i-1)*1.79
        for s in (-1,1):
            flap=[(-.144,y,2.223),(-.208,y+s*(.682-i*.103),1.387),
                  (-.178,y+s*(.427-i*.106),.82),(-.218,y,.742)]
            m.face(flap if s>0 else flap[::-1],(p.stock[2*i],p.stock[2*i+1])[s>0])
            stroke(m,-.244,[(y,2.22),(y+s*(.454-i*.13),1.318),(y,.745)],.013,'halo')
            if i>0:
                stroke(m,-.251,[(y+s*.064,2.04),(y+s*.064,.94)],.010,p.neon)
        for k in range(6):
            z=1.+.163*k
            stroke(m,-.257,[(y,z),(y,z+.072)],.01,'ink')
        if i<2:
            u=y+.88
            stroke(m,-.14,[(u-.08,1.26),(u+.055,1.432),(u-.08,1.57)],.021,p.second)


def type_case(m,p):
    # Two real registration targets, eight raised dies, four inks. Each die
    # is a tiny block of the name that the children picked for their kite.
    for i,char in enumerate('STARLING'):
        y=(i-3.5)*.547
        z=1.47+.102*sin(i*.8)
        plaque(m,-.13,y,z,.498,.723,.082,.037,p.stock[i%4])
        plaque(m,-.18,y,z,.446,.666,.028,.024,'press')
        ink(m,-.207,y,z,char,.352,.45,'halo')
        ink(m,-.161,y,.796,'0'+str(i+1),.22,.118,p.stock[i%4])
    for s in (-1,1):
        y=2.459*s
        enamel(m,-.16,y,1.47,.151,.018,'bone',24)
        for u in (0,1):
            stroke(m,-.178,[(y-.224*u,1.47-.224*(1-u)),(y+.224*u,1.47+.224*(1-u))],.011,p.second)
    for i,t in enumerate(p.stock[:4]):
        y=(i-1.5)*1.02
        plaque(m,-.144,y,2.135,.956,.155,.044,.045,t)


def timepiece(m,p):
    for s in (-1,1):
        wheel(m,-.13,s*1.44,1.47,.469,'brightCopper',8,True)
        wheel(m,-.14,s*2.109,1.73,.208,'brass',6,True)
        wheel(m,-.14,s*2.19,1.022,.33,'oxidised',7,True)
    z=1.446
    enamel(m,-.151,0,z,.916,.062,'brightCopper',48)
    enamel(m,-.157,0,z,.85,.012,p.neon,48)
    for i in range(60):
        a=i*tau/60
        u,v=sin(a),cos(a)
        k=.688 if i%5==0 else .771
        stroke(m,-.174,[(k*u,z+k*v),(.808*u,z+.808*v)],
               .019 if i%5==0 else .008,'bone' if i%5==0 else 'brightCopper')
    # A fixed shop emblem at ten past ten, independent of game time.
    for i,(t,k) in enumerate(((10+10/60,.456),(2,.651))):
        a=t*tau/12
        stroke(m,-.189-.023*i,[(-.1*sin(a),z-.1*cos(a)),(k*sin(a),z+k*cos(a))],.026,'halo')
    m.tube((-.16,0,z),(-.253,0,z),.071,'brass',12)


def keel(m,p):
    for i in range(3):
        y=(i-1)*1.701
        top=2.21-.16*abs(i-1)
        m.tube((-.198,y,.954),(-.198,y,top),.018,'brass',6)
        for side in (-1,1):
            edges=[(-.142,y+side*.04,top-.062),(-.15,y+side*.04,1.061)]
            corners=[edges[0],(-.14,y+side*(.695 if side>0 else .51),1.156)]
            rows=5
            prev=None
            for j in range(rows+1):
                t=j/rows
                point=lambda a,b:add(mul(a,1-t),mul(b,t))
                a=point(*edges)
                b=point(*corners)
                mid=add(mul(add(a,b),.5),(-.115*t,0,0))
                cur=(a,mid,b)
                if prev:
                    for k in (0,1):
                        q=[prev[k],prev[k+1],cur[k+1],cur[k]]
                        m.face(q if side>0 else q[::-1],
                               p.stock[(i+2*k+int(side>0))%6] if j!=3 else 'cotton')
                prev=cur
        stroke(m,-.219,[(y-.652,1.002),(y-.399,.828),(y+.419,.828),(y+.738,1.002)],.035,'oak')
    for j in range(2):
        stroke(m,-.187,[(k*.13,.626+.067*sin(k*.643+j*.6)-.09*j)
                         for k in range(-19,20)],.015,p.second if j else p.neon)


def ephemeris(m,p):
    for j in range(3):
        a=(j-1)*.324
        def orbit(t):
            y=2.31*cos(t)
            z=(.319+.056*j)*sin(t)
            return (y*cos(a)-z*sin(a),1.45+y*sin(a)+z*cos(a))
        stroke(m,-.149-.024*j,[orbit(tau*i/60) for i in range(61)],.013,p.stock[j+1])
        for k in range(3):
            y,z=orbit(tau*k/3+j*.762)
            crystal(m,(-.205,y,z),.054+.024*k,p.stock[(j+k)%6],7)
    enamel(m,-.212,0,1.45,.539,.026,'brass',44)
    gem=Mesh()
    crystal(gem,(0,0,0),.363,'sunGlass',12)
    pose(m,gem,(-.216,0,1.45),(.245,1,1))


def frieze(m,p):
    (wind,wings,type_case,timepiece,keel,ephemeris)[p.number-1](m,p)

def cable(m,x,y,z,tone):
    m.tube((x,y,z),(x,y,3.935),.012,'graphite',5)
    m.tube((x,y,3.899),(x,y,3.955),.075,tone,8,.1)


def canopy(m,p,d,w):
    # Occupies only the middle 66% of the width. The north/south banks
    # remain outside the pre-existing panel lights at +/-0.58*w.
    reach=d*.677
    def station(i,n):
        return reach*(2*i/(n-1)-1)
    for s in (-1,1):
        y=s*2.145
        m.tube((-reach-.45,y,3.905),(reach+.45,y,3.905),.043,p.field,7)
        for i in range(6):
            x=station(i,6)
            m.tube((x,y,3.921),(x,y,3.766),.066,p.rim,9,.112)
            m.tube((x,y,3.766),(x,y,3.742),.098,'halo',9,.089)

    if p.number==1:
        # A yarn winding line. The two directions cross at different heights.
        for i in range(5):
            x=station(i,5)
            y=(-1)**i*.793
            cable(m,x,y,3.254,p.rim)
            pose(m,model(1,p.stock[i],True),(x,y,3.178),.826,roll=(-1)**i*16.)
        for s in (-1,1):
            line=[(station(i,81),s*1.16*cos(pi*i/20),3.15+.111*s+.19*sin(i*pi/10))
                  for i in range(81)]
            ribbon(m,line,.029,p.neon if s>0 else p.second,6)
    elif p.number==2:
        for i in range(12):
            t=i/11
            x=station(i,12)
            y=1.24*sin(t*2*tau)
            z=3.017+.206*cos(t*tau)
            cable(m,x,y,z,p.rim)
            pose(m,model(2,p.stock[i%6],True),(x,y,z),.98 if i%3 else 1.24,
                 yaw=37*cos(t*2*tau),roll=14*sin(t*2*tau),pitch=-6)
    elif p.number==3:
        # Suspended, offset printer's rollers. End journals really touch
        # the suspension straps. Colour bars echo the letterpress wall.
        for i in range(7):
            x=station(i,7)
            col=p.stock[i%4]
            y=.56*sin(i)
            z=3.229+.075*cos(i)
            length=1.41+.32*sin(i*.82)
            m.tube((x,y-length,z),(x,y+length,z),.182,col,18)
            for s in (-1,1):
                v=y+s*length
                cable(m,x,v,z,p.rim)
                m.tube((x,v,z),(x,v+s*.088,z),.225,p.rim,16,.157)
                m.tube((x,v+s*.087,z),(x,v+s*.123,z),.116,'halo',10)
            for j in range(4):
                y0=y-length+.27+j*.23
                m.tube((x,y0,z),(x,y0+.039,z),.185,'bone',16)
    elif p.number==4:
        for i in range(11):
            x=station(i,11)
            y=1.031*sin(i*pi*.4)
            z=3.18+.12*sin(i*.843)
            k=.85-.032*i
            cable(m,x,y,z+.38*k,p.rim)
            pose(m,model(4,p.stock[i%6],True),(x,y,z),k,roll=7*cos(i))
        for s in (-1,1):
            m.hoop((s*reach*.51,0,3.744),1.72,1.675,.044,'brightCopper',44)
            m.hoop((s*reach*.51,0,3.707),1.711,1.69,.031,p.neon,44)
            for a in range(4):
                cable(m,s*reach*.51+1.7*cos(a*pi/2),1.7*sin(a*pi/2),3.731,p.rim)
    elif p.number==5:
        for j in range(-2,3):
            left,right=[],[]
            for i in range(41):
                x=station(i,41)
                u=i*pi/10
                y=j*.743+.16*sin(u+j*.21)
                z=3.111+.249*cos(u)+.078*sin(u+j)
                left.append((x,y-.272,z-.117*sin(u+j*.372)))
                right.append((x,y+.272,z+.117*sin(u+j*.372)))
                if i%20==0:
                    cable(m,x,y,z,p.rim)
            silk(m,left,right,[p.stock[j+2]],'textile' if j%2 else p.stock[j+2])
            ribbon(m,right,.016,p.neon if j%2 else 'bone',5)
    else:
        for j in range(3):
            x=station(j,3)
            for i in range(2):
                disk=Mesh()
                disk.hoop((0,0,0),1.61-i*.35,1.575-i*.35,.029,
                          'brass' if i else p.second,40)
                pose(m,disk,(x,0,3.294),roll=(1-2*i)*13,yaw=34*j)
            for i in range(5):
                a=tau*(i/5.+.15*j)
                u,v=x+1.111*cos(a),1.111*sin(a)
                z=3.12+.192*cos(a+j)
                cable(m,u,v,z,p.rim)
                crystal(m,(u,v,z),.134+.065*(i%2),p.stock[(i+j)%6],10)
            cable(m,x,0,3.227,p.rim)
            crystal(m,(x,0,3.186),.425,p.stock[2*j],14)

