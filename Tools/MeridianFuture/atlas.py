"""Append only surveyed Clock Garden features to the #104 child atlas.

Run after #104 build_shared_cartography on the actual child. The review
belongs to the native integrator. Preserve every original feature and route.
"""
from math import hypot, cos, sin, radians
from pathlib import Path
import argparse
from bake import M02, load, save, sha


def augment(pack,index,approval,output):
    receipt=load(pack/'installed.json')
    atlas=load(index)
    review=load(approval)
    plan=load(pack/'guide.json')
    for key in ('new_map','new_map_sha256','manifest_sha256'):
        if review[key]!=receipt[key] or atlas[key]!=receipt[key]:
            raise ValueError('The installed map, native review and atlas differ')
    if (receipt['manifest_sha256']!=M02 or receipt['guide_sha256']!=sha(pack/'guide.json') or
        receipt['pack_sha256']!=sha(pack/'manifest.json') or
        review.get('future_pack_sha256')!=receipt['pack_sha256'] or
        not all(review.get(k) is True for k in
            ('persistent_world_checked','geometry_verified','runtime_zermatt_clear','helix_surveyed'))):
        raise ValueError('Require new child and helix geometry receipts')
    features=atlas['features']
    if any(f['id'].startswith('meridian.future.') for f in features):
        raise ValueError('Skyline features already present')
    x,y,z=plan['origin_cm']
    a=radians(plan['yaw'])
    def world(p):
        return [round(x+100*(cos(a)*p[0]-sin(a)*p[1]),3),
                round(y+100*(sin(a)*p[0]+cos(a)*p[1]),3),round(z+p[2]*100,3)]
    # A map needs one top-down trace, not 22 almost co-incident copies.
    cx,cy=plan['clock_tower']
    points=[]
    for p in plan['helix']:
        if p[2]>10.3: break
        if not points or hypot(points[-1][0]-p[0],points[-1][1]-p[1])>=3: points.append(p)
    features.append(dict(id='meridian.future.helix',kind='road',label='Clock Garden Spiral',
                         points=list(map(world,points)),width_cm=plan['helix_width']*100,
                         closed=False,teleport=False))
    features.append(dict(id='meridian.future.tower',kind='district',label='Clock Garden',
                         points=[world((cx,cy,0))],teleport=False))
    walk=plan.get('cloud_walk')
    if walk and review.get('cloud_walk_surveyed') is True:
        # One surveyed east entrance. Keep the tower pin, never flatten a
        # second stacked helix into a car road or a teleport destination.
        if (walk.get('schema')!=1 or walk.get('units')!='local metres' or
            walk.get('teleport') is not False or walk.get('road') is not False or
            not all('CloudWalk_'+k in receipt.get('new_assets',{}) for k in
                    ('Structure','Glass','Detail','Marking'))):
            raise ValueError('Expected the installed pedestrian deck')
        p=walk['centres'][-1]
        features.append(dict(id='meridian.future.cloudwalk',kind='district',
                             label='Sky garden walk',points=[world(p)],teleport=False))
    atlas['future_pack_sha256']=receipt['pack_sha256']
    save(output,atlas)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    for field in ('pack','index','approval','output'):
        cli.add_argument(field,type=Path)
    p=cli.parse_args()
    augment(p.pack,p.index,p.approval,p.output)

