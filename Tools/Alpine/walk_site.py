"""Verify two-way pedestrian input along a private, measured R48 inspection path."""
import argparse
import json
import math
import os
from pathlib import Path
import re
import sys

HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
import access_site as access
import ridge_site as site
import runtime_site as primary
import transit_site as transit
from capture_high_ridge import plain,sha
from runtime_site import regular

FOLDER=primary.MODULE/'R48WalkTrial'
FILES=('R48WalkMode.h','R48WalkMode.cpp','R48Pedestrian.h')


def encode(run,local,expected,lifts,approach):
    points=[p for name in site.LIFTS for p in lifts[name]]+approach
    if not 5<=len(approach)<=1024:raise ValueError('Unsupported path size')
    if approach[0][:2]!=list(site.HIRE[:2]) or math.dist(approach[0][:2],approach[-1][:2])<800.:
        raise ValueError('Control or destination mismatch')
    length=0.
    for a,b in zip(approach,approach[1:]):
        distance=math.dist(a[:2],b[:2])
        if (a[0]!=b[0] and a[1]!=b[1]) or distance not in (25.,100.):
            raise ValueError('Disconnected samples')
        if abs(a[2]-b[2])>(15.56 if distance==25. else 12.11):raise ValueError('Unmeasured step')
        length+=math.dist(a,b)
    if not 1000.<=length<=24000.:raise ValueError('Unexpected route length')
    body=[f'R48W1 {run} {local} {expected}',*(f'{x:.2f} {y:.2f} {z:.2f}' for x,y,z in points)]
    return ('\n'.join(body)+'\n').encode('ascii'),length


def choose(report,choice,diagnostic):
    label='steeper_walk_diagnostic_only' if diagnostic else 'gentle_inspection'
    rows=report.get(label,{}).get('sites',{}).get('apron',{}).get('inspection_only',[])
    if not 1<=choice<=len(rows):
        raise ValueError('No matching apron inspection. Keep the existing site refusal.')
    return rows[choice-1],label


def preflight():
    run=os.environ['EBM_R48_ID']
    local=os.environ['EBM_R48_ACCESS']
    expected=os.environ['EBM_R48_HASH']
    choice=int(os.environ['EBM_R48_CHOICE'])
    mode=os.environ['EBM_R48_STEEP']
    if mode not in ('0','1') or not re.fullmatch('[0-9a-f]{32}',run) or run in (
            local,os.environ['EBM_R48_PARENT']):raise ValueError('Invalid walk session')
    root=plain(os.environ['EBM_R48_COPY'])
    source=plain(root/FOLDER)
    files={name:regular(HERE/'WalkTrial'/name).read_bytes() for name in FILES}
    if source.exists() and (set(p.name for p in source.iterdir())!=set(files)
            or any(regular(source/name).read_bytes()!=data for name,data in files.items())):
        raise ValueError('Keep existing walk adapter intact. Use the exact verified sources.')
    os.environ['EBM_R48_ID']=local
    try:
        checked,private,prior,base=transit.reproduce(FOLDER)
    finally:
        os.environ['EBM_R48_ID']=run
    if checked!=root or json.loads(regular(private).read_bytes())!=prior:
        raise ValueError('Mismatched original transit receipt')
    entry,label=choose(prior,choice,mode=='1')
    approach=entry['approach_cm']
    route,length=encode(run,local,expected,base[1],approach)
    seal=dict(run=run,map=expected,parent=prior['parent_run'],access=local,
              transit=sha(private),choice=choice,classification=label,
              adapter=access.digest(files),path=access.digest({'path':route})['path'],
              points=len(approach),length_cm=round(length,3),control=f'{base[-1]:.2f}',
              centre_xy_cm=entry['centre_xy_cm'],bearing_deg=entry['bearing_deg'],
              max_grade_pct=entry['max_grade_pct'],protected_routes=prior['protected_routes'])
    paths={ext:plain(root/'Saved/R48'/('Walk-'+run+'.'+ext)) for ext in ('path','log','seal','json')}
    return source,files,route,seal,paths


