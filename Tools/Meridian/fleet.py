"""Original Swift roadster, Skylark VTOL, ducted road wheels, commuter and lift.

Generate small editable Wavefront sources with the same geometry as the UE bake.
The chassis origin is 83 cm above a flat road, nose +X, wheel axle +Y.
"""
from pathlib import Path
from math import pi, cos, sin, tau
from forms import Mesh, PAINT, GLOW, circle, ring

ART=Path(__file__).resolve().parents[2]/'Art'/'Meridian'/'Fleet'

def profiles(frames):
    result=[]
    for x,width,low,high in frames:
        # Superellipse shoulder, shallow sill and broad central deck.
        rim=[]
        for c,s in circle(1,1,28):
            y=width*(1 if c>=0 else -1)*abs(c)**.62
            z=(low+high)/2+(high-low)/2*(1 if s>=0 else -1)*abs(s)**.67
            rim.append((x,y,z))
        result.append(rim)
    return result

def stripe(m,path,r,c,n=8):
    for a,b in zip(path,path[1:]): m.tube(a,b,r,c,n)

def chassis(air=False,commuter=False):
    m=Mesh()
    coat='skylark' if air else 'swift'
    signal='ice' if air else 'sun'
    if commuter:coat='sapphire'
    sill=[(-2.21,.49,-.38,-.15),(-2.08,.72,-.48,-.09),(-1.87,.81,-.51,-.14),
          (-1.45,.79,-.53,-.17),(-.94,.85,-.55,-.17),(-.21,.91,-.55,-.19),
          (.86,.88,-.53,-.20),(1.44,.79,-.48,-.21),(1.88,.81,-.43,-.20),
          (2.18,.69,-.39,-.21),(2.27,.40,-.36,-.25)]
    m.loft(profiles(sill),'carbon')
    shoulders=[(-2.23,.60,-.23,.025),(-2.12,.82,-.29,.12),(-1.88,.924,-.24,.18),
               (-1.49,.942,-.147,.236),(-1.12,.922,-.203,.178),(-.71,.918,-.35,.126),
               (-.12,.94,-.39,.108),(.46,.929,-.373,.125),(.97,.915,-.304,.137),
               (1.37,.94,-.152,.158),(1.68,.926,-.143,.096),(2.02,.857,-.21,-.018),
               (2.19,.681,-.263,-.09),(2.279,.373,-.27,-.158)]
    m.loft(profiles(shoulders),coat)
    # Flush, low, wrap-around windscreen with two distinct occupant volumes.
    top=.641 if air else .589
    bubble=[(-1.67,.38,.082,.184),(-1.48,.595,.073,.267),(-1.23,.692,.068,.384),
            (-.95,.752,.056,.50),(-.58,.779,.056,top),(-.23,.784,.052,top+.055),
            (.16,.765,.061,top+.02),(.53,.739,.068,top-.108),
            (.88,.704,.073,.34),(1.14,.669,.062,.198),(1.27,.62,.045,.136)]
    m.loft(profiles(bubble),'canopy' if air else 'tint')
    roof=[(-.95,.36,.494,.52),(-.56,.53,top-.009,top+.025),
          (-.22,.548,top+.039,top+.074),(.12,.503,top+.005,top+.044),
          (.345,.287,top-.047,top-.008)]
    m.loft(profiles(roof),coat if air else 'graphite')
    for side in (-1,1):
        # Roof rails, pillars and waist line are built as separate sweeps.
        stripe(m,[(x,side*w*.74,z-.044) for x,w,_,z in bubble[1:-1]],.021,'rim')
        stripe(m,[(-.43,side*.78,.103),(-.475,side*.775,.363),
                  (-.47,side*.634,top-.060),(-.44,side*.49,top+.015)],.034,'carbon')
        stripe(m,[(x,side*(w+.004),lo*.41+hi*.59) for x,w,lo,hi in shoulders[1:-1]],
               .014,signal if air else 'ivory')
        stripe(m,[(-1.05,side*.85,-.382),(-.82,side*.924,-.454),
                  (.794,side*.91,-.454),(1.068,side*.848,-.354)],.037,'alloy')
        stripe(m,[(-.80,side*.94,-.450),(.74,side*.931,-.450)],.011,signal)
        m.slab((-.493,side*.942,-.019),(.203,.033,.041),.015,'graphite',3)
        m.slab((.575,side*.965,.106),(.224,.127,.068),.049,coat,4)
        m.tube((.49,side*.782,.115),(.54,side*.966,.109),.024,'carbon',7)
        # Split intake and active lights follow the nose rather than floating.
        stripe(m,[(1.723,side*.766,.052),(1.976,side*.699,.006),
                  (2.13,side*.557,-.068),(2.194,side*.294,-.089)],.026,'ice')
        stripe(m,[(-2.171,side*.754,.029),(-2.209,side*.497,.042),
                  (-2.22,side*.11,.032)],.029,'tail')
        for x in (-1.45,1.45):
            arch=[(x+.378*cos(t),side*.95,-.49+.379*sin(t))
                  for t in [pi*k/16 for k in range(2,15)]]
            stripe(m,arch,.037,'graphite',7)
        if air:
            # Paired swept stabilisers and slim tracking beacons.
            a=[(-2.15,side*.793,.021),(-1.831,side*.823,.121),
               (-1.548,side*.816,.194),(-2.134,side*.87,.416)]
            b=[(x,y+side*.043,z) for x,y,z in a]
            m.loft([a,b] if side<0 else [b,a],'sapphire')
            stripe(m,[b[2],b[3]],.015,'ice')
        else:
            for i in range(4):
                m.tube((-1.055+i*.069,side*.921,-.23),(-.952+i*.069,side*.93,-.088),
                       .017,'joint',6)
    # Rear diffuser, deck vents and an asymmetric central number mark.
    for i in range(-3,4):
        m.box((-2.097,i*.153,-.359),(.205,.028,.17),'joint')
    for i in range(4):
        x=-1.98+i*.074
        m.slab((x,0,.162+i*.009),(.045,.753,.039),.018,'graphite',2)
    for i in range(3):
        m.box((2.177,0,-.242-i*.035),(.093,1.03-i*.09,.014),'graphite')
    m.slab((-2.227,0,-.104),(.018,.366,.091),.007,'gold',2)
    if commuter:
        # Folded ducts are part of the distant commuter silhouette.
        for x in (-1.45,1.45):
            for side in (-1,1):
                m.hoop((x,side*1.06,-.31),.35,.204,.136,'graphite',16)
                m.hoop((x,side*1.06,-.38),.311,.270,.018,'ice',16)
    return m

