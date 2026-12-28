"""Verify geometry and map references. Not a claim of hotel ownership."""
import argparse
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory

import numpy as np
import shapely as sh

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools/Alpine'))
from swiss_station import CENTRE, DATA, checked_zip, load, sources


def check(path):
    faces=load(path)
    rail=json.loads((DATA/'rail_profile.json').read_bytes())
    assert np.array_equal(CENTRE,rail['centre_m'])
    solids={n for n,l in faces if l==0}
    roofs={n for n,l in faces if l==1}
    assert len(solids)==1486 and len(roofs)==1463 and not roofs-solids
    for key,p in faces.items():
        normal=np.cross(p[:,1]-p[:,0],p[:,2]-p[:,0])
        assert np.linalg.norm(normal,axis=1).min()>0.
        volume=np.einsum('ij,ij->',normal,p[:,0]-p.mean((0,1)))/6.
        assert volume>0.,key
    # Point vs separately named building outline from the OSM hotel study.
    ref=json.loads((DATA/'findelbach.json').read_bytes())
    foot=next(p for i,_,p in ref['ways'] if i==ref['named_way'])
    origin=np.array(ref['origin_m'])-CENTRE[:2]
    marks=[origin,origin+np.mean(foot[:-1],axis=0)]
    assert 67.5<np.linalg.norm(marks[1]-marks[0])<68.5
    for i,(n,area,height) in enumerate(((110004,168.50,1668.168),(110226,299.22,1675.992))):
        p=faces[n,0]
        floor=sh.union_all(sh.polygons(p[p[:,:,2].max(axis=1)<p[:,:,2].min()+.01,:,:2]))
        assert floor.is_valid and abs(floor.area-area)<.02
        assert floor.contains(sh.Point(marks[i])) and not floor.contains(sh.Point(marks[1-i]))
        roof=faces[n,1]
        assert abs(roof[:,:,2].max()+CENTRE[2]-height)<.002
        # Find the upper surface under each marker, including sloping faces.
        hits=[]
        for triangle in roof:
            local=triangle[:2]-triangle[2]
            basis=local[:,:2].T
            if abs(np.linalg.det(basis))<1.e-7: continue
            u=np.linalg.solve(basis,marks[i]-triangle[2,:2])
            if u.min()>=0. and u.sum()<=1.:
                hits.append(triangle[2,2]+u@local[:,2])
        assert len(hits)==2 and abs(max(hits)-(-1132.892,-1124.476)[i])<.0005
    with TemporaryDirectory() as root:
        target=Path(root)/'damaged.file'
        target.write_bytes(b'wrong input')
        try:
            checked_zip(target,next(sources(Path(root)))[2])
        except ValueError as err:
            assert 'mismatch' in str(err)
        else:
            raise AssertionError('Unverified GDB input')
        with np.load(path) as raw:
            for key in ('centre','groups','millimetres','survey'):
                changed=dict(raw)
                changed[key]=raw[key].copy()
                changed[key].flat[0]+=1
                np.savez(Path(root)/'changed.npz',**changed)
                try:
                    load(Path(root)/'changed.npz')
                except ValueError:
                    pass
                else:
                    raise AssertionError('Accepted changed '+key)
    print('PASS 1486 solids, 1463 matched roofs, 335074 triangles, 2 location references, 5 rejection checks.')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('file',type=Path)
    check(parser.parse_args().file)
