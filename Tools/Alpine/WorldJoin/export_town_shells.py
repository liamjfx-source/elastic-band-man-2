"""Deterministic numeric native shell export from the exact R48 town study.
All geometry reflects the swisstopo survey; color/facade assignments are design
study metadata. No doors, business identity, interior or access is implied.
"""
import argparse, hashlib, json, struct
from pathlib import Path
import numpy as np

MAGIC=b'ZMT1'
COUNTS=(1309,293134,52684,21)
def sha(b):return hashlib.sha256(b).hexdigest()
def build(source,target):
    with np.load(source,allow_pickle=False) as d:
        tri=d['tri'];mat=d['materials'];windows=d['windows'];rows=d['records'];palette=d['palette'];ledges=d['ledges']
        assert (len(rows),len(tri),len(windows),len(palette))==COUNTS
        if tri.shape!=(COUNTS[1],3,3) or mat.shape!=(COUNTS[1],) or rows.shape!=(COUNTS[0],7):
            raise ValueError("Unexpected R48 data shape")
        if windows.shape!=(COUNTS[2],7) or ledges.shape!=(COUNTS[2],) or not np.isfinite(tri).all() or not np.isfinite(windows).all():
            raise ValueError("Malformed R48 town")
        if mat.min()<0 or mat.max()>=len(palette):raise ValueError("Invalid palette slot")
        # Millimetres, east/north/up relative to LV95 2624080,1094420/LN02 2800.
        vertices=np.rint(tri*1000).astype('<i4')
        ids=rows[:,0].astype('<u4')
        counts=rows[:,1].astype('<u4')
        if len(set(ids.tolist()))!=COUNTS[0] or int(counts.sum())!=len(tri) or counts.min()==0:
            raise ValueError("Invalid source group partition")
        offsets=np.r_[0,np.cumsum(counts,dtype=np.uint64)[:-1]].astype('<u4')
        groups=np.column_stack((ids,offsets,counts)).astype('<u4')
        rgb=bytes(component for code in palette for component in bytes.fromhex(str(code)))
        # Header + palette padded to 4 bytes + group ranges + triangle vertices
        # + 1-byte material per triangle, padded + illustrative facade geometry.
        header=struct.pack('<4s5I',MAGIC,1,*COUNTS)
        body=header+rgb+bytes(-len(rgb)%4)+groups.tobytes()+vertices.tobytes()+mat.tobytes()+bytes(-len(mat)%4)
        # Preserve the separately generated, explicitly non-survey window metadata.
        body+=windows.astype('<f4').tobytes()+ledges.astype('u1').tobytes()
    target=Path(target)
    with target.open('xb') as f:f.write(body)
    info={"schema":1,"source":"swissBUILDINGS3D 3.0 Beta, 2020 edition; R48 #44 station-setting fit",
          "origin_m":[2624080,1094420,2800],"axes":"mm east, north, up",
          "building_count":COUNTS[0],"triangles":COUNTS[1],"illustrative_window_count":COUNTS[2],
          "palette":COUNTS[3],"sha256":sha(body),"bytes":len(body),
          "source_arrays_sha256":{"triangles":sha(tri.tobytes()),"materials":sha(mat.tobytes()),
           "records":sha(rows.tobytes()),"windows":sha(windows.tobytes())},
          "collision":"not installed; fixture shells are not enterable until separate doors and interiors are authored",
          "credits":["Federal Office of Topography swisstopo","© OpenStreetMap contributors, ODbL 1.0 (exclusion envelopes and route context)"]}
    with target.with_suffix('.json').open('x',encoding='utf8') as f:json.dump(info,f,indent=2)
    print(json.dumps(info,indent=2))
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('source',type=Path);p.add_argument('target',type=Path);a=p.parse_args()
    build(a.source,a.target)
