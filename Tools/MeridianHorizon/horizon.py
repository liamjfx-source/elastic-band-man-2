"""Meridian Horizon. Freeform ceramics, cable structures and hanging gardens.

Coordinates are city metres. All paint uses Marquee's existing Lantern input
contract. Film and moving highlights use only that material's existing clock.
"""
from math import cos,sin,pi,tau,sqrt,radians,dist
from forms import Mesh

# Surface sRGB and independent optical gain. Most of the silhouette is unlit
# coloured ceramic so the structures also work in the daylight preview.
FINISH={
    'snow':('f2f8ef',.02),'milk':('fff0ca',.075),'opal':('9dd9e0',.04),
    'steel':('6689a5',0.),'shadow':('244765',0.),'deep':('0d2444',.015),
    'cable':('536883',.006),'brass':('d48a47',.009),'iris':('7260ca',.057),
    'saffron':('ffb435',.22),'fire':('fc6342',.07),'crimson':('bc244e',.04),
    'peach':('ffa97c',.08),'azure':('197acc',.068),'pool':('06afbf',.115),
    'kelp':('083c48',0.),'pine':('05644b',.014),'teal':('0a9481',.025),
    'jade':('25c493',.031),'bud':('88db73',.05),'lime':('c3f388',.082),
    'petal':('fa649d',.144),'orchid':('b03c94',.048),'blush':('ffbad3',.082),
    'sun':('ffcc58',.61),'ice':('51e6ff',.62),'halo':('fffbd3',.54),
    'aqua':('52f5bc',.49),'rose':('ff80a8',.53),'lilac':('ba93ff',.49),
}


def sub(a,b):return tuple(x-y for x,y in zip(a,b))
def add(a,b):return tuple(x+y for x,y in zip(a,b))
def mul(a,t):return tuple(x*t for x in a)
def mix(a,b,t):return add(a,mul(sub(b,a),t))
def dot(a,b):return sum(x*y for x,y in zip(a,b))
def cross(a,b):return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def unit(v):return mul(v,1./sqrt(dot(v,v)))
def curve(fn,n):return [fn(i/n) for i in range(n+1)]
def bez(a,b,c,d,n=12):
    def fn(t):
        p,q,r=mix(a,b,t),mix(b,c,t),mix(c,d,t)
        return mix(mix(p,q,t),mix(q,r,t),t)
    return curve(fn,n)


class Art(Mesh):
    def face(self,points,colour,uv=None):
        start=len(self.uv)
        super().face(points,colour,uv)
        if uv is None and len(self.uv)>start:
            top=max(v for _,v in self.uv[start:])
            self.uv[start:]=[(u,v-top-1) for u,v in self.uv[start:]]

    def strip(self,left,right,c,run=False):
        for i in range(len(left)-1):
            uv=None
            if run:
                a=.01+.98*i/(len(left)-1)
                b=.01+.98*(i+1)/(len(left)-1)
                uv=[(a,6.01),(b,6.01),(b,6.99),(a,6.99)]
            self.face([left[i],left[i+1],right[i+1],right[i]],c,uv)

    def rail(self,path,r,colour,n=7,run=False):
        """A tubular extrusion with a transported frame, including tight bends."""
        rings=[]
        old=None
        for i,p in enumerate(path):
            t=unit(sub(path[min(i+1,len(path)-1)],path[max(i-1,0)]))
            if old is None:old=(0.,0.,1.) if abs(t[2])<.88 else (1.,0.,0.)
            if abs(dot(t,old))>.999:old=(0.,0.,1.) if abs(t[2])<.88 else (1.,0.,0.)
            b=unit(cross(t,old))
            a=cross(b,t)
            old=a
            radius=r(i/(len(path)-1)) if callable(r) else r
            rings.append([add(p,add(mul(a,radius*cos(j*tau/n)),mul(b,radius*sin(j*tau/n))))
                          for j in range(n)])
        for j in range(n):
            self.strip([q[(j+1)%n] for q in rings],[q[j] for q in rings],colour,run)
        self.face(list(reversed(rings[0])),colour)
        self.face(rings[-1],colour)

    def stone(self,at,size,c,n=12,steps=6):
        def pos(a,h):
            return add(at,(size[0]*cos(a)*cos(h),size[1]*sin(a)*cos(h),size[2]*sin(h)))
        cuts=[[pos(i*tau/n,pi*(j/steps-.5)) for i in range(n)] for j in range(1,steps)]
        for a,b in zip(cuts,cuts[1:]):self.band(a,b,c)
        for side,ring in ((1,cuts[-1]),(-1,cuts[0])):
            for j in range(n):
                self.face([ring[j],ring[(j+side)%n],pos(0,side*pi/2)],c)

    def blade(self,root,tip,sweep,width,colours,vein=None,sections=9):
        """Rigid folded vane. Its two curved faces share a raised midrib."""
        tangent=unit(sub(tip,root))
        crease=mul(unit(cross(tangent,width)),.205*sqrt(dot(width,width)))
        left=[];right=[];mid=[]
        for i in range(sections+1):
            t=i/sections
            f=max(.008,sin(pi*t)**.79)
            p=add(mix(root,tip,t),mul(sweep,f))
            twist=mul(crease,f*(2*t-1)*1.45)
            left.append(add(sub(p,mul(width,f)),twist))
            right.append(sub(add(p,mul(width,f)),twist))
            mid.append(add(p,mul(crease,f)))
        self.strip(left,mid,colours[0])
        self.strip(mid,right,colours[1])
        if vein:self.rail(mid,vein[0],vein[1],5,True)