def rotor():
    # Construct around +Z, then rotate onto the vehicle's lateral axle.
    m=Mesh()
    m.hoop((0,0,0),.34,.277,.185,'carbon',40)
    for s in (-1,1):
        m.hoop((0,0,s*.092),.319,.285,.022,'rim',40)
        m.hoop((0,0,s*.104),.297,.283,.008,'ice',40)
    m.hoop((0,0,0),.279,.255,.172,'graphite',36)
    m.tube((0,0,-.098),(0,0,.098),.076,'joint',24)
    for s in (-1,1):
        m.tube((0,0,s*.091),(0,0,s*.112),.065,'alloy',24,.039)
    for i in range(12):
        a=tau*i/12
        blade=[(.062,a-.28,.013),(.256,a-.061,-.041),(.263,a+.193,.004),(.06,a+.30,.045)]
        section=[(r*cos(t),r*sin(t),z) for r,t,z in blade]
        m.loft([[(x,y,z-.014) for x,y,z in section],section],'rim' if i%3==0 else 'joint')
    m.points=[(x,z,-y) for x,y,z in m.points]
    return m

def lift():
    m=Mesh()
    m.slab((0,0,-.06),(4.9,6.19,.12),.21,'graphite')
    m.slab((0,0,-.008),(4.71,6.02,.025),.15,'alloy')
    m.hoop((0,0,.009),1.62,1.56,.014,'ice')
    for x in (-2.38,2.38):
        for y in (-2.92,2.92):m.tube((x,y,0),(x,y,2.78),.063,'alloy')
        m.tube((x,-2.92,1.12),(x,2.92,1.12),.044,'alloy')
        for y in (-2.25,-1.5,-.75,0,.75,1.5,2.25):
            m.tube((x,y,0),(x,y,1.12),.026,'joint')
    m.slab((0,0,2.83),(4.9,6.17,.126),.23,'graphite')
    for x in (-1.9,1.9):
        m.box((x,0,2.76),(.11,5.33,.037),'lamp')
    return m

def models():
    return {'Swift':chassis(),'Skylark':chassis(True),'Rotor':rotor(),
            'Shuttle':chassis(True,True),'TerraceLift':lift()}

def wavefront():
    ART.mkdir(parents=True,exist_ok=True)
    # OBJ is a conventional right-handed Z-up view. Invert Y and winding as
    # a pair. The native bake consumes the metric source directly.
    fleet=models()
    colours=set()
    for name,m in fleet.items():
        f=['# Meridian 2526 | metres | +X forward | Z up','mtllib Meridian.mtl','o '+name]
        f.extend('v %.5f %.5f %.5f'%(x,-y,z) for x,y,z in m.points)
        f.extend('vt %.5f %.5f'%(u,v) for u,v in m.uv)
        active=None
        for a,b,c in m.faces:
            col=m.colours[a];colours.add(col)
            if col!=active:f.append('usemtl '+col);active=col
            f.append('f '+' '.join('%d/%d'%(i+1,i+1) for i in (a,c,b)))
        (ART/(name+'.obj')).write_text('\n'.join(f)+'\n',encoding='ascii')
    mt=[]
    for colour in sorted(colours):
        base=tuple((v/255)**2.2 for v in bytes.fromhex(PAINT[colour]))
        mt.extend(['newmtl '+colour,'Kd %.5f %.5f %.5f'%base,
                   'Ks 0.35 0.38 0.42','Ns 86','Ke %.5f %.5f %.5f'%tuple(v*GLOW.get(colour,0) for v in base),''])
    (ART/'Meridian.mtl').write_text('\n'.join(mt),encoding='ascii')

if __name__=='__main__':
    wavefront()
