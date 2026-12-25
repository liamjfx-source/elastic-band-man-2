"""Street unions, shoulders, civic paving and the independent walking lane.
Road surfaces adapt the project-owned Shapely method from #101 (4eee09c)."""
from math import hypot, atan2, degrees, sin, cos, pi
from random import Random
import math

from shapely import (LineString, Point, Polygon, STRtree, box, unary_union,
                     constrained_delaunay_triangles, intersection, orient_polygons,
                     get_parts, segmentize, make_valid)
from shapely.ops import substring
from forms import Mesh,Parts,ring,circle
from plan import frame,offset,rect,SEED
from wards import CONE
from fixtures import bench,fixture
from forms import crest,debris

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
        courts.append(rect(offset(p,a,37),a,72,h['width']-2))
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
    basins=unary_union([Polygon(p['outline']) for p in city['basins']]).difference(street.buffer(1.1))
    gardens=green.difference(street.union(basins))
    bank=basins.difference(basins.buffer(-1.88))
    water=basins.buffer(-1.88)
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
        ('Ground',boundary.difference(street.union(green).union(basins)),-.03,'peat'),
        ('Ground',gardens,-.03,'fern'),
        ('Paving',bank,.062,'stone'),('Water',water,-.18,'water'),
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

def street_lamp(m,at,yaw,lights):
    x,y=at
    k=max(0,min(1,(x-100)/1550))
    h=4.3+2.3*k
    pos=lambda dx,dz:(*offset(at,yaw,dx),dz)
    m.tube(pos(0,.075),pos(0,.44),.126,'rail',8,.104)
    m.tube(pos(0,.405),pos(0,h-.4),.092,'joint',8,.056)
    m.tube(pos(0,h-.4),pos(-.452,h),.059,'zinc',8)
    m.box(pos(-.783,h),(.96,.32,.095),'rail',yaw)
    m.box(pos(-.84,h-.053),(.80,.268,.027),'lamp' if k<.43 else 'office',yaw)
    # The day/night owner already limits active local lights near the camera.
    # Concentrate real light on the gateway avenue, with a sparser spread
    # among minor roads. The visible luminaire remains in compact profiles.
    if (x<525. and abs(y)<88.) or int(x+y)%7==0:
        lights.append(['street.column.'+str(len(lights)),pos(-.84,h-.164),
                       3070 if k<.43 else 4620,4200 if k<.43 else 5400,1210])
    # Surveillance grows more conspicuous towards the two ministries.
    if k>.29 and int(x+y)%3==0:
        m.box(pos(-.187,3.22),(.461,.178,.133),'rail',yaw)
        m.box(pos(-.419,3.151),(.38,.211,.192),'bone',yaw)
        m.box(pos(-.628,3.15),(.052,.15,.123),'alarm',yaw)

def landscape(m,x,y,size,j):
    # Original wind-pruned trees with multiple branching crowns.
    trunk=.085*size
    m.tube((x,y,-.08),(x,y,.56*size),trunk*.46,'walnut',7,trunk*.24)
    for i in range(3):
        a=j+i*2.094
        u=x+cos(a)*size*.15; v=y+sin(a)*size*.15
        top=size*(1.-.095*i)
        m.tube((x,y,.32*size),(u,v,top*.8),.024*size,'walnut',6,.01*size)
        outline=circle(.239*size,.202*size,7)
        m.loft([ring(outline,top*.51,u,v,.36),ring(outline,top*.68,u,v),
                ring(outline,top*.87,u,v,.85),ring(outline,top,u,v,.19)],
               ('cedar','fern','sage','orchard')[(i+j)%4])

def platform(data,base):
    # A structural underside stays above every underground chamber. The
    # service lifts are short verified transfers, never free-fall shafts.
    land=Polygon(data['outline'])
    shell=Parts()
    bottom=Mesh()
    floor_patch(bottom,land,base,'ashlar')
    bottom.faces=[(a,c,b) for a,b,c in bottom.faces]
    shell['Ground'].paste(bottom)
    # The actual cliff is supplied by perimeter.edge. This skirt joins
    # street level to the bearing slab, with an opening to the new road.
    for line in get_parts(orient_polygons(land).exterior.difference(box(-.02,-13.30,.02,13.30))):
        if line.geom_type not in ('LineString','LinearRing'):continue
        pts=list(line.coords)
        shell['Ground'].band(ring(pts,base),ring(pts,-.03),'ashlar',False)
    yield 'CalderwickBase',(1320.,0.,base),shell

