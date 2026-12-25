"""A spiral-access tower inside Clock Garden, on the existing Far Harbour arc.

Everything is in local metres. Unlike a torus primitive, the lane is a continuous
sloped surface with open ends. There are no road cross-walls at the lap seams.
"""
from math import cos, sin, pi, tau, hypot, ceil
from shapely import LineString, Point, Polygon, unary_union
from forms import Parts, Mesh, add, sub, mul, norm, circle, ring
from plan import rect, offset
from finish import ribbon, crown, rail
from skyline import curtain

CENTRE = (1943.,90.)
LAPS = 22
RISE = 10.25
SWEEP = 112
# Limit the flat turnaround to a quarter lap to leave clearance above
# the penultimate ascent, including its beams and shields.
APRON = 28
TOP = LAPS*RISE
SKY_Z = 381.
RING_RADIUS = 213.
RING_WIDTH = 22.
SKY_DISC = (CENTRE[0],CENTRE[1],RING_RADIUS+15)
TAXI_CRUISE = 438.
ACCESS_KNOT = (2017.922,87.86)


def ground_access():
    """Travel west out of Far Harbour, then turn tangent to the up lane."""
    controls=(ACCESS_KNOT,(1993.,95.),(1980.,53.5),(1943.,53.5))
    def mix(a,b,t):
        return tuple(x+(y-x)*t for x,y in zip(a,b))
    def point(t):
        a,b,c,d=controls
        u,v,w=mix(a,b,t),mix(b,c,t),mix(c,d,t)
        return mix(mix(u,v,t),mix(v,w,t),t)
    return [point(i/48) for i in range(49)]


def lane_samples():
    path=ground_access()
    for i,p in enumerate(path[:-1]):
        a,b=path[max(0,i-1)],path[i+1]
        d=norm((b[0]-a[0],b[1]-a[1],0))
        # Ease over the existing pavement without occupying the through lanes.
        distance=hypot(p[0]-path[0][0],p[1]-path[0][1])
        if distance<3.30:
            continue
        z=.092 if distance<11 else max(.092-(distance-11)*.008,.02)
        yield p[0],p[1],z,-d[1],d[0],distance>13,False
    # Integrate a speed ramp over the first and last tenth of a turn.
    def phase(v):
        k=.105
        if v<k:return v*v/(2*k)
        if v>LAPS-k:return (LAPS-k)-(LAPS-v)**2/(2*k)
        return v-k*.5
    # Falling radius gives a tower-like silhouette even from the footpath.
    for j in range(LAPS*SWEEP+1):
        t=j/SWEEP
        z=.02+(TOP-.02)*phase(t)/(LAPS-.105)
        a=-pi/2-t*tau
        r=36.5-6.2*(.5-.5*cos(pi*t/LAPS))
        yield (CENTRE[0]+r*cos(a),CENTRE[1]+r*sin(a),z,
               cos(a),sin(a),True,False)
    # Flat crescent apron at the top. A wide inner turnout lets a car turn
    # around without reversing 22 storeys. Stop short of the lower ramp.
    for j in range(1,APRON+1):
        a=-pi/2-j*tau/SWEEP
        yield CENTRE[0]+30.3*cos(a),CENTRE[1]+30.3*sin(a),TOP,cos(a),sin(a),True,True


