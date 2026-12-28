"""Plant the optional R48 tree stand on the exact delivered ground triangles.

The vector mask is ODbL. The placement is fictional, seeded by the mask
rather than individual survey trees. See Design/Alpine/WOODLAND.md.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path

import numpy as np
import shapely as sh
from scipy.spatial import cKDTree
from matplotlib.tri import Triangulation

from embed_rail import PROFILE, profile_bytes
from trial_surface import HEADER, VERTEX, FACE

MASK=PROFILE.with_name('rail_woodland.json')
STAND=PROFILE.with_name('rail_stand.json')
SEED=486511
GROUND='ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25'


def digest(data):
    return hashlib.sha256(data).hexdigest()


class Ground:
    """Reuse the trial's diagonal on every quad, including density transitions."""
    def __init__(self,raw,bounds):
        magic,version,n,f=HEADER.unpack_from(raw)
        if magic!=b'R48G' or version!=1 or len(raw)!=HEADER.size+VERTEX.itemsize*n+FACE.itemsize*f:
            raise ValueError('Malformed surface')
        pts=np.frombuffer(raw,VERTEX,n,HEADER.size)['p']
        faces=np.frombuffer(raw,FACE,f,HEADER.size+n*VERTEX.itemsize)['corners']
        x0,y0,x1,y1=bounds
        # Coarsest cells have 80 m sides. Retain a full border past all queries.
        keep=((pts[:,0]>=x0-16000)&(pts[:,0]<=x1+16000)&
              (pts[:,1]>=y0-16000)&(pts[:,1]<=y1+16000))
        faces=faces[keep[faces].all(axis=1)]
        compressed=np.cumsum(keep,dtype=np.int32)-1
        self.p=pts[keep].astype(np.float64)
        self.tri=Triangulation(*self.p[:,:2].T,compressed[faces[:,::-1]])
        self.find=self.tri.get_trifinder()
        self.plane=self.tri.calculate_plane_coefficients(self.p[:,2])

    def sample(self,xy):
        indices=self.find(*xy.T)
        if np.any(indices<0):raise ValueError('Tree root outside terrain')
        slopes=self.plane[indices,:2]
        z=np.sum(slopes*xy,axis=1)+self.plane[indices,2]
        return z,np.linalg.norm(slopes,axis=1)


def generate(folder):
    surface=(folder/'R48Ground.r48').read_bytes()
    meta=json.loads((folder/'R48Ground.json').read_bytes())
    mask=json.loads(profile_bytes(MASK))
    profile=json.loads(profile_bytes(PROFILE))
    if (digest(surface)!=GROUND or meta['digest']!=GROUND or
        meta['profile_sha256']!=digest(profile_bytes(PROFILE)) or
        mask['source_timestamp']!=profile['timestamp'] or
        mask['centre_lv95_m']!=profile['centre_m'][:2]):
        raise ValueError('Mixed survey revisions')
    pieces=[sh.Polygon(r[0],r[1:]) for r in mask['polygons']]
    if not np.all(sh.is_valid(pieces)):raise ValueError('Check mask topology')
    woods=sh.union_all(pieces)
    xy=np.asarray(profile['points_cm'])[:,:2]
    rail=sh.LineString(xy)
    stops=sh.MultiPoint(xy[[i['index'] for i in profile['stops']]])
    # Keep the village, platform approaches and the whole operating envelope free.
    clear=sh.union_all([rail.buffer(1550),stops.buffer(4800),sh.Point(xy[0]).buffer(80000)])
    plantable=woods.buffer(-310).difference(clear)
    if plantable.is_empty:raise ValueError('No forest left inside corridor')
    g=Ground(surface,plantable.bounds)
    sh.prepare(plantable)
    rng=np.random.Generator(np.random.PCG64(SEED))
    # Jittered proposals with three density bands, then a spatially indexed
    # minimum separation. There is no grid in the accepted root positions.
    proposals=[]
    for piece in pieces:
        a,b,c,d=map(round,piece.bounds)
        count=round((c-a)*(d-b)/140000)
        if count:
            pts=rng.integers([a,b],[c,d],(count,2))
            proposals.append(pts[sh.contains_xy(plantable,*pts.T)])
    candidates=rng.permutation(np.concatenate(proposals))
    z,slope=g.sample(candidates)
    altitude=2800.+z*.01
    roll=rng.random((len(candidates),7))
    treeline=np.clip((2265.-altitude)/213.,0.,1.)
    x,y=candidates.T
    light=np.cos(.00086*x-.00024*y)*np.sin(.00028*y+.00036*x)
    density=(.58+.31*light)*treeline*np.clip((.90-slope)/.39,0.,1.)
    indices=np.flatnonzero(roll[:,0]<density)
    stand=[]
    bins={}
    for idx in indices:
        e,s=map(int,candidates[idx])
        root=round(float(z[idx]))
        _,size,colour,shape,turn,spread,choice=roll[idx]
        height=round((780.+size*1120.)*(.64+.36*treeline[idx]))
        # Colder and higher sites favour shorter stone pines.
        kind=2 if choice<.11+.67*(1.-treeline[idx]) else (1 if colour<.34 else 0)
        if kind==2:height=round(.86*height)
        crown=round(min(289.,height*(.095+.060*spread+(.036 if kind==2 else 0.))))
        crown=max(crown,94)
        radius=crown+68
        cell=(e//750,s//750)
        if any((e-x0)**2+(s-y0)**2<(radius+r0)**2
               for i in range(cell[0]-1,cell[0]+2) for j in range(cell[1]-1,cell[1]+2)
               for x0,y0,r0 in bins.get((i,j),())):continue
        bins.setdefault(cell,[]).append((e,s,radius))
        stand.append([e,s,root,height,crown,int(36000*turn),kind*2+int(shape>=.5)])
    stand.sort(key=lambda r:(r[6],r[0],r[1]))
    if not 1000<=len(stand)<=16000:raise ValueError('Population outside trial budget')
    trees=np.array(stand)
    positions=sh.points(trees[:,:2])
    min_track=min(sh.distance(rail,positions))
    min_stop=min(sh.distance(stops,positions))
    min_space=cKDTree(trees[:,:2]).query(trees[:,:2],k=2)[0][:,1].min()
    if min_track<1540 or min_stop<4750 or min_space<324:
        raise ValueError('Invalid clearance')
    return dict(schema=1,licence=mask['licence'],elevation=profile['terrain_source'],
                use='Proposed tree instances, not surveyed locations',seed=SEED,
                fields=['east_cm','south_cm','surface_cm','height_cm','crown_radius_cm','yaw_centideg','variant'],
                mask_sha256=digest(profile_bytes(MASK)),ground_sha256=GROUND,profile_sha256=meta['profile_sha256'],
                clearance_cm=dict(track=int(min_track),station=int(min_stop),trees=int(min_space)),
                population=dict(sorted(Counter(row[6] for row in stand).items())),trees=stand)


def encode(data):
    return (json.dumps(data,separators=(',',':'),ensure_ascii=False)+'\n').encode()


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('surface',type=Path)
    cli.add_argument('--write',action='store_true')
    args=cli.parse_args()
    result=generate(args.surface)
    print({k:v for k,v in result.items() if k!='trees'},len(result['trees']),'trees')
    if args.write:STAND.write_bytes(encode(result))
    elif profile_bytes(STAND)!=encode(result):raise ValueError('Stale placement')