def city_cells(data,preview,lights,stops):
    scale=480 if preview else CELL
    land,areas,posts,gardens,street=rule_bank(data)
    posts=[(p,a) for p,a in posts if all(hypot(p[0]-q['at'][0],p[1]-q['at'][1])>6. for q in stops)]
    # Split each road material spatially once. A cell boundary never creates
    # an extra upstand across the carriageway.
    banks=[]
    for label,g,z,colour in areas:
        sections=list(polygons(g))
        banks.append((label,sections,STRtree(sections),z,colour))
    trees=[]
    rng=Random(SEED+9)
    plots=[rect(b['at'],b['yaw'],b['depth']+5,b['width']+5) for b in data['buildings']]
    volcano=Point(*CONE[:2]).buffer(CONE[2]+6)
    water=unary_union([Polygon(p['outline']) for p in data['basins']])
    keep=unary_union(plots).union(street.buffer(3)).union(water).union(volcano).union(
        unary_union([rect(offset(h['entrance'],h['yaw'],34),h['yaw'],79,h['width']+4) for h in data['hubs']]))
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
                            parts[label].band(ring(coords,-.219),ring(coords,z),'kerb',False)
            for pos,yaw in posts:
                if left<=pos[0]<left+scale and bottom<=pos[1]<bottom+scale:
                    street_lamp(parts['Detail'],pos,yaw,lights)
            if preview:
                # Keep the same collision topology and marked surface types.
                parts['Paving'].paste(parts.pop('Cycle',Mesh()))
                parts['Lines'].paste(parts.pop('Detail',Mesh()))
            else:
                for x,y,h,k in trees:
                    if left<=x<left+scale and bottom<=y<bottom+scale:landscape(parts['Garden'],x,y,h,k)
            yield f'Public_{i:02}_{j+5:02}',origin,parts

def approach_rows(data):
    # Continue the tip of #37, with no missing length or overlapping bend.
    axis=LineString(data['approach'])
    pts=list(axis.coords)
    rows=[]
    for i,(x,y) in enumerate(pts):
        a=pts[max(0,i-1)];b=pts[min(i+1,len(pts)-1)]
        dx,dy=b[0]-a[0],b[1]-a[1]
        if i in (0,len(pts)-1):dx,dy=1.,0.
        angle=degrees(atan2(dy,dx))
        rows.append(dict(at=[x,y],heading=angle))
    return rows

