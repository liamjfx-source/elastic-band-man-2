"""Find mapped walkable street reference routes without inventing graph links.
Door thresholds, collision, width and grades still require native checks.
"""
import argparse,heapq,json,math
from pathlib import Path
from plan_zermatt_join import load_valley
from plan_zermatt_wide import transform,overlap
KINDS={"lane","pedestrian","footway","path","track"}
def graph(data):
    g={}
    for id_,kind,_,__,pts in data["ways"]:
        if kind not in KINDS:continue
        for p,q in zip(pts,pts[1:]):
            a,b=tuple(p),tuple(q)
            d=math.dist(a,b)
            if not d:continue
            g.setdefault(a,[]).append((b,d,id_,kind))
            g.setdefault(b,[]).append((a,d,id_,kind))
    return g
def nearest(g,p):
    n=min(g,key=lambda q:math.dist(p,q));return n,math.dist(p,n)
def shortest(g,start,end):
    q=[(0.,start)];d={start:0.};prior={}
    while q:
        cost,u=heapq.heappop(q)
        if cost!=d[u]:continue
        if u==end:
            path=[u];edges=[]
            while u in prior:
                u,way,kind=prior[u];path.append(u);edges.append((way,kind))
            return cost,path[::-1],edges[::-1]
        for v,length,way,kind in g[u]:
            re=cost+length
            if re<d.get(v,math.inf):
                d[v]=re;prior[v]=(u,way,kind);heapq.heappush(q,(re,v))
    raise ValueError("No real connected street route")
def build(valley):
    g=graph(load_valley(valley))
    desired=((33929.49561598799,303524.5227751053),(-2959,253989),(-53292,152452))
    names=("East-bank main-world seam","Gornergrat station reference","Matterhorn Express base reference")
    anchors=[nearest(g,p) for p in desired]
    out=[]
    for (i,j) in ((0,1),(1,2)):
        cm,pts,edges=shortest(g,anchors[i][0],anchors[j][0])
        if overlap([(x,-y) for x,y in pts]):raise ValueError("Selected street route crosses existing main-world footprint")
        out.append({"from":names[i],"to":names[j],"length_m":round(cm/100,2),
            "source_xy_east_north_cm":pts,
            "world_xy_cm":[[round(t,2) for t in transform((x,-y))] for x,y in pts],
            "source_ways":[{"way":w,"kind":k} for w,k in edges],
            "status":"mapped_reference_only"})
    return {"schema":1,"status":"proposed_street_route_not_constructed","graph_nodes":len(g),
            "anchors":[{"name":name,"source_reference":list(ref),"street_node":list(a),
                    "required_door_or_seam_connection_m":round(dist/100,2)}
                    for name,ref,(a,dist) in zip(names,desired,anchors)],
            "routes":out,"attribution":"c OpenStreetMap contributors, ODbL 1.0"}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("valley",type=Path);p.add_argument("out",type=Path);a=p.parse_args()
    d=build(a.valley);a.out.write_text(json.dumps(d,indent=2),encoding="utf8")
    print("Graph nodes",d["graph_nodes"])
    for r in d["routes"]:print(r["from"],"to",r["to"],r["length_m"],"m",len(r["world_xy_cm"]),"samples")
    print("Endpoint approach gaps",[(a["name"],a["required_door_or_seam_connection_m"]) for a in d["anchors"]])
if __name__=="__main__":main()


