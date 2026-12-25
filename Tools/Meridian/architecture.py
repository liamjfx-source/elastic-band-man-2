"""Street rooms, public interchanges and climate-responsive tower families."""
from math import sin,cos,tau,pi,ceil,floor
from collections import defaultdict
from forms import Mesh,Parts,ring,circle,rounded
from helios import lookout
from plan import offset

def bench(m,x,y,length,colour='sofa'):
    m.slab((x,y,.17),(.78,length-.08,.32),.11,'graphite',2)
    m.slab((x,y,.415),(.81,length,.21),.12,colour,2)
    m.slab((x+.335,y,.711),(.16,length,.64),.065,colour,2)
    for k in (-1,1):m.box((x,y+k*(length/2-.047),.582),(.73,.092,.16),'oak')

def planter(m,x,y,h=1.3):
    p=circle(.34,.34,8)
    m.loft([ring(p,0,x,y,.72),ring(p,.52,x,y)],'stone')
    for k in range(5):
        a=tau*k/5
        m.tube((x,y,.44),(x+.3*cos(a),y+.3*sin(a),h-.35*(k%2)),.11,
               'cedar' if k%2==0 else 'fern',5,.02)

def desk(m,x,y,length,colour='oak'):
    m.slab((x,y,.506),(1.04,length,1.012),.16,colour,3)
    m.slab((x,y,1.048),(1.16,length+.13,.075),.18,'marble',3)
    m.box((x-.528,y,.77),(.023,length-.36,.038),'sun')
    m.box((x,y,.154),(.996,length+.055,.14),'joint')
    m.box((x,y+.53,1.218),(.104,.15,.3),'carbon')
    m.slab((x,y+.53,1.46),(.118,.684,.416),.048,'graphite',2)
    m.box((x-.065,y+.53,1.46),(.014,.596,.335),'sky')

