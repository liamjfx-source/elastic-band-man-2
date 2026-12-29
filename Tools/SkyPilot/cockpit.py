"""P01 · twin open vehicle tubs and a working flight yoke.

Original mesh sources in metres. +X nose, +Y driver's side. Wheel, rotor
and collision geometry stay on the Meridian fleet. Origin 83 cm above
the road. Clear cabin volume, independent low-opacity curved canopy.
"""
from math import sin, cos, pi, tau

# X, waist half width, rim height, crown height, top half width
GLAZING=((-1.23,.69,.052,.172,.37),(-1.02,.745,.062,.352,.48),
         (-.77,.784,.073,.594,.505),(-.56,.803,.082,.696,.53),
         (-.337,.807,.078,.726,.535),(-.083,.798,.067,.705,.525),
         (.174,.779,.047,.606,.502),(.41,.755,.029,.435,.496),
         (.66,.721,.022,.263,.439),(.895,.644,.014,.119,.414))
SKIRT=((-2.26,.55,-.307,.008),(-2.115,.815,-.389,.145),
       (-1.89,.889,-.417,.217),(-1.57,.922,-.398,.232),
       (-1.26,.939,-.382,.191),(-1.02,.903,-.386,.083))
NOSE=((.806,.89,-.377,.117),(.987,.922,-.335,.139),
      (1.25,.937,-.31,.152),(1.471,.931,-.32,.126),
      (1.741,.889,-.355,.091),(2.019,.776,-.356,.001),
      (2.232,.533,-.319,-.092),(2.265,.366,-.273,-.189))


def signed(n,k):return (-1 if n<0 else 1)*abs(n)**k


def line(m,path,r,c,n=8):
    for a,b in zip(path,path[1:]):m.tube(a,b,r,c,n)


def shell(f,m,sections,coat):
    rings=[]
    for x,w,lo,hi in sections:
        rings.append([(x,w*signed(c,.64),lo+(hi-lo)*(.5+.5*signed(s,.63)))
                      for c,s in f.circle(1,1,24)])
    m.loft(rings,coat)


def arch(frame):
    x,w,z,h,a=frame
    # The arc traverses the upper surface from starboard to port.
    r=[(x,w,z),(x,w-.019,z+(h-z)*.57),(x,w-.086,z+(h-z)*.843),
       (x,a,h-.053),(x,a*.54,h-.009),(x,0,h)]
    return r+[(x,-y,k) for _,y,k in reversed(r[:-1])]


def canopy(f):
    m=f.Mesh()
    rings=[arch(frame) for frame in GLAZING]
    for a,b in zip(rings,rings[1:]):m.band(a,b,'glass',close=False)
    m.face(list(reversed(rings[0])),'glass')
    m.face(rings[-1],'glass')
    return m


def seats(f,m,signal):
    # Twin bucket seats with detached head pads. The real pilot is offset
    # +34 cm from centre, pelvis at -27 cm longitudinal and -31 cm high.
    for s in (-1,1):
        y=s*.34
        m.slab((-.195,y,-.442),(.63,.532,.107),.096,'carbon')
        m.slab((-.187,y,-.381),(.574,.446,.064),.069,'sofa')
        for side in (-1,1):
            m.slab((-.214,y+.23*side,-.341),(.502,.068,.12),.025,'graphite')
            m.tube((-.482,y+side*.224,-.377),(-.616,y+side*.191,.163),.045,'navy',8,.037)
            m.tube((-.501,y+side*.224,-.36),(-.622,y+side*.201,.158),.012,signal,6)
        m.loft([f.ring(f.rounded(.12,.49,.051,3),z,x,y,k)
                for x,z,k in ((-.487,-.411,1),(-.548,-.074,.92),(-.617,.178,.84))],'carbon')
        m.slab((-.633,y,.284),(.123,.261,.193),.053,'canopy')
        m.slab((-.704,y,.306),(.031,.192,.056),.014,signal)
        for x in (.49,.546):
            m.box((x,y+.109*(1 if x>.50 else -1),-.424),(.035,.108,.123),'alloy')
    m.slab((.62,0,.024),(.35,1.476,.157),.072,'navy')
    m.slab((.439,0,.038),(.026,1.291,.064),.012,'carbon')
    m.slab((.421,.338,.134),(.054,.349,.109),.02,'graphite')
    m.slab((.401,.339,.16),(.017,.291,.024),.008,'carbon')
    m.tube((.415,.34,.081),(.162,.34,.09),.026,'joint',12)
    for i in range(9):
        m.box((.413,-.493+i*.059,.035),(.012,.039,.015 if i%3 else .032),signal)
    m.slab((-.078,0,-.297),(.929,.118,.271),.046,'graphite')
    for i in range(4):m.box((.098-i*.045,0,-.151),(.021,.082,.024),'ice' if i==0 else 'joint')


