"""Optional private conversion of measured local bounds to candidate transforms.

Uses approved aliases only. Reads no UE packages, performs no placement,
creates no collision and never substitutes an item. Missing roles stay empty.
"""
import argparse
from collections import defaultdict
from hashlib import sha256
import json
from math import cos,sin,isfinite,radians
from pathlib import Path
import re


def load(p):
    return json.loads(p.read_text(encoding='utf-8-sig'))


def vector(values):
    if len(values)!=3 or any(type(x) not in (float,int) or not isfinite(x) for x in values):
        raise ValueError('Expected three finite coordinates in cm')
    return values


def measured(row):
    name=row['alias']
    if not re.fullmatch('[A-Za-z0-9_-]{1,64}',name):
        raise ValueError('Use local aliases, never asset URLs or package paths')
    lo=vector(row['min_cm'])
    hi=vector(row['max_cm'])
    dx,dy,dz=[b-a for a,b in zip(lo,hi)]
    angle=row['forward_degrees']
    if min(dx,dy,dz)<=0 or not isfinite(angle):
        raise ValueError('Missing measured bounds or facing '+name)
    a=radians(angle)
    c,s=abs(cos(a)),abs(sin(a))
    size=(c*dx+s*dy,s*dx+c*dy,dz)
    bottom=((hi[0]+lo[0])/2,(hi[1]+lo[1])/2,lo[2])
    return dict(alias=name,size=size,bottom=bottom,angle=angle)


def transform(slot,item):
    # Account for off-centre pivots. Local +X is yaw 0, +Y is yaw 90.
    yaw=(slot['front_world_yaw']-item['angle'])%360
    co,si=cos(radians(yaw)),sin(radians(yaw))
    x,y,z=vector(slot['centre_bottom_cm'])
    u,v,w=item['bottom']
    origin=[x-co*u+si*v,y-si*u-co*v,z-w]
    return dict(slot=slot['slot'],role=slot['role'],alias=item['alias'],
                pivot_world_cm=[round(q,4) for q in origin],
                world_yaw=round(yaw,5),uniform_scale=1)


def plan(pack,approved,out):
    if out.exists() or out.is_symlink() or out.suffix.lower()!='.json':
        raise ValueError('Use a new private JSON output')
    if any((p/'.git').exists() or any(p.glob('*.uproject')) for p in out.parents):
        raise ValueError('Keep the local plan outside Unreal and Git')
    meta=load(pack/'manifest.json')
    path=pack/'roles.json'
    if sha256(path.read_bytes()).hexdigest()!=meta['role_sha256']:
        raise ValueError('Role schedule differs from the baked revision')
    schedule=load(path)
    options=defaultdict(list)
    aliases=set()
    for row in load(approved)['items']:
        if row.get('approved_for_role') is not True:
            continue
        item=measured(row)
        key=(row['role'],item['alias'])
        if key in aliases or row['role'] not in schedule['role_notes']:
            raise ValueError('Duplicate or unknown role '+str(key))
        aliases.add(key)
        options[row['role']].append(item)
    candidates=[]
    omitted=[]
    for room in schedule['rooms']:
        for slot in room['slots']:
            limits=vector(slot['max_depth_width_height_cm'])
            fits=[item for item in options[slot['role']]
                  if all(size<=limit for size,limit in zip(item['size'],limits))]
            if not fits:
                omitted.append(dict(slot=slot['slot'],role=slot['role']))
                continue
            # Stable across cook order. A changed alias affects only its role.
            choice=max(fits,key=lambda item:sha256((slot['slot']+'|'+item['alias']).encode()).digest())
            candidates.append(transform(slot,choice))
    result=dict(revision=meta['revision'],source_schedule_sha256=meta['role_sha256'],
                review_required=True,candidates=candidates,unresolved=omitted)
    with out.open('x',encoding='utf-8') as f:
        json.dump(result,f,indent=2,allow_nan=False)
    print(len(candidates),'unplaced candidates,',len(omitted),'unresolved. Native clearance still required.')


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('pack',type=Path)
    cli.add_argument('approved',type=Path)
    cli.add_argument('out',type=Path)
    args=cli.parse_args()
    plan(args.pack.resolve(),args.approved.resolve(),args.out.resolve())

