"""Planar street and public-realm surfaces for the surveyed Meridian platform.

Roads are a single union before clipping into cells. Cycle bands continue
across the forecourts and the gaps left in their kerbs. No overlapping roads.
"""
from math import hypot, atan2, degrees, sin, cos, pi
from random import Random
import math

from shapely import (LineString, Point, Polygon, STRtree, box, unary_union,
                     constrained_delaunay_triangles, intersection, orient_polygons,
                     get_parts, segmentize, make_valid)
from shapely.ops import substring
from forms import Mesh,Parts,ring,circle
from plan import frame,offset,rect,SEED

CELL=240

def polygons(geom):
    if geom.is_empty: return
    if geom.geom_type=='Polygon':
        if geom.area>.0001: yield geom
    elif hasattr(geom,'geoms'):
        for part in geom.geoms: yield from polygons(part)

def floor_patch(mesh,g,z,pigment):
    for poly in polygons(g):
        for tri in get_parts(constrained_delaunay_triangles(poly)):
            pts=list(tri.exterior.coords)[:3]
            a,b,c=pts
            if (b[0]-a[0])*(c[1]-a[1])<(b[1]-a[1])*(c[0]-a[0]):pts.reverse()
            mesh.face([(x,y,z) for x,y in pts],pigment)

def edging(mesh,g,low,high,colour):
    for p in polygons(orient_polygons(g)):
        for loop in (p.exterior,*p.interiors):
            pts=list(loop.coords)[:-1]
            mesh.band(ring(pts,low),ring(pts,high),colour)

def rule_bank(city):
    tracks=[LineString(r['path']) for r in city['roads']]
    # Shared widths are measured from each centreline in metres.
    def strip(extra):
        return unary_union([way.buffer(r['half']+extra,quad_segs=4,cap_style='flat' if i==0 else 'round')
                            for i,(r,way) in enumerate(zip(city['roads'],tracks))])
    road=strip(0)
    separator=strip(.55)
    cycles=strip(2.65)
    walks=strip(5.85)
    courts=[]
    crossings=[]
    ramps=[]
    foot=[]
    signs=[]
    stripes=[]
    for h in city['hubs']:
        p,a=h['entrance'],h['yaw']
        courts.append(rect(offset(p,a,33),a,64,49))
        walkway=rect(offset(p,a,20),a,25,22)
        ramps.append(walkway)
        for sign in (-1,1):
            cross=offset(p,a,0,sign*15.2)
            crossings.append(rect(cross,a,22,4.6))
            ramps.append(rect(cross,a,22,5))
            for k in range(-4,5):
                if k: stripes.append(rect(offset(cross,a,k*.8),a,.42,3.45))
        signs.append((p,a))
    # These strips lead through a real door or across a retained portico.
    for b in city['buildings']:
        foot.append(LineString([b['kerb'],b['door']]).buffer(1.55,quad_segs=2))
    forecourt=unary_union(courts)
    crosswalk=unary_union(crossings)
    dropped=unary_union(ramps)
    paved=unary_union(foot)
    boundary=Polygon(city['outline'])
    green=unary_union([Polygon(p['outline']) for p in city['parks']])
    curb=separator.difference(road)
    bike=cycles.difference(separator)
    sidewalk=walks.difference(cycles)
    street=walks.union(forecourt).union(paved)
    gardens=green.difference(street)
    # A shoulder and a planting reserve keep structures off the asphalt.
    areas=[
        ('Road',road,0,'asphalt'),
        ('Paving',curb.intersection(dropped),0,'kerb'),
        ('Paving',curb.difference(dropped),.085,'kerb'),
        ('Cycle',bike,.012,'cycle'),
        ('Paving',sidewalk.difference(dropped),.085,'path'),
        ('Paving',sidewalk.intersection(dropped),.012,'path'),
        ('Road',forecourt.difference(walks),0,'pave'),
        ('Paving',paved.difference(walks.union(forecourt)),.042,'stone'),
        ('Ground',boundary.difference(street.union(green)),-.03,'peat'),
        ('Ground',gardens,-.03,'fern'),
        ('Lines',unary_union(stripes).intersection(road),.021,'paint'),
    ]
    # Dashes stop before another carriageway so there are no lane markings
    # through junctions, zebra crossings or turning heads.
    dashes=[];edges=[];cycle_marks=[];posts=[]
    for i,(way,r) in enumerate(zip(tracks,city['roads'])):
        other=unary_union([g.buffer(city['roads'][j]['half']+3.4,quad_segs=2)
                           for j,g in enumerate(tracks) if j!=i])
        clear=other.union(crosswalk).union(forecourt)
        stripes=[substring(way,s,min(s+3,way.length)).buffer(.075,cap_style='flat')
                 for s in range(2,int(way.length)-2,8)]
        dashes.append(unary_union(stripes).difference(clear))
        for side in (-1,1):
            edge=way.offset_curve(side*(r['half']-.19),quad_segs=3)
            edges.append(edge.buffer(.064,cap_style='flat').difference(clear))
            # Directional chevrons face along the left lane of each route.
            for s in range(35,int(way.length)-20,74):
                p,yaw=frame(way,s,side)
                q=offset(p,yaw,r['half']+1.55)
                if clear.distance(Point(q))<7: continue
                cycle_marks.append(Polygon([offset(q,yaw,a,b) for a,b in
                    ((0,.81),(-.39,-.22),(0,.0),(.39,-.22))]))
            for s in range(22+(13 if side>0 else 0),int(way.length)-20,48):
                p,yaw=frame(way,s,side)
                q=offset(p,yaw,r['half']+3.18)
                if clear.distance(Point(q))<10 or paved.distance(Point(q))<1:continue
                posts.append((q,yaw))
    areas.extend([('Lines',unary_union(dashes+edges).intersection(road),.019,'paint'),
                  ('Lines',unary_union(cycle_marks).intersection(bike),.028,'paint')])
    return boundary,areas,posts,gardens,street