def body(f,flight,paint=None):
    m=f.Mesh()
    coat,signal=('skylark','ice') if flight else ('swift','sun')
    if paint:coat,signal=paint
    shell(f,m,SKIRT,coat)
    shell(f,m,NOSE,coat)
    shell(f,m,[(-2.19,.452,-.415,-.28),(-1.68,.661,-.473,-.24),
               (-.995,.759,-.623,-.572),(.863,.794,-.623,-.572),
               (1.59,.702,-.489,-.249),(2.134,.483,-.398,-.324)],'carbon')
    m.slab((-.007,0,-.585),(2.178,1.6,.043),.16,'graphite')
    seats(f,m,signal)
    for s in (-1,1):
        # The side panel closes only the sill. There is no solid block
        # through the lower half of the driver or under the front window.
        rings=[]
        for x,w,z,h,a in GLAZING:
            profile=[(w-.07,-.506),(w+.062,-.406),(w+.148,-.168),
                     (w+.135,z-.034),(w+.063,z+.036),(w-.026,z+.012)]
            r=[(x,y*s,k) for y,k in profile]
            rings.append(r if s>0 else list(reversed(r)))
        m.loft(rings,coat)
        line(m,[(x,s*(w+.142),z-.113) for x,w,z,h,a in GLAZING],.014,signal)
        line(m,[(x,s*w,z+.012) for x,w,z,h,a in GLAZING],.022,'alloy')
        line(m,[(x,s*a,h-.048) for x,w,z,h,a in GLAZING],.022,coat)
        line(m,[(-.933,s*.872,-.422),(-.82,s*.928,-.446),(.74,s*.906,-.432),(.90,s*.857,-.363)],.046,'slate')
        line(m,[(-.778,s*.971,-.433),(.702,s*.951,-.417)],.011,signal)
        # Flush catches, low digital mirrors, and changing rearward fins.
        m.slab((-.553,s*.959,-.082),(.18,.035,.025),.014,'rim')
        m.tube((.44,s*.806,.044),(.425,s*.986,.087),.021,'joint',8)
        m.slab((.424,s*.988,.092),(.179,.117,.052),.042,coat)
        m.slab((.338,s*.988,.095),(.011,.08,.031),.004,'glass')
        line(m,[(1.58,s*.88,.031),(1.82,s*.84,.022),
                (2.069,s*.728,-.051),(2.219,s*.412,-.131)],.038,'graphite')
        line(m,[(1.58,s*.889,.049),(1.82,s*.852,.04),
                (2.082,s*.742,-.041),(2.226,s*.418,-.116)],.023,'ice')
        line(m,[(-2.033,s*.831,.071),(-2.167,s*.731,.058),(-2.255,s*.473,.001),
                (-2.273,s*.123,-.023)],.027,'tail')
        for x in (-1.45,1.45):
            arc=[(x+.389*cos(j*pi/16),s*.938,-.49+.39*sin(j*pi/16)) for j in range(1,16)]
            line(m,arc,.032,'carbon')
        if flight:
            # A swept vane and illuminated leading edge flank each rear fan.
            upper=[(-2.18,.845*s,.389),(-1.99,.832*s,.384),
                   (-1.437,.803*s,.139),(-2.071,.779*s,.036)]
            lower=[(x,y-.065*s,z) for x,y,z in upper]
            m.loft([lower,upper] if s>0 else [upper,lower],'sapphire')
            line(m,upper[:3],.018,'ice')
        else:
            for k in range(4):
                m.tube((-1.138+k*.069,s*.925,-.228),(-1.044+k*.069,s*.937,-.103),.017,'joint',7)
    for i in (0,2,8,9):
        line(m,arch(GLAZING[i]),.023 if i!=2 else .031,'navy' if i==2 else coat)
    # Short dorsal spine over a clear curved roof. Leaves a downwards view.
    line(m,[(x,0,h+.014) for x,w,z,h,a in GLAZING[2:6]],.026,'alloy')
    line(m,[(x,-.016,h+.022) for x,w,z,h,a in GLAZING[2:6]],.009,signal)
    m.slab((-1.422,0,.218),(.232,1.18,.041),.018,'graphite')
    for j in range(5):m.box((-1.50+.039*j,0,.241),(.021,.945,.02),'joint')
    m.slab((-2.252,0,-.159),(.032,.39,.126),.014,'gold')
    m.box((2.247,0,-.224),(.053,.564,.047),'carbon')
    for i in (-1,0,1):
        m.tube((2.258,i*.085-.021,-.207),(2.258,i*.085+.021,-.207),.011,signal,6)
    return m


def yoke(f):
    m=f.Mesh()
    m.tube((-.03,0,0),(.036,0,0),.043,'graphite',16)
    m.tube((-.049,0,0),(-.028,0,0),.029,'ice',12)
    for s in (-1,1):
        line(m,[(0,s*.018,0),(0,s*.132,-.034),(0,s*.18,-.026)],.019,'alloy')
        line(m,[(0,s*.18,.075),(0,s*.18,-.079),(0,s*.14,-.125),
                (0,0,-.128)],.015,'navy')
        m.tube((0,s*.18,-.046),(0,s*.18,.064),.021,'graphite',10)
        m.tube((0,s*.18,.064),(0,s*.18,.078),.02,'mint',10)
        m.slab((-.024,s*.095,-.021),(.024,.05,.037),.01,'ice')
    return m


def make(f):
    charge=f.Mesh()
    charge.slab((0,.14,0),(.012,.28,.018),.005,'mint')
    brake=f.Mesh()
    for s in (-1,1):
        line(brake,[(-2.224,s*.62,.044),(-2.274,s*.42,.008),(-2.286,s*.13,-.007)],.036,'tail')
    brake.box((-1.421,0,.273),(.044,.743,.031),'tail')
    return dict(Swift=body(f,False),Skylark=body(f,True),Canopy=canopy(f),Yoke=yoke(f),
                Charge=charge,Brake=brake)
