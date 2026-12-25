"""Connected rooms with real openings, opposing floors and guarded service lifts.

Each chamber is built in its own frame. The floor, fitting, prompt and combat
coordinates share one origin. Each hall has at least one free 5 m through way.
"""
from math import atan2,degrees,hypot,cos,sin,tau,pi
from collections import deque
from forms import Mesh,Parts,ring,circle,crest,debris
from fixtures import place,fixture,pod,terminal,bench,valve,shelf,travel
from depths import at

STYLE={
    'store': ('brick','buff','oak','lamp',3250),
    'water': ('ward','tile','petrol','office',4650),
    'rail':  ('buff','lead','dried','lamp',3350),
    'ward':  ('chalk','tile','ward','office',4500),
    'cells': ('ashlar','lead','iron','lamp',3400),
    'glass': ('bone','sage','green','office',4100),
    'works': ('iron','zinc','rust','lamp',3500),
    'lava':  ('basalt','iron','petrol','office',4300),
}

def wall(parts,r,ceiling,style,open_door,heading):
    q=Parts()
    face,ground,stripe,lamp,_=STYLE[style]
    wall=q['Brick'] if style=='store' else q['Structure']
    d=q['Detail']
    # Positive X is the outer face. The quarter-turn at the end rotates both
    # the clear opening and the repeat of the ward's caution band.
    for lo,hi in ([(-r,-2.6),(2.6,r)] if open_door else [(-r,r)]):
        mid=(lo+hi)/2
        wall.box((r-.157,mid,ceiling/2),(.314,hi-lo,ceiling),face)
        d.box((r-.335,mid,1.39),(.044,hi-lo,.327),stripe)
        d.box((r-.36,mid,.22),(.082,hi-lo,.44),'iron')
        for i in range(1,int((hi-lo)/3.25)+1):
            y=lo+i*3.25-.54
            d.box((r-.4,y,ceiling/2),(.17,.12,ceiling),'rail')
    if open_door:
        wall.box((r-.157,0,(ceiling+4.68)/2),(.314,5.2,ceiling-4.68),face)
        d.box((r-.4,0,4.41),(.36,5.53,.521),'iron')
        d.box((r-.609,0,4.601),(.076,4.56,.052),'exit')
        for j in (-1,1):
            d.box((r-.383,2.54*j,2.24),(.395,.265,4.48),'steel')
            d.box((r-.607,2.54*j,1.622),(.069,.18,1.4),'amber')
    else:
        crest(d,r-.45,0,min(3.45,ceiling-.95),.845)
    place(parts,q,yaw=heading)

def corridor(a,b,link,style):
    m=Parts()
    face,ground,stripe,bulb,_=STYLE[style]
    solid,d=m['Structure'],m['Detail']
    sx,sy=link['along']
    r,t=a['size']/2,b['size']/2
    src=[a['xy'][0]+r*sx,a['xy'][1]+r*sy]
    dst=[b['xy'][0]-t*sx,b['xy'][1]-t*sy]
    L=hypot(dst[0]-src[0],dst[1]-src[1])
    solid.box((0,0,-.165),(L,5.78,.33),ground)
    solid.box((0,0,4.832),(L,5.78,.304),'slate')
    for s in (-1,1):
        solid.box((0,s*2.745,2.34),(L,.29,4.68),face)
        d.box((0,s*2.591,1.36),(L,.048,.244),stripe)
        d.box((0,s*2.08,.012),(L,.122,.022),'exit' if s==1 else 'gold')
        d.tube((-L*.5,s*2.21,3.74),(L*.5,s*2.21,3.74),.187,'bronze',9)
    for k in range(1,int(L/3)+1):
        x=k*L/(int(L/3)+1)-L/2
        d.box((x,0,4.57),(.19,5.24,.21),'joint')
        fixture(d,x,0,4.466,2.2,bulb,90)
        for sign in (-1,1):d.box((x,sign*2.522,2.235),(.197,.17,4.47),'iron')
    xy=[.5*(u+v) for u,v in zip(src,dst)]
    return m,xy,degrees(atan2(sy,sx))

