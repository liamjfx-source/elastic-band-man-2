"""Compute a proposed, non-operational Zermatt world join from audited inputs.
All distances centimetres; no native map writes, transfer, collision or boat data.
"""
import json,struct,hashlib,math,collections,argparse
from pathlib import Path
GROUND_SHA="ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25"
VALLEY_BLOB="1cf057e336345ed8168d7075513d8927518f793f"
GUIDE_BLOB="88a8f547254b6274ac74bf0094f329adbd24e328"
GONDOLA_BLOB="d2c1d9b530d11f6c9427bd0f38e8667f4ca887d3"
SOURCE_Y=-302000
MAIN_Y=126600
MAIN_RIVER_X=45500
MAIN_RIVER_Z=-110 # verified existing native river actor plane, not dry ground
STOPS=("Zermatt GGB","Findelbach","Riffelalp","Riffelberg","Rotenboden","Gornergrat")
def read_git_json(p,want):
    b=Path(p).read_bytes()
    if hashlib.sha1(("blob "+str(len(b))).encode()+bytes([0])+b).hexdigest()!=want:
        raise ValueError("route source mismatch")
    return json.loads(b)
def load_valley(p):
    b=Path(p).read_bytes()
    if hashlib.sha1(("blob "+str(len(b))).encode()+bytes([0])+b).hexdigest()!=VALLEY_BLOB:
        raise ValueError("valley source mismatch")
    d=json.loads(b)
    if d["origin"]!=[2624080,1094420] or d["axes"]!="cm east and north":
        raise ValueError("wrong datum")
    return d
def crosses(points,y):
    out=[]
    for a,b in zip(points,points[1:]):
        if a[1]!=b[1] and min(a[1],b[1])<=y<=max(a[1],b[1]):
            out.append(a[0]+(b[0]-a[0])*(y-a[1])/(b[1]-a[1]))
    return out
def ground_at(p,query):
    raw=Path(p).read_bytes()
    if hashlib.sha256(raw).hexdigest()!=GROUND_SHA:
        raise ValueError("ground source mismatch")
    magic,version,n,m=struct.unpack_from("<4I",raw)
    if (magic,version)!=(0x47383452,1) or len(raw)!=16+n*20+m*16:
        raise ValueError("ground format mismatch")
    verts=list(struct.iter_unpack("<iii3hH",raw[16:16+n*20]))
    results=[[] for _ in query]
    for i,j,k,band in struct.iter_unpack("<4I",raw[16+n*20:]):
        a,b,c=verts[i],verts[j],verts[k]
        xmin=min(a[0],b[0],c[0]);xmax=max(a[0],b[0],c[0])
        ymin=min(a[1],b[1],c[1]);ymax=max(a[1],b[1],c[1])
        den=(b[1]-c[1])*(a[0]-c[0])+(c[0]-b[0])*(a[1]-c[1])
        if den==0: continue
        for at,(x,y) in enumerate(query):
            if not (xmin<=x<=xmax and ymin<=y<=ymax):continue
            u=((b[1]-c[1])*(x-c[0])+(c[0]-b[0])*(y-c[1]))/den
            v=((c[1]-a[1])*(x-c[0])+(a[0]-c[0])*(y-c[1]))/den
            w=1-u-v
            if min(u,v,w)>=-1e-9:results[at].append(u*a[2]+v*b[2]+w*c[2])
    if not all(results) or any(max(x)-min(x)>1 for x in results):
        raise ValueError("missing or conflicting ground triangle")
    return [round(sum(x)/len(x),2) for x in results]