def bearings(site,buildings,m):
    """Four shoes per installation. Fit their flat backs to measured triangles."""
    ends=[]
    for support in site['supports']:
        b=buildings[support['address']]
        a=radians(b['yaw'])
        out=(-cos(a),-sin(a),0)
        span=.70 if not support['tier'] else b['depth']/2+1.01+dot(
            sub((b['at'][0],b['at'][1],0),support['contacts'][0]['face_m']),out)
        pair=[]
        for q in support['contacts']:
            foot=tuple(q['face_m'])
            end=add(foot,mul(out,span))
            m.box(mix(foot,end,.5),(span,.55,.071),'steel',b['yaw'])
            m.box(add(foot,mul(out,.094)),(.188,.93,.077),'shadow',b['yaw'])
            m.box(add(end,mul(out,-.088)),(.195,.658,.105),'brass',b['yaw'])
            m.box(end,(.123,.388,.134),'sun',b['yaw'])
            pair.append(end)
        ends.append(pair)
    return ends


def dawn_loom(m,site,b,ends):
    """Two skew gables hold an open loom. Pearl ribs frame a sunrise lens."""
    south,north=ends
    # Both banks have the same local Y order, but their front normals oppose.
    # Reverse the north pair to keep the west and east strands continuous.
    def arch(t,side):
        j=0 if side<0 else 1
        p=mix(south[j],north[1-j],t)
        k=4*t*(1-t)
        return add(p,(side*(6.48 if side<0 else 3.64)*k,0,
                      (13.94+side*1.52+1.64*sin(t*tau))*k**.634))
    for side in (-1,1):
        path=curve(lambda t:arch(t,side),48)
        # Small sockets at the real lintel. The expanded shoulders and
        # suspended keystone face the approaching player, not the road deck.
        m.rail(path,lambda t:.083+.303*sin(pi*t)**.69,'snow',10)
        for s in (-1,1):
            inset=curve(lambda t:add(arch(t,side),(s*(.058+.29*sin(pi*t)),0,-.057)),48)
            m.rail(inset,.058,'ice' if side<0 else 'sun',6,True)
        spur=curve(lambda t:add(arch(t,side),(side*.679*sin(pi*t),0,1.15*sin(pi*t))),42)
        m.rail(spur,lambda t:.064+.088*sin(pi*t),'opal',7)
        for k in range(1,14):
            t=k/14
            m.tube(arch(t,side),spur[3*k],.051,'steel',6)
    # Open along the centre. Each folded span turns through a different
    # angle, revealing gold undersides, blue recesses and the sky beyond.
    for bank in (-1,1):
        for i in range(7):
            t=.5+bank*(.103+i*.051)
            a=arch(t,-1)
            d=arch(t-.03*bank,1)
            r=sin(pi*t)
            bow=(0,-bank*(.334+.889*r),1.01+2.31*r)
            width=(0,bank*(.236+.552*r),.276*cos(i*1.73))
            m.blade(a,d,bow,width,('opal' if i%3 else 'pool','milk' if i%2 else 'snow'),
                    (.049,'halo' if i%3 else 'ice'),15)
            if i%2==0:
                m.rail(bez(a,add(a,(4.82,.52*bank,-1.2)),add(d,(-4.2,.82*bank,-1.6)),d),
                       .063,'brass',6)
    # A deep, angled aperture. Nested tines and enamel rim read as a
    # rising sun even when the shader is in its unlit daytime state.
    spine=arch(.5,-1)
    center=add(spine,(-.60,0,-2.727))
    def sun(a,r,depth):
        return add(center,(depth+.154*r*sin(a),r*cos(a),r*sin(a)))
    for radius,depth,thick,c in ((2.91,.03,.185,'snow'),(2.622,-.146,.079,'sun'),
                                 (2.797,.415,.097,'azure'),(2.32,.717,.062,'ice')):
        m.rail(curve(lambda t:sun(t*tau,radius,depth),50),thick,c,8,c in ('sun','ice'))
    for i in range(13):
        a=i*pi/12
        p=sun(a,2.96,.08)
        m.blade(p,sun(a,3.59+1.98*sin(a)**2,-.30),(-.38,.16,.1),
                (.04,-.205*sin(a),.205*cos(a)),('brass','saffron'))
    for k in range(6):
        a=tau*k/6
        m.tube(sun(a,2.914,.02),sun(a,2.32,.73),.064,'brass',6)
    for sign in (-1,1):
        m.tube(sun(1.57+sign*.73,2.89,.04),arch(.5-sign*.128,-1),.101,'steel',7)
    m.rail(curve(lambda t:sun(t*pi,1.57,-.08),26),.19,'sun',9,True)
    for j,r in enumerate((2.19,1.746,1.16)):
        p=lambda s:add(center,(-.11,s*r,-.11-.479*j))
        m.tube(p(-1),p(1),.086,'halo' if j!=1 else 'saffron',8)

