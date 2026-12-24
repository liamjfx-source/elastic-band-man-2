"""Smooth the last 60–180 metres against actual tagged track coordinates."""
import math

def grades(points):
    return [(b[2]-a[2])/max(1e-6,math.dist(a[:2],b[:2]))
            for a,b in zip(points,points[1:]+points[:1])]

def brake_run(points, clearance=lambda p: True, flat_cm=1600., max_grade=.17):
    pts=list(map(tuple,points))
    base=pts[0][2]
    back=[0.]*len(pts)
    for i in range(len(pts)-1,0,-1):
        back[i]=(back[i+1] if i+1<len(pts) else 0.)+math.dist(pts[i][:2],pts[(i+1)%len(pts)][:2])
    g=grades(pts)
    # Start before the approach steepening, join the old track continuously;
    # leave every point outside the final 180m exactly unchanged.
    failures=[]
    for start in sorted((i for i in range(1,len(pts)-1) if 6500<=back[i]<=18000),key=lambda i:back[i]):
        span=back[start]-flat_cm
        z0=pts[start][2]
        slope=g[start-1]
        if abs(slope)>max_grade or z0<base-2:continue
        out=pts.copy()
        for i in range(start+1,len(pts)):
            t=min(1.,max(0.,(back[start]-back[i])/span))
            # Cubic Hermite with original entering tangent and zero slope at flat lead.
            h=(2*t**3-3*t*t+1)*z0+(t**3-2*t*t+t)*span*slope+(-2*t**3+3*t*t)*base
            out[i]=(pts[i][0],pts[i][1],max(base,h))
        gg=grades(out)
        final=gg[start:]
        if max(map(abs,final))>max_grade+1e-6:continue
        if any(x>0.015 for x in final):continue
        bad=[i for i in range(start+1,len(pts)) if not clearance(out[i])]
        if bad:
            failures.append((start,bad[:8]))
            continue
        flat=[i for i in range(start,len(pts)) if back[i]<=flat_cm]
        assert len(flat)>2 and all(abs(out[i][2]-base)<.01 for i in flat)
        report=dict(approach_m=round(back[start]/100.,2),flat_lead_m=round(back[flat[0]]/100.,2),
                    old_max_grade=round(max(map(abs,g[start:])),4),new_max_grade=round(max(map(abs,final)),4),
                    old_max_degrees=round(math.degrees(math.atan(max(map(abs,g[start:])))),2),
                    new_max_degrees=round(math.degrees(math.atan(max(map(abs,final)))),2),
                    start_index=start,changed_samples=sum(a!=b for a,b in zip(pts,out)))
        return out,report
    raise RuntimeError("No safe shallow brake approach without reroute; clearance conflicts: "+str(failures[:12]))
