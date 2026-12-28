"""Convert the local ODbL extract to named, centimetre-accurate Unreal plan guides.

Horizontal coordinates only. No rail gradients or cable heights are implied.
The underlying data are rounded to centimetres by the extraction stage.
"""
import argparse
from collections import Counter
import json
from math import dist
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT/'Art'/'Alpine'/'Data'
SOURCE = DATA/'routes_osm.json'
GUIDES = DATA/'route_guides.json'
CENTRE = (2624080.,1094420.)
TYPES = {'gondola','mixed_lift','cable_car','chair_lift','t-bar','magic_carpet','platter','funicular'}
SERVICES = {12267970:'Gornergrat Bahn',14616807:'Glacier Express · local alignment'}
STATIONS = {664632080:"Zermatt GGB", 207858194:"Riffelalp", 964378108:"Riffelberg",
            964585792:"Rotenboden", 841046956:"Gornergrat"}
NOTICE = "© OpenStreetMap contributors, ODbL 1.0 | https://www.openstreetmap.org/copyright"


def export_source(extract, destination=SOURCE):
    source=json.loads(extract.read_bytes())
    # No town buildings in this release. Source relations reference retained
    # way/node IDs. Exclude local names and highway metadata from context.
    source['context']=[]
    source['relations']=[r for r in source['relations'] if r[0] in SERVICES]
    source['licence']=NOTICE
    write(destination,source)


def write(file, data):
    file.parent.mkdir(parents=True,exist_ok=True)
    file.write_text(json.dumps(data,ensure_ascii=False,separators=(',',':'),allow_nan=False)+'\n',encoding='utf8')


def xy(pt):
    x, y = round(100*(pt[0]-CENTRE[0])),round(100*(CENTRE[1]-pt[1]))
    if max(abs(x),abs(y))>1008000:
        raise ValueError(f"Guide outside the Landscape {pt}")
    return [x,y]


def distance(points):
    return sum(dist(a,b) for a,b in zip(points,points[1:]))


def retired(t):
    label = (t.get('name','')+' '+t.get('piste:name','')).casefold()
    return "stillgelegt" in label or t.get('railway')=='proposed'


def usable(t):
    return t.get("aerialway") in TYPES and not retired(t)


def compact(pts):
    result=[]
    for p in pts:
        point=xy(p)
        if not result or point!=result[-1]:
            result.append(point)
    if len(result)<2:
        raise ValueError("Degenerate route")
    return result


def rail(ways, links, start):
    chunks=[ways[w][1] for kind,w,role in links if kind=='w' and not role]
    first=chunks[0]
    out=list(first if dist(first[0],start)<dist(first[-1],start) else first[::-1])
    for part in chunks[1:]:
        if out[-1]==part[-1]: part=part[::-1]
        if out[-1]!=part[0]:
            raise ValueError("Railway relation has a gap. Never invent a straight chord.")
        out.extend(part[1:])
    return compact(out)


def nearest_on_line(p,points):
    best=None
    d=0.
    for a,b in zip(points,points[1:]):
        ab=[b[0]-a[0],b[1]-a[1]]
        length=dist(a,b)
        t=min(1.,max(0.,sum((p[k]-a[k])*ab[k] for k in range(2))/(length*length)))
        v=[round(a[k]+ab[k]*t) for k in range(2)]
        candidate=(dist(v,p),round(d+t*length),v)
        if best is None or candidate<best: best=candidate
        d+=length
    return best


def build(data):
    if data["crs"]!="EPSG:2056":
        raise ValueError("Expected LV95")
    ways={i:(t,pts) for i,t,pts in data['lines']}
    nodes={i:(t,p) for i,t,p in data['points']}
    records=[]
    stops=[]
    for i,t,members in data["relations"]:
        if i not in SERVICES:continue
        start=nodes[next(w for kind,w,role in members if kind=='n' and role=='stop')][1]
        pts=rail(ways,members,start)
        rec=dict(id=f'r{i}',kind="rack" if i==12267970 else "valley",name=SERVICES[i],
                 ref=t['ref'],xy_cm=pts,plan_length_m=round(distance(pts)*.01,2),
                 source_ways=[w for kind,w,role in members if kind=='w' and not role])
        records.append(rec)
        if i==12267970:
            marks=[(label,[(min(v)+max(v))/2. for v in zip(*ways[w][1])])
                   for w,label in STATIONS.items()]
            marks.insert(1,next((t['name'],p) for t,p in nodes.values() if t.get('name')=='Findelbach'))
            for label,point in marks:
                separation,chainage,projected=nearest_on_line(xy(point),pts)
                if separation>6500: raise ValueError("Check platform reference "+label)
                stops.append(dict(station=label,xy_cm=projected,chainage_m=round(chainage/100,2),
                                  offset_to_source_m=round(separation/100.,2)))
            if any(a['chainage_m']>=b['chainage_m'] for a,b in zip(stops,stops[1:])):
                raise ValueError("Station order")
    if len(records)!=2 or len(stops)!=6:
        raise ValueError("Missing train or stop")
    for i,(t,points) in ways.items():
        if retired(t):continue
        if usable(t): kind=t['aerialway']
        elif t.get('piste:type') in ('downhill','connection'): kind=t['piste:type']
        elif t.get('railway')=='tram': kind='tram'
        elif t.get('railway')=='funicular': kind='funicular'
        else:continue
        pts=compact(points)
        records.append(dict(id=f'w{i}', kind=kind, name=t.get('piste:name',t.get('name','')),
                           ref=t.get('piste:ref',t.get('ref','')),difficulty=t.get('piste:difficulty',''),
                           xy_cm=pts,plan_length_m=round(.01*distance(pts),2),
                           tunnel=t.get('tunnel',''),bridge=t.get('bridge','')))
    if len({v["id"] for v in records})!=len(records): raise ValueError('Duplicate OSM guide')
    return dict(schema=1,source=NOTICE,timestamp=data['timestamp'],source_crs='EPSG:2056',
                centre_m=list(CENTRE),axes="+X east, +Y south, horizontal cm relative to centre",
                use="Planning guides only. Survey structures and grades before building.",
                counts=dict(Counter(r['kind'] for r in records)),rack_stops=stops,features=records)


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('--extract',type=Path,help="Replace the locked local data from extract_routes.py")
    parser.add_argument('--output',type=Path,default=GUIDES)
    args=parser.parse_args()
    if args.extract:export_source(args.extract)
    data=build(json.loads(SOURCE.read_bytes()))
    write(args.output,data)
    print(data['counts'])
    print(data['rack_stops'])
