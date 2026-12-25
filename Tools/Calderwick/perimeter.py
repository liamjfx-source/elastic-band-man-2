"""Weathered flood escarpment and a safe edge beyond Outer Freight Road."""
from math import sin,cos,hypot,atan2,degrees
from shapely import Polygon,orient_polygons,box,segmentize,get_parts
from forms import Parts

def edge(data):
    polygon=orient_polygons(Polygon(data['outline']))
    # Leave the complete approach open including both service paths.
    outline=polygon.exterior.difference(box(-3,-15.5,2.2,15.5))
    for i,line in enumerate(get_parts(outline)):
        if line.geom_type not in ('LineString','LinearRing'):continue
        path=list(segmentize(line,7.).coords)
        kit=Parts()
        rock=kit['Rock'];bars=kit['Structure'];light=kit['Detail']
        old=None
        for j,point in enumerate(path):
            x,y=point
            a=path[max(0,j-1)];b=path[min(j+1,len(path)-1)]
            t=atan2(b[1]-a[1],b[0]-a[0])
            dx,dy=sin(t),-cos(t)
            s=j*.077
            rim=[(x,y,-.03),(x+5*dx,y+5*dy,-1.54+.82*sin(s*5)),
                 (x+21*dx,y+21*dy,-9.+2.5*sin(s*1.4)),
                 (x+36*dx,y+36*dy,-25.+4.*cos(s)),(x+36*dx,y+36*dy,-186.)]
            if old:
                for k,col in enumerate(('pumice','ash','basalt','clinker')):
                    rock.face([old[k],old[k+1],rim[k+1],rim[k]],col)
                first,second=old[0],rim[0]
                length=hypot(x-first[0],y-first[1])
                if length>.001:
                    angle=degrees(atan2(y-first[1],x-first[0]))
                    bars.box(((x+first[0])/2,(y+first[1])/2,.555),(length+.037,.41,1.17),'ashlar',angle)
                    light.box(((x+first[0])/2,(y+first[1])/2,1.166),(length,.456,.077),'zinc',angle)
            if j%4==0:light.box((x,y,1.257),(.322,.285,.182),'amber')
            old=rim
        yield 'Floodwall_'+str(i),(1320.,0,0),kit
