"""Local -X faces a street viewer. Screen right is +Y. Units are metres.

A panel is a set of moulded shells, bent trim, metal sides and raised letters.
The few moving pixels use their own islands in UV0. All lettering is geometry.
"""
from functools import lru_cache
from math import cos, sin, pi, tau, hypot, radians
from shapely import LineString, Polygon, get_parts, unary_union, constrained_delaunay_triangles
from shapely.geometry.polygon import orient
from forms import Mesh
from lamp_street import PEN


# Aperture colours are sRGB. Alpha holds optical gain, never transparency.
COLOUR = {
    'black':'080e20','mid':'111e38','back':'243750','case':'3c526b',
    'side':'526d86','foil':'a5c4d9','pearl':'e8f8ff','warm':'fff0bc',
    'haze':'8aabc9','white':'f1fcff','cream':'fff4ce','ink':'0a1324',
    'neon':'14e9ff','mint':'61ffbc','gold':'ffbe40','salmon':'ff6c5a',
    'pink':'ff479b','lime':'caf744','violet':'b281ff','laser':'6ca7ff',
    'blue':'184ad7','marine':'02385a','tide':'066875','fern':'055547',
    'plum':'501548','aubergine':'32155a','rust':'6d2034','spice':'b23236',
    'sky':'4064da','petal':'ffa4cc','tomato':'f54336','squash':'f87f29',
    'blueberry':'3a2196','berry':'c63383','jade':'158e89','corn':'ffe16d',
    'rind':'ffbf57','celadon':'36db94','grape':'742ab2','tangerine':'fc6e25',
    'pinkGlass':'db6aaa','iceGlass':'62c8e9','greenGlass':'42ccae','gel':'7989f5',
    'curb':'6ac6d3','lane':'94e6cc','inlay':'1b4e65','cross':'ffd781',
    'lampWhite':'fff3d6','sodium':'ffaf4b','cool':'91dfff','deck':'284766',
}
GAIN = {
    'pearl':.12,'warm':.42,'white':.54,'cream':.48,'neon':.78,'mint':.67,
    'gold':.72,'salmon':.64,'pink':.72,'lime':.59,'violet':.75,'laser':.69,
    'haze':.10,'petal':.22,'corn':.26,'rind':.16,'celadon':.27,'squash':.18,
    'pinkGlass':.25,'iceGlass':.28,'greenGlass':.27,'gel':.27,'blue':.15,
    'curb':.29,'lane':.23,'cross':.46,'inlay':.026,'lampWhite':.83,
    'sodium':.58,'cool':.68,'foil':.025,'sky':.15,'tomato':.19,
}


class Art(Mesh):
    """V below 2 is conventional art. Higher V selects a shielded effect."""
    def face(self, points, colour, uv=None):
        if uv is not None:
            super().face(points,colour,uv)
            return
        start=len(self.uv)
        super().face(points,colour)
        # Keep physical coordinates for flat hardware but reserve positive V
        # for controlled screens. A common offset preserves all face tangents.
        if len(self.uv)>start:
            top=max(v for u,v in self.uv[start:])
            self.uv[start:]=[(u,v-top-1.) for u,v in self.uv[start:]]


def circle(y,z,ry,rz,n=24,start=0.):
    return [(y+ry*cos(start+tau*k/n),z+rz*sin(start+tau*k/n)) for k in range(n)]


def rounded(y,z,w,h,r,steps=3):
    r=min(r,w*.499,h*.499)
    pts=[]
    for i,(sx,sy) in enumerate(((1,1),(-1,1),(-1,-1),(1,-1))):
        for k in range(steps+1):
            a=(i+k/steps)*pi/2
            pts.append((y+sx*(w*.5-r)+r*cos(a),z+sy*(h*.5-r)+r*sin(a)))
    return pts


def arc(y,z,ry,rz,a,b,n=14):
    return [(y+ry*cos(radians(a+(b-a)*k/n)),z+rz*sin(radians(a+(b-a)*k/n))) for k in range(n+1)]


def ccw(pts):
    return list(pts) if sum(a*d-b*c for (a,b),(c,d) in zip(pts,pts[1:]+pts[:1]))>=0 else list(reversed(pts))


@lru_cache(None)
def glyph(letter,bold):
    """Machine-cut stroke union. Preserve the counters of B, A, O, 8, etc."""
    weights=(.484,.727,.924)
    paths=[]
    for stroke in PEN[letter].split():
        pts=[(int(stroke[i]),8-int(stroke[i+1])) for i in range(0,len(stroke),2)]
        paths.append(LineString(pts).buffer(weights[bold],quad_segs=2,cap_style='square',
                                            join_style='bevel' if bold==2 else 'round'))
    faces=[]
    loops=[]
    for p in get_parts(unary_union(paths)):
        p=orient(p,sign=1.)
        for ring in [p.exterior,*p.interiors]:
            loops.append(list(ring.coords)[:-1])
        for tri in get_parts(constrained_delaunay_triangles(p)):
            faces.append(ccw(list(tri.exterior.coords)[:3]))
    return faces,loops