def open_room(parts,depth,width,style,variant,identifier,hub=False):
    """An accessible street room with a 3.2 m clear central opening.

    Sides, rear wall and canopy are solid. Low-detail upper storeys are
    facades. Lighting panels and furniture are modelled inside the glazing.
    """
    solid,glass,detail=parts['Structure'],parts['Glass'],parts['Detail']
    d,w=depth/2,width/2
    ceiling=5.22 if hub else 3.96
    face='brick' if style in ('gable','sawtooth') else ('timber' if style=='solar' else 'ceramic')
    apron='bronze' if variant%2 else 'joint'
    opening=2.66 if hub else 1.6
    floor=.05
    solid.box((0,0,-.046),(depth,width,.192),'marble' if variant%2 else 'stone')
    solid.box((d-.13,0,ceiling/2),(.26,width,ceiling),face)
    # A real circulation route links the flight lift to the hall on its west wall.
    for s in (-1,1):
        y=s*(w-.118)
        if s<0 and hub:
            for lo,hi in ((-d,-11.52),(-6.48,d)):
                solid.box(((lo+hi)/2,y,ceiling/2),(hi-lo,.236,ceiling),face)
            solid.box((-9,y,ceiling-.72),(5.04,.236,1.44),face)
        else:
            solid.box((0,y,ceiling/2),(depth,.236,ceiling),face)
        # Ground-floor glass stops on the two jambs of the open doorway.
        span=w-opening-.51
        n=max(2,round(span/3.05))
        for j in range(n+1):
            a=s*(opening+span*j/n)
            solid.box((-d+.12,a,ceiling*.5),(.27,.15,ceiling),apron)
            if j<n:
                glass.box((-d+.164,a+s*span/n*.5,ceiling*.455),
                          (.035,span/n-.15,ceiling*.74),'glass')
        solid.box((-d+.12,s*(w-.253),ceiling/2),(.32,.506,ceiling),face)
        solid.box((-d+.105,s*(opening+span*.5),.177),(.29,span,.354),apron)
        solid.box((-d+.07,s*(opening+span*.5),ceiling*.911),(.35,span,ceiling*.188),apron)
    solid.box((0,0,ceiling+.11),(depth+.28,width+.28,.22),face)
    solid.box((-d+.06,0,ceiling-.4),(.34,2*opening,.8),apron)
    solid.slab((-d-.55,0,ceiling-.65),(1.72,2*opening+1.13,.15),.23,apron)
    detail.box((-d-1.42,0,ceiling-.646),(.027,2*opening+.6,.068),
               ('lamp','ice','mint','sun')[variant%4])
    for s in (-1,1):
        for x in ((-d*.62,0,d*.57) if hub else (-d*.52,d*.52)):
            length=min(3.76,w*.58)
            y=s*w*.58
            detail.box((x,y,ceiling-.065),(length,.46,.13),'graphite')
            detail.box((x,y,ceiling-.139),(length-.13,.35,.025),'lamp')
    # Four distinct ground-floor uses. All leave a through route from street.
    if not hub:
        furnishing=('sofa','plum','lagoon','timber')[variant%4]
        if variant%4==0:
            desk(solid,d*.43,-w*.36,min(w*.73,4.4))
            bench(solid,-d*.36,w*.61,3.4,furnishing)
            planter(detail,-d+.94,-w+.96)
        elif variant%4==1:
            bench(solid,-d*.31,-w*.55,3.3,furnishing)
            bench(solid,d*.55,w*.33,4.1,'sofa')
            for j in (-1,1):
                solid.tube((-d*.55,j*w*.48,.05),(-d*.55,j*w*.48,.69),.12,'alloy',8)
                solid.tube((-d*.55,j*w*.48,.69),(-d*.55,j*w*.48,.77),.59,'oak',16)
        elif variant%4==2:
            for j in (-1,1):
                solid.slab((-d*.51,j*w*.64,.582),(1.82,2.34,1.12),.17,'ivory')
                detail.tube((-d*.51,j*w*.64,1.143),(-d*.51,j*w*.64,1.94),.61,
                            'copper' if j>0 else 'sky',7,.16)
            planter(detail,d*.65,0,1.89)
        else:
            for j in (-1,1):
                solid.box((-d*.16,j*w*.67,.581),(depth*.49,.78,1.06),'oak')
                for k in (-2,-1,0,1,2):
                    detail.box((-d*.16+k*.76,j*w*.67,1.33),(.69,.59,.43),
                               ('ceramic','ochre','sage','rose')[(variant+k)%4])
            desk(solid,d*.61,0,3.6,'lagoon')
    return ceiling+.22

def roof_gables(parts,d,w,base,h,teeth):
    # Shallow folded roofs run perpendicular to the shop window.
    m=parts['Structure']
    for k in range(teeth):
        a=-w*.5+w*k/teeth;b=a+w/teeth
        section=[(a,base),(b,base),(a+(b-a)*(.5 if teeth==1 else .78),h)]
        p=[[(x,y,z) for y,z in section] for x in (-d*.5,d*.5)]
        m.loft(p,('roof','slate','ash'))
        for side in (-1,1):
            parts['Detail'].tube((side*d*.5,section[2][0],h),
                                 (side*(d*.5+.12),section[2][0],h),.079,'bronze',8)

