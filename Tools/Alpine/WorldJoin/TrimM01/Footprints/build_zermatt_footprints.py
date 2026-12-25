"""Rebuild cartographic triangles from the *installed* Swiss shell source, for private native QA.
No synthetic positions, no filling of concavities or courtyards; no alterations to world/teleport.
Requires Shapely >=2.1. Build from pinned ZMT and original generated map index.
"""
import argparse, hashlib, json, math, pathlib, re, struct
from shapely import constrained_delaunay_triangles, union_all
from shapely.geometry import Polygon
C=math.cos(math.radians(35));S=math.sin(math.radians(35))
def xy(x,y,z):
    x=x/10.-31752.251453488374;y=-y/10.+302000.
    return 45500.+x*C-y*S,126600.+x*S+y*C
def main(zmt,index,dest):
    raw=zmt.read_bytes(); digest=hashlib.sha256(raw).hexdigest()
    assert digest=='47b7bf158e6d0a1cdf3590b5da514641eca23e87d6087f04e14d9513e28a5442'
    rect={}
    for line in index.read_text().splitlines()[3:-1]:
        n=[float(v) for v in re.findall(r'-?\d+(?:\.\d+)?',line)]
        assert len(n)==10
        rect[int(n[0])]=Polygon(zip(n[1:9:2],n[2:9:2]))
    assert len(rect)==1283
    magic,version,n,nt,nw,colors=struct.unpack_from('<4s5I',raw)
    assert (magic,version,n,nt,nw,colors)==(b'ZMT1',1,1309,293134,52684,21)
    off=24+colors*3+(-colors*3)%4;data=off+n*12;rows=[];vertices=[]
    area_original=area_rendered=outside=0.;max_error=0.
    for i in range(n):
        gid,start,count=struct.unpack_from('<III',raw,off+i*12)
        if gid not in rect:continue
        pts=[xy(x,y,z) for x,y,z in struct.iter_unpack('<iii',raw[data+start*36:data+(start+count)*36])]
        faces=[Polygon(pts[j:j+3]) for j in range(0,len(pts),3)]
        geom=union_all([p for p in faces if p.area>1e-3])
        assert geom.is_valid and not geom.is_empty
        # Simplify only when topology survives and actual geometric displacement <=10cm.
        simple=geom.simplify(10.,preserve_topology=True)
        if simple.hausdorff_distance(geom)>10.00001 or simple.is_empty or not simple.is_valid:simple=geom
        max_error=max(max_error,simple.hausdorff_distance(geom))
        tri=[p for p in constrained_delaunay_triangles(simple).geoms if p.area>1e-6]
        check=union_all(tri);err=check.symmetric_difference(simple).area
        assert err<max(0.1,simple.area*1e-7),(gid,err)
        rows.append((gid,len(vertices),len(tri)*3))
        for t in tri:
            v=list(t.exterior.coords)[:3];vertices.extend(v)
        area_original+=geom.area;area_rendered+=check.area
        outside+=check.difference(geom).area
    assert len(rows)==1283 and len(vertices)%3==0
    assert sorted(rect)==sorted(gid for gid,_,_ in rows)
    lines=['// Derived from pinned native shell geometry; projected XY, up to 10cm simplification.',
           '// Keep source swisstopo credit. Per-building grouping retained; no mapped destinations changed.',
           'struct FZermattFootprintRange {int32 Id, First, Count;};',
           'static const FZermattFootprintRange ZermattFootprintRanges[]={']
    lines.extend('{%d,%d,%d},'%row for row in rows);lines.extend(['};','static const FVector2D ZermattFootprintVertices[]={'])
    lines.extend('{%.2f,%.2f},'%v for v in vertices);lines.append('};')
    dest.write_text('\n'.join(lines)+'\n')
    receipt=dict(schema=1,zmt_sha256=digest,original_index_sha256=hashlib.sha256(index.read_bytes()).hexdigest(),generated_sha256=hashlib.sha256(dest.read_bytes()).hexdigest(),groups=len(rows),triangles=len(vertices)//3,hausdorff_max_cm=max_error,area_original_m2=area_original/1e4,area_rendered_m2=area_rendered/1e4,area_outside_original_m2=outside/1e4,release='source-only; native compile/capture pending')
    dest.with_suffix('.json').write_text(json.dumps(receipt,indent=2)+'\n');print(json.dumps(receipt))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('zmt',type=pathlib.Path);p.add_argument('index',type=pathlib.Path);p.add_argument('dest',type=pathlib.Path);a=p.parse_args();main(a.zmt,a.index,a.dest)
