"""P01. Folded paper gliders and a rotary postage seal in metres.

All geometry is original. +X is forward. Each wing's origin is its root crease.
The two ink colours, luminous trim and silhouette differ with each glider.
"""
from math import sin, cos, tau

STAMPS = {
    "Ink": ("sapphire", "navy", "ice", 0.28, -0.05),
    "Zip": ("red", "plum", "lamp", 0.31, -0.12),
    "Skim": ("lagoon", "canopy", "mint", 0.36, -0.21),
}


def fold(f, mesh, a, b, c, front, back="ivory", edge="gold"):
    """Cut a thin triangle with a reverse side and a visible paper edge."""
    n = f.norm(f.cross(f.sub(b, a), f.sub(c, a)))
    if n[2] < 0:
        b, c = c, b
        n = f.mul(n, -1)
    points = [a, b, c]
    below = [f.sub(p, f.mul(n, .0018)) for p in points]
    mesh.face(points, front)
    mesh.face(below[::-1], back)
    mesh.band(below, points, edge)


def body(f, style):
    ink, dark, accent, _, _ = style
    m = f.Mesh()
    # Hexagonal profiles normal to X. A low folded keel and a raised
    # forehead run into a separate two-tone beak. The back clears the tail.
    def loop(x, y, z, r):
        return [(x, 0, z+r), (x, -y, z+.31*r), (x, -.82*y, z-.6*r),
                (x, 0, z-1.26*r), (x, .82*y, z-.6*r), (x, y, z+.31*r)]
    profiles = [loop(-.116,.012,.007,.014), loop(-.034,.041,.002,.043),
                loop(.042,.046,.008,.046), loop(.082,.039,.034,.036),
                loop(.126,.033,.059,.032), loop(.158,.023,.057,.017)]
    m.face(profiles[0][::-1], dark)
    for i, (a, b) in enumerate(zip(profiles, profiles[1:])):
        collar = i == 2
        m.band(a,b,(accent if collar else ink, "gold" if collar else dark,
                    "ivory","ivory","gold" if collar else dark,accent if collar else ink))
    m.face(profiles[-1], "gold")
    m.loft([loop(.156,.023,.058,.015),loop(.216,.0018,.048,.002)], ("sun","gold","copper","copper","gold","sun"))
    # Small ink dots are printed on the gliders, independent of the hero.
    for side in (-1, 1):
        p=(.129,side*.028,.066)
        m.tube(p,(.129,side*.036,.066),.009,"ivory",8)
        m.tube((.13,side*.036,.066),(.13,side*.037,.066),.005,"navy",8)
    return m


def wing(f, style, side):
    ink, dark, accent, span, sweep = style
    m=f.Mesh()
    def p(x,y,z): return x,side*y,z
    a,b=p(-.084,-.007,.0),p(.075,-.007,.0)
    c=p(.083,.34*span,.041)
    d=p(.018,.685*span,.053)
    e=p(sweep,span,.022)
    g=p(sweep-.012,.708*span,.005)
    h=p(-.104,.38*span,-.006)
    spine=p(-.016,.416*span,.063)
    star=p(-.008,.539*span,.045)
    stripe=p(.045,.411*span,.05)
    # Folded gores. Different spans and wing-tip sweeps make
    # all three birds readable before their colour comes into view.
    for x,y,z,col,under in (
        (a,b,spine,"ivory",ink),(b,c,spine,ink,"ivory"),
        (c,d,stripe,accent,dark),(c,stripe,spine,ink,dark),
        (stripe,d,star,"gold",ink),(spine,stripe,star,"ivory",accent),
        (d,e,star,ink,"ivory"),(e,g,star,dark,accent),
        (g,h,star,ink,"ivory"),(h,spine,star,accent,"gold"),
        (a,spine,h,dark,ink)):
        fold(f,m,x,y,z,col,under)
    return m


def tail(f):
    m=f.Mesh()
    for s in (-1,1):
        a=(.016,0.,.006)
        b=(-.016,.024*s,.019)
        c=(-.173,.087*s,.027)
        d=(-.074,.004*s,-.008)
        e=(-.087,.021*s,.02)
        fold(f,m,a,b,e,"gold","ivory")
        fold(f,m,b,c,e,"navy","gold")
        fold(f,m,e,c,d,"ivory","navy")
        fold(f,m,a,e,d,"sun","gold")
    return m


def seal(f):
    m=f.Mesh()
    m.hoop((0,0,0),.838,.705,.018,"sapphire",72)
    m.hoop((0,0,.012),.835,.817,.009,"lamp",72)
    m.hoop((0,0,.012),.735,.713,.009,"ice",72)
    for i in range(36):
        a=tau*i/36
        m.box((.776*cos(a),.776*sin(a),.014),(.056 if i%3==0 else .027,.029,.009),
              "sun" if i%3==0 else "ivory",360*i/36)
    # Tiny envelope with a folded edge at the centre.
    m.box((0,0,.0),(.288,.379,.016),"ceramic")
    fold(f,m,(.144,.19,.017),(.144,-.19,.017),(-.046,0,.026),"lamp")
    fold(f,m,(-.144,.19,.016),(-.144,-.19,.016),(-.071,0,.021),"gold")
    m.tube((-.042,0,.026),(-.042,0,.043),.034,"tail",12)
    return m


def nib(f):
    m=f.Mesh()
    a,b,c,d=(.879,0,.057),(.774,.089,.093),(.636,0,.046),(.774,-.089,.093)
    eye=(.782,0,.139)
    for x,y,col in ((a,b,"lamp"),(b,c,"gold"),(c,d,"swift"),(d,a,"sun")):
        fold(f,m,x,y,eye,col)
    return m


def make(forms):
    out={"Seal":seal(forms),"Nib":nib(forms),"Tail":tail(forms)}
    for name,style in STAMPS.items():
        out[name]=body(forms,style)
        out[name+"Left"]=wing(forms,style,-1)
        out[name+"Right"]=wing(forms,style,1)
    return out
