"""Read only. Estimate where a station or transfer apron could fit near High Ridge.

Use actual Pawn traces and the signed-off atlas routes. The results are
inspection leads. They never supply an active world transform or change a map.
Units are cm throughout. No external Python packages are required.
"""
import collections
import hashlib
import heapq
import json
import math
from pathlib import Path
import re

ATLAS=Path(__file__).resolve().parents[1]/'NativeQA/UnifiedAtlas/EBMRegionalCartographyData.inl'
# Starting location and standing capsule Z from the verified Village Shoulder
# launch. This is a control for the traces, never a platform placement.
HIRE=(4838.,59047.,2196.59148)
STEP=100
HALF=90
SIDE=2*HALF+1
DIRECTIONS=((1,0),(-1,0),(0,1),(0,-1))
LIFTS=('VILLAGE','MEADOW','PARK')
PISTES={'G1','G2','B1','B2','B3','R1','R2','R3','K1','K2'}
LINKS={'A'+str(i) for i in range(1,9)}
# Conservative footprint around the actual 42 m deck, trampling margin,
# 12 m cross-slope ramp and the initial length of track beyond both ends.
AREAS={
    'platform':((-2370.,2370.,-350.,805.),(1010.,1450.,680.,2010.),
                (-3350.,-2370.,-320.,320.),(2370.,4070.,-320.,320.)),
    'apron':((-475.,475.,-335.,335.),),
}
APPROACH={'platform':(1230.,2140.),'apron':(0.,495.)}


def xy(i,j):
    return HIRE[0]+i*STEP,HIRE[1]+j*STEP


def atlas(path=ATLAS):
    """Read only the existing ten ski runs and eight access routes."""
    raw=path.read_text(encoding='utf-8-sig')
    controls={}
    sections={}
    for key,body in re.findall(r'const FVector Map(\w+)\[\]=\{(.*?)\};',raw):
        if key not in PISTES|LINKS:continue
        if key in controls:raise ValueError('Repeated atlas polyline')
        controls[key]=[(float(x),float(y)) for x,y in re.findall(
            r'\{([-0-9.]+),([-0-9.]+),[-0-9.]+\}',body)]
    for key,half in re.findall(r'Map(\w+),UE_ARRAY_COUNT\(Map\1\),([0-9.]+)\}',raw):
        if key not in PISTES|LINKS:continue
        if key in sections:raise ValueError('Repeated route key')
        sections[key]=float(half)
    if set(controls)!=PISTES|LINKS or set(sections)!=set(controls):
        raise ValueError('Atlas incomplete. Preserve all ten pistes and eight links.')
    result={}
    for key,points in controls.items():
        if len(points)<2 or not 100.<=sections[key]<=800. or any(
            not math.isfinite(v) for p in points for v in p):
            raise ValueError('Invalid atlas dimensions')
        result[key]=points,sections[key]+205.
    return result


def reserve(reserved,a,b,radius):
    dx,dy=b[0]-a[0],b[1]-a[1]
    denom=dx*dx+dy*dy
    if not denom:return
    def span(index):
        lo=math.floor((min(a[index],b[index])-radius-HIRE[index])/STEP)
        hi=math.ceil((max(a[index],b[index])+radius-HIRE[index])/STEP)
        return range(max(-HALF,lo),min(HALF,hi)+1)
    for i in span(0):
        for j in span(1):
            x,y=xy(i,j)
            t=max(0.,min(1.,((x-a[0])*dx+(y-a[1])*dy)/denom))
            if math.hypot(x-a[0]-dx*t,y-a[1]-dy*t)<radius:
                reserved.add((i,j))


def exclusions(lifts,reserve_hire=True):
    if set(lifts)!=set(LIFTS):raise ValueError('Need three measured lift corridors')
    paths=atlas()
    for name,ends in lifts.items():
        if len(ends)!=2 or any(len(p)!=3 or not all(math.isfinite(a) for a in p) for p in ends):
            raise ValueError('Bad lift endpoints')
        if not 3000.<=math.dist(ends[0][:2],ends[1][:2])<=100000.:
            raise ValueError('Unexpected lift span')
        # Preserve the off-centre running lanes, supports and station areas.
        paths[name]=ends,1010.
    reserved=set()
    for points,radius in paths.values():
        for a,b in zip(points,points[1:]):reserve(reserved,a,b,radius)
    if not reserve_hire:return reserved
    # Keep the verified ski shop approach free for its normal users.
    for i in range(-11,12):
        for j in range(-11,12):
            if i*i+j*j<=110:reserved.add((i,j))
    return reserved


def walkable(grid,edges=None,starts=None):
    if (0,0) not in grid:raise ValueError('Missing walking control at the hire counter')
    costs={(0,0):0.} if starts is None else dict(starts)
    if not costs or any(p not in grid or not math.isfinite(v) or v<0. for p,v in costs.items()):
        raise ValueError('Invalid walking control')
    parents={p:None for p in costs}
    pending=[(v,p) for p,v in costs.items()]
    heapq.heapify(pending)
    while pending:
        cost,p=heapq.heappop(pending)
        if cost!=costs[p]:continue
        for di,dj in DIRECTIONS:
            q=p[0]+di,p[1]+dj
            if q not in grid:continue
            change=abs(grid[q]-grid[p])
            if change>STEP*.12:continue
            if edges is not None and tuple(sorted((p,q))) not in edges:continue
            total=cost+math.hypot(STEP,change)
            if total>=costs.get(q,math.inf):continue
            costs[q]=total
            parents[q]=p
            heapq.heappush(pending,(total,q))
    return costs,parents


