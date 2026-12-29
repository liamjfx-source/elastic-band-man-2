"""I01. Original four-wheel skates, metres. Ankle origin, +X forward.

A roller is a separate rigid part spinning about local Y. A small
pin is repeated on each cuff as the player earns distance badges.
"""
from math import sin, cos, tau

AXLES=(-.0775,-.0039,.0697,.1433)
COLOURS={
    'Comet':('red','sapphire','lamp'),
    'Seaglass':('lagoon','navy','ice'),
    'Sunflower':('gold','plum','sun'),
}


def ring(f,centre,length,width,rise,z):
    return f.ring(f.rounded(length,width,rise,4),z,centre)


def runner(f):
    m=f.Mesh()
    # Welt, heel cup, toe cap and replaceable grooved aluminium tracks.
    m.loft([ring(f,.043,.305,.131,.049,-.056),
            ring(f,.043,.316,.145,.052,-.045),
            ring(f,.043,.322,.151,.056,-.028)],'graphite')
    m.slab((.043,0,-.033),(.325,.154,.011),.056,'rim',4)
    for s in (-1,1):
        profile=[(-.092,-.048),(.171,-.048),(.159,-.090),
                 (.143,-.104),(-.077,-.104),(-.092,-.088)]
        # Clockwise in X,Z gives the +Y front cap.
        m.loft([[(x,.024*s+y,z) for x,z in profile] for y in (-.004,.004)],'alloy')
        for x in AXLES:
            m.tube((x,.027*s,-.0935),(x,.032*s,-.0935),.007,'carbon',10)
            m.tube((x,.032*s,-.0935),(x,.033*s,-.0935),.0048,'bronze',6)
        for a,b in zip(AXLES,AXLES[1:]):
            m.tube((a+.014,.029*s,-.068),(b-.014,.029*s,-.068),.0036,'navy',7)
    # Rear brake lies above the neutral contact plane.
    m.slab((-.115,0,-.081),(.043,.066,.049),.009,'carbon',2)
    m.slab((-.118,0,-.1),(.041,.068,.014),.006,'slate',2)
    return m


def shell(f,colours):
    main,edge,light=colours
    m=f.Mesh()
    # Sloping toe box. The rear is high and the toe falls forward.
    low=ring(f,.044,.315,.147,.057,-.028)
    mid=ring(f,.047,.307,.145,.055,.006)
    high=[(x,y,.041-.153*x) for x,y,z in ring(f,.036,.273,.137,.054,.0)]
    m.loft([low,mid,high],main)
    m.loft([ring(f,-.014,.174,.15,.065,.021),
            ring(f,-.014,.167,.157,.063,.086),
            ring(f,-.017,.162,.153,.058,.103)],edge)
    m.slab((-.016,0,.097),(.169,.161,.014),.063,main,4)
    m.slab((-.015,0,.106),(.153,.147,.011),.058,'graphite',4)
    for s in (-1,1):
        # Paired light rails inset into the side blade, an eyelet run
        # and contrasting lace crossings rather than a painted texture.
        for a,b in (((-.081,.0),(-.029,.016)),((-.029,.016),(.031,-.009)),((.031,-.009),(.138,.0))):
            m.tube((a[0],.074*s,a[1]),(b[0],.074*s,b[1]),.0047,light,7)
        for i in range(4):
            x=.068+.021*i
            z=.046-x*.153
            m.tube((x,s*.038,z),(x+.013,-s*.038,z+.0035),.0027,'ivory',7)
            m.tube((x,s*.038,z-.004),(x,s*.038,z+.003),.006,'alloy',8)
        m.box((-.013,.079*s,.057),(.116,.008,.032),'graphite')
        m.tube((-.079,s*.057,.092),(-.091,s*.042,.125),.008,main,9)
    m.tube((-.091,-.042,.125),(-.091,.042,.125),.008,main,9)
    m.slab((.066,0,.064),(.026,.131,.029),.009,main,3)
    m.box((.081,.0,.064),(.007,.044,.021),'gold')
    m.box((.086,.0,.064),(.005,.027,.012),edge)
    return m


def roller(f):
    m=f.Mesh()
    # Rounded running surface. A single coloured sector and open spokes
    # reveal the real axle spin as the hero pushes off.
    def axle(y,r):
        return [(r*cos(a*tau/24),y,-r*sin(a*tau/24)) for a in range(24)]
    r=.0345  # 69 mm outside diameter, same as EBMSkate::Radius
    rings=[axle(y,t) for y,t in ((-.014,.0205),(-.014,.028),(-.01,.033),(-.005,r),
                                 (.005,r),(.01,.033),(.014,.028),(.014,.0205))]
    for j,(a,b) in enumerate(zip(rings,rings[1:])):
        col='carbon' if j in (2,3,4) else 'rim' if j in (1,5) else 'sky'
        m.band(a,b,tuple(('sun' if i<3 else col) for i in range(24)))
    m.band(rings[-1],rings[0],'navy')
    m.tube((0,-.021,0),(0,.021,0),.0076,'joint',12)
    for i in range(5):
        a=tau*i/5
        m.tube((0.,0.,0.),(.021*cos(a),0.,.021*sin(a)),.004,'gold' if not i else 'sapphire',7)
    return m


def pin(f):
    m=f.Mesh()
    m.tube((0.,-.004,0.),(0.,.004,0.),.014,'bronze',8)
    for s in (-1,1):
        m.tube((0.,.004*s,0.),(0.,.007*s,0.),.0105,'sun',6,.008)
    return m


def make(forms):
    out={'Runner':runner(forms),'Roller':roller(forms),'Pin':pin(forms)}
    for name,colours in COLOURS.items():
        out[name]=shell(forms,colours)
    return out
