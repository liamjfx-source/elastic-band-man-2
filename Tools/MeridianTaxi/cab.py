"""Aurora T01. Original metre-scale city car, transit stand and air-lane LOD.

Local +X is the nose and +Y the sliding door. The moving model's reference
is 1.51 m above the apron. The boarding stencil and sign belong only to the
stand. The working ducts use the native Meridian rotor supplied by the host.
"""
from math import sin, cos, tau

# Independent vector cuts. No fonts, images, decals, or imported vehicle parts.
GLYPHS = {
    'T': (((0,1),(1,1)), ((.5,1),(.5,0))),
    'A': (((0,0),(.35,1),(.66,1),(1,0)), ((.18,.39),(.82,.39))),
    'X': (((0,0),(1,1)), ((1,0),(0,1))),
    'I': (((.18,1),(.82,1)), ((.5,1),(.5,0)), ((.18,0),(.82,0))),
    # Winged sunrise. Match the Meridian transit blades on the street.
    '*': (((.03,.57),(.50,.98),(.97,.57)),
           ((.03,.39),(.31,.50),(.50,.72),(.69,.50),(.97,.39)),
           ((.14,.25),(.86,.25)), ((.32,.08),(.68,.08))),
}

def letters(m, word, at, width, height, colour, normal, weight):
    """Draw both faces in reading order, as seen facing into the sign."""
    x,y,z=at
    span=width/(1.45*len(word)-.45)
    for k,char in enumerate(word):
        def point(a,b):
            t=-width*.5+(1.45*k+a)*span
            if normal=='up':return x+t,y-b*height,z
            if normal=='side':return x+t,y,z+(b-.5)*height
            if normal=='far':return x-t,y,z+(b-.5)*height
            return x,y-normal*t,z+(b-.5)*height
        for path in GLYPHS[char]:
            for p,q in zip(path,path[1:]):
                m.tube(point(*p),point(*q),weight,colour,6)

