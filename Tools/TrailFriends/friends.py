"""P01 art. Original closed forms on local pivots, authored in centimetres.

+X points along the muzzle. All paws touch local Z=0 in the rest assembly.
The eight colours on each animal travel on the vertices, not eight draws.
"""
from math import cos, pi, sin, tau

PAINT = dict(clay="CB6936", ginger="E98644", caramel="F0A461", apricot="FFB777",
             winter="FFF3DB", biscuit="FFE2BC", pink="F28C85", soot="241F2E",
             stripe="353953", smoke="595F7D", dusk="777F9D", ivory="F7FDFF",
             leaf="77CA8E", glint="FDFEFF", moss="226D73", sea="13ACAA",
             ink="112D43", signal="68FFFF", sun="FFBC35", warm="FFE482",
             porcelain="D2E7F2", joint="496486", copper="B95930")
GLOW = dict(signal=.91, warm=.48, sun=.21, glint=.18)


class Shape:
    def __init__(self, factory):
        self.m = factory.Mesh()

    def skin(self, rows, colour):
        # Share neighbours on each surface, retaining smooth normals
        # without welding the eyelid, face and eye into one material island.
        m = self.m
        n = len(rows[0])
        start = len(m.points)
        for j, row in enumerate(rows):
            for i, (x, y, z) in enumerate(row):
                m.points.append((.01*x, .01*y, .01*z))
                m.uv.append((i/n, j/(len(rows)-1)))
                m.colours.append(colour)
                if j:
                    a = start + (j-1)*n + i
                    b = start + (j-1)*n + (i+1) % n
                    m.faces.extend(((a, b, b+n), (a, b+n, a+n)))
        last = start+(len(rows)-1)*n
        for i in range(1, n-1):
            m.faces.extend(((start, start+i+1, start+i), (last, last+i, last+i+1)))

    def profile(self, sections, colour, axis="z", n=24):
        def oval(x, y, z, a, b):
            for i in range(n):
                u, v = a*cos(tau*i/n), b*sin(tau*i/n)
                yield (x+u, y+v, z) if axis == "z" else (x, y+u, z+v)
        self.skin([list(oval(*s)) for s in sections], colour)

    def oval(self, centre, radii, colour, n=20):
        x, y, z = centre
        a, b, c = radii
        steps = max(6, n//2)
        # Small end rings keep the cap at each pole non-degenerate.
        angles = [(-.5 + k/steps)*(pi-.17) for k in range(steps+1)]
        self.profile([(x, y, z+c*sin(t), a*cos(t), b*cos(t)) for t in angles], colour, n=n)

    def line(self, pts, r, colour, n=8):
        for a, b in zip(pts, pts[1:]):
            self.m.tube(tuple(v*.01 for v in a), tuple(v*.01 for v in b), r*.01, colour, n)

    def band(self, at, rx, ry, thickness, colour, n=24):
        x, y, z = at
        ring = [(x+rx*cos(i*tau/n), y+ry*sin(i*tau/n), z) for i in range(n+1)]
        self.line(ring, thickness, colour)


def animal(f, cat):
    body, face, front, back, tail = (Shape(f) for _ in range(5))
    coat, light, dark = ("smoke", "dusk", "stripe") if cat else ("ginger", "caramel", "clay")
    tie = "sun" if cat else "sea"
    # Long, low sheepdog silhouette and a lighter, high-shouldered kitten.
    body.profile([(-23,0,24,1,2), (-21,0,24,6,6), (-17,0,24,9.8,9.4),
                  (-12,0,24,10.5,10.5), (-6,0,24,10.1,10.), (2,0,24,9.6,9.8),
                  (9,0,24.7,10.6,11.), (14,0,25,10.4,11.), (18,0,25.5,8.2,9.5),
                  (20.8,0,27,5.1,6.7), (21.6,0,28,1,2)], coat, "x")
    body.oval((12,0,22.7),(9.6,8.3,9.4),"winter")
    body.oval((15,0,30),(8.3,9.,9.4),light)
    body.band((15,0,31),9.1,9.25,1.55,tie)
    body.band((15,0,30.2),9.1,9.25,.31,"winter")
    body.oval((24.,0,28.6),(.84,2.2,2.45),"sun")
    body.oval((24.8,0,28.75),(.3,1.1,1.3),"moss" if cat else "ivory",14)
    # Neck joint is at (15,0,32) in the component. Eyebrows and pupils
    # remain attached to the moving head instead of world-facing sprites.
    face.oval((3,0,7.5),(10.8,12.9,11.1),coat,28)
    face.oval((4.2,0,4.4),(10.1,12.45,7.1),light,26)
    if not cat:
        face.oval((12.15,0,10.1),(1.96,2.95,6.42),"winter",20)
    for s in (-1,1):
        # Tapered ears with a second recessed inner panel.
        tip = 22 if cat else 25
        face.profile([(-.8,8*s,12,4.4,5.5), (-1.1,9.2*s,16,4.1,5.),
                      (-1.5,10.9*s,tip-2.2,1.9,2.), (-1.9,11.4*s,tip,.63,.77)],dark,n=18)
        face.profile([(2.2,9.1*s,13.7,.83,3.82), (2.55,9.4*s,16.1,.75,3.15),
                      (.23,10.7*s,tip-2.4,.63,.68)],"pink",n=14)
        face.oval((11.85,5.62*s,8.2),(1.69,2.48,2.89),"soot")
        if cat:
            face.oval((13.,5.59*s,8.15),(.76,1.99,2.44),"leaf",18)
            face.oval((13.7,5.59*s,8.17),(.42,.7,2.14),"soot",14)
        face.oval((13.99 if cat else 13.35,5.16*s,9.19),(.4,.66,.61),"glint",12)
        face.oval((13.68 if cat else 13.,6.14*s,7.37),(.23,.29,.28),"glint",10)
        if not cat:
            face.oval((10.01,6.83*s,12.64),(1.27,2.1,1.03),"apricot",14)
        face.oval((12.8 if cat else 14.,2.44*s,3.4),(3.45,4.6,3.74),"winter")
        if cat:
            for j in range(3):
                face.line([(14.75,s*4,3.15+j*.61),(14.45,s*9.,2.88+j*.99),
                           (12.6,s*15.1,2.1+j*1.57)],.117,"winter",6)
            for x0, z0 in ((-11,31),(-4,31.4),(3,31)):
                body.line([(x0,6*s,z0),(x0+1,9.35*s,z0-3),(x0+2.,9.9*s,z0-6)],.66,dark)
        else:
            for x, y, z in ((17.,3.9,4.),(16.94,4.8,3.1),(16.9,3.5,2.7)):
                face.oval((x,s*y,z),(.23,.23,.23),"copper",9)
    nose = 16.27 if cat else 17.45
    face.oval((nose,0,5.04),(1.,1.58 if cat else 2.15,1.24),"pink" if cat else "soot",16)
    face.oval((nose+.77,-.35,5.48),(.18,.58,.24),"glint",10)
    face.line([(nose+.4,0,4.45),(nose+.08,0,2.95)],.18,"soot")
    for s in (-1,1):
        face.line([(nose+.08,0,2.95),(nose-.28,s*1.32,2.29),
                   (nose-.57,s*2.84,2.7)],.18,"soot")
    if not cat:
        face.oval((15.7,0,.68),(.99,1.81,1.5),"pink",14)
    else:
        for s in (-1,0,1):
            face.line([(8.75,s*3.,16.),(11.45,s*2.6,13.45),
                       (12.45,s*2.49,11.88)],.57,dark,7)
    # Shoulder/haunch pivots at +/-13, +/-7, 22 cm.
    for leg, rear in ((front,False),(back,True)):
        bend = -2.45 if rear else .32
        leg.profile([(bend,0,-17.,2.81,2.67),(bend,0,-12.,3.,2.99),
                     (2.3 if rear else -.87,0,-8.,4.1,3.49),
                     (0,0,-1.5,6.3 if rear else 5.3,4.56),
                     (0,0,3.1,5.42,4.1),(0,0,6.6,2.2,2.2)],coat,n=18)
        leg.profile([(bend+.55,0,-20.6,3.21,3.),(bend,0,-16.,3.12,2.97),
                     (bend,0,-13.78,3.08,3.02)],"winter",n=16)
        leg.oval((bend+1.85,0,-19.35),(5.27,3.95,2.67),"winter",18)
        for y in (-1.34,1.34):
            leg.line([(bend+6.69,y,-19.68),(bend+6.31,y,-18.3)],.1,"biscuit",5)
    # Tail pivot at the back of the spine. The kitten curls its longer
    # tail above the back. The dog has a bright-tipped waving brush.
    path = [(-1,0,0),(-7,0,4),(-10,0,10),(-10,0,16),(-6,0,22),(-2,0,23)] if cat else [
        (-1,0,0),(-6,0,3),(-9,0,7),(-10,0,11)]
    for j, (a,b) in enumerate(zip(path,path[1:])):
        colour = "winter" if j == len(path)-2 else dark if cat and j%2 else coat
        width = 1.98 if cat else 3.6-.35*j
        tail.line([a,b],width,colour,12)
        tail.oval(b,(width,width,width),colour,13)
    return {"Body":body.m, "Head":face.m, "Front":front.m, "Back":back.m, "Tail":tail.m}

def beacon(f):
    hull, fan, lens = (Shape(f) for _ in range(3))
    hull.profile([(0,0,-9,6,6),(0,0,-7,12,10),(0,0,-4,14,12),
                  (0,0,1,14,12),(0,0,5,12,10),(0,0,7.1,8,7)],"porcelain",n=32)
    hull.band((0,0,-4.5),13.9,11.88,.96,"ink")
    hull.band((0,0,-4.49),14.63,12.59,.47,"signal")
    hull.oval((0,0,6.55),(8.3,7.54,2.1),"ivory")
    hull.line([(-5,0,5),(-9,0,13)],.43,"joint")
    hull.oval((-9,0,13),(1.45,1.45,1.45),"warm")
    for s in (-1,1):
        hull.line([(-1,8*s,1),(-1,16*s,2.7)],2.4,"ink",10)
        hull.m.hoop((-.01,.21*s,.027),.091,.071,.041,"ivory",24)
        hull.m.hoop((-.01,.21*s,.026),.092,.086,.013,"sun",24)
        hull.m.hoop((-.01,.21*s,.004),.084,.076,.006,"signal",24)
        hull.line([(0,7*s,-7),(0,10*s,-12),(2,10*s,-12)],.81,"ink",8)
    for i in range(5):
        a = i*tau/5
        fan.line([(0,0,0),(5.65*cos(a),5.65*sin(a),0),
                  (6.2*cos(a+.11),6.2*sin(a+.11),.18)],.62,"joint",8)
    fan.oval((0,0,0),(1.93,1.93,1.14),"sun",14)
    lens.oval((0,0,0),(3.4,10.81,5.5),"ink",26)
    for s in (-1,1):
        lens.oval((3.27,4.34*s,.94),(.53,1.3,2.21),"signal",15)
        lens.line([(3.11,3.84*s,-1.87),(3.04,5.21*s,-1.87)],.25,"warm")
    lens.line([(3.32,-1.4,-1.7),(3.5,0,-2.23),(3.32,1.4,-1.7)],.25,"signal")
    return {"Sola":hull.m, "SolaFan":fan.m, "SolaLens":lens.m}


def make(f):
    models = beacon(f)
    # Shared camp award. Raised star on an enamel disk, facing forwards.
    badge = Shape(f)
    badge.oval((0,0,0),(.67,3.85,3.85),"ink",22)
    badge.oval((.41,0,0),(.42,3.44,3.44),"sun",22)
    pts = []
    for i in range(11):
        t, r = pi*.5 + i*pi/5, 1.39 if i%2 else 2.93
        pts.append((.89,r*cos(t),r*sin(t)))
    badge.line(pts,.315,"warm")
    models["Star"] = badge.m
    for name, cat in (("Pip",False),("Mica",True)):
        for part, mesh in animal(f,cat).items():
            models[name+part] = mesh
    return models

