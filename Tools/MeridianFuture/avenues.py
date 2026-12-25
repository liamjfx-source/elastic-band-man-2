"""Street furniture and small planted canals fitted to the M02 public surfaces."""
from math import cos, sin, pi, tau, floor
from shapely import LineString, Point, Polygon, STRtree, unary_union, prepare
from forms import Parts, Mesh, ring, circle
from plan import district, rect, offset, frame
from civil import rule_bank, polygons, floor_patch, edging
from finish import place, step_frame, crown, lightbox, WARDS, ribbon
from clock_garden import CENTRE

# Keep exactly the same cell origins for culling and per-source receipts.
def cell_id(p, size=180):
    i,j=floor(p[0]/size),floor(p[1]/size)
    return (f'Walk_{i:02}_{j+8:02}',((i+.5)*size,(j+.5)*size,0))


def furniture(style, colour, plant, kind, reduced, ward, pulse=None):
    kit=Parts()
    s,m=kit['Structure'],kit['Detail']
    # x increases away from the road. All feet and obstructions fit the
    # outermost 0.9 metre. Clear pavement and bike strips are separate.
    if style==0:
        # Backlit porcelain seat, rounded bamboo slats and three armrests.
        s.slab((.08,0,.22),(.58,3.16,.44),.13,'titanium',2)
        s.slab((0,0,.445),(.715,3.48,.089),.18,'porcelain',2)
        s.box((.276,0,.745),(.119,3.27,.53),'satin')
        for i in range(5):
            m.box((-.273+i*.104,0,.504),(.092,3.13,.042),'oak' if i%2 else 'timber')
        for y in (-1.57,0,1.57):
            m.tube((-.26,y,.5),(-.26,y,.699),.032,'titanium',6)
            m.tube((-.26,y,.699),(.28,y,.699),.044,'titanium',6)
        m.box((-.225,0,.218),(.042,2.93,.068),colour)
    elif style==1:
        # Two sets of satin cycle stands with inset threshold lights.
        for y in (-1.2,0,1.2):
            s.slab((0,y,.066),(.78,.32,.132),.058,'titanium',2)
            path=[(-.289,y,.12),(-.289,y,.72),(-.185,y,.85),(.185,y,.85),(.289,y,.72),(.289,y,.12)]
            ribbon(s,path,.048,'porcelain',8)
            m.box((-.39,y,.071),(.034,.21,.034),colour)
    elif style==2:
        # Split rain planter and a pruned, high crown. Front canopy starts
        # above 2.3 metres to keep player and close camera clearance.
        s.slab((0,0,.36),(.809,3.33,.72),.28,'porcelain',3)
        m.slab((0,0,.715),(.75,3.2,.127),.3,'juniper',2)
        s.tube((0,0,.71),(0,0,2.51),.117,'charbrick',7,.083)
        crown(m,(0,0,2.39),1.08,plant,kind)
        if not reduced:
            for i in (-1,1):
                for j in range(4):
                    y=i*(.37+j*.284)
                    m.tube((0,y,.75),(.12*sin(j),y,.97+.2*cos(i+j)),.131,'tea',6,.025)
        m.box((-.408,0,.603),(.024,2.71,.053),colour)
    elif style==3:
        # A two-sided backlit district monolith, matching the tower accents.
        s.slab((0,0,.103),(.8,1.84,.206),.17,'satin',2)
        s.slab((0,0,1.572),(.36,1.35,2.78),.14,'ink',2)
        lightbox(m,(-.192,-.254,1.628),ward,.575,colour)
        for i in range(7):
            m.box((-.202,.397,.728+.304*i),(.04,.32 if i%3 else .21,.067),
                  colour if i%3 else 'snow')
        reverse=Parts()['Detail']
        lightbox(reverse,(-.192,-.254,1.628),ward,.575,colour)
        m.paste(reverse,yaw=180)
        for i in range(7):
            m.box((.202,-.397,.728+.304*i),(.04,.32 if i%3 else .21,.067),
                  colour if i%3 else 'snow')
    elif style==4:
        # Sheltered bench, cantilever projects over pedestrians only.
        s.box((0,0,.234),(.63,2.68,.468),'porcelain')
        m.slab((-.064,0,.488),(.63,2.73,.076),.13,'oak',2)
        for y in (-1.39,1.39):
            s.box((.246,y,1.524),(.175,.193,3.047),'titanium')
            m.box((.146,y,2.262),(.03,.068,1.335),colour)
        s.slab((-.655,0,3.056),(2.045,3.48,.174),.38,'porcelain',3)
        m.slab((-.655,0,3.163),(1.94,3.29,.071),.34,'cobalt',3)
        m.box((-1.416,0,2.958),(.203,2.57,.042),'daylamp')
        m.box((-1.681,0,3.065),(.039,2.48,.067),colour)
    else:
        # Pillar of layered optical glass with a miniature star chart.
        s.slab((0,0,.496),(.7,1.53,.992),.21,'titanium',2)
        m.slab((0,0,1.023),(.73,1.6,.126),.255,'porcelain',2)
        if pulse:
            pulse.cabinet(kit,ward,reduced)
            return kit
        for j in range(3):
            a=j*tau/3
            m.hoop((0,0,1.257+j*.185),.39-j*.085,.366-j*.085,.038,colour,19)
            m.tube((.31*cos(a),.31*sin(a),1.25+j*.185),
                   (.31*cos(a),.31*sin(a),1.31+j*.185),.066,'snow',8)
    return kit


