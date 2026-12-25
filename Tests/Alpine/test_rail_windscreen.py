"""Ray-check the leading eye, destination and beam origins against the reviewed train."""
from pathlib import Path
import argparse
import numpy as np

from test_rail_sightlines import rail_vehicle,unobstructed


def run(file):
    samples=np.loadtxt(file)
    assert samples.shape==(1650,7)
    groups=list(rail_vehicle.batches(rail_vehicle.GLB))
    for frame,way in enumerate((1,-1)):
        opaque,glass,lens=[],[],[]
        for (host,paint,kind),points,faces in groups:
            if host!=frame:continue
            t=points['point'][faces].astype(float)
            near=t[(way*t[:,:,0]).max(axis=1)>1480.]
            bucket=lens if paint==0xcce4ec else glass if kind==1 else opaque
            bucket.append(near)
        body=np.concatenate(opaque)
        covers=np.concatenate(lens)
        panes=np.concatenate(glass)
        assert len(covers)==708
        windshield=body[(body[:,:,2].max(axis=1)>165.) & (body[:,:,2].min(axis=1)<302.)]
        data=samples[samples[:,0]==way,1:]
        assert len(data)==825 and len(np.unique(data,axis=0))>=140
        eye=data[0,:3]
        for axis in np.eye(3):
            for sign in (1.,-1.):
                assert unobstructed(body,eye,sign*axis*13.),(way,axis,sign)
        for x,y,z,u,v,w in np.unique(data,axis=0):
            ray=np.array([u,v,w])
            assert np.allclose([x,y,z],eye)
            assert unobstructed(windshield,eye,ray),(way,eye,ray)
            assert not unobstructed(panes,eye,ray),(way,eye,ray,'no windscreen')
        # The lit label sits on the cabin side of the clear cover. Rays
        # to the passenger must meet the lens and miss opaque geometry.
        for offset in (-50.,-25.,0.,25.,50.):
            for z in (319.,323.,327.):
                start=np.array([way*1679.8,offset,z])
                ray=np.array([way*560.,0.,-85.])
                assert unobstructed(body,start,ray),(way,offset,z)
                assert not unobstructed(covers,start,ray),(way,offset,z)
        for side in (1.,-1.):
            start=np.array([way*1681.5,side*109.1,71.2])
            for dy in (-100.,0.,100.):
                ray=np.array([way*1250.,dy,-71.2])
                assert unobstructed(body,start,ray),(way,side,dy)
        print('End',frame,'clear through real windscreen',len(data),'samples',
              len(np.unique(data,axis=0)),'distinct. Lettering and beam exits clear.')


if __name__=='__main__':
    cli=argparse.ArgumentParser()
    cli.add_argument('rays',type=Path)
    run(cli.parse_args().rays)