def cloud_koi(m,site,b,ends):
    """A four-point kinetic-art mobile, with a folded tail and pearl scales."""
    center=tuple(site['origin'])
    theta=radians(113)
    def P(u,v,h):
        return add(center,(u*cos(theta)-v*sin(theta),u*sin(theta)+v*cos(theta),h))
    def delta(u,v,h):return sub(P(u,v,h),center)
    def ring(a):return P(3.94*cos(a),2.44*sin(a),12.882+.178*cos(a+.44))
    # One cable per structural shoe. The ring hangs below the lower bank.
    taps=[2.39,3.88,-.73,.73]
    for p,a in zip(ends[0]+ends[1],taps):
        q=ring(a)
        m.tube(p,q,.047,'cable',6)
        m.tube(p,mix(p,q,.08),.071,'brass',7)
        m.stone(q,(.137,.137,.161),'sun',9,4)
    m.rail(curve(lambda t:ring(t*tau),42),.103,'snow',8)
    m.rail(curve(lambda t:add(ring(t*tau),(0,0,-.109)),42),.039,'ice',6,True)
    for i in range(6):
        a=i*tau/6
        q=ring(a)
        r=P(2.81*cos(a),.694*sin(a),10.56)
        m.tube(q,r,.024,'steel',5)
        m.tube(q,mix(q,r,.23),.043,'saffron',6)
    # A narrow emerald spine, bone-coloured belly and overlapping enamel
    # cheeks. Elliptical ribs turn as the fish bends, including the tail.
    def body(u,t,inflate=1.):
        r=max(.005,sin(pi*(u+3.83)/8.02))**.578
        return P(u,.334*sin(.71*u)+1.173*r*cos(t)*inflate,
                 10.332+.138*cos(.91*u)+1.227*r*sin(t)*inflate)
    rings=[[body(-3.83+8.02*j/21,k*tau/20) for k in range(20)] for j in range(22)]
    for j,(a,d) in enumerate(zip(rings,rings[1:])):
        paints=['fire' if j>15 else 'milk' if j%7<4 else 'peach']*20
        paints[3:7]=['crimson','fire','fire','crimson'] if j>13 else ['pool','azure','azure','pool']
        paints[12:18]=['snow']*6
        m.band(a,d,tuple(paints))
    m.face(rings[-1],'fire')
    m.face(list(reversed(rings[0])),'milk')
    for side in (-1,1):
        for i in range(8):
            for k in range(3):
                u=-2.84+.628*i+.189*k
                a=(0 if side>0 else pi)+side*(k*.529-.434)
                rim=[body(u+du,a+da,1.049) for du,da in
                     ((-.373,.0),(-.033,-.228),(.339,-.134),(.339,.149),(-.033,.226))]
                mid=body(u,a,1.111)
                paint=('milk','peach','saffron','snow','fire')[(i+2*k)%5]
                for e in range(5):
                    m.face([rim[e],rim[(e+1)%5],mid],paint if e!=2 else 'brass')
        m.rail([body(-3.3+i*.245,pi*int(side<0)-side*.763,1.046) for i in range(28)],
               .049,'sun',6,True)
        # Convex eye with two separate catchlights and flying whiskers.
        eye=body(2.79,0 if side>0 else pi,1.078)
        for step,rad,c in ((0,.429,'milk'),(.101,.337,'deep'),(.191,.182,'azure')):
            m.stone(add(eye,delta(.015,side*step,.035)),(rad,rad,rad),c,12,6)
        m.stone(add(eye,delta(.072,.367*side,.091)),(.082,.082,.082),'halo',9,4)
        m.stone(add(eye,delta(-.078,.345*side,-.03)),(.036,.036,.036),'ice',7,4)
        m.rail(bez(P(3.96,.34*side,10.11),P(5.49,.926*side,10.14),
                   P(4.616,2.48*side,9.19),P(3.16,2.704*side,9.49)),
               lambda t:.094-.062*t,'sun',7,True)
        for i in range(3):
            m.blade(P(1.03-.42*i,.879*side,10.23),P(-.55-i*.57,(3.38-i*.36)*side,10.91-.38*i),
                    delta(.16,.23*side,-.47),delta(.466,.236*side,.155),
                    ('azure' if i==1 else 'fire','saffron' if i==1 else 'peach'),(.034,'halo'))
        # A forked pennant, visible through the aperture from below.
        for i in range(3):
            m.blade(P(-3.21,-.09,10.14),P(-7.04+.6*i,side*(2.08-.516*i),10.62+side*.636-.279*i),
                    delta(-.217,-.71*side,.628),delta(.12,.427*side,.306),
                    ('fire' if i%2==0 else 'crimson','peach' if i else 'saffron'),(.046,'sun'))
    m.rail([P(4.177-.246*t*t,.331*t,10.065+.124*t*t) for t in [-1.,-.5,0.,.5,1.]],.049,'deep',6)
    for j in range(5):
        m.blade(P(1.19-.64*j,0,11.16),P(.74-j*.821,.169,12.28-.166*j),
                delta(.031,0,.134),delta(.38,.08,.17),('pool','opal'),(.033,'ice'))
    # Beaded ribbons hang clear of the pavements. A vivid teal tail and
    # a trail of bubbles keep the lower silhouette legible from the road.
    for i in range(4):
        top=ring(3.53+i*.479)
        r=.129+.04*i
        end=add(top,(0,0,-3.73-.266*(i%3)))
        m.tube(top,end,.014,'cable',5)
        m.stone(end,(r,r,r),'pool' if i%2 else 'opal',10,5)
        m.stone(add(end,(0,0,.47)),(.071,.071,.071),'halo',8,4)