def road(parts,lights,walk=None):
    surface=parts['Spiral']
    white=parts['Structure']
    paint=parts['Marking']
    trim=parts['Detail']
    path=list(lane_samples())
    last=None
    def patch(m,first,second,u,v,lift,colour):
        # Perpendicular offsets increase toward the geometric outside. The
        # direction along the route crossed with the normal points up.
        m.face([first(u,lift),second(u,lift),second(v,lift),first(v,lift)],colour)
    for i,(x,y,z,nx,ny,edge,top) in enumerate(path):
        extra=min(1.,(i-(len(path)-1-APRON))/12.) if top else 0.
        def row(lateral,up=0,x=x,y=y,z=z,nx=nx,ny=ny,extra=extra):
            # Widen only beyond the marked carriageway for the turnaround.
            widen=(max(lateral-4,0)*7.5+min(lateral+4,0)*5.0)*extra
            v=lateral+widen
            return x+nx*v,y+ny*v,z+up
        if last:
            patch(surface,last,row,-5,5,0,'darkroad')
            if z>1.0:
                patch(white,last,row,5,-5,-.81,'porcelain')
            # The shoulder slants up from the existing kerb to the helix.
            bottom=-.81 if z>.72 else -z-.04
            for s in (-1,1):
                lo=s*5
                a,b=last,row
                if s>0:a,b=b,a
                white.face([a(lo,bottom),b(lo,bottom),b(lo),a(lo)],'porcelain')
                if edge and last_edge:
                    # Collision barriers go all the way to the road. The
                    # transparent strip above them is decorative only.
                    m=white
                    lip=lo-s*.13
                    m.face([a(lip),a(lip,1.16),b(lip,1.16),b(lip)],'satin')
                    m.face([a(lo),b(lo),b(lo,1.22),a(lo,1.22)],'porcelain')
                    patch(m,last,row,min(lip,lo),max(lip,lo),1.19,'porcelain')
                    trim.face([a(lo+s*.012,.53),b(lo+s*.012,.53),
                               b(lo+s*.012,.76),a(lo+s*.012,.76)],
                              'blossom' if s<0 else 'aqua')
                    patch(paint,last,row,3.83*s-.057,3.83*s+.057,.018,'paint')
            if i%5<3 and not top:
                patch(paint,last,row,-.066,.066,.023,'paint')
            if not top and i%13==0:
                # Direction arrows on the left. Both lanes can be used to
                # reach and leave the same terrace.
                for u,s in ((-2.,1),(2.,-1)):
                    front,back=(row,last) if s==1 else (last,row)
                    paint.face([front(u,.024),back(u+.33*s,.024),back(u-.33*s,.024)],'snow')
        if edge and i%18==0 and z>3:
            a=row(4.82,1.07)
            b=row(4.82,3.86)
            trim.tube(a,b,.069,'titanium',6)
            trim.tube(b,row(3.48,3.86),.074,'satin',6)
            trim.tube(row(3.45,3.76),row(4.35,3.76),.052,'daylamp',6)
            lights.add(row(3.8,3.68),'street','helix','aqua')
        if edge and z>1.4 and not top and i%14==0:
            # The deck lands on a radial beam from the concrete service core.
            a=(CENTRE[0]+nx*7,CENTRE[1]+ny*7,z-3.7)
            white.tube(a,row(4.5,-.77),.7,'satin',8,.31)
            white.tube((a[0],a[1],z-.75),row(3,-.73),.41,'porcelain',6)
        last,last_edge=row,edge
    if walk:
        walk.turnout(white,trim,last)
    else:
        white.face([last(-5),last(5),last(5,1.32),last(-5,1.32)],'titanium')
        trim.tube(last(-5,1.34),last(5,1.34),.075,'honey',6)
    return [[round(x,3),round(y,3),round(z,3)] for x,y,z,*_ in path]


