"""Calderwick metric surfaces. Adapted from our original Meridian #101
mesh helpers at 4eee09c. UE triangles are reversed once, at ingestion."""
from math import cos,sin,radians,hypot,tau,pi,sqrt
from collections import defaultdict

PAINT={
    'soot':'201d21','iron':'30353a','rail':'333b3c','black':'14171f','joint':'43444b',
    'alloy':'aeb6b4','lead':'535961','slate':'414351','zinc':'738189','steel':'657986',
    'basalt':'353036','lava':'ec4918','ember':'ff822a','core':'ffe6a1','pumice':'51423f',
    'clinker':'251e22','dust':'69595b','sulphur':'bc9c50','fume':'7e645a','ash':'454048',
    'barn':'663532','brick':'97503b','smog':'783d34','terracotta':'ba6949','cream':'eddbc0',
    'buff':'b9a381','stone':'ad9e8f','ashlar':'897e72','bone':'d4d7cb','chalk':'eeece6',
    'rust':'9e4e32','verdigris':'466d63','bronze':'ae7951','brass':'c79f5a','gold':'e3b459',
    'teak':'825437','oak':'b28253','walnut':'573732','felt':'334537','coal':'231f24',
    'road':'343438','asphalt':'373a41','path':'9b918a','kerb':'bdb5ab','cycle':'5f403e',
    'pave':'757374','peat':'554d42','fern':'456141','orchard':'536739','cedar':'324635',
    'sage':'798450','leaf':'a27136','paint':'eddfc8','water':'23434c','marsh':'38483c',
    'red':'ae2726','dried':'831924','green':'23423b','petrol':'235458','navy':'2a3847',
    'ward':'b5d3c8','tile':'71968e','violet':'584863','marine':'305365','linen':'ede4d2',
    'glass':'719498','tint':'233846','frost':'8fabaa','mirror':'556570','sky':'495b67',
    'lamp':'ffd697','office':'d6f2ee','exit':'56c6a8','alarm':'ff341a','amber':'ffae22',
    'toxic':'bbfa52','plasma':'76dddf','signal':'fff0cc','blue':'2476a6','shock':'ff571c',
}
GLOW={'lamp':.48,'office':.42,'exit':.53,'alarm':.94,'amber':.92,'signal':.79,
      'lava':.66,'ember':.85,'core':1.,'toxic':.42,'plasma':.46,'shock':.8}

def add(a,b): return tuple(x+y for x,y in zip(a,b))
def mul(a,k): return tuple(x*k for x in a)
def sub(a,b): return tuple(x-y for x,y in zip(a,b))
def cross(a,b):
    return (a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0])
def norm(a):
    v=hypot(*a)
    return mul(a,1/v) if v>1e-9 else (0,0,0)
def circle(rx,ry,n=24):
    return [(rx*cos(tau*i/n),ry*sin(tau*i/n)) for i in range(n)]
def rounded(d,w,r,steps=4):
    a,b=d*.5,w*.5; r=min(r,a*.97,b*.97)
    return [(x+r*cos((q+i/steps)*pi/2),y+r*sin((q+i/steps)*pi/2))
            for q,(x,y) in enumerate(((a-r,b-r),(-a+r,b-r),(-a+r,-b+r),(a-r,-b+r)))
            for i in range(steps+1)]
def ring(profile,z=0,x=0,y=0,factor=1):
    return [(x+a*factor,y+b*factor,z) for a,b in profile]

