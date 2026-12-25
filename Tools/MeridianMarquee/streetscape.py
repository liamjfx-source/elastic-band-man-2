"""Accessories on P02 mounts and paint on the surveyed kerb and sidewalk.

The #104 surface partition and the approved P02 lamp inventory are read-only.
Nothing here owns a light, a simulation, a collision surface or a service.
"""
from collections import defaultdict
from math import cos, dist, floor, sin, tau, radians
from shapely import Point, LineString, Polygon, box, unary_union, intersection
from civil import rule_bank, floor_patch
from plan import district, rect, offset, frame
from clock_garden import CENTRE, ground_access
from finish import WARDS, ribbon, step_frame
from wards import SIGNS, ART
from prism import Art, Panel
from frontages import tone


def cell(pos):
    return (floor(pos[0]/480),floor(pos[1]/480)+5)


def origin(ij):
    return (480*ij[0]+240,480*(ij[1]-5)+240,0.)


def lamp(style,accent):
    """Split ceramic arms around the old solar plate. Origin at head height."""
    m=Art()
    # A common collar accepts three replaceable silhouettes. Keep the
    # existing central lens and the upper 1.15 x .56 m collector unobscured.
    m.box((0,0,-.365),(.157,.302,.109),'case')
    if style==0:
        # Willow. A long, thin double crescent with dropped point.
        curve=[(.008,.115,-.376),(-.126,.286,-.215),(-.363,.397,-.012),
               (-.754,.428,.151),(-1.18,.404,.192),(-1.574,.318,.134),
               (-1.806,.163,.017),(-1.869,0,-.075)]
        c='lampWhite'
    elif style==1:
        # Kite. Serrated aft wing and a floating forward crossbar.
        curve=[(.013,.113,-.37),(.128,.302,-.161),(.102,.457,.061),
               (-.268,.496,.198),(-.838,.431,.158),(-1.362,.392,.013),
               (-1.757,.305,-.109),(-1.916,.124,-.078)]
        c='cool'
        m.tube((-1.917,-.129,-.079),(-1.917,.129,-.079),.047,accent,6)
    else:
        # Observatory. A tilted orbital loop carried by twin spurs.
        curve=[(.02,.116,-.362),(-.004,.291,-.161),(-.219,.482,-.091),
               (-.598,.588,-.033),(-1.107,.582,.064),(-1.506,.452,.16),
               (-1.726,.257,.215),(-1.801,.0,.234)]
        c='lampWhite'
    for sign in (-1,1):
        path=[(x,y*sign,z) for x,y,z in curve]
        ribbon(m,path,.056,'foil',5)
        ribbon(m,[(x,y,z-.052) for x,y,z in path[2:]],.035,c,4)
        ribbon(m,[(x,y+sign*.052,z+.011) for x,y,z in path[1:]],.027,accent,4)
    return m


def projections(m,colour,style):
    """Interrupted cone of light, separated optical hoops and an airborne model."""
    for i in range(14):
        a=tau*i/14
        b=tau*(i+.74)/14
        def pt(r,theta,h):
            return (-.657+r*cos(theta),r*sin(theta),h)
        m.face([pt(.163,a,3.529),pt(.163,b,3.529),pt(.646,b,4.548),pt(.646,a,4.548)],
               ('iceGlass','greenGlass','gel')[style],
               [(.01,8.01),(.99,8.01),(.99,8.99),(.01,8.99)])
    m.hoop((-.657,0,3.51),.284,.151,.046,colour,16)
    m.hoop((-.657,0,4.488),.729,.692,.041,'white',24)
    for i in range(3):
        path=[]
        for k in range(13):
            a=tau*(k/49.+i/3.)
            path.append((-.657+.799*cos(a),.99*sin(a),4.286+.21*sin(a+.9)))
        ribbon(m,path,.034,colour if i!=1 else 'warm',5)
    # Three exhibits sharing the same projector base, each an object in
    # space rather than a plane that turns to follow the viewer.
    if style==0:
        # Floating commuter miniature. Its long axis follows the sidewalk.
        m.slab((-.659,0.,4.878),(.754,1.767,.249),.315,'pearl',3)
        m.slab((-.659,-.019,4.756),(.71,1.604,.082),.321,colour,3)
        outline=[(cos(i*tau/12),sin(i*tau/12)) for i in range(12)]
        m.loft([[(-.659+rx*x,dy+ry*y,z) for x,y in outline] for rx,ry,dy,z in
                ((.35,.741,.0,4.932),(.291,.57,-.092,5.197),(.156,.31,-.142,5.269))],
               'marine')
        for side in (-1,1):
            for front in (-1,1):
                x=-.659+.521*side
                y=.614*front
                m.box((x-.144*side,y,4.876),(.264,.087,.13),'foil')
                m.hoop((x,y,4.881),.201,.144,.093,colour,10)
            m.tube((-.659+.18*side,.856,4.889),(-.659+.058*side,.9,4.889),.045,'warm',5)
    elif style==1:
        # Eight metallic petals suspended at alternating heights.
        for k in range(8):
            a=tau*k/8
            def pw(r,t,z):
                return (-.657+cos(a)*r-sin(a)*t,sin(a)*r+cos(a)*t,z)
            low=pw(.018,0,4.571)
            tip=pw(.687 if k%2 else .527,0,5.031 if k%2 else 5.437)
            mid=pw(.291,0,4.706)
            for s in (-1,1):
                wing=pw(.416,s*.162,4.985)
                m.face([low,mid,wing] if s==1 else [low,wing,mid],'foil')
                m.face([mid,tip,wing] if s==1 else [mid,wing,tip],colour if s>0 else 'mint')
        m.tube((-.657,0,4.65),(-.657,0,5.244),.084,'warm',7,.035)
    else:
        # A cut star sapphire with an inclined orbit.
        cuts=[(.04,4.54),(.488,5.022),(.371,5.324),(.182,5.415)]
        m.loft([[(-.657+r*cos(i*tau/7),r*sin(i*tau/7),z) for i in range(7)]
                for r,z in cuts],('iceGlass',colour,'laser','white'))
        orbit=[(-.657+.661*cos(i*tau/22),.798*sin(i*tau/22),5.103+.449*sin(i*tau/22))
               for i in range(22)]
        ribbon(m,orbit+orbit[:1],.033,'warm',5)