def bed(parts,x,y):
    m,d=parts['Structure'],parts['Detail']
    m.box((x,y,.46),(2.16,.984,.568),'steel')
    m.slab((x,y,.839),(2.18,1.018,.22),.085,'linen',2)
    d.slab((x+.744,y,1.013),(.409,.82,.155),.08,'chalk',2)
    d.box((x-.28,y,.978),(1.48,1.038,.06),'ward')
    d.tube((x+.765,y+.573,.15),(x+.765,y+.573,2.047),.036,'zinc',6)
    d.box((x+.756,y+.583,1.93),(.235,.138,.306),'plasma')

def industrial(parts,x,y,style):
    m,d=parts['Structure'],parts['Detail']
    for i in (-1,1):
        u=x+i*.77
        m.tube((u,y,0),(u,y,2.98),.56,'rust' if style=='works' else 'steel',12)
        for z in (.29,1.6,2.74):d.hoop((u,y,z),.603,.55,.109,'bronze',12)
        d.tube((u,y,2.9),(u,y,4.54),.17,'joint',9)
        d.tube((u,y,4.53),(x,y,4.53),.166,'zinc',9)
        d.box((u-.56,y,1.7),(.081,.42,.354),'black')
        d.box((u-.615,y,1.78),(.051,.336,.1),'amber')

def flavour(parts,style,x,y,k):
    m,d=parts['Structure'],parts['Detail']
    if style=='store':
        shelf(parts,x,y,cold=k%2==0)
    elif style=='ward':
        if k%2:bed(parts,x,y)
        else:terminal(parts,x,y,'ward')
    elif style=='glass':
        m.box((x,y,.42),(1.96,2.63,.84),'stone')
        d.box((x,y,.86),(1.85,2.54,.105),'walnut')
        for j in range(6):
            t=tau*j/6
            d.tube((x,y,.86),(x+.8*cos(t),y+.99*sin(t),2.03+j*.19),.155,'fern',7,.04)
            d.tube((x+.32*cos(t),y+.4*sin(t),1.36),(x-.8*sin(t),y+.83*cos(t),2.547),.094,'toxic',6,.021)
    elif style=='rail':
        bench(m,x,y,0,3.3,'dried')
        if k%2:
            d.box((x+.43,y,1.64),(.115,3.14,.991),'cream')
            for j in (-1,0,1):d.box((x+.36,y,1.59+.15*j),(.053,2.902,.041),'red' if j else 'navy')
    elif style=='cells':
        bench(m,x+.55,y,0,2.75,'slate')
        for j in range(10):
            m.tube((x-.57,y-1.467+j*.326,0),(x-.57,y-1.467+j*.326,3.185),.047,'iron',7)
        d.box((x-.57,y,3.152),(.17,3.22,.21),'lead')
    elif style=='lava' and k==1:
        pod(parts,x,y,4.84,False)
    else:industrial(parts,x,y,style)

