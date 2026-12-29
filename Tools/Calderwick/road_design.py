"""Draft an approach profile from a particular paired capture.

The engineer can accept or edit these stations in the separate site draft.
No elevations are imputed as measurements. Where no terrain exists we propose
a filled road with collision under both verges. Existing obstacles require
review and cannot be deleted or smoothed away by this tool.
"""
from pathlib import Path
import argparse
import math
from runtime_fit import native,read,digest,save,ROOT,FIELDS

def design(live,clearance=.08):
    rows=live['samples']
    start=rows[0]['centre']['z']
    old=live['approach'][0]['seam_z']
    if abs(old[5]-start)>.035:raise ValueError('Different elevations at the original road centre')
    d=[0.]
    for a,b in zip(rows,rows[1:]):
        gap=math.dist(a['at'],b['at'])
        if not .25<=gap<=12:raise ValueError('Revise the approach stations before fitting')
        d.append(d[-1]+gap)
    # The nominal grade eases into both junctions. Add a minimum raised
    # envelope above observed road and bike-lane heights. A high interval
    # may be a structure. Keep its source label and require manual review.
    floor=[]
    target=[]
    observations=[]
    for i,row in enumerate(rows):
        t=d[i]/d[-1]
        aim=start*(1-t*t*(3-2*t))
        available={k:row[k]['z'] for k in FIELDS if row[k]}
        need=max([aim]+[z+clearance for z in available.values()])
        if i==0:need=start
        if i==len(rows)-1:
            if available and max(available.values())>.005:
                raise ValueError('Real terrain intersects the new platform. Review the datum and resurvey.')
            need=0.
        floor.append(need)
        target.append(aim)
        observations.append(dict(station=i,chainage=round(d[i],3),measured_m=available,
            surface={k:row[k]['label'] for k in available},missing=[k for k in FIELDS if k not in available],
            engineered=not bool(row['centre']),terrain_raises_design=need>aim+.005))
    # Propagate each elevation constraint in both directions. A 5.25% design
    # target leaves grading margin under the 6.5% physical limit.
    slope=.0525
    curve=list(floor)
    for seq,step in ((range(1,len(d)),1),(range(len(d)-2,-1,-1),-1)):
        for i in seq:curve[i]=max(curve[i],curve[i-step]-slope*abs(d[i]-d[i-step]))
    if curve[0]>start+.0001 or curve[-1]>.0001:
        raise ValueError('Obstruction incompatible with the road ends. Inspect runtime actors or reroute.')
    curve[0],curve[-1]=start,0.
    # Raise rounded shoulders around crests, preserving all clearance and
    # both fixed ends. Weight each neighbour by its actual chainage.
    for _ in range(42):
        nxt=curve.copy()
        for i in range(1,len(d)-1):
            a,b=d[i]-d[i-1],d[i+1]-d[i]
            blend=(b*curve[i-1]+a*curve[i+1])/(a+b)
            nxt[i]=max(floor[i],curve[i]+.44*(blend-curve[i]))
        curve=nxt
    grade=[]
    for i,row in enumerate(rows):
        z=round(curve[i],5)
        r=dict(at=row['at'],heading=row['heading'],road_z=z)
        for name in ('left','right'):
            if i==0:edge=old[0 if name=='left' else -1]
            elif i==len(rows)-1:edge=-.03
            else:edge=row[name]['z'] if row[name] else z-.18
            r[name+'_z']=round(edge,5)
        if i==0:r['seam_z']=old
        if i:
            bank=abs(z-grade[-1]['road_z'])/(d[i]-d[i-1])
            if bank>.065:raise ValueError(f'Reroute or refit at row {i}')
            observations[i]['running_grade']=round(bank,6)
        observations[i]['proposed_centre_m']=z
        observations[i]['nominal_centre_m']=round(target[i],5)
        grade.append(r)
    base=min(-2.5,math.floor(min(min(item[k] for k in ('road_z','left_z','right_z')) for item in grade)-1.5))
    return dict(schema=1,request_sha256=live['request_sha256'],runtime_sha256=live['runtime_sha256'],
                unreviewed=True,clearance_m=clearance,approach=grade,support_base_m=base,
                max_grade=max(t.get('running_grade',0.) for t in observations),
                observations=observations)

if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('work',type=Path)
    p.add_argument('--clearance',type=float,default=.08,help='minimum additional vertical allowance in metres')
    args=p.parse_args()
    work=args.work.resolve()
    if work.is_relative_to(ROOT) or not .02<=args.clearance<=.5:
        raise ValueError('Use private work folder and 2 to 50 cm of terrain clearance')
    live=native(work)
    if read(work/'live_profile.json')!=live:raise ValueError('Recreate the fit from the current world')
    data=design(live,args.clearance)
    data['live_profile_sha256']=digest(work/'live_profile.json')
    save(work/'engineering.json',data)