def node(name,ward,style):
    """A civic exhibit on an actual shade canopy. All geometry above its roof."""
    m=Art()
    accent=tone(ward)
    m.slab((-.657,0.,3.3715),(1.773,3.056,.176),.328,'case',3)
    m.slab((-.657,0.,3.462),(1.688,2.974,.058),.28,'deck',3)
    projections(m,accent,style)
    p=Panel(m,(-1.57,0.,3.769))
    p.box(0.,0.,3.06,.762,'mid',.006,.21,.117,'foil',1)
    p.line([(-1.361,-.288),(.986,-.288),(1.343,-.135)],.038,accent,.04,3)
    p.text(.246,.11,2.118,.267,name,'white',.061,2,condense=.68)
    code,mark=SIGNS[ward]
    p.text(.125,-.116,1.657,.157,code+'   SKY GALLERY',accent,.065,1,condense=.76)
    for stroke in ART[mark]:
        p.line([(-1.159+(x-5)*.052,(5-y)*.052) for x,y in stroke],.042,accent,.067)
    return m

def index_mounts(city,lamps,posts,protected):
    """Resolve both source IDs and three coordinates before attaching art."""
    wanted={}
    for x,y,z,kind,key,channel in lamps:
        if (kind=='street' and key.startswith('road_')) or (kind=='door' and key.startswith('shade')):
            if key in wanted:raise ValueError('Duplicate mount '+key)
            wanted[key]=((x,y,z),channel)
    result=defaultdict(list)
    def match(key,at,yaw,point,style,model,road=None):
        entry=wanted.pop(key,None)
        ward=district(*at)
        if entry is None or dist(entry[0],point)>.003 or entry[1]!=WARDS[ward][2]:
            raise ValueError('Missing or moved P02 fixture '+key)
        result[cell(at)].append(dict(key=key,at=at,yaw=yaw,lens=entry[0],ward=ward,style=style,
                                     model=model,road=road))
    for i,(p,a) in enumerate(posts):
        if protected.covers(Point(p)):continue
        h=4.3+2.3*min(1,max(0,(p[0]-100)/1550))
        match('road_'+str(i),p,a,step_frame(p,a)(-.84,0,h-.105),
              (i//5+int(p[0]/260))%3,'head')
    # Iterate only the P02 reduced layout. A recorded shade lens proves a
    # canopy was actually built, not just considered as a candidate.
    for j,r in enumerate(city['roads']):
        axis=LineString(r['path'])
        for sign in (-1,1):
            for n,s in enumerate(range(13+(j*7+10*sign)%43,int(axis.length)-9,43)):
                key=f'shade{j}_{sign}_{n}'
                if key not in wanted:continue
                p,a=frame(axis,s,sign)
                at=offset(p,a,r['half']+5.365)
                if (j*13+sign+n*5)%6!=4:raise ValueError('Changed shade '+key)
                match(key,at,a,step_frame(at,a)(-1.416,0,2.96),(n//6+j+(sign>0))%3,
                      'gallery',r['name'])
    if wanted:raise ValueError('Unmapped P02 fixtures '+str(sorted(wanted)))
    return result


def mount(m,row):
    if row['model']=='head':
        h=row['lens'][2]+.105
        m.paste(lamp(row['style'],tone(row['ward'])),(*row['at'],h),row['yaw'])
    else:
        m.paste(node(row['road'],row['ward'],row['style']),(*row['at'],0.),row['yaw'])


def inlays(city,areas,protected):
    """Construct narrow luminous inserts on actual surfaces, never asphalt.

    Three real levels are retained, including the flat crossing on each side
    of each hub. Edge lighting stops short of the original approach seam.
    """
    road=next(g for k,g,z,paint in areas if paint=='asphalt')
    patio=next(g for k,g,z,paint in areas if paint=='pave')
    axes=[LineString(r['path']) for r in city['roads']]
    # Junction arcs are a different width, colour and spacing from long
    # straight curbs. They do not communicate traffic right of way.
    junctions=[]
    for i,axis in enumerate(axes):
        for other in axes[:i]:
            if axis.intersects(other):
                junctions.append(axis.intersection(other).buffer(10.5,quad_segs=5))
    junction=unary_union(junctions)
    gates=[]
    zips=[]
    points=[]
    for h in city['hubs']:
        a=h['yaw']
        for direction in (-1,1):
            p=offset(h['entrance'],a,0,direction*15.2)
            points.append(dict(hub=h['id'],at=p,yaw=a))
            gates.append(rect(p,a,22,4.85))
            # Amber and white dots on the approach, aligned with the ends
            # of the existing stripes. They stop before the carriageway.
            for sign in (-1,1):
                for k in range(6):
                    zips.append(rect(offset(p,a,0,sign*(.264+k*.34)),a,21.,.154))
    zebra=unary_union(gates)
    studs=unary_union(zips)
    # Door and portico access stays free, as do the helix, camera crossing,
    # the west join and delivery spurs. Hub crosswalks have their own inlays.
    clear=box(12,-1200,2750,1200).difference(protected.buffer(2))
    doors=unary_union([LineString([b['kerb'],b['door']]).buffer(1.83,quad_segs=3)
                       for b in city['buildings']])
    porticos=unary_union([rect(offset(h['entrance'],h['yaw'],21),h['yaw'],31,23.4)
                          for h in city['hubs']])
    def stripe(r,w):
        return road.buffer(r+w/2,quad_segs=4).difference(road.buffer(r-w/2,quad_segs=4))
    curb=stripe(.192,.108)
    kerb_pair=stripe(.391,.081).intersection(junction)
    walk=stripe(4.111,.086)
    walk_pair=stripe(4.331,.055).intersection(junction)
    out=[]
    for layer,g,z,paint in areas:
        if paint not in ('path','kerb'):continue
        allowed=g.intersection(clear)
        if paint=='kerb':
            # A separate inner edge on the far side of the separator
            # picks out junctions without hiding the white line on the road.
            led=allowed.intersection(curb).difference(zebra)
            out.extend([(led.difference(junction),z+.011,'curb'),
                        (led.intersection(junction),z+.011,'cool'),
                        (allowed.intersection(kerb_pair).difference(zebra),z+.011,'inlay')])
            crosses=allowed.intersection(zebra).intersection(curb)
        else:
            free=allowed.difference(doors).difference(porticos)
            out.append((free.intersection(walk).difference(zebra),z+.012,'lane'))
            out.append((free.intersection(walk_pair).difference(zebra),z+.012,'curb'))
            crosses=free.intersection(zebra).intersection(walk)
        out.extend([(crosses.intersection(studs),z+.012,'cross'),
                    (crosses.difference(studs),z+.012,'pearl')])
    # Match #104 Public_NN_NN_Road by its actual clip. Forecourt surfaces
    # can be in the same section. The road material keeps their old finish.
    sections={}
    cells=defaultdict(list)
    for i in range(6):
        for j in range(2,8):
            at=origin((i,j))
            clip=box(at[0]-240,at[1]-240,at[0]+240,at[1]+240)
            if any(intersection(clip,g,grid_size=.001).area>.0001 for g in (road,patio)):
                sections[f'Public_{i:02}_{j:02}_Road']=at
            for shape,z,pigment in out:
                if not clip.intersects(shape):continue
                part=intersection(clip,shape,grid_size=.001)
                if part.area>.0001:cells[(i,j)].append((part,z,pigment))
    return cells,sections,points


def survey(city,lamps):
    _,areas,posts,_,_=rule_bank(city)
    protected=Point(CENTRE).buffer(46).union(LineString(ground_access()).buffer(5.6))
    fixtures=index_mounts(city,lamps,posts,protected)
    markings,roads,crossings=inlays(city,areas,protected)
    return fixtures,markings,roads,crossings


def paint(m,items):
    for shape,z,pigment in items:
        floor_patch(m,shape,z,pigment)