def street_lamp(m,at,yaw):
    x,y=at
    k=max(0,min(1,(x-100)/1550))
    h=4.3+2.3*k
    pos=lambda dx,dz:(*offset(at,yaw,dx),dz)
    m.tube(pos(0,.075),pos(0,.44),.126,'graphite',8,.104)
    m.tube(pos(0,.405),pos(0,h-.4),.092,'joint',8,.056)
    m.tube(pos(0,h-.4),pos(-.452,h),.059,'rim',8)
    m.box(pos(-.783,h),(.96,.32,.095),'graphite',yaw)
    m.box(pos(-.84,h-.053),(.80,.268,.027),'lamp' if k<.43 else 'ice',yaw)
    if k>.28:
        m.box(pos(-.74,h+.088),(1.15,.56,.048),'sapphire',yaw)
    if k>.64:
        m.tube(pos(0,1.65),pos(0,h-.57),.094,'ice',8,.07)

def landscape(m,x,y,size,j):
    # Original wind-pruned trees with multiple branching crowns.
    trunk=.085*size
    m.tube((x,y,-.08),(x,y,.56*size),trunk*.46,'charbrick',7,trunk*.24)
    for i in range(3):
        a=j+i*2.094
        u=x+cos(a)*size*.15; v=y+sin(a)*size*.15
        top=size*(1.-.095*i)
        m.tube((x,y,.32*size),(u,v,top*.8),.024*size,'charbrick',6,.01*size)
        outline=circle(.239*size,.202*size,7)
        m.loft([ring(outline,top*.51,u,v,.36),ring(outline,top*.68,u,v),
                ring(outline,top*.87,u,v,.85),ring(outline,top,u,v,.19)],
               ('cedar','fern','sage','orchard')[(i+j)%4])

def city_cells(data,preview=False):
    scale=480 if preview else CELL
    land,areas,posts,gardens,street=rule_bank(data)
    # Split each road material spatially once. A cell boundary never creates
    # an extra upstand across the carriageway.
    banks=[]
    for label,g,z,colour in areas:
        sections=list(polygons(g))
        banks.append((label,sections,STRtree(sections),z,colour))
    trees=[]
    rng=Random(SEED+9)
    plots=[rect(b['at'],b['yaw'],b['depth']+5,b['width']+5) for b in data['buildings']]
    keep=unary_union(plots).union(street.buffer(3)).union(
        unary_union([rect(offset(h['entrance'],h['yaw'],34),h['yaw'],74,57) for h in data['hubs']]))
    canplant=land.buffer(-5).difference(keep)
    from shapely import prepare
    prepare(canplant);prepare(gardens)
    for x in range(15,2640,27):
        for y in range(-1020,1040,27):
            u,v=x+rng.uniform(-8,8),y+rng.uniform(-8,8)
            p=Point(u,v)
            if not canplant.contains(p):continue
            if gardens.contains(p) or rng.random()<.31:
                trees.append((u,v,rng.uniform(4.25,10.8),rng.randrange(9)))
    for i in range(math.ceil(2640/scale)):
        for j in range(-math.ceil(1040/scale),math.ceil(1040/scale)):
            left,bottom=i*scale,j*scale
            clip=box(left,bottom,left+scale,bottom+scale)
            if not clip.intersects(land):continue
            origin=(left+scale/2,bottom+scale/2,0)
            parts=Parts()
            for label,shapes,index,z,colour in banks:
                for k in index.query(clip):
                    area=intersection(clip,shapes[k],grid_size=.001)
                    floor_patch(parts[label],area,z,colour)
                    if label in ('Paving','Cycle') and z>.02:
                        # Real kerb ends, no walls on artificial cell cuts.
                        sides=shapes[k].boundary.intersection(clip)
                        for line in get_parts(sides):
                            if line.geom_type not in ('LineString','LinearRing'):continue
                            coords=list(line.coords)
                            parts[label].band(ring(coords,-.035),ring(coords,z),'kerb',False)
            for pos,yaw in posts:
                if left<=pos[0]<left+scale and bottom<=pos[1]<bottom+scale:
                    street_lamp(parts['Detail'],pos,yaw)
            if preview:
                # Keep the same collision topology and marked surface types.
                parts['Paving'].paste(parts.pop('Cycle',Mesh()))
                parts['Lines'].paste(parts.pop('Detail',Mesh()))
            else:
                for x,y,h,k in trees:
                    if left<=x<left+scale and bottom<=y<bottom+scale:landscape(parts['Garden'],x,y,h,k)
            yield f'Public_{i:02}_{j+5:02}',origin,parts