def rotated(u,v,bearing):
    a=math.radians(bearing)
    return u*math.cos(a)-v*math.sin(a),u*math.sin(a)+v*math.cos(a)


def mask(kind,bearing):
    # A grid cell overlapping the outline must qualify even on a diagonal.
    padding=STEP/math.sqrt(2.)
    samples=set()
    for lo,hi,left,right in AREAS[kind]:
        bound=math.ceil(math.hypot(max(abs(lo),abs(hi)),max(abs(left),abs(right)))/STEP)+2
        for i in range(-bound,bound+1):
            for j in range(-bound,bound+1):
                x,y=rotated(i*STEP,j*STEP,-bearing)
                if lo-padding<=x<=hi+padding and left-padding<=y<=right+padding:
                    samples.add((i,j))
    return sorted(samples,key=lambda p:-(p[0]*p[0]+p[1]*p[1]))


def score(grid,open_cells,paths,parents,kind,limit=3,prefixes=None):
    """Find level sites with an independently reachable point beyond the ramp."""
    best=[]
    stats=collections.Counter()
    for bearing in range(0,360,45):
        pattern=mask(kind,bearing)
        ramp=rotated(*APPROACH[kind],bearing)
        rx,ry=round(ramp[0]/STEP),round(ramp[1]/STEP)
        for i in range(-HALF,HALF+1,3):
            for j in range(-HALF,HALF+1,3):
                if (i,j) not in open_cells:continue
                dest=i+rx,j+ry
                if dest not in paths:
                    stats['no_access']+=1
                    continue
                bottom=top=grid[i,j]
                for x,y in pattern:
                    key=i+x,j+y
                    if key not in open_cells:
                        stats['occupied_or_not_measured']+=1
                        break
                    z=grid[key]
                    bottom=min(z,bottom)
                    top=max(z,top)
                    if top-bottom>(110. if kind=='platform' else 44.):
                        stats['excessive_ground_change']+=1
                        break
                else:
                    level=(top+bottom)*.5
                    if abs(grid[dest]-level)>18.:
                        stats['ramp_mismatch']+=1
                        continue
                    # Reject paths that would need to cross the structure.
                    path=[]
                    node=dest
                    forbidden={(i+x,j+y) for x,y in pattern}
                    while node is not None and node not in forbidden:
                        path.append(node)
                        node=parents[node]
                    if node is not None:
                        stats['path_intersects_site']+=1
                        continue
                    if prefixes is not None:
                        approach=prefixes[path[-1]]
                        if not approach or any((round((a-HIRE[0])/STEP),round((b-HIRE[1])/STEP))
                                               in forbidden for a,b,_ in approach):
                            stats['connector_intersects_site']+=1
                            continue
                    stats['screened']+=1
                    best.append((paths[dest]+(top-bottom)*25.,i,j,bearing,level,top-bottom,
                                 paths[dest],len(pattern),path))
    selected=[]
    for _,i,j,bearing,level,variation,distance,samples,path in sorted(best):
        x,y=xy(i,j)
        if any(math.dist((x,y),row['centre_xy_cm'])<1500. for row in selected):continue
        extra=prefixes[path[-1]][:-1] if prefixes is not None else []
        selected.append(dict(centre_xy_cm=[x,y],bearing_deg=bearing,ground_mid_cm=round(level,1),
            relief_cm=round(variation,1),walk_m=round(distance*.01,2),clear_samples=samples,
            approach_cm=extra+[[a,b,round(grid[n],1)] for n in reversed(path) for a,b in [xy(*n)]]))
        if len(selected)>=limit:break
    return dict(inspection_only=selected,counts=dict(stats))


def assess(rows,lifts,edges,map_sha,raw_count):
    if not re.fullmatch('[a-f0-9]{64}',map_sha):raise ValueError('Bad map SHA')
    if raw_count!=SIDE*SIDE:raise ValueError('Incomplete survey')
    grid={}
    clear=set()
    for i,j,z,free in rows:
        if (type(i)!=int or type(j)!=int or max(abs(i),abs(j))>HALF or (i,j) in grid or
            not math.isfinite(z) or abs(z-HIRE[2])>1700. or type(free)!=bool):
            raise ValueError('Invalid ground sample')
        grid[i,j]=z
        if free:clear.add((i,j))
    if (0,0) not in grid or not 55.<=HIRE[2]-grid[0,0]<=135.:
        raise ValueError('Hire control floor failed. Discard uninitialised or wrong-map traces.')
    if len(grid)<250:raise ValueError('Too few usable floor samples')
    blocked=exclusions(lifts)
    valid=set()
    for a,b in edges:
        a,b=tuple(a),tuple(b)
        if a not in grid or b not in grid or math.dist(a,b)!=1.:
            raise ValueError('Bad access sweep')
        valid.add(tuple(sorted((a,b))))
    paths,parents=walkable(grid,valid)
    if len(paths)<25:raise ValueError('Insufficient supported access from the control point')
    candidates=clear.intersection(paths).difference(blocked)
    results={kind:score(grid,candidates,paths,parents,kind) for kind in AREAS}
    return dict(schema=1,scope='R48 High Ridge reconnaissance only',map_sha256=map_sha,
        atlas_sha256=hashlib.sha256(ATLAS.read_bytes()).hexdigest(),
        placement_authorised=False,join_verified=False,unreal_units='centimetres',
        samples=raw_count,usable=len(grid),connected=len(paths),clear=len(candidates),
        verified_edges=len(valid),protected_routes=sorted(PISTES|LINKS|set(lifts)),sites=results)
