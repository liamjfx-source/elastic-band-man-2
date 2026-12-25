"""Inspect a possible walk out of an existing lift reservation. No engine calls.

Supply the same private reference and copy as for the prior measurements.
The original decisions and masks are immutable. Only a measured pedestrian
departure may cross an existing reservation boundary, once, outwards.
"""
import argparse
import collections
import json
import math
import os
from pathlib import Path
import sys

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import access_site as access
import ridge_site as site
from capture_high_ridge import plain,sha
from runtime_site import regular


def zones(lifts):
    """Cull distant segments, preserving the full exclusion radii at the doorway."""
    site.exclusions(lifts)  # same geometry validation as the construction mask
    paths=site.atlas()
    for key,ends in lifts.items():paths[key]=ends,1010.
    ranges=[]
    for key,(points,radius) in paths.items():
        limit=access.HALF*access.STEP+radius
        for a,b in zip(points,points[1:]):
            x,y=a[0]-site.HIRE[0],a[1]-site.HIRE[1]
            dx,dy=b[0]-a[0],b[1]-a[1]
            if (min(x,x+dx)>limit or max(x,x+dx)<-limit or
                    min(y,y+dy)>limit or max(y,y+dy)<-limit):continue
            if dx or dy:ranges.append((key,x,y,dx,dy,dx*dx+dy*dy,radius*radius))

    def at(i,j):
        found=set()
        for key,x,y,dx,dy,d,r2 in ranges:
            u=i*access.STEP-x
            v=j*access.STEP-y
            t=min(1.,max(0.,(u*dx+v*dy)/d))
            if (u-t*dx)**2+(v-t*dy)**2<=r2:found.add(key)
        return found
    return at


def egress(nodes,grid,at):
    """Allow a pedestrian already under a lift to leave, never enter a corridor."""
    initial=at(0,0)
    if initial-set(site.LIFTS):
        raise ValueError('Control inside piste or ski link. No lift-only exit possible.')
    history=[]
    rejects=collections.Counter()
    ties=[]
    for index,(i,j,h,link) in enumerate(nodes):
        now=at(i,j)
        if link<0:
            total,steepest,crossed=0.,0,False
        else:
            total,steepest,crossed,prior=history[link]
            a,b,z,_=nodes[link]
            half=at((i+a)*.5,(j+b)*.5)
            crossed=crossed or not now<=half<=prior
            total+=math.hypot(access.STEP,(h-z)*.01)
            steepest=max(steepest,abs(h-z))
        history.append((total,steepest,crossed,now))
        if i%4 or j%4:continue
        cell=i//4,j//4
        if cell not in grid:continue
        if abs(grid[cell]-h*.01)>.51:rejects['height']+=1
        elif crossed:rejects['entered_or_returned']+=1
        elif now:rejects['still_inside']+=1
        else:ties.append((cell,total,steepest,index))
    return ties,dict(control_reservations=sorted(initial),excluded=dict(rejects),
                     external_ties=len(ties),gentle_ties=sum(dz<=300 for _,_,dz,_ in ties),
                     least_maximum_step_cm=min((dz*.01 for _,_,dz,_ in ties),default=None))


def prefix(nodes,index):
    path=[]
    while index>=0:
        i,j,h,index=nodes[index]
        path.append([site.HIRE[0]+i*access.STEP,site.HIRE[1]+j*access.STEP,round(h*.01,2)])
    return list(reversed(path))