def make(f):
    body,pane,door,stand,far=[f.Mesh() for _ in range(5)]
    def section(z,x,rx,ry,n=32):
        # A rounded superellipse with a longer, slightly narrower nose.
        def bend(t):
            return (-1 if t<0 else 1)*abs(t)**.72
        return [(x+rx*bend(u),ry*bend(v)*(1-.10*u),z) for u,v in f.circle(1,1,n)]
    def line(m,points,r,colour,n=8):
        for p,q in zip(points,points[1:]):m.tube(p,q,r,colour,n)
    def keel(m,n):
        rings=[section(*p,n) for p in ((-1.00,-.18,1.77,.61),(-.91,-.08,2.26,.87),
               (-.71,.05,2.52,.99),(-.64,.05,2.61,1.03))]
        m.loft(rings[:2],'graphite')
        m.band(rings[1],rings[2],'gold')
        m.band(rings[2],rings[3],'ivory')
        m.face(rings[-1],'slate')
        for s in (-1,1):
            # Integrated strakes and downward signalling lights.
            m.tube((-1.63,.71*s,-.92),(1.56,.71*s,-.92),.055,'navy',8)
            m.tube((-1.53,.71*s,-.96),(1.46,.71*s,-.96),.028,'ice',6)
            for d in (-1,1):
                a,b=1.73*d,1.51*s
                m.tube((a*.63,.65*s,-.74),(a,b,-.48),.134,'ivory',8,.093)
                m.tube((a*.93,.69*s,-.65),(a,b,-.47),.07,'navy',6)
                m.hoop((a,b,-.38),.644,.567,.25,'ivory',n)
                m.hoop((a,b,-.51),.61,.563,.022,'ice',n)
                m.hoop((a,b,-.25),.63,.571,.019,'gold',n)
                if m is far:
                    m.tube((a,b,-.42),(a,b,-.34),.566,'carbon',10)
                else:
                    for i in range(6):
                        c=tau*i/6
                        x,y=a+cos(c)*.595,b+sin(c)*.595
                        m.box((x,y,-.228),(.052,.132,.018),'joint',60*i)
                    # Ski-like short landing legs below the duct supports.
                    m.tube((1.24*d,.62*s,-.84),(1.4*d,.73*s,-1.31),.05,'alloy',10,.079)
                    m.slab((1.4*d,.73*s,-1.35),(.54,.22,.089),.08,'carbon')
                    m.slab((1.4*d,.73*s,-1.302),(.42,.21,.017),.07,'gold')
    keel(body,32)
    keel(far,12)
    # Boot and sensor nose leave a clear path through the entire passenger side.
    for k,x in ((1,1.64),(-1,-1.59)):
        body.loft([f.ring(f.rounded(l,w,min(.49,.30*w),4),z,xc*k)
                   for z,xc,l,w in ((-.64,1.67,1.61,1.70),(-.32,1.63,1.86,1.8),
                                      (-.14,1.55,1.74,1.74),(-.065,1.46,1.29,1.63))],
                  'ivory')
        body.slab((k*1.8,0,-.046),(.61,1.27,.043),.14,'navy')
        for s in (-1,1):
            body.slab((k*1.81,s*.61,-.015),(.51,.049,.027),.016,'sun')
            body.box((k*2.523,s*.36,-.326),(.074,.65,.163),'carbon',-k*s*4)
            body.box((k*2.567,s*.36,-.319),(.032,.55,.078),'ice' if k>0 else 'tail',-k*s*4)
        for j in range(-2,3):
            body.slab((k*1.86,j*.186,-.014),(.27,.121,.029),.031,'joint')
            body.box((k*1.91,j*.186,.004),(.055,.105,.012),'mint')
    body.slab((0,0,-.649),(2.32,1.99,.053),.17,'joint')
    body.slab((-.12,0,-.613),(1.73,1.74,.036),.13,'carbon')
    body.slab((-.48,0,-.506),(.55,1.52,.211),.105,'navy')
    for s in (-1,1):
        body.slab((-.38,s*.335,-.327),(.595,.617,.147),.097,'sofa')
        body.slab((-.76,s*.335,-.022),(.147,.621,.71),.064,'sofa')
        body.slab((-.78,s*.335,.408),(.144,.44,.218),.061,'mist')
        body.box((-.688,s*.335,.12),(.011,.52,.034),'gold')
        body.slab((-.31,s*.707,-.129),(.51,.082,.073),.032,'rim')
        body.tube((.761,.77*s,-.27),(.825,.55*s,.014),.027,'bronze')
    body.slab((.81,0,.011),(.159,1.39,.071),.032,'navy')
    for j in range(-2,3):
        body.box((.733,j*.227,.06),(.029,.176,.114),'canopy')
        body.box((.712,j*.227,.058),(.015,.142,.023),'sun' if j==0 else 'ice')
    # Passenger door incorporates a window aperture. The front, driver's side
    # and rear have separate translucent glass. Keep the opening unobstructed.
    base=[(-1.35,-.891,-.09),(1.44,-.891,-.09),(1.44,.891,-.09),(-1.35,.891,-.09)]
    roof=[(-.995,-.776,.769),(.72,-.776,.769),(.72,.776,.769),(-.995,.776,.769)]
    for i in (0,1,3):
        j=(i+1)%4
        pane.face([base[i],base[j],roof[j],roof[i]],'glass')
    for p,q in zip(base,roof):
        body.tube(p,q,.051,'ivory',12,.039)
        body.tube((p[0],p[1]*1.05,p[2]),(q[0],q[1]*1.05,q[2]),.016,'ice',6)
    body.slab((.01,-.883,-.355),(2.73,.109,.562),.035,'ivory')
    body.box((0,-.945,-.24),(2.69,.025,.15),'gold')
    body.box((-.41,-.964,-.24),(.93,.024,.16),'navy')
    letters(body,'TAXI',(-.41,-.98,-.24),.63,.113,'sun','far',.010)
    for s in (-1,1):
        body.box((s*.992,.882,-.353),(.75,.109,.566),'ivory')
        body.box((s*.992,.945,-.239),(.75,.025,.148),'gold')
        body.tube((.623*s,.892,-.11),(.623*s,.78,.767),.031,'rim')
        pane.face([(.623*s,.889,-.096),base[2 if s>0 else 3],
                   roof[2 if s>0 else 3],(.623*s,.783,.764)],'glass')
    door.slab((0,1.018,-.351),(1.241,.096,.56),.039,'ivory')
    door.box((0,1.071,-.24),(1.231,.026,.149),'gold')
    door.box((0,1.088,-.24),(.89,.015,.173),'navy')
    letters(door,'TAXI',(0,1.105,-.24),.618,.119,'sun','side',.012)
    door.slab((.428,1.078,-.409),(.21,.031,.048),.01,'tint')
    for s in (-1,1):
        line(door,[(.589*s,1.018,-.09),(.589*s,.917,.76),(0,.917,.76)],.039,'ivory')
    door.box((0,1.016,-.074),(1.22,.096,.033),'navy')
    door.box((0,1.08,-.551),(1.16,.022,.022),'ice')
    for j in range(2):
        body.slab((0,1.10+.16*j,-.71-.193*j),(1.19,.311,.081),.057,'graphite')
        body.box((0,1.258+.16*j,-.691-.193*j),(1.078,.019,.023),'ice')
    body.loft([f.ring(f.rounded(1.98,1.837,.341),.736,-.142),
               f.ring(f.rounded(1.84,1.718,.363),.873,-.153)],'ivory')
    body.slab((-.17,0,.875),(1.57,1.414,.044),.36,'canopy')
    for s in (-1,1):
        line(body,[(-.799,.592*s,.902),(.437,.592*s,.902)],.016,'ice')
    body.slab((-.055,0,1.012),(.244,1.051,.293),.092,'navy')
    body.slab((-.055,0,1.174),(.223,1.044,.034),.086,'sun')
    for k in (-1,1):
        letters(body,'TAXI',(-.055+k*.129,0,1.014),.825,.192,'sun',k,.019)
    # Low draw cost distant silhouette, opaque canopy and gold colourway.
    far.loft([section(*s,12) for s in ((-.638,0,2.55,1),(-.17,0,2.34,.99),
              (-.069,0,1.69,.97))],'ivory')
    far.loft([section(-.091,0,1.84,.99,12),section(.769,-.15,.975,.84,12)],'canopy')
    far.slab((-.15,0,.814),(1.79,1.609,.113),.36,'gold',1)
    far.box((0,0,1.),(.246,1.,.262),'sun')
    for s in (-1,1):
        far.box((0,1.006*s,-.25),(2.69,.062,.191),'gold')
        far.box((2.471*s,0,-.324),(.11,1.33,.112),'ice' if s>0 else 'tail')
    # Trim in the painted apron. This is a marker, never a landing collision.
    for i in range(4):
        a=i*tau/4
        for r,colour in ((3.06,'ice'),(2.957,'gold')):
            chain=[(r*cos(a+t*tau/96),r*sin(a+t*tau/96),-1.479) for t in range(2,23)]
            line(stand,chain,.023,colour,5)
    for s in (-1,1):
        stand.box((1.93*s,3.80,-1.471),(.053,1.44,.023),'sun')
        for t in range(4):
            stand.box((1.61*s,3.30+t*.364,-1.48),(.31,.103,.017),'ivory',s*22)
    for i in range(3):
        for s in (-1,1):
            stand.box((s*.214,3.19+.291*i,-1.468),(.479,.057,.014),'mint',s*21)
    # Projecting sign stays outside the boarding and swept flight volumes.
    x,y=-2.87,4.17
    stand.slab((x,y,-1.398),(.571,.493,.147),.19,'navy')
    stand.slab((x,y,.229),(.169,.165,3.164),.061,'joint')
    stand.box((x+.083,y,-.029),(.019,.072,2.516),'ice')
    for z in (-1.19,1.118,1.177):
        stand.slab((x,y,z),(.195,.197,.042),.057,'sun')
    stand.slab((x,y,1.681),(.92,.193,.876),.059,'navy')
    stand.slab((x,y,2.148),(1.14,.371,.077),.078,'sun')
    stand.slab((x,y,.947),(1.457,.207,.468),.079,'navy')
    for s,side in ((1,'side'),(-1,'far')):
        letters(stand,'*',(x,y+.106*s,1.703),.601,.593,'ice',side,.026)
        letters(stand,'TAXI',(x,y+.117*s,.95),1.259,.262,'sun',side,.028)
    return dict(Aurora=body,Glass=pane,Door=door,Stand=stand,Passing=far)

