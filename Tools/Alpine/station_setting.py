"""Ground the public Swiss buildings for a Blender railway sightline study.

All generated positions are local metres east, north and up. Exclude conflicts
rather than relocate surveyed buildings. Nothing here places an Unreal actor.
"""
import argparse
from collections import Counter
import json
from pathlib import Path

import numpy as np
import shapely as sh
from scipy.spatial import cKDTree

from rail_woodland import GROUND, Ground, digest
from swiss_station import CENTRE, DATA, load

# Material slots shared with Art/Alpine/valley_view.py.
WALLS=10
EAVE, SNOW, STONE, SEAL, BLUE, HONEY, ICE, SHUTTER, RED, GREEN, LEDGE=range(10,21)
PALETTE=('754635','502f25','a06b46','724937','965d40','4f3732','eddfc9','ebe5d7',
         'c3bab1','dec5a4','4c3930','e9f3ff','978779','281d1c','425663','ffce83',
         'a2bac7','77482d','803f35','395a55','c39865')


def station_clearance():
    profile=json.loads((DATA/'rail_profile.json').read_bytes())
    if not np.array_equal(CENTRE, profile['centre_m']):
        raise ValueError('Wrong station geometry')
    route=np.asarray(profile['points_cm'])[:,:2]*[.01,-.01]
    line=sh.LineString(route)
    clear=[line.buffer(5.25,quad_segs=12)]
    for stop in profile['stops'][:2]:
        i=stop['index']
        along=route[i+1]-route[i-1]
        along/=np.linalg.norm(along)
        axes=np.array([along,[along[1],-along[0]]])
        for x0,x1,y0,y1 in [(-24.,24.,-6.,10.),(8.5,16.,5.,25.)]:
            corners=np.array([[x0,y0],[x1,y0],[x1,y1],[x0,y1]])
            clear.append(sh.Polygon(corners@axes+route[i]))
    protected=sh.union_all(clear)
    sh.prepare(protected)
    return line,protected


def surface(path):
    data=path.read_bytes()
    if digest(data)!=GROUND:
        raise ValueError('Expected the R48 operating surface')
    model=Ground(data,[-145000,-373000,102000,-43000])
    def at(xy):
        return model.sample(xy*[100.,-100.])[0]*.01
    return at


def normals(v):
    n=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0])
    return n/np.linalg.norm(n,axis=1)[:,None]


def fit(solid,roof,at,protected):
    points=solid.reshape(-1,3)
    options=points if roof is None else np.vstack([points,roof.reshape(-1,3)])
    hull=sh.convex_hull(sh.multipoints(options[:,:2]))
    if sh.intersects(protected,hull):
        # A long, L-shaped building backs onto the Zermatt platform. Its
        # convex hull runs across the approach, the actual structure does
        # not. Check the projected triangles before excluding the building.
        parts=sh.polygons(options.reshape(-1,3,3)[:,:,:2])
        outline=sh.union_all(parts[sh.area(parts)>1.e-9])
        if outline.is_empty or sh.intersects(protected,outline):
            return 'envelope'
        hull=outline
    # Check every roof point against the same triangular surface as the
    # operating model. Reject cut-through hillside dwellings in this study.
    xy=np.unique(points[:,:2],axis=0)
    z=at(xy)
    bottom=points[:,2].min()
    if bottom-z.min()>3.:
        return 'unsupported'
    if points[:,2].max()-z.max()<.65:
        return 'buried'
    if roof is not None:
        edge=np.unique(roof.reshape(-1,3),axis=0)
        if (edge[:,2]-at(edge[:,:2])).min()<.18:
            return 'roof'
    # Extend the sub-grade ring only. Preserve the LV95 roof and every
    # above-ground coordinate. Sample intermediate points along long edges.
    wall=normals(solid)
    base=solid[:,:,2]<=bottom+.006
    edges=solid[(base.sum(axis=1)==2)&(np.abs(wall[:,2])<.01)]
    if not len(edges):
        return 'base'
    lines=edges[edges[:,:,2]<=bottom+.006].reshape(-1,2,3)[:,:,:2]
    u=np.linspace(0.,1.,17)[None,:,None]
    border=(lines[:,0:1]*(1.-u)+lines[:,1:2]*u).reshape(-1,2)
    base_height=min(bottom,min(z.min(),at(border).min())-.4)
    if bottom-base_height>3.5:
        return 'unsupported'
    solid=solid.copy()
    solid[:,:,2][base]=base_height
    return solid,hull,float(z.min()),float(z.max()),float(bottom-base_height)


