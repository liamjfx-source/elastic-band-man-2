"""Build an in-town delivery guide from the exact graded road centrelines.

No smoothing across plots. Intersections are noded at grade before routing.
Each row stores X,Y in metres then one downhill next-hop per service court.
"""
from collections import defaultdict
from heapq import heappush, heappop
import json
from math import dist
from pathlib import Path
from shapely import LineString, unary_union, get_parts, segmentize

DIRECTORY=Path(__file__).resolve().parents[2]/'Art'/'Meridian'

def guidance(city):
    # A node every eight metres allows the player to pick the route back up
    # even after turning into a different street. Retain every junction.
    spine=unary_union([LineString(s['path']) for s in city['roads']],grid_size=.01)
    graph=defaultdict(dict)
    for edge in get_parts(spine):
        coords=[(round(x,2),round(y,2)) for x,y in segmentize(edge,8).coords]
        for a,b in zip(coords,coords[1:]):
            if a==b:continue
            graph[a][b]=graph[b][a]=dist(a,b)
    vertices=sorted(graph)
    index={key:i for i,key in enumerate(vertices)}
    anchors=[min(vertices,key=lambda v:dist(v,h['entrance'])) for h in city['hubs']]
    tables=[]
    legs=[]
    for i,target in enumerate(anchors):
        onward={target:target}
        remaining={target:0}
        queue=[(0,target)]
        while queue:
            cost,here=heappop(queue)
            if cost>remaining[here]:continue
            for node,step in sorted(graph[here].items()):
                total=cost+step
                if node not in remaining or total<remaining[node]:
                    remaining[node]=total
                    onward[node]=here
                    heappush(queue,(total,node))
        if any(a not in remaining for a in anchors):
            raise ValueError('Disconnected service street at '+city['hubs'][i]['id'])
        tables.append([index[onward[node]] if node in onward else -1 for node in vertices])
        # A street leg begins and ends inside a real 18 m service entrance.
        legs.append(dict(start=city['hubs'][i-1]['id'],end=city['hubs'][i]['id'],
                         street_metres=round(remaining[anchors[i-1]],2)))
    # A final next-hop equal to the current index identifies a hub mouth.
    return dict(schema=1,order=[h['id'] for h in city['hubs']],legs=legs[1:]+legs[:1],
                nodes=[[x,y]+[row[k] for row in tables] for k,(x,y) in enumerate(vertices)])

if __name__=='__main__':
    city=json.loads((DIRECTORY/'Meridian.json').read_text(encoding='utf8'))
    guide=guidance(city)
    (DIRECTORY/'StreetGuide.json').write_text(json.dumps(guide,separators=(',',':'))+'\n',encoding='utf8')
    print(len(guide['nodes']),'junction and lane samples,',guide['legs'])