def approach_rows(data):
    # The measured spine starts at the existing carriageway edge, 3.40 m
    # from the published centre, and ends at city X=0. The private survey
    # can replace the intermediate points while retaining common endpoints.
    axis=LineString(data['approach'])
    pts=list(substring(axis,3.4,axis.length).coords)
    rows=[]
    for i,(x,y) in enumerate(pts):
        a=pts[max(0,i-1)];b=pts[min(i+1,len(pts)-1)]
        dx,dy=b[0]-a[0],b[1]-a[1]
        if i==len(pts)-1:dx,dy=1.,0.
        angle=degrees(atan2(dy,dx))
        rows.append(dict(at=[x,y],heading=angle))
    return rows

def approach(data,site):
    """A measured profile is mandatory, including the two outer terrain toes.

    Each row carries the reviewed finished road Z in metres, in the local
    frame, and the actual outer verge heights. The old road is never lowered.
    """
    base=approach_rows(data)
    profile=site['approach']
    if len(profile)!=len(base) or len(profile)<10:raise ValueError('Incomplete approach survey')
    layers=Parts()
    way=layers['Road']
    sections=[]
    stops=[]
    former=None
    for i,(plan,row) in enumerate(zip(base,profile)):
        t=i/(len(base)-1)
        p=row['at']
        yaw=row['heading']
        if i in (0,len(base)-1) and hypot(p[0]-plan['at'][0],p[1]-plan['at'][1])>.02:
            raise ValueError('Revise the road study and candidate survey together')
        z=row['road_z']
        if i==len(base)-1 and (abs(z)>.005 or abs(yaw)>.05):
            raise ValueError('Last cross-section must meet the platform')
        if former:
            gap=hypot(p[0]-former[0],p[1]-former[1])
            if gap<.25 or gap>12 or abs(z-former[2])>.065*gap:
                raise ValueError('Approach profile requires a smooth engineer-reviewed grade')
        former=(*p,z)
        half=3.4+.3*t
        # At the old turn keep the mouth compact. The two verges widen once
        # the connection clears the existing through carriageway.
        taper=max(.06,min(1.,i/4))
        ds=[half,half+.55*taper,half+2.65*taper,half+5.85*taper,half+9.6*taper]
        offsets=[-a for a in ds[::-1]]+ds
        lifts=[row['left_z']-z,.06,.012,.012,0,0,.012,.012,.06,row['right_z']-z]
        if i==0:lifts=[0]*10
        sections.append([(*offset(p,yaw,0,v),z+h) for v,h in zip(offsets,lifts)])
        if 7<i<len(base)-6 and i%9==0:
            stops.append((p,yaw,z,t,half))
    for i,(a,b) in enumerate(zip(sections,sections[1:])):
        for j,(key,col) in enumerate([('Ground','peat'),('Paving','stone'),('Cycle','cycle'),
            ('Paving','kerb'),('Road','asphalt'),('Paving','kerb'),('Cycle','cycle'),
            ('Paving','stone'),('Ground','peat')]):
            layers[key].face([a[j],b[j],b[j+1],a[j+1]],col)
        # World-conforming interrupted white line.
        def point(row,f):
            return tuple(v*(1-f)+w*f for v,w in zip(row[4],row[5]))
        if i>0:
            l,r=point(a,.49),point(a,.51)
            t,u=point(b,.49),point(b,.51)
            halfway=lambda m,n:tuple((v+w)/2 for v,w in zip(m,n))
            layers['Lines'].face([(x,y,z+.022) for x,y,z in (l,halfway(l,t),halfway(r,u),r)],'paint')
    for p,yaw,z,t,half in stops:
        # Familiar steel uprights give way to thin solar roofs, then the
        # induction and glass details seen at Relay Works.
        m=Mesh()
        for side in (-1,1):
            for x in (-1.8,1.8):
                m.box((x,side*.11,1.36),(.115,.11,2.72),'joint')
        m.box((0,0,2.748),(4.52,1.54,.15),'roof' if t<.33 else 'alloy')
        m.box((0,-.4,2.66),(3.92,.14,.036),'lamp' if t<.62 else 'ice')
        m.box((0,-.51,.47),(3.5,.48,.1),'timber')
        for x in (-1.35,1.35): m.box((x,-.51,.23),(.105,.39,.46),'graphite')
        if t>.33:
            for x in (-1.08,1.08):m.box((x,0,2.85),(2.03,1.26,.055),'sapphire')
        if t>.62:
            m.slab((1.22,-.19,1.62),(.68,.095,1.06),.04,'carbon')
            m.box((1.22,-.25,1.64),(.54,.021,.84),'ice')
        # Feet sit on the paved side of the lay-by. Leave the cycleway clear.
        q=offset(p,yaw,0,half+4.85)
        layers['Structure'].paste(m,(*q,z+.056),yaw)
    return layers
