"""Export public swissBUILDINGS3D triangles near the Zermatt railway for Blender.

The local working file contains numeric geometry and layer groupings only.
Federal Office of Topography swisstopo. See Design/Alpine/SOURCES.md.
"""
import argparse
import hashlib
import json
from pathlib import Path
import zipfile

import numpy as np

DATA = Path(__file__).resolve().parents[2] / 'Art/Alpine/Data'
MANIFEST = DATA / 'swiss_stations.json'
# LV95, then axes in the Blender study are east, north and up in metres.
CENTRE = np.array([2624080., 1094420., 2800.])
BOUNDARY = (-1210., 650., 825., 3500.)
LAYERS = ('Building_solid', 'Roof_solid')
EXPECTED = ((1359, 1370), (440, 446))


def sources(folder):
    manifest = json.loads(MANIFEST.read_bytes())
    for number, row in enumerate(manifest['tiles']):
        key = '1348-' + str(11+number)
        stem = 'swissbuildings3d_3_0_2020_' + key
        name = stem + '_2056_5728.gdb.zip'
        url = 'https://data.geo.admin.ch/ch.swisstopo.swissbuildings3d_3_0/' + stem + '/' + name
        if number >= len(EXPECTED) or row['url'] != url or row['tile'] != key:
            raise ValueError('Unexpected swissBUILDINGS3D source')
        yield folder / name, url, row['sha256']


def checked_zip(path, expected):
    if path.stat().st_size > 100*1024**2:
        raise ValueError('Unexpected building tile size')
    with path.open('rb') as handle:
        if hashlib.file_digest(handle, 'sha256').hexdigest() != expected:
            raise ValueError('Building tile hash mismatch')
    # GDAL reads the GeoDatabase inside the checked ZIP in place.
    with zipfile.ZipFile(path) as archive:
        candidates = {x.split('.gdb/')[0]+'.gdb' for x in archive.namelist() if '.gdb/' in x}
        if len(candidates) != 1:
            raise ValueError('Expected a single GeoDatabase')
    return '/vsizip/' + str(path.resolve()) + '/' + candidates.pop()


def triangles(geometry):
    if geometry.GetGeometryName() not in ('TIN', 'MULTIPOLYGON'):
        raise ValueError('Expected a triangle set')
    out = []
    for i in range(geometry.GetGeometryCount()):
        patch = geometry.GetGeometryRef(i)
        ring = patch.GetGeometryRef(0).GetPoints()
        if patch.GetGeometryCount()!=1 or len(ring)!=4 or ring[-1]!=ring[0]:
            raise ValueError('Non-triangular GDB patch')
        out.append(ring[:3])
    data = np.asarray(out, float) - CENTRE
    if not out or data.shape[1:]!=(3,3) or not np.isfinite(data).all():
        raise ValueError('Malformed building triangle')
    return np.rint(data*1000.).astype('<i4')


def extract(folder, destination):
    from osgeo import gdal, ogr

    gdal.UseExceptions()
    ogr.UseExceptions()
    if destination.exists():
        raise FileExistsError(destination)
    xmin,ymin,xmax,ymax = BOUNDARY
    patches,rows,origins = [],[],[]
    seen, index, by_id = set(), 0, {}
    unmatched = 0
    tiles = list(sources(folder))
    if len(tiles)!=len(EXPECTED):
        raise ValueError('Both tiles required')
    for tile, (filename, _, digest) in enumerate(tiles):
        db = ogr.Open(checked_zip(filename,digest), 0)
        if db.GetDriver().GetName()!='OpenFileGDB':
            raise ValueError('Use the GDAL OpenFileGDB driver')
        for number,layer in enumerate(LAYERS):
            current = db.GetLayerByName(layer)
            if current.GetFeatureCount()!=EXPECTED[tile][number]:
                raise ValueError('Unexpected layer population')
            for item in current:
                key=item.GetField('UUID')
                shape=item.GetGeometryRef()
                x0,x1,y0,y1,_,_=shape.GetEnvelope3D()
                if number==0:
                    if key in seen:
                        raise ValueError('Repeated solid across tiles')
                    seen.add(key)
                    if not (xmin <= .5*(x0+x1)-CENTRE[0] <= xmax and
                            ymin <= .5*(y0+y1)-CENTRE[1] <= ymax):
                        continue
                    ident=(11+tile)*10000+item.GetFID()
                    by_id[key]=ident
                    origins.append((ident,int(item.GetField('HERKUNFT_JAHR') or 0)))
                elif key not in by_id:
                    # Do not attach a free-standing roof to another building.
                    unmatched+=int(key not in seen)
                    continue
                data=triangles(shape)
                rows.append((by_id[key],number,index,len(data)))
                patches.append(data)
                index+=len(data)
        db=None
    print('Within crop',len(origins),'solids,',len(rows)-len(origins),'matched roofs,',
          index,'triangles. Excluded',unmatched,'unmatched roofs across both tiles.')
    with destination.open('xb') as handle:
        np.savez_compressed(handle, centre=CENTRE, survey=np.asarray(origins,'<i4'),
                            groups=np.asarray(rows,'<i4'), millimetres=np.concatenate(patches))


def load(path):
    # Check the reconstructed geometry, independently of the ZIP container
    # and archive creation timestamps. No code or pickled values are loaded.
    with np.load(path,allow_pickle=False) as extracted:
        if not np.array_equal(extracted['centre'],CENTRE):
            raise ValueError('Wrong railway origin')
        groups=extracted['groups']
        survey=extracted['survey']
        patches=extracted['millimetres']
    locked=((groups,(2949,4),'e1657cb1aad1e4c250e8ea42b2f65fe6a026ee3574c73aa08a4d251adfcc2f23'),
            (survey,(1486,2),'930514b112b3f96c38624283f6e4a4dbcb6d053cb8178372324d6fcc42c206fc'),
            (patches,(335074,3,3),'c5ffb61c4a48b1697b684d0d5032d6b8dedf337f0882cc05d4258edb5720296b'))
    for data,shape,digest in locked:
        if data.dtype!='<i4' or data.shape!=shape or hashlib.sha256(data.tobytes()).hexdigest()!=digest:
            raise ValueError('Unexpected FileGDB conversion. Check source edition, GDAL and coordinates.')
    # Both layers use inward-facing triangles. Reverse winding once in
    # Blender's right-handed east/north frame. Keep all geometry in metres.
    return {(int(n),int(kind)):patches[a:a+b,::-1].astype(float)*.001 for n,kind,a,b in groups}


def main():
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('tile_directory',type=Path)
    parser.add_argument('destination',type=Path)
    parser.add_argument('--fetch', action='store_true',help='Download missing files from the pinned STAC collection')
    args=parser.parse_args()
    if args.fetch:
        from urllib.request import urlopen
        args.tile_directory.mkdir(exist_ok=True,parents=True)
        for path,url,digest in sources(args.tile_directory):
            if path.exists():
                continue
            with urlopen(url,timeout=90) as response:
                data=response.read(100*1024**2+1)
            if hashlib.sha256(data).hexdigest()!=digest:
                raise ValueError('Unexpected response for '+url)
            with path.open('xb') as out:
                out.write(data)
    extract(args.tile_directory,args.destination)
    load(args.destination)


if __name__=='__main__':
    main()
