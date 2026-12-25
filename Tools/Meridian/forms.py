"""Original metric geometry shared by the editor bake and the vehicle source.

Coordinates use Unreal axes. Faces below are outward right-hand ordered.
Reverse each triangle exactly once when passing to Geometry Script.
"""
from math import cos, sin, radians, hypot, tau, pi, sqrt
from collections import defaultdict

# Hex is sRGB. Alpha in the editor is a separate light mask, never opacity.
PAINT={
    'carbon':'15232d','graphite':'273746','joint':'415767','rim':'a6bbbe','alloy':'aebec7',
    'bronze':'b08255','copper':'da915d','ochre':'d9a04e','ceramic':'ece6d7','chalk':'d2d8cd',
    'ivory':'f4eee1','slate':'354959','ash':'797977','lime':'d3dc76','red':'b94036',
    'swift':'dd6135','skylark':'d8e5df','sapphire':'164370','lagoon':'1d8385',
    'canopy':'204252','tint':'0d2634','smoke':'395864','glass':'79a5ae','lake':'1a5365',
    'brick':'9a5943','charbrick':'69443c','stone':'bfb09e','timber':'a1724b','oak':'d2a16c',
    'peat':'505f4b','cedar':'284e44','fern':'527d5e','sage':'729478','orchard':'91a467',
    'asphalt':'373e43','path':'a8aaa5','kerb':'d8d7c8','cycle':'376a68','pave':'999b96',
    'paint':'efe6cd','gold':'e6b249','roof':'53606a','sofa':'51868b','plum':'7f4e60',
    'lamp':'ffe5b0','sun':'ffd04e','ice':'82f3ff','tail':'f44440','mint':'8ef6c1',
    'pearl':'e5dbce','mist':'92a7a7','rose':'d19982','sky':'6996aa','door':'44706c',
    'ocean':'3a6579','indigo':'50627b','navy':'243456','marble':'e2dac8',
}
GLOW={'lamp':.33,'sun':.56,'ice':.65,'tail':.62,'mint':.46}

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