def core_lab():
    """A three-band specimen, grated causeways and a lit lava channel.

    The access axis and all four perimeter doorways are clear. A player
    crosses the enclosed run of lava along the central steel bridge.
    """
    p=Parts()
    m,d=p['Structure'],p['Detail']
    # Solid west, middle bridge and east strips meet along x=−5 and x=−2.
    for x,w in [(-7.5,5.),(4.,12.)]:m.box((x,0,-.21),(w,20,.42),'rail')
    for y,w in [(0,5.4),(-8.86,2.28),(8.86,2.28)]:
        m.box((-3.5,y,-.135),(3.,w,.27),'steel')
        for i in range(14):d.box((-4.92+i*.213,y,.012),(.077,w,.022),'joint')
    for side in (-1,1):
        y=side*5.21
        p['Lava'].box((-3.5,y,-1.49),(3.03,5.02,.25),'lava')
        for x in (-5.,-2.):
            m.box((x,y,-.75),(.18,5.08,1.5),'basalt')
            for v in (-2.51,-1.24,0,1.24,2.51):
                m.tube((x,y+v,0),(x,y+v,1.092),.05,'zinc',8)
            m.tube((x,y-2.51,1.09),(x,y+2.51,1.09),.061,'brass',9)
        for v in (side*2.69,side*7.71):
            m.box((-3.5,v,-.76),(3.02,.144,1.52),'basalt')
            m.tube((-5,v,1.09),(-2,v,1.09),.066,'brass',8)
        for j in range(7):
            debris(d,(-3.4+.7*sin(j),y-2+j*.68,-1.49),(.5,.46,.43),j+710,('clinker','lava','core'))
    science=Parts()
    pod(science,0,0,5.38)
    for mesh in science.values():
        mesh.points=[(1.64*x,1.64*y,1.43*z) for x,y,z in mesh.points]
    place(p,science,(3.62,3.83,0))
    terminal(p,6.24,-5.,'ward',3.23)
    for side in (-1,1):
        d.tube((3.62,3.83+side*.71,7.35),(3.62,3.83+side*.71,9.6),.269,'bronze',12)
        d.tube((3.62,3.83+side*.71,9.55),(9.7,3.83+side*.71,9.55),.269,'steel',12)
    for j in range(10):
        x=-8.91+1.98*j
        debris(d,(x,9.822,8.34),(1.33,1.286,2.),80+j,('basalt','soot','clinker'))
    # Raised control balcony and stairs above the opposite wall quadrant.
    m.box((7.85,5.98,3.625),(3.55,6.51,.31),'lead')
    for j in range(18):
        h=.21*(j+1)
        # Climb from the end of the clear central aisle; keep the recorder free.
        m.box((8.12,-2.53+j*.3,h/2),(1.61,.301,h),'steel')
        d.box((8.12,-2.66+j*.3,h+.008),(1.61,.05,.012),'gold')
    for j in range(7):
        m.tube((6.12,3.+j,3.71),(6.12,3.+j,4.84),.049,'joint',7)
    m.tube((6.12,2.85,4.84),(6.12,9.28,4.84),.06,'amber',7)
    return p

def chamber(room,style,key):
    role=room['role']
    core=key=='caldera2' and role=='archive'
    parts=core_lab() if core else Parts()
    solid,d=parts['Structure'],parts['Detail']
    r=room['size']/2
    face,ground,stripe,lamp,temp=STYLE[style]
    z=10.4 if core else (8.4 if role=='custodian' else 6.35)
    if not core:solid.box((0,0,-.194),(2*r,2*r,.388),ground)
    solid.box((0,0,z+.162),(2*r,2*r,.324),'slate')
    for (dx,dy),a in [((1,0),0),((0,1),90),((-1,0),180),((0,-1),270)]:
        wall(parts,r,z,style,[dx,dy] in room['open'],a)
    for j in (-1,1):
        for k in (-1,1):
            x,y=j*r*.56,k*r*.57
            fixture(d,x,y,z,3.7,lamp)
            # Suspended duct routes, outside the fixture brackets.
            d.tube((-r+.3,y+1.6*j,z-.52),(r-.3,y+1.6*j,z-.52),.174,'bronze',8)
    fixture(d,0,0,z,4.21,'lamp' if style=='lava' else 'office',90)
    if role=='access':travel(parts,-4,-4)
    if role=='valve':valve(parts,-6,5)
    if role=='gallery':
        for sign in (-1,1):
            for i in range(12):d.box((-4.15+i*.75,sign*3.11,.012),(.46,.15,.021),'amber',-28)
        for k in (-1,1):
            d.tube((k*4.68,-3.25,.036),(k*4.68,3.25,.036),.044,'brass',7)
    if role=='archive' and not core:terminal(parts,6.22,-5,'ward' if style in ('ward','glass') else 'security')
    if role=='vault':travel(parts,5,5,'hatch')
    if role=='custodian':
        for rad in (9.71,10.14):d.hoop((0,0,.015),rad,rad-.104,.022,'gold',60)
    if not core:
        for j,(u,v) in enumerate([(-1,-1),(-1,1),(1,-1),(1,1)]):
            if (role,j) in (('access',0),('valve',1),('archive',2),('vault',3)):continue
            x,y=u*(r-2.51),v*(r-2.56)
            if role=='archive' and j==3:pod(parts,x,y,4.17,False)
            else:flavour(parts,style,x,y,j)
    return parts,z,temp

