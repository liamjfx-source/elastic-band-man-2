"""Check a Blender study against the inputs, without loading a game build."""
import argparse
import json
from pathlib import Path
import sys
import numpy as np
import shapely as sh

sys.path.insert(0,str(Path(__file__).resolve().parents[2]/'Tools/Alpine'))
from swiss_station import load
from station_setting import station_clearance, surface
from valley_paths import INPUT, LAYERS, SOURCE


def structures(source,terrain,fitted):
    terrain_z=surface(terrain)
    faces=load(source)
    _,envelope=station_clearance()
    with np.load(fitted,allow_pickle=False) as packed:
        tri,records=packed['tri'],packed['records']
        materials=packed['materials']
        panes,ledges=packed['windows'],packed['ledges']
        omit=packed['rejected']
        assert len(packed['palette'])>materials.max()
    assert len(tri)==len(materials)==293134
    assert np.isfinite(tri).all() and np.isfinite(panes).all()
    visible=set(records[:,0].astype(int))
    assert len(omit)==len(set(omit))==177 and len(records)==len(visible)==1309
    assert not (visible&set(omit)) and visible|set(omit)=={n for n,l in faces if not l}
    # Both anonymous reference solids, plus the L-shaped station neighbour.
    assert {110004,110226,110063}<=visible and {110674,111176}<=set(omit)
    assert len(panes)==len(np.unique(panes[:,:3],axis=0))==records[:,2].sum()
    assert np.isin(panes[:,5],records[:,0]).all()
    assert np.max(np.abs(np.linalg.norm(panes[:,3:5],axis=1)-1.))<1.e-5
    # The 0.2 mm tolerance allows for the render cache's float precision.
    foot=terrain_z(panes[:,:2]+panes[:,3:5]*.22)
    assert np.min(panes[:,2]-foot)>.909
    front=panes[ledges,:2]+panes[ledges,3:5]*.99
    assert not np.any(sh.contains_xy(envelope.buffer(1.219),*front.T))
    assert np.min(panes[ledges,2]-terrain_z(front))>3.399
    assert np.count_nonzero(ledges)>10000
    cursor=0
    for row in records:
        n,count=int(row[0]),int(row[1])
        dst=tri[cursor:cursor+count]
        cursor+=count
        wall=faces[n,0]
        shell=dst[:len(wall)]
        # No horizontal shift. Only the sub-grade ring can extend down.
        assert np.max(np.abs(shell[:,:,:2]-wall[:,:,:2]))<.0002
        floor=wall[:,:,2].min()
        change=shell[:,:,2]-wall[:,:,2]
        assert np.max(change)<.0002 and np.min(change)>=-3.501
        assert np.max(np.abs(change[wall[:,:,2]>floor+.006]))<.0002
        assert floor-row[3]<=3. and row[5]<=3.5 and row[6]>5.25
        assert shell[:,:,2].min()<=row[3]-.399
        if (n,1) in faces:
            assert np.max(np.abs(dst[len(wall):]-faces[n,1]))<.0002
        else:
            assert count==len(wall)
    assert cursor==len(tri)
    print('PASS',len(records),'surveyed placements,',len(tri),'triangles,',len(panes),'windows,',
          int(np.count_nonzero(ledges)),'balcony candidates.',int(np.sum(records[:,5]>0)),'plinths extended.')


def routes(terrain,paths):
    raw=json.loads(INPUT.read_bytes())
    assert raw['sha256']==SOURCE and len({row[0] for row in raw['ways']})==len(raw['ways'])==792
    assert {22327676,141532425,295854710} <= {row[0] for row in raw['ways']}
    terrain_z=surface(terrain)
    with np.load(paths,allow_pickle=False) as packed:
        tri,layers,trees=packed['routes'],packed['layers'],packed['trees']
    assert tri.shape[1:]==(3,3) and np.isfinite(tri).all()
    assert len(layers)==len(LAYERS) and len(trees)>10000
    v=tri.astype(float)
    areas=np.cross(v[:,1]-v[:,0],v[:,2]-v[:,0])[:,2]*.5
    assert np.all(areas>0.)
    index=0
    for layer,((_,height,_),record) in enumerate(zip(LAYERS,layers)):
        assert int(record[0])==layer and record[3]==height
        count=int(record[1])
        assert abs(areas[index:index+count].sum()-record[2])<.25
        part=v[index:index+count]
        probes=np.hstack((part,part.mean(axis=1)[:,None,:])).reshape(-1,3)
        diff=probes[:,2]-terrain_z(probes[:,:2])
        assert np.max(np.abs(diff-height))<.001,(layer,diff.min(),diff.max())
        index+=count
    assert index==len(tri)
    tree_z=terrain_z(trees[:,:2]*[.01,-.01])
    assert np.max(np.abs(tree_z-trees[:,2]*.01))<.011
    assert np.all(trees[:,3:5]>0) and np.all((trees[:,6]>=0)&(trees[:,6]<6))
    print('PASS',len(tri),'ground-conforming faces,',len(trees),'roots and',len(raw['ways']),'source features.')


if __name__=='__main__':
    parser=argparse.ArgumentParser()
    parser.add_argument('ground',type=Path)
    parser.add_argument('survey',type=Path)
    parser.add_argument('fitted',type=Path)
    parser.add_argument('paths',type=Path)
    args=parser.parse_args()
    structures(args.survey,args.ground,args.fitted)
    routes(args.ground,args.paths)