def facade(solid,normal,ground,base,id_number):
    """Infer a regular window rhythm. Every corner must touch an actual face."""
    walls=np.abs(normal[:,2])<.01
    bottom=solid[:,:,2]<=base+.007
    candidates=np.flatnonzero(walls & (bottom.sum(axis=1)==2))
    high=solid[:,:,2].max()
    storey=2.78+((id_number*7)%5)*.085
    levels=np.arange(ground+1.48,high-.77,storey)
    if not len(levels):
        return []
    out=[]
    for i in candidates:
        a,b=solid[i,bottom[i],:2]
        size=float(np.linalg.norm(b-a))
        if size<2.12:
            continue
        t=(b-a)/size
        n=normal[i,:2]
        n=n/np.linalg.norm(n)
        count=max(1,int(size/2.40))
        # Windows should not spill over onto an adjacent gable or show
        # in mid-air above a lean-to.
        possible=solid[walls & ((normal[:,:2]@n)>.9995)]
        offset=(possible[:,:,:2]-a)@n
        possible=possible[np.max(np.abs(offset),axis=1)<.052]
        if not len(possible):
            continue
        u=(possible[:,:,:2]-a)@t
        h=possible[:,:,2]
        x,z=np.meshgrid((np.arange(count)+.5)*size/count,levels)
        columns=x.size
        cx,cz=x.flatten(),z.flatten()
        qx=cx[:,None]+np.array([-.77,.77,.77,-.77,0.])
        qz=cz[:,None]+np.array([-.88,-.88,.88,.88,0.])
        dx=np.roll(u,-1,axis=1)-u
        dz=np.roll(h,-1,axis=1)-h
        area=(qx.reshape(-1,1,1)-u)*dz-(qz.reshape(-1,1,1)-h)*dx
        inside=(area.min(axis=2)>=-1.e-4)|(area.max(axis=2)<=1.e-4)
        valid=inside.any(axis=1).reshape(columns,5).all(axis=1)
        out.extend((a[0]+t[0]*u0,a[1]+t[1]*u0,z0,n[0],n[1],id_number,j)
                   for j,(u0,z0,keep) in enumerate(zip(cx,cz,valid)) if keep)
    return out


def generate(path,ground):
    faces=load(path)
    line,protected=station_clearance()
    at=surface(ground)
    excluded=Counter()
    rejected=[]
    blocks,styles,records,windows,plots=[],[],[],[],[]
    for (number,layer),raw in faces.items():
        if layer: continue
        roof=faces.get((number,1))
        accepted=fit(raw,roof,at,protected)
        if isinstance(accepted,str):
            excluded[accepted]+=1
            rejected.append(number)
            continue
        shape,hull,ground_min,ground_max,extension=accepted
        base=shape[:,:,2].min()
        n=normals(shape)
        body=(number*7919+number//7)%WALLS
        colours=np.where(shape[:,:,2].max(axis=1)<ground_min+1.,STONE,body)
        if roof is None:
            colours[n[:,2]>.5]=SNOW
        panels=facade(shape,n,ground_min,base,number)
        count=len(panels)
        if count:
            windows.append(np.asarray(panels))
        if roof is not None:
            colours=np.concatenate((colours,np.where(normals(roof)[:,2]>.4,SNOW,EAVE)))
            shape=np.concatenate((shape,roof))
        records.append([number,len(shape),count,ground_min,ground_max,extension,line.distance(hull)])
        plots.append(hull)
        blocks.append(shape)
        styles.append(colours)
    panes=np.vstack(windows)
    # Reject basement windows, including those on a steep uphill wall.
    foot=at(panes[:,:2]+panes[:,3:5]*.22)
    mask=panes[:,2]-foot>.91
    # Avoid party walls and duplicates where the source models two
    # adjoining wings as separate solids or a wall has extra triangles.
    m=np.asarray([row[0] for row in records])
    tree=sh.STRtree(plots)
    near,other=tree.query(sh.points(panes[:,:2]+panes[:,3:5]*.15),
                          predicate='dwithin',distance=.47)
    mask[near[panes[near,5]!=m[other]]]=False
    pairs=cKDTree(panes[:,:3]).query_pairs(1.73,output_type='ndarray')
    for i,j in pairs:
        if not mask[i] or not mask[j]: continue
        if np.linalg.norm(panes[i,:3]-panes[j,:3])<.1 or panes[i,3:5]@panes[j,3:5]>.98:
            mask[j]=False
    panes=panes[mask]
    # Only decorate eligible upper storeys with short timber balconies.
    # Leave the platform envelope and neighbouring houses clear.
    fronts=panes[:,:2]+panes[:,3:5]*.99
    free=(panes[:,2]-at(fronts)>3.4)&(panes[:,4]<.42)
    free&=~sh.contains_xy(protected.buffer(1.22),*fronts.T)
    near,other=tree.query(sh.points(fronts),predicate='dwithin',distance=1.32)
    free[near[panes[near,5]!=m[other]]]=False
    free&=(panes[:,5].astype(int)%4!=1)
    for i,j in cKDTree(np.column_stack((fronts,panes[:,2]))).query_pairs(2.25,output_type='ndarray'):
        if free[i] and free[j]:free[j]=False
    surviving=Counter(panes[:,5].astype(int))
    for row in records:
        row[2]=surviving[row[0]]
    print('Displayed',len(records),'houses;',dict(excluded),'excluded;',len(panes),'illustrative windows.')
    return dict(tri=np.concatenate(blocks).astype('<f4'), materials=np.concatenate(styles).astype('u1'),
                windows=panes.astype('<f4'),records=np.asarray(records),palette=np.asarray(PALETTE),
                ledges=free,rejected=np.asarray(rejected,dtype='<i4'))


if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('buildings',type=Path)
    p.add_argument('surface',type=Path)
    p.add_argument('destination',type=Path)
    args=p.parse_args()
    if args.destination.exists():
        raise FileExistsError(args.destination)
    result=generate(args.buildings,args.surface)
    with args.destination.open('xb') as f:
        np.savez_compressed(f,**result)