class Panel:
    """Coordinates on a design drawing. Depth runs towards the viewer."""
    def __init__(self,m,at,scale=1.):
        self.m,self.at,self.k=m,at,scale

    def point(self,p,t):
        return (self.at[0]-t,self.at[1]+p[0]*self.k,self.at[2]+p[1]*self.k)

    def face(self,pts,c,t,mode=0,box=None):
        # Fan triangulation is used only on convex cuts and triangles.
        rim=list(reversed(ccw(pts)))
        uv=None
        if mode:
            if box is None:
                ys,zs=zip(*rim)
                box=min(ys),min(zs),max(ys),max(zs)
            a,b,d,e=box
            uv=[(.01+.98*(y-a)/(d-a),mode*2+.01+.98*(z-b)/(e-b)) for y,z in rim]
        self.m.face([self.point(p,t) for p in rim],c,uv)

    def walls(self,loop,front,back,c):
        # CCW in the YZ plane points into the building. Outer loops are
        # CCW and counters CW, so the two sets have opposite side normals.
        a=[self.point(p,front) for p in loop]
        b=[self.point(p,back) for p in loop]
        self.m.band(a,b,c)

    def solid(self,pts,c,t,depth=.07,side='case',mode=0):
        pts=ccw(pts)
        self.face(pts,c,t,mode)
        self.walls(pts,t,t-depth,side)
        self.m.face([self.point(p,t-depth) for p in pts],'back')

    def disc(self,y,z,r,c,t,n=20,aspect=1.,depth=0.,side='case',mode=0):
        p=circle(y,z,r,r*aspect,n)
        if depth:self.solid(p,c,t,depth,side,mode)
        else:self.face(p,c,t,mode)

    def box(self,y,z,w,h,c,t,r=0,depth=0,side='case',mode=0):
        pts=rounded(y,z,w,h,r) if r else [(y-w/2,z-h/2),(y+w/2,z-h/2),
                                           (y+w/2,z+h/2),(y-w/2,z+h/2)]
        if depth:self.solid(pts,c,t,depth,side,mode)
        else:self.face(pts,c,t,mode)

    def line(self,pts,width,c,t,mode=0):
        lengths=[hypot(b[0]-a[0],b[1]-a[1]) for a,b in zip(pts,pts[1:])]
        total=sum(lengths)
        run=0.
        for a,b,L in zip(pts,pts[1:],lengths):
            if L<1.e-5:continue
            u,v=(b[0]-a[0])/L,(b[1]-a[1])/L
            k=width*.5
            pad=min(width*.16,L*.12)
            corners=[(p[0]+x*u-y*v,p[1]+x*v+y*u) for p,x,y in
                     ((a,-pad,k),(b,pad,k),(b,pad,-k),(a,-pad,-k))]
            uv=None
            if mode:
                lo,hi=.01+.98*run/total,.01+.98*(run+L)/total
                uv=[(lo,mode*2+.98),(hi,mode*2+.98),(hi,mode*2+.02),(lo,mode*2+.02)]
            self.m.face([self.point(p,t) for p in corners],c,uv)
            run+=L

    def halo(self,y,z,r,w,c,t,sides=26,aspect=1.,mode=0):
        p=circle(y,z,r,r*aspect,sides)
        self.line(p+p[:1],w,c,t,mode)

    def text(self,y,z,w,h,message,c,t,bold=1,italic=0.,depth=0.,space=10.,condense=1.):
        # The glyph cap height and advance are solved together, with narrow
        # metro cuts, broad soft drink titles and swept racing lettering.
        msg=message.upper()
        advance=lambda ch:space if ch!=' ' else .56*space
        span=sum(advance(ch) for ch in msg)-space+8.+8*abs(italic)
        sy=min(h/10.,w/(span*condense))
        sx=sy*condense
        left=y-sx*(span/2.-1.-4*abs(italic))
        for ch in msg:
            if ch!=' ':
                faces,loops=glyph(ch,bold)
                def points(path):
                    return [(left+(a+(b-4.)*italic)*sx,z+(b-4.)*sy) for a,b in path]
                for face in faces:self.face(points(face),c,t)
                if depth:
                    for loop in loops:self.walls(points(loop),t,t-depth,'side')
            left+=sx*advance(ch)

    def star(self,y,z,r,c,t):
        for k in range(4):
            a=k*pi/2
            p=lambda x,h:(y+r*(x*cos(a)-h*sin(a)),z+r*(x*sin(a)+h*cos(a)))
            self.face([p(0,0),p(.22,-.22),p(1,0),p(.22,.22)],c,t)