def spire(parts):
    """Two curved glass skins braid around a stationary service core."""
    shell, panes, detail = parts['Structure'],parts['Facade'],parts['Detail']
    x,y=CENTRE
    shell.tube((x,y,-.04),(x,y,409),8.1,'midnight',36,6.8)
    n=44
    def floor(z):
        radius=12.1+2.35*cos(z*.036)
        if z>TOP+12: radius+=4.5*sin(pi*(z-TOP-12)/(410-TOP-12))
        theta=z*.032
        return [(x+radius*(1+.20*cos(2*(j*tau/n-theta)))*cos(j*tau/n),
                 y+radius*(1+.20*cos(2*(j*tau/n-theta)))*sin(j*tau/n),z)
                for j in range(n)]
    flights=104
    floors=[floor(i*408./flights) for i in range(flights+1)]
    for i,(lo,hi) in enumerate(zip(floors,floors[1:])):
        curtain(panes,lo,hi,'cobalt' if i%9 else 'reef')
        if i%5==0:
            detail.band(hi,[(u,v,z+.28) for u,v,z in hi],'satin')
    shell.face(floors[-1],'porcelain')
    for index in range(8):
        pts=[]
        for i in range(321):
            z=408*i/320
            a=z*.032+index*tau/8
            r=12.1+2.35*cos(z*.036)
            if z>TOP+12:r+=4.5*sin(pi*(z-TOP-12)/(410-TOP-12))
            r=r*(1+.2*cos(2*index*tau/8))+.27
            pts.append((x+cos(a)*r,y+sin(a)*r,z))
        ribbon(detail,pts,.29 if index%2 else .48,'satin' if index%2 else
               ('blossom' if index%4==0 else 'aqua'),7)
    for z,r in ((254,42),(301,30),(407,15.8)):
        shell.hoop((x,y,z),r,10.,1.42,'porcelain',96)
        detail.hoop((x,y,z-.22),r+.077,r-.3,.32,'aqua',96)
        for j in range(12):
            a=tau*j/12
            shell.tube((x+8*cos(a),y+8*sin(a),z-8),
                       (x+(r-1)*cos(a),y+(r-1)*sin(a),z-.57),.56,'satin',6,.32)
    shell.tube((x,y,407.95),(x,y,417),5.8,'satin',24,1.56)
    detail.tube((x,y,416.95),(x,y,421),1.42,'snow',16,.38)
    # A broad base plinth and a shaded sheltered walk at ground level.
    shell.tube((x,y,-.055),(x,y,.045),22.,'porcelain',72)
    shell.hoop((x,y,5.1),21.,11.,.47,'porcelain',64)
    detail.hoop((x,y,4.84),20.6,20.34,.052,'butter',64)
    for i in range(16):
        a=tau*i/16
        shell.tube((x+18*cos(a),y+18*sin(a),.04),(x+20*cos(a),y+20*sin(a),5),
                   .24,'titanium',9,.135)


