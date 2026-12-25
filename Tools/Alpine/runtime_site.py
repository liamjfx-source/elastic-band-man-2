"""Private game-world survey guard and numeric receipt reader for UE 5.9.

The launcher calls this with one of check / stage / ready / finish. Nothing
here can install a rail actor, launch the reference or save a level.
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
from capture_high_ridge import inputs,plain,sha,winio
import ridge_site as site

MODULE=Path('Source/ElasticBandManV2')
STAGE=MODULE/'R48SiteTrial'
ADAPTER=('R48SiteMode.h','R48SiteGrid.h','R48SiteMode.cpp')
REQUIRED=('ElasticBandManV2.uproject','Config/DefaultEngine.ini',
          'Source/ElasticBandManV2Editor.Target.cs','Source/ElasticBandManV2.Target.cs',
          MODULE/'ElasticBandManV2.Build.cs',MODULE/'ElasticBandManV2.cpp')
N=site.SIDE*site.SIDE


def regular(path):
    f=winio(plain(path))
    if not f.is_file() or f.stat().st_nlink!=1:
        raise ValueError('Unshared local file required for '+path.name)
    return f


def tree(path):
    """Never cross a junction, link or shared writable file in a build folder."""
    where=winio(plain(path))
    if not where.exists():return
    if not where.is_dir():raise ValueError('Expected directory')
    for obj in where.iterdir():
        p=path/obj.name
        item=winio(plain(p))
        if item.is_dir():yield from tree(p)
        else:
            regular(p)
            yield p


def fingerprint(root,additional_stage=None,walk_stage=None):
    h=hashlib.sha256()
    for p in sorted([root/'ElasticBandManV2.uproject',*tree(root/'Config'),*tree(root/'Source')]):
        if root/STAGE in p.parents or (additional_stage and root/additional_stage in p.parents):continue
        if walk_stage and root/walk_stage in p.parents:continue
        h.update(p.relative_to(root).as_posix().encode('utf8')+b'\0')
        h.update(bytes.fromhex(sha(p)))
    return h.hexdigest()


def bind():
    root=plain(os.environ['EBM_R48_COPY'])
    ref=plain(os.environ['EBM_R48_REFERENCE'])
    expected=os.environ['EBM_R48_HASH']
    level=os.environ['EBM_R48_LEVEL']
    run=os.environ['EBM_R48_ID']
    if not re.fullmatch(r'[0-9a-f]{32}',run):raise ValueError('Invalid session')
    if any(c in str(root) for c in '&|<>^%!;"\r\n'):raise ValueError('Unsupported build path')
    # Refuse the project itself, Git worktrees and actual parent checkouts.
    # Shared scratch roots can have a reserved, empty .git directory.
    if (root/'.git').exists() or any((p/'.git').is_file() or (p/'.git/HEAD').is_file()
                                      for p in root.parents):
        raise ValueError('Do not stage inside a checkout')
    inputs(root,ref,level,expected)
    for name in REQUIRED:regular(root/name)
    project=json.loads(regular(root/REQUIRED[0]).read_text(encoding='utf-8-sig'))
    if not any(m.get('Name')=='ElasticBandManV2' and m.get('Type')=='Runtime'
               for m in project.get('Modules',[])):raise ValueError('Expected native game module')
    if winio(plain(root/'Saved/SaveGames')).exists() and any(tree(root/'Saved/SaveGames')):
        raise ValueError('Use a disposable copy with no saves')
    for name in ('Binaries','Saved','Intermediate','DerivedDataCache','Plugins'):
        for _ in tree(root/name):pass
    files={name:regular(HERE/'SiteTrial'/name).read_bytes() for name in ADAPTER}
    folder=plain(root/STAGE)
    if folder.exists():
        if set(p.name for p in folder.iterdir())!=set(files) or any(
            regular(folder/name).read_bytes()!=data for name,data in files.items()):
            raise ValueError('A different adapter already exists. Use a fresh QA copy.')
    dest=plain(root/'Saved/R48')
    paths={ext:plain(dest/('Runtime-'+run+'.'+ext)) for ext in ('grid','log','json','seal')}
    return root,expected,run,files,paths


def decode(raw,run,expected):
    """Discard missing, duplicated, truncated or inconsistent rows before scoring."""
    data=raw.splitlines()
    if len(data)!=N+8 or data[0]!=f'R48R1 {run} {expected}':
        raise ValueError('Wrong session, map or grid length')
    lifts={name:[] for name in site.LIFTS}
    for idx,line in enumerate(data[1:7]):
        tag,index,x,y,z=line.split()
        if (tag,index)!=('L',str(idx)):raise ValueError('Duplicate or absent lift control')
        coords=[float(x),float(y),float(z)]
        if not all(math.isfinite(c) and abs(c)<1.e8 for c in coords):
            raise ValueError('Invalid lift endpoint')
        lifts[site.LIFTS[idx//2]].append(coords)
    tag,*tail=data[-1].split()
    count,lines,sweeps,usable,edge_count,ground,transit=map(int,tail)
    if tag!='END' or count!=N:raise ValueError('Incomplete grid')
    rows=[]
    heights={}
    edges=[]
    vacant=0
    for index,line in enumerate(data[7:-1]):
        height,flags=map(int,line.split())
        if not flags and not height:continue
        if not (0<flags<=15 and flags&1) or abs(height*.01-site.HIRE[2])>1700.:
            raise ValueError('Invalid grid cell')
        x=index%site.SIDE-site.HALF
        y=index//site.SIDE-site.HALF
        cell=(x,y)
        heights[cell]=height
        rows.append([x,y,height*.01,bool(flags&2)])
        vacant+=int(bool(flags&2))
        for bit,neighbour in [(4,(x-1,y)),(8,(x,y-1))]:
            if flags&bit:
                if neighbour not in heights or abs(heights[neighbour]-height)>1200:
                    raise ValueError('Disconnected or steep edge')
                edges.append((neighbour,cell))
    max_edges=2*site.SIDE*(site.SIDE-1)
    if (usable!=len(rows) or edge_count!=len(edges) or
        not N+edge_count<=lines<=N+max_edges or
        not 2+usable+vacant+edge_count<=sweeps<=2+2*N+max_edges or
        ground<vacant or transit<0 or not usable+edge_count+1<=ground+transit<=lines+1):
        raise ValueError('Inconsistent query counters')
    if (0,0) not in heights:raise ValueError('Missing control')
    return rows,lifts,edges,dict(line=lines,capsule=sweeps,ground=ground,transit=transit,
                                free_columns=vacant),heights[(0,0)]*.01


def verified_grid(paths,run,expected):
    grid=regular(paths['grid'])
    if grid.stat().st_size>2_000_000:raise ValueError('Unexpected grid size')
    rows,lifts,edges,counts,z=decode(grid.read_text(encoding='ascii'),run,expected)
    log=regular(paths['log']).read_text(encoding='utf-8-sig',errors='replace')
    begin=f'EBM_R48_SITE_BEGIN {run} standalone=1'
    end=(f'EBM_R48_SITE_RUNTIME {run} samples={N} usable={len(rows)} '
         f'edges={len(edges)} ground={counts["ground"]}')
    if (log.count(begin)!=1 or log.count(end)!=1 or log.index(begin)>=log.index(end) or
        any(x in log for x in ('EBM_R48_SITE_FAIL','Fatal error:','EBM_WORLD_FALL','Assertion failed:'))):
        raise ValueError('No unique clean standalone measurement')
    print('R48 collision checks',len(rows),'standing,',len(edges),'edges,',counts,'control_cm',z)
    if not counts['ground']:raise ValueError('No identified static terrain. Classification inconclusive.')
    return rows,lifts,edges,counts,z


def read_grid(paths,run,expected):
    rows,lifts,edges,counts,z=verified_grid(paths,run,expected)
    grid=regular(paths['grid'])
    result=site.assess(rows,lifts,edges,expected,N)
    result.update(run_id=run,engine='5.9',mode='standalone game ECC_Pawn simple',
                  control_z_cm=z,trace_counts=counts,lift_endpoints_cm=lifts,
                  source_map_unchanged=True,copy_map_unchanged=True,grid_sha256=sha(grid))
    return result


def perform(action):
    root,expected,run,files,paths=bind()
    seal=dict(run=run,map=expected,original_source_and_config=fingerprint(root),
              atlas=sha(site.ATLAS),adapter={n:hashlib.sha256(d).hexdigest() for n,d in files.items()})
    folder=root/STAGE
    if action in ('check','stage'):
        if any(winio(p).exists() for p in paths.values()):raise ValueError('Use a fresh run ID')
        if action=='check':
            print('R48 runtime inputs OK. No files staged or engine started.')
            return
        if not folder.exists():
            folder.mkdir()
            for name,payload in files.items():
                with (folder/name).open('xb') as out:out.write(payload)
        paths['seal'].parent.mkdir(parents=True,exist_ok=True)
        with paths['seal'].open('x',encoding='ascii') as out:json.dump(seal,out,sort_keys=True)
        print('R48 measurement adapter staged in independent copy.')
        return
    if not folder.is_dir() or json.loads(regular(paths['seal']).read_bytes())!=seal:
        raise ValueError('Original source, config or survey inputs changed')
    if action=='ready':
        if any(paths[k].exists() for k in ('log','grid','json')):raise ValueError('Used measurement ID')
        print('R48 pre-launch hashes and original source verified.')
        return
    if action!='finish':raise ValueError('Unknown phase')
    result=read_grid(paths,run,expected)
    inputs(root,os.environ['EBM_R48_REFERENCE'],os.environ['EBM_R48_LEVEL'],expected)
    if fingerprint(root)!=seal['original_source_and_config']:
        raise ValueError('Original project sources changed during measurement')
    result['original_source_and_config_unchanged']=True
    with paths['json'].open('x',encoding='ascii') as out:
        json.dump(result,out,allow_nan=False,indent=2)
    print('R48 inspection leads', {k:len(v['inspection_only']) for k,v in result['sites'].items()},
          'connected',result['connected'],'clear',result['clear'])


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('phase',choices=['check','stage','ready','finish'])
    perform(parser.parse_args().phase)
