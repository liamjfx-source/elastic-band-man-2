"""Find a rigid rotation that fits the mapped resort around the preserved EB2 world."""
import argparse, json, math
from pathlib import Path
from plan_zermatt_join import load_valley, read_git_json, GUIDE_BLOB, GONDOLA_BLOB, ground_at, STOPS
SOURCE_ANCHOR=(31752.251453488374,-302000.)
WORLD_ANCHOR=(45500.,126600.)
MAIN=(-120000.,-25800.,240000.,126600.)
ANGLE=35.
Z_OFFSET=121144.66
MARGIN=30000.
def transform(p,angle=ANGLE):
    a=math.radians(angle);c,s=math.cos(a),math.sin(a)
    x,y=p[0]-SOURCE_ANCHOR[0],p[1]-SOURCE_ANCHOR[1]
    return [WORLD_ANCHOR[0]+x*c-y*s,WORLD_ANCHOR[1]+x*s+y*c]
def inverse(p,angle=ANGLE):
    a=math.radians(angle);c,s=math.cos(a),math.sin(a)
    x,y=p[0]-WORLD_ANCHOR[0],p[1]-WORLD_ANCHOR[1]
    return [SOURCE_ANCHOR[0]+x*c+y*s,SOURCE_ANCHOR[1]-x*s+y*c]
def intersects(a,b,box=MAIN):
    lo,hi=0.,1.
    for i in range(2):
        delta=b[i]-a[i]
        if abs(delta)<1.e-9:
            if not box[i]<=a[i]<=box[i+2]:return False
            continue
        x=(box[i]-a[i])/delta;y=(box[i+2]-a[i])/delta
        lo=max(lo,min(x,y));hi=min(hi,max(x,y))
        if lo>hi:return False
    return True
def overlap(line,angle=ANGLE):
    q=[transform(p,angle) for p in line]
    return any(intersects(a,b) for a,b in zip(q,q[1:]))
def build(valley,guide,gondola,ground):
    v=load_valley(valley);r=read_git_json(guide,GUIDE_BLOB);g=read_git_json(gondola,GONDOLA_BLOB)
    assert tuple(x["station"] for x in r["rack_stops"])==STOPS
    guides=r["features"]
    intentional=[f["id"] for f in guides if f["kind"]=="valley" and overlap(f["xy_cm"])]
    bad=[f["id"] for f in guides if f["kind"]!="valley" and overlap(f["xy_cm"])]
    if bad:raise ValueError("Mapped resort guide overlaps main map: "+str(bad))
    assert len(intentional)==1
    approved = g["ways"]+g["mixed_ways"]
    if any(overlap(f["xy_cm"]) for f in approved):raise ValueError("gondola guide overlap")
    mountain=[p for f in guides if f["kind"]!="valley" for p in f["xy_cm"]]
    xs,ys=zip(*mountain)
    source_extent=[min(xs)-MARGIN,min(ys)-MARGIN,max(xs)+MARGIN,max(ys)+MARGIN]
    crossings=[]
    for id_,kind,_,__,pts in v["ways"]:
        if kind not in ("lane","pedestrian","river","path","footway","track"):continue
        q=[transform((p[0],-p[1])) for p in pts]
        for a,b in zip(q,q[1:]):
            if a[1]!=b[1] and min(a[1],b[1])<=MAIN[3]<=max(a[1],b[1]):
                x=a[0]+(b[0]-a[0])*(MAIN[3]-a[1])/(b[1]-a[1])
                if abs(x-WORLD_ANCHOR[0])<=9000:
                    crossings.append({"id":id_,"kind":kind,"world_xy_cm":[round(x,2),MAIN[3]],"source_cm":inverse((x,MAIN[3]))})
    me=next(w for w in g["ways"] if w["key"]=="ME1")
    anchors=[{"name":x["station"],"source_cm":x["xy_cm"]} for x in r["rack_stops"]]+[
            {"name":"Matterhorn Express base","source_cm":me["xy_cm"][0]},
            {"name":"Furi","source_cm":me["xy_cm"][-1]}]
    query=[tuple(c["source_cm"]) for c in crossings]+[tuple(a["source_cm"]) for a in anchors]
    z=ground_at(ground,query)
    for c,h in zip(crossings,z):c["proposed_ground_z_cm"]=round(h+Z_OFFSET,2)
    for a,h in zip(anchors,z[len(crossings):]):
        a["world_xy_cm"]=[round(t,2) for t in transform(a["source_cm"])]
        a["proposed_ground_z_cm"]=round(h+Z_OFFSET,2)
    return {"schema":1,"status":"proposed_not_activated","angle_degrees":ANGLE,
            "source_anchor_cm":SOURCE_ANCHOR,"world_anchor_cm":WORLD_ANCHOR,"z_offset_cm":Z_OFFSET,
            "source_extent_cm":source_extent,"excluded_main_world_rect_cm":MAIN,
            "mapped_guides":len(guides),"non_valley_overlapping_main":[],"intentional_valley_overlap":intentional,
            "gondola_routes_checked":len(approved),"route_coverage_status":"map geometry only, not operational",
            "stations":anchors,"crossings":crossings,
            "terrain_clip_policy":"north, west or east of preserved rectangle; no south terrain needed",
            "credits":["c OpenStreetMap contributors, ODbL 1.0","Federal Office of Topography swisstopo"]}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    for s in ("valley","guide","gondola","ground","output"):p.add_argument(s,type=Path)
    a=p.parse_args();out=build(a.valley,a.guide,a.gondola,a.ground)
    a.output.write_text(json.dumps(out,indent=2),encoding="utf8");print(json.dumps(out,indent=2))
if __name__=="__main__":main()