def approach(data,site,lights):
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
        half=4.25-.55*t
        # The original asphalt ends at ±4.25 m. Begin with the actual
        # shoulder on #37 and widen to a protected path and cycle track.
        taper=min(1.,i/5)
        ds=[half+old+(new-old)*taper for old,new in
            zip((0,.625,1.25,2.55,3.75),(0,.55,2.65,5.85,9.6))]
        offsets=[-a for a in ds[::-1]]+ds
        lifts=[row['left_z']-z,.06,.012,.012,0,0,.012,.012,.06,row['right_z']-z]
        if i==0:
            lifts=[v-z for j,v in enumerate(row['seam_z']) if j!=5]
        if i==len(base)-1:
            lifts=[-.03,.085,.012,.085,0,0,.085,.012,.085,-.03]
        sections.append([(*offset(p,yaw,0,v),z+h) for v,h in zip(offsets,lifts)])
        if 7<i<len(base)-6 and i%11==0:
            stops.append((p,yaw,z,t,half))
    # Use one surveyed or explicitly engineered bearing level along the
    # entire run. Close the underside and starting face. At the other end
    # it meets the underside of the district and leaves no cross-wall.
    base_z=site['support_base_m']
    low=lambda pt:(pt[0],pt[1],base_z)
    for a,b in zip(sections[0],sections[0][1:]):
        layers['Ground'].face([a,b,low(b),low(a)],'ashlar')
    for i,(a,b) in enumerate(zip(sections,sections[1:])):
        layers['Ground'].face([low(a[0]),low(a[-1]),low(b[-1]),low(b[0])],'ashlar')
        for j,(key,col) in enumerate([('Ground','peat'),('Paving','stone'),('Cycle','cycle'),
            ('Paving','kerb'),('Road','asphalt'),('Paving','kerb'),('Cycle','cycle'),
            ('Paving','stone'),('Ground','peat')]):
            if j==4:
                centre_a=(*base[i]['at'],profile[i]['road_z'])
                centre_b=(*base[i+1]['at'],profile[i+1]['road_z'])
                layers[key].face([a[j],b[j],centre_b,centre_a],col)
                layers[key].face([centre_a,centre_b,b[j+1],a[j+1]],col)
            else:layers[key].face([a[j],b[j],b[j+1],a[j+1]],col)
        # Both sides have a retaining wall and a continuous handrail, even
        # where the surveyed approach leaves the old landscape completely.
        for j in (0,9):
            p,q=a[j],b[j]
            panel=[p,q,low(q),low(p)]
            layers['Ground'].face(panel if j else panel[::-1],'ashlar')
            inner=1 if j==0 else 8
            l,r=a[inner],b[inner]
            if i>1:
                layers['Structure'].tube(l,(*l[:2],l[2]+1.12),.068,'joint',6)
                layers['Structure'].tube((*l[:2],l[2]+1.12),(*r[:2],r[2]+1.12),.082,'steel',6)
        # World-conforming interrupted white line.
        def point(row,index,edge):
            centre=(*base[index]['at'],profile[index]['road_z'])
            return tuple(v*.98+w*.02 for v,w in zip(centre,row[edge]))
        if i>0:
            l,r=point(a,i,4),point(a,i,5)
            t,u=point(b,i+1,4),point(b,i+1,5)
            halfway=lambda m,n:tuple((v+w)/2 for v,w in zip(m,n))
            layers['Lines'].face([(x,y,z+.022) for x,y,z in (l,halfway(l,t),halfway(r,u),r)],'paint')

    # A continuous lit escape path. The original lane and capsule-height
    # sightlines stay clear, including under the new checkpoint equipment.
    for i,(p,a,z,t,half) in enumerate(stops):
        for side in (-1,1):
            pt=offset(p,a,0,side*(half+3.09))
            pole=Mesh()
            pole.tube((0,0,0),(0,0,5.3),.101,'rail',9,.067)
            pole.box((0,-side*.59,5.33),(.482,1.43,.17),'lead')
            pole.box((0,-side*.74,5.22),(.355,.988,.088),'lamp')
            if t>.52:
                pole.box((0,0,3.11),(.34,.23,.463),'bone')
                pole.box((-.185,0,3.11),(.073,.159,.244),'alarm')
            layers['Structure'].paste(pole,(*pt,z+.018),a)
            if side==(-1 if i%2 else 1):
                lights.append(['street.boulevard.'+str(i),[*offset(pt,a,0,-side*.74),z+5.115],3560,4900,1160])
    return layers

def entrance(data):
    kit=Parts();m=kit['Structure'];d=kit['Detail']
    # Outer road and pavements stay open to normal traffic. Two elevated
    # inspection beams stand on the kerb, leaving cycle space beside them.
    for x in (38.,63.):
        for side in (-1,1):
            m.box((x,side*4.024,3.612),(.654,.38,7.134),'iron')
            d.box((x-.357,side*4.024,2.221),(.077,.277,3.743),'amber')
        m.box((x,0,7.18),(.91,8.455,.684),'rail')
        for side in (-1,1):
            fixture(d,x,side*1.984,6.828,2.81,'office',90)
            d.box((x-.67,side*2.89,6.751),(.623,.563,.5),'bone')
            d.box((x-1.019,side*2.89,6.714),(.151,.466,.342),'alarm')
    # Inward-facing city seal above the original left-driving approach.
    m.box((37.944,0,9.41),(.636,4.411,4.397),'dried')
    crest(d,37.57,0,9.43,1.641)
    for side in (-1,1):
        p=Parts()
        for i in range(6):
            p['Structure'].box((.75*i,0,.52),(.59,.86,1.04),'stone')
            p['Detail'].box((.75*i,0,1.067),(.606,.89,.066),'lamp')
        place_gate=(74.,side*11.582,-.03)
        for k,v in p.items():kit[k].paste(v,place_gate)
    yield 'Boundary',(55,0,0),kit