class Mesh:
    def __init__(self):
        self.points=[]
        self.faces=[]
        self.colours=[]
        self.uv=[]

    def face(self,points,colour,uv=None):
        n=len(self.points)
        if len(points)<3: return
        if uv is None:
            # Default planar coordinates keep a metre consistent on every lot.
            normal=cross(sub(points[1],points[0]),sub(points[2],points[0]))
            k=max(range(3),key=lambda i:abs(normal[i]))
            u,v=((1,2),(0,2),(0,1))[k]
            uv=[(p[u],p[v]) for p in points]
        self.points.extend(points)
        self.uv.extend(uv)
        self.colours.extend([colour]*len(points))
        for i in range(1,len(points)-1):
            if hypot(*cross(sub(points[i],points[0]),sub(points[i+1],points[0])))>1e-8:
                self.faces.append((n,n+i,n+i+1))

    def band(self,bottom,top,colour,close=True,panels=False):
        for i in range(len(bottom) if close else len(bottom)-1):
            j=(i+1)%len(bottom)
            points=[bottom[i],bottom[j],top[j],top[i]]
            uv=None
            if panels:
                a,b=hypot(*sub(points[0],points[1])),hypot(*sub(points[0],points[3]))
                uv=[(0,0),(a,0),(a,b),(0,b)]
            self.face(points,colour[i%len(colour)] if isinstance(colour,tuple) else colour,uv)

    def loft(self,sections,colour,closed=True):
        if closed:self.face(list(reversed(sections[0])),colour if isinstance(colour,str) else colour[0])
        for a,b in zip(sections,sections[1:]):self.band(a,b,colour)
        if closed:self.face(sections[-1],colour if isinstance(colour,str) else colour[0])

    def box(self,at,size,colour,yaw=0):
        d,w,h=size
        a=radians(yaw);c,s=cos(a),sin(a)
        profile=[(at[0]+x*c-y*s,at[1]+x*s+y*c)
                 for x,y in ((-d/2,-w/2),(d/2,-w/2),(d/2,w/2),(-d/2,w/2))]
        self.loft([ring(profile,at[2]-h/2),ring(profile,at[2]+h/2)],colour)

    def slab(self,at,size,r,colour,steps=3):
        d,w,h=size
        p=rounded(d,w,r,steps)
        self.loft([ring(p,at[2]-h/2,*at[:2]),ring(p,at[2]+h/2,*at[:2])],colour)

    def tube(self,a,b,r,colour,n=10,r2=None):
        w=norm(sub(b,a))
        u=norm(cross((0,0,1) if abs(w[2])<.92 else (1,0,0),w))
        v=cross(w,u)
        dirs=[add(mul(u,c),mul(v,s)) for c,s in circle(1,1,n)]
        self.loft([[add(pt,mul(d,rad)) for d in dirs] for pt,rad in ((a,r),(b,r if r2 is None else r2))],colour)

    def hoop(self,at,outer,inner,h,colour,n=36):
        x,y,z=at
        p,q=circle(outer,outer,n),circle(inner,inner,n)
        out=[ring(p,z+e,x,y) for e in (-h/2,h/2)]
        inside=[ring(q,z+e,x,y) for e in (-h/2,h/2)]
        for a,b in ((out[0],out[1]),(inside[1],inside[0]),(out[1],inside[1]),(inside[0],out[0])):
            self.band(a,b,colour)

    def paste(self,source,at=(0,0,0),yaw=0):
        n=len(self.points)
        c,s=cos(radians(yaw)),sin(radians(yaw))
        self.points.extend((x*c-y*s+at[0],x*s+y*c+at[1],z+at[2]) for x,y,z in source.points)
        self.faces.extend((a+n,b+n,c+n) for a,b,c in source.faces)
        self.uv.extend(source.uv)
        self.colours.extend(source.colours)

    def pack(self,origin=(0,0,0)):
        # Palette indexing prevents a material draw call per trim colour.
        palette=sorted(set(self.colours))
        ids={c:i for i,c in enumerate(palette)}
        rows=[[round(x-origin[0],4),round(y-origin[1],4),round(z-origin[2],4),
               ids[col],round(u,4),round(v,4)]
              for (x,y,z),col,(u,v) in zip(self.points,self.colours,self.uv)]
        return dict(palette=palette,vertices=rows,triangles=self.faces)

class Parts(defaultdict):
    def __init__(self):
        super().__init__(Mesh)

def crest(m,x,y,z,r,front=-1):
    # A white slit inside two broken red arcs. Drawn in the wall's YZ plane.
    m.box((x,y,z),(.023*r,.118*r,1.66*r),'signal')
    for side in (-1,1):
        def p(a):
            return (x+front*r*.018,y+side*r*cos(a),z+r*sin(a))
        for i in range(14):
            m.tube(p(-1.33+i*.19),p(-1.33+(i+1)*.19),.077*r,'alarm',6)

def debris(m,at,radii,seed,palette):
    import random
    rng=random.Random(seed)
    x,y,z=at
    a,b,c=radii
    levels=[]
    for h,w in [(-.94,.29),(-.51,.87),(-.04,1),(.64,.78),(.95,.32)]:
        levels.append([(x+u*w*rng.uniform(.76,1.2),y+v*w*rng.uniform(.78,1.22),z+c*(h+rng.uniform(-.051,.051)))
                       for u,v in circle(a,b,10)])
    m.loft(levels,palette)