def pearl_cascade(m,site,b,ends):
    """A climbing pair of planted ceramic shells on the Second Hand sail."""
    building=b['M0823']
    theta=radians(building['yaw'])
    # X points outward from the front. Y follows the real straight chord.
    def vector(x,y,z):
        return (-cos(theta)*x-sin(theta)*y,-sin(theta)*x+cos(theta)*y,z)
    def P(x,y,z):
        return add((*building['at'],0),vector(building['depth']*.5+x,y,z))
    def pot(side,j,y,z,length):
        # Hollow seed shapes with a pointed keel, no tread, ramp or deck.
        root=P(1.71,side*y,z)
        rows=[]
        for k in range(19):
            t=k/18
            a=sin(t*pi)**.71
            rows.append([add(root,vector(.321*a+xx*a,side*(t-.5)*length,
                                  1.409*(1-a)+.635*t+dz*a))
                         for xx,dz in ((-.71,.15),(-.33,-.851),(.49,-1.57),(.95,-.91),
                                       (1.15,.28),(.853,.461),(.49,.13),(-.246,.057))])
        for r,q in zip(rows,rows[1:]):m.band(r,q,('steel','opal','snow','snow','brass','milk','pine','kelp'))
        m.rail([r[4] for r in rows],.086,'aqua' if j%2 else 'sun',6,True)
        m.rail([r[2] for r in rows],.112,'opal',6)
        for k in (4,13):
            end=rows[k][0]
            m.rail(bez(add(root,vector(-.15,-side*1.1,3.61)),add(root,vector(.41,0,2.31)),
                       add(end,vector(.62,0,1.68)),end),.093,'brass',6)
        # Organised fans of folded leaves. The rosettes and trailing vines
        # are individually modelled with daylight contrast and shaded backs.
        for k in (3,6,9,12,15):
            seed=mix(rows[k][5],rows[k][7],.56)
            for i in range(9):
                a=tau*(i/9.+.027*k+.094*j)
                extent=.78+.44*sin(i*4.03+j)
                h=1.3+1.457*(.5+.5*cos(i*1.349+k))
                tip=add(seed,vector(.604*extent*cos(a),1.34*extent*sin(a),h))
                m.blade(seed,tip,vector(-.096,.202*sin(a),.556),
                        vector(-.265*sin(a),.39*cos(a),.087),
                        (('teal','pine','jade')[i%3],('jade','bud','lime')[(i+k)%3]),sections=5)
            if k in (6,12):
                flower=add(seed,vector(.584,.22,2.514))
                m.tube(seed,flower,.047,'pine',6)
                for i in range(8):
                    a=i*tau/8
                    m.blade(flower,add(flower,vector(.027,.937*cos(a),.912*sin(a))),
                        vector(.274,0,.134),vector(.067,-.233*sin(a),.235*cos(a)),
                        ('petal' if i%2 else 'orchid','blush'),sections=5)
                m.stone(add(flower,vector(.221,0,0)),(.24,.24,.24),'sun',9,5)
            p=rows[k][4]
            path=curve(lambda t:add(p,vector(.113+.257*sin(t*pi),.28*sin(t*5.94+j),
                                -t*(2.46+.123*k+1.03*(j%2)))),10)
            m.rail(path,.041,'pine',5)
            for i,q in enumerate(path[1:]):
                toward=1 if i%2 else -1
                m.blade(q,add(q,vector(.282,.487*toward,-.665)),vector(.095,0,-.12),
                        vector(.09,.179,.105*toward),('teal','bud' if i%3 else 'jade'),sections=4)
            m.stone(path[-1],(.101,.101,.159),'aqua',8,4)
    for idx,side in enumerate((-1,1)):
        a=ends[0][idx]
        d=ends[1][idx]
        # Double twisted tendons connect both real floor bands. One sweep
        # continues down into a tapered hanging garden below the first lip.
        top=bez(a,P(1.49,side*15.2,30.3),P(2.47,side*12.1,47.3),d,32)
        bottom=bez(a,P(1.99,side*12.5,26.),P(2.61,side*10.6,18.5),P(1.71,side*5.6,15.9),22)
        for path in (top,bottom):
            m.rail(path,lambda t:.18+.257*sin(pi*t),'snow',9)
            m.rail([add(q,vector(.18+.258*sin(pi*i/(len(path)-1)),0,0))
                    for i,q in enumerate(path)],.073,'aqua',6,True)
            m.rail([add(q,vector(.166,side*.658*sin(pi*i/(len(path)-1)),.07))
                    for i,q in enumerate(path)],.092,'brass',6)
        for j,(frac,y,z,size) in enumerate(((.58,6.18,18.54,8.82),(.157,8.063,28.466,10.26),
                                           (.536,9.13,36.281,10.71),(.873,6.841,44.514,9.24))):
            z+=.86 if side==1 else 0
            path=bottom if j==0 else top
            tap=path[round(frac*(len(path)-1))]
            root=P(1.56,side*(y-1.1),z+3.61)
            m.rail(bez(tap,add(tap,vector(.236,-1.01*side,1.461)),
                       add(root,vector(-.448,1.392*side,1.015)),root),.163,'steel',7)
            pot(side,j,y,z,size)
        for i in range(5):
            root=top[-3-i]
            m.blade(root,P(1.64,side*(7.53+1.563*i),58.8-2.37*i),
                    vector(.638,1.4*side,.081),vector(.265,.904*side,.237),
                    ('pool','opal' if i%2 else 'milk'),(.063,'rose' if i%2 else 'halo'),12)


def sculpt(site,buildings):
    m=Art()
    ends=bearings(site,buildings,m)
    {'DawnLoom':dawn_loom,'CloudKoi':cloud_koi,'PearlCascade':pearl_cascade}[site['id']](m,site,buildings,ends)
    return m