def squares(data,manifest):
    # The approach axis and both the lift routes remain open through each square.
    for h in data['hubs']:
        kit=Parts();q=Parts();m=q['Structure'];d=q['Detail']
        for side in (-1,1):
            bench(m,-27,side*8.8,0,3.984,'teak')
            for j in range(4):
                x=-27.4+j*1.638
                m.tube((x,side*20.21,0),(x,side*20.21,.86),.119,'iron',7)
                d.tube((x,side*20.21,.81),(x,side*20.21,.913),.126,'lamp',7)
            # Geometric lamp standards and fingerpost above the seated head line.
            m.tube((-31.,side*10.3,0),(-31.,side*10.3,4.63),.102,'green',8,.071)
            d.tube((-31.,side*10.3,4.56),(-31.,side*10.3,5.),.25,'lamp',8,.337)
            d.tube((-31.,side*10.3,4.98),(-31.,side*10.3,5.212),.414,'iron',8,.057)
        # Local press display. The upper status strip is driven by the
        # live surveillance network so every civic square reports the leak.
        m.box((-29.,5.32,.115),(.924,3.094,.23),'ashlar')
        for y in (4.24,6.4):
            m.tube((-29.,y,.216),(-29.,y,3.52),.082,'steel',8)
        m.box((-29.,5.32,2.152),(.374,2.71,2.705),'rail')
        d.box((-29.196,5.32,2.103),(.041,2.56,2.461),'soot')
        d.box((-29.229,5.32,2.13),(.035,2.267,1.103),'linen')
        for col in (0,1,2):
            for line in range(7):
                d.box((-29.25,4.577+.741*col,2.551-line*.142),
                      (.014,.516+.12*((col+line)%2),.054),'lead')
        d.box((-29.24,5.32,3.186),(.041,2.234,.117),'tile')
        d.box((-29.327,5.32,3.548),(.927,2.923,.138),'green')
        fixture(d,-29.52,5.32,3.471,2.264,'lamp',90)
        at=lambda x,y,z:[*offset(h['centre'],h['yaw'],x,y),z]
        manifest['labels'].append(['EVENING  PRESS',at(-29.254,5.32,2.908),h['yaw']+180,.213])
        manifest['service']['boards'].append(dict(at=at(-29.285,5.32,3.188),yaw=h['yaw']))
        for side in (-1,1):
            manifest['lights'].append(['street.plaza.'+h['id']+str(side),
                  at(-31.,side*10.3,4.602),3020,3820,975])
        if h['id']=='clock':
            # Stone stepped fountain in the left half of the municipal square.
            for z,r,top,col in [(0,4.02,.29,'stone'),(.29,3.768,.58,'cream'),(.57,3.45,.62,'water'),
                                 (.62,1.88,1.218,'ashlar'),(1.218,.79,4.08,'bronze')]:
                m.tube((-27.,-15.,z),(-27.,-15.,top),r,col,28)
            d.hoop((-27,-15,.611),3.768,3.38,.262,'stone',40)
            d.tube((-27,-15,4.046),(-27,-15,5.55),.422,'brass',8,.12)
        elif h['id']=='trams':
            # Sheltered street queue at the station.
            for j in (-1,1):
                m.box((-25.4,-14.+j*2.5,1.661),(.149,.16,3.323),'green')
            m.box((-25.395,-14.,3.351),(2.785,6.19,.143),'green')
            fixture(d,-25.51,-14.,3.266,3.74,'lamp',90)
        origin=(*h['centre'],0.)
        for material,shape in q.items():kit[material].paste(shape,origin,h['yaw'])
        yield 'Square_'+h['id'],origin,kit