def build(valley,guide,gondola,ground):
    v=load_valley(valley); r=read_git_json(guide,GUIDE_BLOB)
    g=read_git_json(gondola,GONDOLA_BLOB)
    if r["centre_m"]!=[2624080.0,1094420.0] or g["origin_m"]!=[2624080,1094420]:
        raise ValueError("wrong route datum")
    river=next(w for w in v["ways"] if w[0]==22327676 and w[1]=="river")
    river_x,=crosses(river[4],-SOURCE_Y)
    dx=MAIN_RIVER_X-river_x;dy=MAIN_Y-SOURCE_Y
    crossings=[]
    for id_,kind,_,__,pts in v["ways"]:
        if kind not in ("lane","pedestrian","footway","path","track","river"):continue
        for x in crosses(pts,-SOURCE_Y):
            if abs(x-river_x)<=5500:
                crossings.append({"way_id":id_,"kind":kind,"source_cm":[x,SOURCE_Y],"world_xy_cm":[round(x+dx,2),MAIN_Y]})
    stops=r["rack_stops"]
    if tuple(s["station"] for s in stops)!=STOPS:raise ValueError("rail stations differ")
    me=next(w for w in g["ways"] if w["key"]=="ME1" and w["from"]=="Zermatt")
    anchors=[{"name":s["station"],"source_cm":s["xy_cm"],"kind":"rail"} for s in stops]
    anchors.extend([{"name":"Matterhorn Express base","source_cm":me["xy_cm"][0],"kind":"gondola"},
                    {"name":"Furi","source_cm":me["xy_cm"][-1],"kind":"gondola"}])
    probes=[(river_x,SOURCE_Y)]+[tuple(c["source_cm"]) for c in crossings]+[tuple(a["source_cm"]) for a in anchors]
    heights=ground_at(ground,probes)
    # Water plane is not source river water surface; this is provisional and must be surveyed.
    dz=MAIN_RIVER_Z-heights[0]
    for c,z in zip(crossings,heights[1:1+len(crossings)]):c["proposed_ground_z_cm"]=round(z+dz,2)
    for a,z in zip(anchors,heights[1+len(crossings):]):
        x,y=a["source_cm"];a["world_xy_cm"]=[round(x+dx,2),round(y+dy,2)];a["proposed_ground_z_cm"]=round(z+dz,2)
        a["status"]="site_survey_required"
    # The first phase is south of the seam and cannot overlap any surveyed main-world footprint.
    extent=[-351955,SOURCE_Y,407156,766004]
    return {"schema":1,"status":"proposed_not_activated","axes":"source +X east, +Y south; preserve handedness in world X/Y",
            "seam_world_y_cm":MAIN_Y,"source_clip_extent_cm":extent,"proposed_offset_cm":[round(dx,2),dy,round(dz,2)],
            "world_extent_xy_cm":[round(extent[0]+dx,2),MAIN_Y,round(extent[2]+dx,2),extent[3]+dy],
            "river_reference":{"source_way":22327676,"main_river_xy_cm":[MAIN_RIVER_X,MAIN_Y],
                               "source_ground_relative_z_cm":heights[0],"existing_water_plane_z_cm":MAIN_RIVER_Z},
            "crossings":crossings,"stations":anchors,
            "unavailable_until_native":["dry approach blend, terrain tags and collision","enterable station doors and safe platform ramps",
            "main-world geometry footprint clearance","single normal pawn/provider and rail UI binding",
            "rail fare and same inventory accounting","gondola profile and door clearance","map tiles and safe dev travel"],
            "north_wing_deferred":"Kumme and other routes north of the seam require a non-overlapping terrain extension. No teleport until native support.",
            "credits":["c OpenStreetMap contributors, ODbL 1.0","Federal Office of Topography swisstopo"]}
def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("valley",type=Path);p.add_argument("guide",type=Path);p.add_argument("gondola",type=Path);p.add_argument("ground",type=Path)
    p.add_argument("out",type=Path);a=p.parse_args()
    result=build(a.valley,a.guide,a.gondola,a.ground)
    a.out.write_text(json.dumps(result,indent=2),encoding="utf8")
    print(json.dumps(result,indent=2))
if __name__=="__main__":main()