def building(b):
    m=Parts()
    d,w,h=b['depth'],b['width'],b['height']
    v,kind=b['variant'],b['style']
    bottom=open_room(m,d,w,kind,v,b['id'])
    trim=('ceramic','rim','bronze','pearl','ash','chalk','copper','mist')[v]
    tint=('ocean','mist','sky','indigo','slate','lagoon','sky','ocean')[v]
    if kind in ('gable','sawtooth'):
        spring=max(bottom,h-2.21)
        if spring>bottom+.05:
            p=rounded(d-.16,w-.16,.24,1)
            m['Brick'].loft([ring(p,bottom),ring(p,spring)],'brick' if v%2 else 'charbrick')
            panes=max(2,floor(w/3.7))
            for i in range(panes):
                y=(i+.5)*w/panes-w*.5
                m['Facade'].box((-d*.5+.04,y,(spring+bottom)*.5),(.14,1.72,(spring-bottom)*.6),'canopy')
        roof_gables(m,d,w,spring,h,1 if kind=='gable' else 3)
        return m

    # Towers are lofted between setback floors. The material builds individual
    # floor/window reveals in metric UV space. Shaped fins break up reflections.
    tiers=1 if h<17 else (2 if h<43 else (3 if h<93 else 5))
    profile=rounded(d-.28,w-.28,min(d,w)*(.39 if kind in ('lantern','spire','sail') else .095),4)
    radius=.97
    roof=h-(min(12.,h*.11) if kind=='spire' else 0)
    detail=m['Detail']
    for i in range(tiers):
        a=bottom+(roof-bottom)*i/tiers
        z=bottom+(roof-bottom)*(i+1)/tiers
        end=radius-(.083 if kind in ('sail','spire') else .011)
        twist=.7*sin(i*1.43) if kind=='sail' else 0
        shift=.69*sin((i+1)*1.43) if kind=='sail' else 0
        left=ring(profile,a,twist,0,radius)
        right=ring(profile,z,shift,0,end)
        m['Facade'].band(left,right,tint,panels=True)
        m['Structure'].face(right,trim)
        if i>0:
            m['Structure'].face(list(reversed(left)),trim)
        ledge=min(1.036,radius+.054 if kind in ('terrace','conservatory') else end+.026)
        detail.loft([ring(profile,z-.425,shift,0,ledge),ring(profile,z-.078,shift,0,ledge)],trim)
        if kind in ('fin','sail','lantern','spire'):
            for j in range(v%3,len(profile),3 if kind=='fin' else 5):
                # Place the vertical spine outside the curving window wall.
                lo,hi=left[j],right[j]
                detail.tube(lo,hi,.173,trim,6,.136)
        if kind=='terrace' and i:
            for j in range(0,len(profile),5):
                x,y,_=right[j]
                detail.slab((x*.97,y*.97,z+.26),(1.66,1.07,.55),.30,'sage',2)
        radius=end*(.936 if kind in ('terrace','conservatory') else .985)
    if kind=='spire':
        m['Structure'].tube((0,0,roof-.06),(0,0,h),min(w,d)*.12,trim,10,.32)
        detail.tube((0,0,h-.4),(0,0,h+.16),.153,'ice',8)
    else:
        detail.slab((0,0,h+.41),(d*.31,w*.253,.82),.66,'roof',2)
        for side in (-1,1):
            detail.box((side*d*.245,0,h+.083),(d*.128,w*.46,.162),'sapphire')
    if kind=='conservatory':
        for k in (-1,1):
            for y in (-w*.23,0,w*.23):planter(detail,k*(d*.5+.34),y,1.92)
    return m

