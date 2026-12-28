"""Separate ODbL layer for railway review images around Zermatt.

Drape on the actual R48 mesh. These surfaces are illustrative, without
collisions or an assertion that a mapped way is open to the public.
"""
import argparse
from collections import defaultdict
from hashlib import sha256
import json
from pathlib import Path

import numpy as np
import shapely as sh

from rail_woodland import GROUND, Ground, digest
from swiss_station import CENTRE, DATA

INPUT=DATA/'valley_paths.json'
SOURCE='f49b99e01ce3153df243d66d84f948fe2dcedef98691dd68c9d68932415c60ca'
CLIP=sh.box(-1290.,595.,900.,3550.)
WIDTH={'river':9.6,'stream':2.3,'lane':4.3,'pedestrian':4.9,'track':2.8,
       'steps':1.45,'footway':1.8,'path':1.13}


def subset(source):
    old=source.read_bytes()
    if sha256(old).hexdigest()!='9f5c495ec568512404f82ba27a01e48310770ff1bef12ae8d25ae9adddf5b40f':
        raise ValueError('Use the original extract_routes.py snapshot')
    data=json.loads(old)
    if data['sha256']!=SOURCE or data['crs']!='EPSG:2056':
        raise ValueError('Different Swiss inputs')
    out={k:data[k] for k in ('source','timestamp','sha256','crs')}
    out.update(origin=CENTRE[:2].tolist(),axes='cm east and north',ways=[])
    for number,tags,coords in data['context']:
        if tags.get('tunnel','no')!='no' or len(coords)<2:
            continue
        kind=tags.get('highway')
        if kind in ('residential','service','living_street','unclassified'):
            kind='lane'
        if tags.get('natural')=='wood' or tags.get('landuse')=='forest':
            kind='wood'
        elif tags.get('waterway') in ('river','stream'):
            kind=tags['waterway']
        if kind not in WIDTH and kind!='wood':
            continue
        area=kind=='wood' or tags.get('area')=='yes'
        bridge=tags.get('bridge','no')!='no'
        v=np.asarray(coords)-CENTRE[:2]
        geometry=sh.Polygon(v) if area else sh.LineString(v)
        if not sh.intersects(CLIP,geometry):
            continue
        out['ways'].append([number,kind,int(area),int(bridge),np.rint(v*100.).astype(int).tolist()])
    out['ways'].sort()
    return out


def ways(ref):
    if ref['sha256']!=SOURCE or ref['origin']!=CENTRE[:2].tolist() or ref['axes']!='cm east and north':
        raise ValueError('Wrong valley map')
    parts=defaultdict(list)
    for _,kind,area,bridge,coords in ref['ways']:
        v=np.asarray(coords)*.01
        if area:
            part=sh.Polygon(v).buffer(0)
        else:
            part=sh.LineString(v).buffer(WIDTH[kind]*.5,quad_segs=3)
        # Keeping bridges separate allows the channel to remain visible on
        # both sides of a higher crossing. Widths are visual estimates.
        group=('bridge' if bridge else 'trail' if kind in ('footway','steps','path','track')
               else 'square' if area and kind=='pedestrian' else kind)
        parts[group].append(sh.intersection(part,CLIP))
    return {k:sh.union_all(v) for k,v in parts.items()}

# Ordered from ground to bridge deck. The slight offsets are for rendering
# coplanar layers only and should never be used as physical walk surfaces.
LAYERS=(('trail',.038,'b6afa3'),('lane',.053,'77736f'),('pedestrian',.065,'9f968a'),
        ('square',.077,'ac9986'),('bank',.094,'797676'),('water',.111,'347487'),
        ('bridge',.155,'756457'))


def surface(raw):
    if digest(raw)!=GROUND:
        raise ValueError('Different terrain')
    return Ground(raw,(-130000.,-360000.,95000.,-55000.))


def projected(surface,cover):
    """Intersect the polygon with complete ground triangles before lifting."""
    xy=surface.p[:,:2]*[.01,-.01]
    triangles=sh.polygons(xy[surface.tri.triangles])
    tree=sh.STRtree(triangles)
    hist=[]
    batches=[]
    for index,(name,h,_) in enumerate(LAYERS):
        pieces=sh.get_parts(cover[name])
        row,cell=tree.query(pieces,predicate='intersects')
        clipped=sh.intersection(pieces[row],triangles[cell])
        # GEOS constrained triangulation preserves courtyard holes and
        # does not jump over bends. Filter zero-area tangencies at edges.
        clipped=clipped[sh.area(clipped)>1.e-7]
        faces=sh.get_parts(sh.constrained_delaunay_triangles(clipped))
        faces=sh.orient_polygons(faces[sh.area(faces)>1.e-7])
        local=sh.get_coordinates(faces).reshape(-1,4,2)[:,:3].reshape(-1,2)
        z=surface.sample(local*[100.,-100.])[0]*.01+h
        if abs(sh.area(faces).sum()-cover[name].area)>.05:
            raise ValueError('Lost road area '+name)
        data=np.column_stack([local,z]).reshape(-1,3,3)
        batches.append(data)
        hist.append([index,len(data),cover[name].area,h])
    return np.concatenate(batches).astype('<f4'),np.asarray(hist)


