"""Validate a separate game-world access trace against an existing R48 grid.

Only the original station grid supplies construction clearances. The second
measurement supplies paths from the known standing control to that grid.
"""
import argparse
import hashlib
import json
import math
import os
from pathlib import Path
import re
import sys

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import runtime_site as primary
import ridge_site as site
from capture_high_ridge import inputs,plain,sha
from runtime_site import regular

FOLDER=primary.MODULE/'R48AccessTrial'
FILES=('R48AccessMode.h','R48AccessMode.cpp','R48AccessGrid.h')
HALF=80
STEP=25.
LIMIT=(HALF*2+1)**2
CARDINALS=((1,0),(0,1),(-1,0),(0,-1))
FAILURES=('pass','no_floor','height','midpoint','support','blocked')


def decode(raw,run,parent,expected,lifts,control):
    data=raw.splitlines()
    if not (9<=len(data)<=LIMIT+8 and data[0]==f'R48A1 {run} {parent} {expected}'):
        raise ValueError('Incorrect local trace identity or size')
    for index,line in enumerate(data[1:7]):
        tag,number,x,y,z=line.split()
        target=lifts[site.LIFTS[index//2]][index%2]
        if (tag,number)!=('L',str(index)) or [float(x),float(y),float(z)]!=target:
            raise ValueError('The two lift surveys differ')
    tag,*totals=data[-1].split()
    n,lines,contacts,sweeps,miss,high,mid,support,blocked,*first=map(int,totals)
    errors=[miss,high,mid,support,blocked]
    if (tag!='END' or n!=len(data)-8 or len(first)!=4 or min(errors)<0 or
        n-1+sum(errors)>n*4 or any(f not in range(len(FAILURES)) for f in first) or
        lines!=2*n-1+miss+high+2*(mid+support+blocked) or
        contacts!=n+support+blocked or sweeps!=n+blocked):
        raise ValueError('Invalid local query counts')
    seen=set()
    nodes=[]
    neighbours=set()
    previous=-1
    for pos,line in enumerate(data[7:-1]):
        i,j,h,link=map(int,line.split())
        if (max(abs(i),abs(j))>HALF or (i,j) in seen or
            abs(h-site.HIRE[2]*100.)>=170000.):
            raise ValueError('Invalid local sample')
        if pos==0:
            if (i,j,link)!=(0,0,-1) or abs(h*.01-control)>.51:
                raise ValueError('Standing control mismatch')
        else:
            if not 0<=link<pos or link<previous:raise ValueError('Broken local parent')
            a,b,height,_=nodes[link]
            if abs(a-i)+abs(b-j)!=1 or abs(height-h)>1500:raise ValueError('Invalid local edge')
            if not link:neighbours.add((i,j))
        previous=link
        seen.add((i,j))
        nodes.append((i,j,h,link))
    if {d for d,r in zip(CARDINALS,first) if not r}!=neighbours:
        raise ValueError('Contradictory first steps')
    return nodes,dict(points=n,line=lines,support=contacts,sweeps=sweeps,
                      refusals=dict(zip(FAILURES[1:],errors)),
                      first_steps=dict(zip(('east','south','west','north'),[FAILURES[k] for k in first])))


def connections(nodes,grid,protected):
    """Reconstruct only measured paths, keeping rejected wider grades diagnostic."""
    seeds={}
    paths={}
    history=[]
    rejected={'steep':0,'protected':0,'different_height':0}
    matched=0
    steep=[]
    for index,(i,j,h,link) in enumerate(nodes):
        p=(round(i/4),round(j/4))
        if link<0:
            distance,slope,blocked=0.,0.,False
        else:
            distance,slope,blocked=history[link]
            dz=abs(h-nodes[link][2])*.01
            distance+=math.hypot(STEP,dz)
            slope=max(slope,dz/STEP)
        blocked=blocked or p in protected
        history.append((distance,slope,blocked))
        if i%4 or j%4 or p not in grid:continue
        if abs(grid[p]-h*.01)>.51:
            rejected['different_height']+=1
            continue
        matched+=1
        if blocked:
            rejected['protected']+=1
            continue
        if slope>.12+1.e-9:
            rejected['steep']+=1
            steep.append((distance,index,slope))
            continue
        seeds[p]=distance
        path=[]
        while True:
            x=site.HIRE[0]+i*STEP
            y=site.HIRE[1]+j*STEP
            path.append([x,y,round(h*.01,2)])
            if link<0:break
            i,j,h,link=nodes[link]
        paths[p]=list(reversed(path))
    inspection=[]
    # Keep the first measured contact beyond a steeper ramp for diagnosis.
    # These paths are never included in the approved-gradient scoring graph.
    for distance,index,slope in sorted(steep):
        i,j,h,link=nodes[index]
        x,y=site.xy(i/4,j/4)
        if any(math.hypot(x-p['x_cm'],y-p['y_cm'])<500. for p in inspection):continue
        inspection.append(dict(x_cm=x,y_cm=y,z_cm=h*.01,walk_m=round(distance*.01,2),
                               max_step_cm=round(slope*STEP,2)))
        if len(inspection)>=3:break
    return seeds,paths,dict(coincident=matched,eligible=len(seeds),excluded=rejected,
                            steep_diagnostics_only=inspection,
                            furthest_m=round(max(x[0] for x in history)*.01,2))


def assess(base,nodes,diagnostics,run,parent,expected):
    rows,lifts,edges,counts,z=base
    grid={(i,j):height for i,j,height,_ in rows}
    free={(i,j) for i,j,_,clear in rows if clear}
    if len(grid)<250 or (0,0) not in grid or not 55.<=site.HIRE[2]-z<=135.:
        raise ValueError('No confirmed primary survey')
    closed=site.exclusions(lifts)
    protected=site.exclusions(lifts,reserve_hire=False)
    valid={(a,b) for a,b in edges if a not in protected and b not in protected}
    seeds,prefixes,diagnostic=connections(nodes,grid,protected)
    if seeds:
        costs,parents=site.walkable(grid,valid,seeds)
    else:costs,parents={},{}
    available=free.intersection(costs).difference(closed)
    examined=len(costs)>=25
    sites={kind:site.score(grid,available,costs,parents,kind,prefixes=prefixes)
           for kind in site.AREAS} if examined else {}
    print('R48 access',diagnostics,diagnostic)
    print('R48 connected',len(costs),'clear',len(available),'scored',examined,
          {k:len(v['inspection_only']) for k,v in sites.items()})
    return dict(schema=1,engine='5.9',scope='R48 local connector inspection only',
                run_id=run,parent_run=parent,map_sha256=expected,atlas_sha256=sha(site.ATLAS),
                samples=primary.N,trace_counts=counts,protected_routes=sorted(site.PISTES|site.LINKS|set(lifts)),
                usable=len(grid),clear=len(available),connected=len(costs),control_z_cm=z,
                access=diagnostics,ties=diagnostic,scored=examined,sites=sites,placement_authorised=False,
                join_verified=False,unreal_units='centimetres',source_map_unchanged=True,
                copy_map_unchanged=True,original_source_and_config_unchanged=True)


def digest(files):
    return {n:hashlib.sha256(data).hexdigest() for n,data in files.items()}


def preflight(walk_stage=None):
    root,expected,run,old_files,_=primary.bind()
    parent=os.environ['EBM_R48_PARENT']
    if not re.fullmatch('[0-9a-f]{32}',parent) or parent==run:
        raise ValueError('Specify the previous runtime grid ID')
    if not (root/primary.STAGE).is_dir():raise ValueError('Keep the original survey adapter intact')
    source=plain(root/FOLDER)
    files={name:regular(HERE/'AccessTrial'/name).read_bytes() for name in FILES}
    if source.exists() and (set(p.name for p in source.iterdir())!=set(files)
                            or any(regular(source/n).read_bytes()!=data for n,data in files.items())):
        raise ValueError('Separate access folder required. Existing files are protected.')
    folder=root/'Saved/R48'
    prior={ext:plain(folder/('Runtime-'+parent+'.'+ext)) for ext in ('grid','log','seal')}
    fileset=primary.fingerprint(root,FOLDER,walk_stage)
    old_seal=json.loads(regular(prior['seal']).read_bytes())
    if old_seal!=dict(run=parent,map=expected,original_source_and_config=fileset,
                       atlas=sha(site.ATLAS),adapter=digest(old_files)):
        raise ValueError('Coarse measurement or original sources no longer match')
    base=primary.verified_grid(prior,parent,expected)
    control=base[-1]
    if not 55.<=site.HIRE[2]-control<=135.:raise ValueError('Unverified hire control')
    seal=dict(parent=parent,run=run,map=expected,original_source_and_config=fileset,
              prior={key:sha(regular(value)) for key,value in prior.items()},adapter=digest(files),
              control=f'{control:.2f}',atlas=sha(site.ATLAS))
    outputs={ext:plain(folder/('Access-'+run+'.'+ext)) for ext in ('grid','log','seal','json')}
    return root,source,files,base,seal,outputs


def perform(action):
    root,source,files,base,seal,paths=preflight()
    if action in ('check','stage'):
        if any(p.exists() for p in paths.values()):raise ValueError('Fresh access ID required')
        if action=='check':
            print('R48 access preflight OK. No files staged or engine started.')
            return
        if not source.exists():
            source.mkdir()
            for name,payload in files.items():
                with (source/name).open('xb') as out:out.write(payload)
        with paths['seal'].open('x',encoding='ascii') as out:json.dump(seal,out,sort_keys=True)
        return
    if not source.is_dir() or json.loads(regular(paths['seal']).read_bytes())!=seal:
        raise ValueError('Changed coarse evidence or project')
    if action=='ready':
        if any(paths[k].exists() for k in ('grid','log','json')):raise ValueError('Used access identifier')
        return
    if action!='finish':raise ValueError('Unexpected access phase')
    result,_=read_access(root,base,seal,paths)
    with paths['json'].open('x',encoding='ascii') as out:json.dump(result,out,indent=2,allow_nan=False)


def read_access(root,base,seal,paths,walk_stage=None):
    """Validate the two native runs and reconstruct the original decision."""
    run,parent,expected=seal['run'],seal['parent'],seal['map']
    grid=regular(paths['grid'])
    if grid.stat().st_size>1_600_000:raise ValueError('Unexpected local survey size')
    nodes,diag=decode(grid.read_text(encoding='ascii'),run,parent,expected,base[1],base[-1])
    log=regular(paths['log']).read_text(encoding='utf-8-sig',errors='replace')
    begin=f'EBM_R48_ACCESS_BEGIN {run} parent={parent}'
    body='EBM_R48_ACCESS_BODY radius=38.00 half=90.00'
    end=(f'EBM_R48_ACCESS_END {run} reachable={len(nodes)} line={diag["line"]} '
         f'capsule={diag["support"]+diag["sweeps"]}')
    if (any(log.count(item)!=1 for item in (begin,body,end)) or
            not log.index(begin)<log.index(body)<log.index(end) or
            any(bad in log for bad in ('EBM_R48_ACCESS_FAIL','Fatal error:','EBM_WORLD_FALL','Assertion failed:'))):
        raise ValueError('Incomplete or failed access measurement')
    result=assess(base,nodes,diag,run,parent,expected)
    result.update(access_grid_sha256=sha(grid),site_grid_sha256=seal['prior']['grid'])
    inputs(root,os.environ['EBM_R48_REFERENCE'],os.environ['EBM_R48_LEVEL'],expected)
    if preflight(walk_stage)[4]!=seal:raise ValueError('Session inputs changed before receipt')
    return result,nodes


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('phase',choices=['check','stage','ready','finish'])
    perform(parser.parse_args().phase)