def parse(text,seal):
    run=seal['run']
    if any(bad in text for bad in ('EBM_R48_WALK_FAIL','EBM_WORLD_FALL','Fatal error:',
                                    'Assertion failed:','Ensure condition failed:')):
        raise ValueError('Failed pedestrian test. Keep the log and check the waypoint.')
    entries=re.findall(r'EBM_R48_WALK_([^\r\n]+)',text)
    number=r'(\d+\.\d{2})'
    patterns=[f'BEGIN {run} access={seal["access"]}',
        f'BODY points={seal["points"]} length_cm={number} radius=38 half=90',
        f'OUT {run} grounded=1',f'TURN {run} grounded=1 distance_cm={number}',
        f'END {run} frames=([1-9][0-9]*) seconds={number} covered_cm={number} '
        f'drift_cm={number} height_cm={number} speed_cm_s={number}']
    matches=[re.fullmatch(pattern,item) for pattern,item in zip(patterns,entries)]
    if len(entries)!=len(patterns) or not all(matches):raise ValueError('Incomplete walk events')
    length=float(matches[1][1])
    outward=float(matches[3][1])
    frames=int(matches[-1][1])
    elapsed,covered,drift,height,speed=map(float,matches[-1].groups()[1:])
    if not (abs(length-seal['length_cm'])<.011 and 0.<elapsed<=500. and
            frames>=elapsed*2. and 0.<speed<=470. and covered<=speed*elapsed*1.15 and
            .76*length<=outward<=1.3*length and .76*length<=covered-outward<=1.3*length
            and 1.55*length-.02<=covered<=2.55*length+.02 and drift<=18. and height<=18.):
        raise ValueError('Implausible walking evidence')
    return dict(frames=frames,seconds=elapsed,covered_cm=covered,peak_drift_cm=drift,
        peak_height_error_cm=height,peak_speed_cm_s=speed,outward_cm=outward)


def perform(action):
    source,files,route,seal,paths=preflight()
    if action in ('check','stage'):
        if any(p.exists() for p in paths.values()):raise ValueError('Fresh walk ID required')
        if action=='check':
            print('R48 walk preflight OK',seal['classification'],seal['points'],'points',
                  seal['length_cm'],'cm. No staged files or engine launch.')
            return
        if not source.exists():
            source.mkdir()
            for name,data in files.items():
                with (source/name).open('xb') as out:out.write(data)
        with paths['path'].open('xb') as out:out.write(route)
        with paths['seal'].open('x',encoding='ascii') as out:json.dump(seal,out,sort_keys=True)
        return
    if (not source.is_dir() or regular(paths['path']).read_bytes()!=route or
            json.loads(regular(paths['seal']).read_bytes())!=seal):
        raise ValueError('Changed walk path or sources')
    if paths['json'].exists():raise ValueError('Preserve previous walk report')
    if action=='ready':
        if paths['log'].exists():raise ValueError('Existing walk log')
        return
    if action!='finish':raise ValueError('Unexpected walk phase')
    report=receipt(seal,paths)
    with paths['json'].open('x',encoding='ascii') as out:json.dump(report,out,indent=2,allow_nan=False)
    print('R48 existing walk, out and back',report['results'],'No accessibility, placement or join approval.')


def receipt(seal,paths):
    findings=parse(regular(paths['log']).read_text(encoding='utf-8-sig',errors='replace'),seal)
    report=dict(schema=1,engine='5.9',scope='QA walking input along existing surface only',
        run_id=seal['run'],parent_run=seal['parent'],access_run=seal['access'],map_sha256=seal['map'],
        samples=primary.N,protected_routes=seal['protected_routes'],source_map_unchanged=True,
        copy_map_unchanged=True,original_source_and_config_unchanged=True,walk_verified=True,
        accessible_route_approved=False,placement_authorised=False,join_verified=False,
        route=seal,results=findings,path_sha256=sha(paths['path']),log_sha256=sha(paths['log']))
    return report


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('phase',choices=('check','stage','ready','finish'))
    perform(cli.parse_args().phase)