def halo(parts,lights,city,reduced,walk=None):
    """Garden in the sky. Above even the Helios traffic, below taxi cruise.
    Cables, loads and attachment points are visual architecture, not a model
    for constructing a building. All walk and landing surfaces are solid.
    """
    x,y=CENTRE
    def at(r,a,z):return (x+r*cos(a),y+r*sin(a),z)
    shell, trim = parts['Structure'],parts['Detail']
    r=RING_RADIUS
    k=RING_WIDTH/2
    z=SKY_Z
    shell.hoop((x,y,z-2.21),r+k,r-k,4.42,'porcelain',240)
    # Only these horizontal surfaces accept a Skylark. No landable tag on
    # the helix, roof obstructions, rails, cables or surrounding sculpture.
    for index in (16,76,136,196):
        a=tau*index/240
        px,py,_=at(r,a,z)
        angle=90+a*360/tau
        parts['SkyLanding'].box((px,py,z-.016),(11.6,8.2,.116),'midnight',angle)
        trim.hoop((px,py,z+.057),3.59,3.48,.023,'snow',48)
        for side in (-1,1):
            trim.box((px+side*1.06*cos(a),py+side*1.06*sin(a),z+.059),
                     (4.,.41,.024),'aqua',angle)
        trim.box((px,py,z+.059),(.42,2.1,.024),'aqua',angle)
    for dr in (k,-k):
        trim.hoop((x,y,z-1.65),r+dr+.19,r+dr-.19,1.03,'cold',240)
        trim.hoop((x,y,z-2.32),r+dr+.21,r+dr-.21,.22,'skybeam',240)
        trim.hoop((x,y,z-3.88),r+dr+.22,r+dr-.22,.19,'aqua',240)
        if walk and dr<0:
            walk.inner_rail(shell,(x,y,z+.64),r+dr+.09,r+dr-.09,1.28,'satin')
            walk.inner_rail(trim,(x,y,z+1.29),r+dr+.15,r+dr-.15,.095,'snow')
        else:
            shell.hoop((x,y,z+.64),r+dr+.09,r+dr-.09,1.28,'satin',240)
            trim.hoop((x,y,z+1.29),r+dr+.15,r+dr-.15,.095,'snow',240)
    # Six supported radial spokes carry the ring back to Clock Garden. The
    # structure begins above the highest 352 m transit corridor.
    for j in range(6):
        a=tau*j/6+.18
        shell.tube(at(8,a,z-12),at(r,a,z-2.36),2.4,'porcelain',10,1.31)
        shell.tube(at(10,a,z+20),at(r,a,z-1),.69,'satin',9,.46)
        for i in range(1,10):
            t=i/10.
            shell.tube(at(10+(r-10)*t,a,z-12+9.64*t),
                       at(10+(r-10)*t,a,z+20-21*t),.3,'titanium',6)
    # A second, lower pearl orbit is deliberately separated from the air lanes.
    shell.hoop((x,y,367.),r-12.,r-16.,1.81,'titanium',240)
    trim.hoop((x,y,366.81),r-11.91,r-12.1,.46,'lilac',240)
    for j in range(72):
        a=tau*j/72
        shell.tube(at(r-14.,a,367.5),at(r-6.,a,377.),.49,'porcelain',6,.27)
    for j in range(180):
        a=tau*j/180
        for sign in (-1,1):
            if walk and sign<0 and j in (18,19,20):
                continue
            q=r+sign*7.7
            shell.tube(at(q,a,z-.08),at(q,a,z+.89),2.12,'porcelain',10,2.47)
            trim.tube(at(q,a,z+.8),at(q,a,z+1.04),2.37,'juniper',10)
            if not reduced or j%2==0:
                crown(trim,at(q,a,z+.89),1.4+(j%3)*.26,
                      ('spring','tea','petal','spruce')[j%4],j)
        if j%3==0 and not (walk and j==18):
            shell.tube(at(r-5,a,z),at(r-5,a,z+4.7),.1,'satin',6)
            trim.tube(at(r-5,a,z+4.7),at(r-3,a,z+4.7),.11,'daylamp',6)
            lights.add(at(r-3.66,a,z+4.48),'street','skywalk','snow')
    # Keep the lift and takeoff columns open even when a hub lies near the
    # new ring. Startup refuses the pack if a subsequent site plan moves.
    for h in city['hubs']:
        for p in (h['stop'],h['berth'],h['centre']):
            d=hypot(p[0]-x,p[1]-y)
            if d<49 or abs(d-r)<k+19:
                raise ValueError('Resolve sky garden and lift clearance at '+h['id'])


def generate(city,lights,reduced,walk=None):
    parts=Parts()
    centre=Point(CENTRE)
    grounds=centre.buffer(46)
    access=LineString(ground_access()).buffer(5.6)
    harbour=next(row for row in city['roads'] if row['name']=='Far Harbour')
    if min(hypot(x-ACCESS_KNOT[0],y-ACCESS_KNOT[1]) for x,y in harbour['path'])>.005:
        raise ValueError('Reconcile the Far Harbour junction')
    footprint=grounds.union(access)
    for b in city['buildings']:
        if rect(b['at'],b['yaw'],b['depth']+3,b['width']+3).intersects(footprint):
            raise ValueError('Clock Garden would overlap '+b['id'])
    for a in city['air']:
        if LineString(a['path']).distance(centre)<63:
            raise ValueError('Reroute Clock Garden clear of '+a['name'])
    for h in city['hubs']:
        if rect(offset(h['entrance'],h['yaw'],34),h['yaw'],72,59).intersects(footprint):
            raise ValueError('Reconcile service court '+h['id'])
    spire(parts)
    guide=road(parts,lights,walk)
    halo(parts,lights,city,reduced,walk)
    return parts,guide,footprint