def hub(h):
    key=h['id']
    kit=Parts()
    street=kit['Structure']
    detail=kit['Detail']
    lines=kit['Lines']
    finish={'works':'swift','market':'lagoon','clinic':'ivory',
            'exchange':'ochre','harbour':'sky','crown':'sapphire'}[key]
    base=open_room(kit,32,34,'solar' if key in ('works','market') else 'fin',
                   1 if key=='works' else 2,key,True)
    # A six-metre central aisle gives the entrance and lift a clear route.
    desk(street,5,0,5.3,finish)
    for side in (-1,1):
        planter(detail,-14.6,side*4.5,2.13)
        bench(street,8.5,side*10,5.5,'sofa' if side>0 else 'plum')
        # Charge columns are beyond the wings of both parked cars.
        street.slab((-24,side*9,.91),(1.02,.88,1.82),.19,'graphite')
        detail.box((-24.52,side*9,1.3),(.045,.65,.54),'mint')
        for x in (-39,-34,-29,-24,-19):
            lines.box((x,side*8.28,.017),(2,.142,.021),'paint')
        street.box((-16.4,side*10,4.62),(.86,11,.21),finish)
    for x in (-10.5,-3.3,4.4,12.05):
        for y in (-11.4,-4.3,4.3,11.4):
            detail.tube((x,y,5.12),(x,y,5.22),.54,'rim',16)
            detail.tube((x,y,5.07),(x,y,5.12),.456,'lamp',16)
    # Centre of a service court is 28 m in front of the hub origin.
    for radius in (6.94,7.36):
        lines.hoop((-28,0,.019),radius,radius-.104,.013,'sun',52)
    if key=='works':
        # A real workshop bench and racks of spare ducted wheels.
        for side in (-1,1):
            street.box((-.8,side*12.7,.53),(9.8,1.6,1.06),'graphite')
            detail.box((-.8,side*12.7,1.111),(9.9,1.78,.12),'alloy')
            for n in range(5):
                x=-4.3+1.72*n
                detail.hoop((x,side*12.7,1.312),.54,.348,.286,'carbon',24)
                detail.hoop((x,side*12.7,1.46),.425,.38,.028,'ice',24)
        roof_gables(kit,32,34,base,8.45,4)
    elif key=='market':
        for side in (-1,1):
            for col in range(3):
                x=-5.6+5.9*col
                for band in (6.7,13.4):
                    y=band*side
                    street.box((x,y,.57),(3.5,2.25,1.04),'timber')
                    for j in range(3):
                        for k in (-1,1):
                            detail.slab((x+(j-1)*1.07,y+k*.54,1.269),
                                        (.99,.95,.36),.089,('brick','orchard','ochre')[j],2)
                    for end in (-1,1):
                        detail.tube((x+1.62*end,y,.98),(x+1.62*end,y,2.97),.047,'alloy')
                    detail.slab((x,y,2.96),(3.9,2.67,.17),.22,'lagoon' if col%2 else 'ivory')
        street.slab((0,0,base+.26),(30,32,.52),1.25,'cedar')
        for i in range(6):
            detail.box((-12+i*4.8,0,base+.62),(3.8,25,.24),'sapphire')
    elif key=='clinic':
        for i in range(3):
            for s in (-1,1):
                x=-4.5+i*7
                street.slab((x,s*8.8,.47),(3.45,1.68,.74),.27,'ceramic')
                detail.slab((x+.99,s*8.8,.94),(.93,1.43,.23),.18,'mist')
                street.box((x+2.08,s*8.8,1.03),(.38,1.94,2.06),'ocean')
                detail.box((x+1.87,s*8.8,1.57),(.06,1.46,.72),'mint')
                detail.tube((x,s*10.4,.09),(x,s*10.4,2.91),.044,'rim',8)
    elif key=='exchange':
        for y in (-10,10):
            for j in range(4):
                x=-4+3.5*j
                street.slab((x,y,.612),(1.4,3.77,1.122),.34,'marble')
                detail.box((x,y,1.74),(.15,2.54,1.17),'joint')
                detail.box((x-.081,y,1.74),(.021,2.39,.979),'sky')
                for n in range(4):detail.box((x-.095,y,1.477+.154*n),(.01,1.87,.024),'ice')
    elif key=='harbour':
        for y in (-10,10):
            for j in range(3):
                x=-4+j*5
                street.slab((x,y,.31),(3.86,5.29,.52),.39,'ash')
                for n in range(3):
                    detail.box((x,y-1.6+n*1.6,1.153),(3.43,1.47,1.16),('bronze','sky','oak')[n])
                for n in range(4):
                    detail.box((x-1.728,y-1.5+n,1.14),(.032,.51,.128),'paint')
    elif key=='crown':
        # Brass orrery on the public floor under the observatory.
        for x,y in [(-1,-9),(-1,9)]:
            street.tube((x,y,.05),(x,y,.93),2.85,'graphite',32,2.53)
            for i in range(4):
                r=1.0+i*.43; z=1.22+i*.32
                detail.hoop((x,y,z),r,r-.052,.064,'bronze')
                detail.tube((x,y,.88),(x,y,z),.084,'rim')
                detail.tube((x,y,z),(x+r*cos(i),y+r*sin(i),z),.034,'alloy')
                detail.tube((x+r*cos(i),y+r*sin(i),z-.135),
                            (x+r*cos(i),y+r*sin(i),z+.135),.161,'ice',12)
            detail.tube((x,y,2.15),(x,y,2.85),.55,'sun',24,.39)
    z=h['roof']
    if z:
        # A straight, unobstructed outer west wall carries the lift. The deck
        # touches the lift at Y=-17 m, with a 5.04 m gap in the parapet.
        p=rounded(31.6,33.91,3.8,6)
        kit['Facade'].band(ring(p,base),ring(p,z-.63),'ocean',panels=True)
        for i in range(1,int((z-base)/11.2)+1):
            height=base+i*11.2
            if height>=z-.92:break
            detail.slab((0,.12,height),(31.92,33.98,.42),3.55,finish)
            detail.box((-15.98,0,height),(.062,22,.15),'ice')
        for side in (-1,1):
            for j in range(5):
                y=-10+5*j
                detail.box((side*15.87,y,(z+base)/2),(.25,.32,z-base),finish)
        kit['Landing'].slab((0,0,z-.32),(32,34,.64),1.42,'slate',6)
        for side in (-1,1):
            street.box((side*15.68,0,z+.61),(.25,31.2,1.22),'alloy')
            detail.box((side*15.68,0,z+1.24),(.26,31.2,.046),'ice')
        for y,l,r in ((16.67,-15.53,15.53),(-16.67,-15.53,-11.52),(-16.67,-6.48,15.53)):
            street.box(((l+r)/2,y,z+.61),(r-l,.25,1.22),'alloy')
            detail.box(((l+r)/2,y,z+1.24),(r-l,.26,.046),'ice')
        for r in (10.6,10.1,7.72):
            lines.hoop((3,0,z+.014),r,r-.13,.018,'ice' if r>10 else 'paint',72)
        for side in (-1,1):
            lines.box((3,side*1.5,z+.021),(6.25,.56,.019),'paint')
        lines.box((3,0,z+.021),(.52,3,.019),'paint')
        for s in (-1,1):
            street.box((-9+s*2.52,-20.1,z*.5),(.14,.19,z),'graphite')
            detail.box((-9+s*2.52,-20.219,z*.5),(.075,.047,z),'ice')
        if key=='crown':
            for layer,asset in lookout().items():
                kit[layer].paste(asset,(0,0,z))
    return kit