def public_space(areas):
    # Modelled geometry is kept clear of the platform and its ramp in the
    # review scene. Paths underneath the railway remain off the track bed.
    line=json.loads((DATA/'rail_profile.json').read_bytes())
    route=np.asarray(line['points_cm'])[:,:2]*[.01,-.01]
    rail=sh.LineString(route).buffer(1.35)
    water=sh.union_all([areas['river'],areas['stream']])
    bank=water.buffer(1.1,quad_segs=3)
    zones=dict(areas,water=water,bank=bank)
    return {name:zones[name].difference(rail) if name not in ('water','bank') else zones[name]
            for name,_,_ in LAYERS}


def gardens(buildings,areas,model):
    # A purely visual scatter. Trees inside the crop are screened against
    # the houses, the path edges and the rail envelope before drawing.
    from scipy.spatial import cKDTree
    from station_setting import station_clearance

    def extents(catalog):
        entry=0
        for _,count,*_ in catalog['records']:
            end=entry+int(count)
            pts=catalog['tri'][entry:end,:,:2].reshape(-1,2)
            yield sh.convex_hull(sh.multipoints(pts))
            entry=end

    with np.load(buildings,allow_pickle=False) as packed:
        houses=list(extents({'records':packed['records'],'tri':packed['tri']}))
    _,station=station_clearance()
    platform=sh.Point(-29.593,2539.895).buffer(39.)
    forest=areas['wood']
    blocked=sh.STRtree(houses+[station,platform]+[v for k,v in areas.items() if k!='wood'])
    existing=np.asarray(json.loads((DATA/'rail_stand.json').read_bytes())['trees'])
    use=sh.contains_xy(CLIP,existing[:,0]*.01,-existing[:,1]*.01)
    existing=existing[use]
    xy=existing[:,:2]*[.01,-.01]
    conflicts=blocked.query(sh.points(xy),predicate='dwithin',distance=existing[:,4]*.01+.28)[0]
    keep=np.ones(len(xy),bool)
    keep[conflicts]=False
    existing=existing[keep]
    xy=xy[keep]
    rng=np.random.Generator(np.random.PCG64(54858957))
    # Dense forest inside the mapped patches. Sparse garden trees outside.
    u,v=np.mgrid[-1285.:896.:5.,600.:3541.:5.]
    proposals=np.column_stack([u.ravel(),v.ravel()])
    proposals+=rng.uniform(-1.68,1.68,proposals.shape)
    canopy=sh.contains_xy(forest,*proposals.T)
    z,slope=model.sample(proposals*[100.,-100.])
    x,y=proposals.T
    grove=.5*np.sin(.048*x+.023*y)+.45*np.sin(.105*y-.033*x)+.32*np.cos(.132*x+.09*y)
    density=np.where(canopy,.82,np.where(grove>.77,.19,.018))
    chosen=(rng.uniform(size=x.size)<density)&(slope<1.02)&(z<-51500.)
    xy0=proposals[chosen]
    # Preserve a gap around the existing stand, including the crowns.
    empty=cKDTree(xy).query(xy0)[0]>5.5
    conflicts=blocked.query(sh.points(xy0),predicate='dwithin',distance=3.25)[0]
    empty[conflicts]=False
    keep=xy0[empty]
    mask=canopy[chosen][empty]
    h=rng.uniform(.59,1.18,len(keep))*np.where(mask,14.,10.)
    radius=h*rng.uniform(.11,.165,len(keep))
    # Thin any remaining pairs whose projected crowns would intersect.
    pairs=cKDTree(keep).query_pairs(5.7,output_type='ndarray')
    mask=np.ones(len(keep),bool)
    for i,j in pairs:
        if mask[i] and mask[j] and np.linalg.norm(keep[i]-keep[j])<radius[i]+radius[j]+.18:
            mask[max(i,j)]=False
    xyz=np.rint(keep[mask]*[100.,-100.])
    roots=model.sample(xyz)[0]
    other=np.column_stack([xyz,roots,100.*h[mask],100.*radius[mask],
                           rng.integers(0,36000,len(roots)),rng.integers(0,6,len(roots))])
    print('Trees in valley',len(existing),'from the railway and',len(other),'for the study.')
    return np.vstack([existing,np.rint(other)]).astype('<i4')


def data(ground,buildings):
    ref=json.loads(INPUT.read_bytes())
    area=ways(ref)
    model=surface(ground.read_bytes())
    paths=public_space(area)
    geometry,stats=projected(model,paths)
    print(len(ref['ways']),'OSM ways.',len(geometry),'triangles.')
    if buildings is not None:
        trees=gardens(buildings,area,model)
    else:
        trees=np.empty((0,7),dtype='<i4')
    return dict(routes=geometry,layers=stats,dyes=np.asarray([row[2] for row in LAYERS]),trees=trees)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('ground',type=Path)
    cli.add_argument('destination',type=Path)
    cli.add_argument('--check-snapshot',type=Path)
    cli.add_argument('--gardens',type=Path,help='Use this fitted station archive to screen the trees')
    args=cli.parse_args()
    if args.check_snapshot and subset(args.check_snapshot)!=json.loads(INPUT.read_bytes()):
        raise ValueError('Wrong geodata subset')
    if args.destination.exists():
        raise FileExistsError(args.destination)
    scene=data(args.ground,args.gardens)
    with args.destination.open('xb') as output:
        np.savez_compressed(output,**scene)