def park_water(city,street,protected,all_areas,reduced):
    # Shallow raised water gardens use only continuous grass. A 25 cm rim
    # and a colliding basin retain all ground contacts. No inferred rivers.
    clear=street.buffer(5).union(protected)
    for j,p in enumerate(city['parks']):
        if p['name']=='Clock Garden':
            continue
        g=Polygon(p['outline'])
        a=g.buffer(-10).difference(clear)
        parts=Parts()
        for piece in polygons(a):
            if piece.area<320:continue
            # Each island follows the park's real boundary with a central
            # promenade gap left on both banks.
            cx,cy=g.centroid.coords[0]
            for side in (-1,1):
                path=LineString([(cx+t,cy+side*(14.5+5.8*sin(t*.046+j))) for t in range(-85,86,3)])
                canal=piece.intersection(path.buffer(5.6,quad_segs=4))
                for basin in polygons(canal):
                    if basin.area<100:continue
                    inner=basin.buffer(-.52)
                    if inner.is_empty:continue
                    floor_patch(parts['Water'],inner,.152,'ripples')
                    floor_patch(parts['Structure'],basin,.026,'petrol')
                    floor_patch(parts['Structure'],basin.difference(inner),.32,'porcelain')
                    edging(parts['Structure'],basin,-.04,.32,'satin')
                    edging(parts['Structure'],inner,.02,.32,'porcelain')
                    # A thin, recessed waterline. Reachable surfaces use the
                    # physical floor above, never reflection geometry.
                    edging(parts['Detail'],inner.buffer(-.025),.21,.27,'aqua')
        # Retain the path through the middle of the reserve.
        if parts:
            all_areas.append(('Garden_'+str(j),(*g.centroid.coords[0],0.),parts))


def dress(city, lights, protected, reduced, pulse=None, columns=None):
    from collections import defaultdict
    land,areas,posts,gardens,street=rule_bank(city)
    # The banks originate in #101, including all dropped kerbs, bicycle
    # lanes and the exact 3.10 m-wide door approaches.
    sidewalk=unary_union([g for layer,g,z,paint in areas if paint=='path' and z>.08])
    entrances=[LineString([b['kerb'],b['door']]).buffer(1.83) for b in city['buildings']]
    courts=[rect(offset(h['entrance'],h['yaw'],33),h['yaw'],74,62) for h in city['hubs']]
    exclusions=unary_union([protected.buffer(2),*entrances,*courts])
    free=sidewalk.difference(exclusions)
    prepare(free)
    bins=defaultdict(Parts)
    occupied=defaultdict(list)
    def keys(p):
        x,y=(floor(u/8) for u in p)
        return [(x+i,y+j) for i in (-1,0,1) for j in (-1,0,1)]
    def occupy(p,shape):
        occupied[keys(p)[4]].append(shape)
    for i,(p,a) in enumerate(posts):
        occupy(p,Point(p).buffer(1.65))
        local=step_frame(p,a)
        h=4.3+2.3*min(1,max(0,(p[0]-100)/1550))
        line=WARDS[district(*p)][2]
        # Use the existing solar post, housing and lens coordinates. M02
        # already bakes these posts into its public mesh. No duplicate poles.
        if protected.covers(Point(p)):
            continue
        lights.add(local(-.84,0,h-.105),'street','road_'+str(i),line)
        m=bins[cell_id(p)]['Detail']
        m.box(local(-.84,0,h-.082),(.76,.249,.027),line,a)
        if not reduced or i%2==0:
            m.box(local(.11,0,h-.89),(.08,.15,.78),'ink',a)
            for j in range(3):
                m.box(local(.162,0,h-1.145+j*.226),(.043,.154,.094),line,a)
    art={}
    counts={}
    for j,r in enumerate(city['roads']):
        axis=LineString(r['path'])
        placed=0
        for sign in (-1,1):
            # Offset alternate sides so the route never feels like a picket fence.
            stride=24 if not reduced else 43
            for n,s in enumerate(range(13+(j*7+10*sign)%stride,int(axis.length)-9,stride)):
                p,a=frame(axis,s,sign)
                at=offset(p,a,r['half']+5.365)
                style=(j*13+sign+n*5)%6
                footprint=rect(at,a,.89,3.64)
                if not free.contains(footprint):
                    continue
                shape=footprint.buffer(.78)
                if any(shape.intersects(o) for key in keys(at) for o in occupied[key]):
                    continue
                ward=district(*at)
                colour,plant=WARDS[ward][2],WARDS[ward][4]
                key=(style,ward,n%4)
                if key not in art:
                    art[key]=furniture(style,colour,plant,n,reduced,ward,pulse)
                if pulse and style==5:
                    columns.append(dict(at=[*at,.085],angle=a,road=r['name'],ward=ward,
                                        cell=cell_id(at)[0]+'_Structure'))
                place(bins[cell_id(at)],art[key],(*at,.085),a)
                if style==4:
                    lights.add(step_frame(at,a)(-1.416,0,2.96),'door',f'shade{j}_{sign}_{n}',colour)
                occupy(at,shape)
                placed+=1
        counts[r['name']]=placed
    groups=[(name,origin,bins[(name,origin)]) for name,origin in sorted(bins)]
    park_water(city,street,protected,groups,reduced)
    return groups,counts