def silhouette(b):
    # First-placement variant. Keep each real footprint, roof and tier
    # height. Exteriors seal the doorways until the full rooms are baked.
    pieces=Parts()
    d,w,z=b['depth'],b['width'],b['height']
    kind=b['style']
    v=b['variant']
    if kind in ('gable','sawtooth'):
        spring=max(4.18,z-2.21)
        pieces['Brick'].box((0,0,spring/2-.022),(d,w,spring+.044),'brick' if v%2 else 'charbrick')
        roof_gables(pieces,d,w,spring,z,1 if kind=='gable' else 3)
    else:
        rounded_tower=kind in ('sail','lantern','spire')
        profile=rounded(d,w,min(d,w)*(.39 if rounded_tower else .08),2)
        shoulder=z-(min(12.,z*.11) if kind=='spire' else 0)
        low=ring(profile,-.04)
        top=ring(profile,shoulder,0,0,.61 if rounded_tower else .89)
        pieces['Facade'].band(low,top,('ocean','mist','sky','indigo','slate','lagoon','sky','ocean')[v],
                              panels=True)
        pieces['Structure'].face(top,'pearl')
        if kind=='spire':
            pieces['Structure'].tube((0,0,shoulder-.01),(0,0,z),min(w,d)*.12,'ceramic',8,.32)
    return pieces

def cells(data,preview=False):
    extent=360 if preview else 180
    clusters=defaultdict(list)
    for b in data['buildings']:
        x,y=b['at']
        clusters[floor(x/extent),floor(y/extent)].append(b)
    for (i,j),group in sorted(clusters.items()):
        centre=(extent*(i+.5),extent*(j+.5),0)
        batch=Parts()
        for b in group:
            kit=silhouette(b) if preview else building(b)
            for kind,mesh in kit.items():
                batch[kind].paste(mesh,(*b['at'],0),b['yaw'])
        yield f'Block_{i:02}_{j+6:02}',centre,batch

def public_rooms(data):
    for h in data['hubs']:
        parts=Parts()
        for key,geo in hub(h).items():
            parts[key].paste(geo,(*h['centre'],0),h['yaw'])
        yield 'Hub_'+h['id'],(*h['centre'],0),parts
