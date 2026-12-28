"""Clip OSM woodlands, including inner rings, to the R48 landscape.

Input is the same Geofabrik Switzerland snapshot as the operating alignment.
Only derived forest masks leave this process. No building geometry, names,
private locations, user metadata or textures are retained.
"""
import argparse
from collections import Counter
import hashlib
import json
from pathlib import Path

import numpy as np
import osmium as osm
from pyproj import Transformer
import shapely as sh

from route_guides import DATA, CENTRE, NOTICE, write

LV=Transformer.from_crs(4326,2056,always_xy=True)
LOCK='f49b99e01ce3153df243d66d84f948fe2dcedef98691dd68c9d68932415c60ca'
SHAPES=(('natural','wood'),('landuse','forest'),('natural','water'),('waterway','riverbank'))
KEYS=('natural','landuse','waterway','railway','aerialway','piste:type','building','highway')


def local(node):
    return node.location.valid() and 7.655<node.lon<7.860 and 45.914<node.lat<46.074


def project(ring):
    a=np.array([(n.lon,n.lat) for n in ring])
    x,y=LV.transform(a[:,0],a[:,1])
    return np.rint(np.column_stack((x-CENTRE[0],CENTRE[1]-y))*100.)*.01


def areas(geom):
    if geom.is_empty:return
    if geom.geom_type=='Polygon':
        yield geom
    elif geom.geom_type in ('MultiPolygon','GeometryCollection'):
        for g in geom.geoms:yield from areas(g)


def read(source):
    with source.open('rb') as f:
        if hashlib.file_digest(f,'sha256').hexdigest()!=LOCK:raise ValueError('Use the reviewed OSM snapshot')
    raw=json.loads((DATA/'rail_profile.json').read_bytes())
    line=sh.LineString(np.array(raw['points_cm'])[:,:2]*.01)
    clip=line.buffer(330.)
    border=clip.buffer(95.)
    sh.prepare(border)
    forests=[]
    cuts=[]
    counts=Counter()
    reader=(osm.FileProcessor(source).with_locations('flex_mem')
            .with_areas(osm.filter.TagFilter(*SHAPES))
            .with_filter(osm.filter.EntityFilter(osm.osm.AREA|osm.osm.WAY))
            .with_filter(osm.filter.KeyFilter(*KEYS)))
    for item in reader:
        if item.is_area():
            cover=item.tags.get('natural')=='wood' or item.tags.get('landuse')=='forest'
            if not cover and item.tags.get('natural')!='water' and item.tags.get('waterway')!='riverbank':
                continue
            for outer in item.outer_rings():
                if len(outer)<4 or not local(outer[0]):continue
                shape=sh.make_valid(sh.Polygon(project(outer),[project(inner) for inner in item.inner_rings(outer)]))
                if not sh.intersects(border,shape):continue
                if cover:
                    counts['forest_polygons']+=1
                    counts['forest_holes']+=len(list(item.inner_rings(outer)))
                    forests.extend(areas(shape))
                else:
                    counts['water']+=1
                    cuts.append(shape.buffer(4.))
        elif item.is_way():
            points=item.nodes
            if len(points)<2 or not local(points[0]):continue
            k=next((t for t in ('piste:type','aerialway','railway','building','highway','waterway') if t in item.tags),None)
            if not k or not all(n.location.valid() for n in points):continue
            path=project(points)
            geom=sh.LineString(path)
            if not sh.intersects(border,geom):continue
            if k=='building' and len(path)>=4 and geom.is_ring:geom=sh.make_valid(sh.Polygon(path))
            width={'aerialway':12.,'piste:type':19.,'railway':10.,'waterway':6.,
                   'building':8.,'highway':(4.5 if item.tags[k] in ('footway','path','steps') else 8.)}[k]
            cuts.append(geom.buffer(width,quad_segs=3))
            counts[k]+=1
    if not forests or not cuts:raise ValueError('Missing forest or access geometry')
    woods=sh.intersection(sh.union_all(forests),clip)
    # Permit individual crowns only outside vegetation-free corridors and
    # a conservative buffer around the actual delivery alignment.
    clear=sh.union_all([*cuts,line.buffer(12.)])
    remain=sh.set_precision(woods.difference(clear),.1)
    def encode(ring):return np.rint(np.array(ring.coords)*100.).astype(int).tolist()
    polygons=[[encode(piece.exterior),*[encode(inner) for inner in piece.interiors]]
              for piece in areas(remain) if piece.area>=65.]
    polygons.sort(key=lambda a:tuple(a[0][0]))
    return dict(schema=1,licence=NOTICE,pbf_sha256=LOCK,
        source_timestamp=reader.header.get('osmosis_replication_timestamp'),
        centre_lv95_m=list(CENTRE),units='centimetres east south',radius_m=330,
        area_before_m2=round(woods.area),area_after_m2=round(sum(sh.Polygon(p[0],p[1:]).area for p in polygons)*.0001),
        input_counts=dict(sorted(counts.items())),polygons=polygons)


if __name__=='__main__':
    cli=argparse.ArgumentParser(description=__doc__)
    cli.add_argument('source',type=Path)
    cli.add_argument('output',type=Path)
    args=cli.parse_args()
    result=read(args.source)
    print({k:v for k,v in result.items() if k!='polygons'},'pieces',len(result['polygons']))
    write(args.output,result)