# The outward way is determined by the authored open passages. A player
# following a green arrow always moves one room closer to the lift.
def way_back(hall):
    adjacent={room['id']:[] for room in hall['rooms']}
    for link in hall['links']:
        i,j=link['src'],link['dst']
        adjacent[i].append(j)
        adjacent[j].append(i)
    access=next(r['id'] for r in hall['rooms'] if r['role']=='access')
    distance={access:0}
    queue=deque([access])
    while queue:
        i=queue.popleft()
        for j in adjacent[i]:
            if j in distance:continue
            distance[j]=distance[i]+1
            queue.append(j)
    if len(distance)!=len(adjacent):raise ValueError('Unreachable lift in '+hall['name'])
    return distance

def door_labels(hall,a,b,dist,labels):
    dx,dy=(v-u for u,v in zip(a['xy'],b['xy']))
    n=hypot(dx,dy)
    x,y=a['xy']
    advance=a['size']/2-.67
    upper=hall['id'].endswith('1')
    messages={'access':'STREET LIFT' if upper else 'UP LIFT','valve':'SHUTOFF','gallery':'HAZARD',
              'vault':'LOWER HATCH' if upper else 'BACK EXIT','archive':'RECORDS','custodian':'RESTRICTED'}
    route=dist[b['id']]<dist[a['id']]
    text=('UP  /  ' if route and b['role']!='access' else '')+messages[b['role']]
    labels.append([text,at(hall,x+advance*dx/n,y+advance*dy/n,hall['z']+4.364),
                   hall['yaw']+degrees(atan2(dy,dx))+180,.232])

def arrows(parts,length,sign):
    # Twin green chevrons avoid the need to distinguish a route by colour.
    for distance in (-length*.28,0.,length*.28):
        for j in (-1,1):
            a=distance+sign*j*.29
            for side in (-1,1):
                parts['Detail'].box((a,side*.237,.023),(.705,.142,.029),'exit',-sign*side*42.)

def underground(book,lights,labels,rooms):
    for hall in book['levels']:
        kit=Parts()
        cells={r['id']:r for r in hall['rooms']}
        dist=way_back(hall)
        for room in hall['rooms']:
            raw,ceiling,temp=chamber(room,hall['style'],hall['id'])
            x,y=room['xy']
            place(kit,raw,(x,y,0))
            rooms.append(dict(at=at(hall,x,y,hall['z']),yaw=hall['yaw'],
                               size=[room['size'],room['size'],ceiling],deep=True))
            key=hall['id']+'_'+room['role']
            lights.append([key,at(hall,x,y,hall['z']+ceiling-.35),temp,4900,1550])
            if hall['id']=='caldera2' and room['role']=='archive':
                for sign in (-1,1):
                    lights.append([key+'_trench',at(hall,x-3.5,y+sign*5.21,hall['z']-.68),2100,2500,595])
            if room['role']=='access':
                labels.append([hall['name'],at(hall,x-4.952,y-4,hall['z']+3.448),hall['yaw']+180,.243])
        for j,link in enumerate(hall['links']):
            a,b=cells[link['src']],cells[link['dst']]
            seg,(x,y),angle=corridor(a,b,link,hall['style'])
            door_labels(hall,a,b,dist,labels)
            door_labels(hall,b,a,dist,labels)
            length=hypot(*(v-u for u,v in zip(a['xy'],b['xy'])))-(a['size']+b['size'])/2
            if dist[a['id']]!=dist[b['id']]:
                arrows(seg,length,1 if dist[b['id']]<dist[a['id']] else -1)
            place(kit,seg,(x,y,0),angle)
            rooms.append(dict(at=at(hall,x,y,hall['z']),yaw=hall['yaw']+angle,
                              size=[length,5.2,4.68],deep=True))
            lights.append([hall['id']+'_link_'+str(j),at(hall,x,y,hall['z']+4.08),3550,1460,970])
        origin=(*hall['centre'],hall['z'])
        dst=Parts()
        place(dst,kit,origin,hall['yaw'])
        yield 'Vault_'+hall['id'],origin,dst