def inspect(base,nodes):
    rows,lifts,edges,_,_=base
    grid={(i,j):z for i,j,z,_ in rows}
    closed=site.exclusions(lifts)
    protected=site.exclusions(lifts,reserve_hire=False)
    free={(i,j) for i,j,_,clear in rows if clear and (i,j) not in closed}
    ties,summary=egress(nodes,grid,zones(lifts))
    valid={(a,b) for a,b in edges if a not in protected and b not in protected}

    def candidates(maximum):
        accepted={p:(d,k) for p,d,dz,k in ties if dz<=maximum and p not in protected}
        if not accepted:return dict(connected=0,clear=0,sites={})
        seeds={p:d for p,(d,_) in accepted.items()}
        paths={p:prefix(nodes,k) for p,(_,k) in accepted.items()}
        costs,parents=site.walkable(grid,valid,seeds)
        available=free.intersection(costs)
        sites={kind:site.score(grid,available,costs,parents,kind,prefixes=paths)
               for kind in site.AREAS} if len(costs)>=25 else {}
        for records in sites.values():
            for entry in records['inspection_only']:
                pts=entry['approach_cm']
                segments=[(math.dist(a[:2],b[:2]),abs(a[2]-b[2])) for a,b in zip(pts,pts[1:])]
                entry['max_25cm_step_cm']=round(max((d for length,d in segments if length==access.STEP),default=0.),2)
                entry['max_grade_pct']=round(max(d/length for length,d in segments)*100.,2)
                entry['walk_verified']=False
        return dict(connected=len(costs),clear=len(available),sites=sites)

    result=dict(ties=summary,gentle_inspection=candidates(300))
    # No invented smooth link across a sharp doorstep. Keep it separate,
    # with its true peak step and all intermediate measured points.
    if summary['gentle_ties']<len(ties):
        result['steeper_walk_diagnostic_only']=candidates(1500)
    return result


def read_prior(walk_stage=None):
    root,source,_,base,seal,paths=access.preflight(walk_stage)
    if not source.is_dir() or json.loads(regular(paths['seal']).read_bytes())!=seal:
        raise ValueError('Missing or changed local measurement')
    verified,nodes=access.read_access(root,base,seal,paths,walk_stage)
    if json.loads(regular(paths['json']).read_bytes())!=verified:
        raise ValueError('Preserve the original access decision')
    return root,verified,base,nodes,paths


def reproduce(walk_stage=None):
    root,old,base,nodes,paths=read_prior(walk_stage)
    original={key:sha(regular(p)) for key,p in paths.items()}
    run=old['run_id']
    output=plain(root/'Saved/R48'/('Transit-'+run+'.json'))
    report=inspect(base,nodes)
    report.update(schema=1,scope='Existing pedestrian lift exit inspection only',
        access_run=run,parent_run=old['parent_run'],map_sha256=old['map_sha256'],
        atlas_sha256=old['atlas_sha256'],access_digests=original,protected_routes=old['protected_routes'],
        original_scored=old['scored'],unreal_units='centimetres',
        placement_authorised=False,join_verified=False,walk_verified=False)
    if access.preflight(walk_stage)[4]!=json.loads(regular(paths['seal']).read_bytes()) or original!={k:sha(regular(p)) for k,p in paths.items()}:
        raise ValueError('Changed inputs')
    return root,output,report,base


def review():
    _,output,report,_=reproduce()
    if output.exists():raise ValueError('Review already exists. Preserve that receipt.')
    with output.open('x',encoding='ascii') as out:json.dump(report,out,allow_nan=False,indent=2)
    print('R48 existing pedestrian exit',report['ties'])
    for label in ('gentle_inspection','steeper_walk_diagnostic_only'):
        if label not in report:continue
        result=report[label]
        print(label,'connected',result['connected'],'clear',result['clear'])
        for key,data in result['sites'].items():
            leads=data['inspection_only']
            print(key,len(leads),data['counts'])
            for row in leads:
                print(' inspection only',{k:v for k,v in row.items() if k!='approach_cm'})
    print('Private transit receipt',output.name,'No walk, placement or join approved.')
    return report


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    for name in ('Reference','Copy','Level','MapSha256','AccessFrom','AccessId'):
        parser.add_argument('-'+name,required=True)
    args=parser.parse_args()
    os.environ.update(EBM_R48_REFERENCE=args.Reference,EBM_R48_COPY=args.Copy,
        EBM_R48_LEVEL=args.Level,EBM_R48_HASH=args.MapSha256.lower(),
        EBM_R48_ID=args.AccessId,EBM_R48_PARENT=args.AccessFrom)
    review()
