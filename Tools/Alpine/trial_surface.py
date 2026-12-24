"""Lightweight mesh for a cold-start UE rail trial with no private map.

Includes every original 5 m lattice vertex in the operating corridor, both
termini, and the summit. One triangulation joins the density bands. Each
triangle is clockwise from above, like the game's East Reaches generator.
"""
import argparse
import hashlib
import json
from pathlib import Path
import struct
import numpy as np
from scipy.spatial import cKDTree, Delaunay

from embed_rail import PROFILE, profile_bytes
from landscape import N, load_height, sha
from staging import SPAN, STEP, Z_SCALE

ROOT=Path(__file__).resolve().parents[2]
RECEIPT=ROOT/'Design/Alpine/rail_bed.json'
HEADER=struct.Struct('<4sIII')
VERTEX=np.dtype([('p','<i4',3),('n','<i2',3),('band','<u2')])
FACE=np.dtype([('corners','<u4',3),('band','<u4')])
BANDS=10


def select(terrain,profile):
    # Avoid a 4033² coordinate table by querying narrow strips.
    tree=cKDTree(np.array(profile['points_cm'])[:,:2])
    xx=[];yy=[]
    for y0 in range(0,N,96):
        y,x=np.mgrid[y0:min(y0+96,N),0:N]
        x=x.ravel();y=y.ravel()
        near=np.zeros(len(x),dtype=bool)
        e=x*STEP-SPAN
        s=y*STEP-SPAN
        # Near the summit a small extra patch retains the iconic silhouette.
        summit=(e+703000.)**2+(s-274500.)**2
        near|=summit<40000.**2
        near|=(summit<150000.**2) & (x%3==0)&(y%3==0)
        near|=(x%16==0)&(y%16==0)
        lo,hi=tree.mins-125000.,tree.maxes+125000.
        region=(e>=lo[0])&(e<=hi[0])&(s>=lo[1])&(s<=hi[1])
        indices=np.flatnonzero(region)
        if len(indices):
            d=tree.query(np.stack((e[indices],s[indices]),axis=1),distance_upper_bound=125000.)[0]
            near[indices]|=(d<13000.)|((d<42000.)&(x[indices]%3==0)&(y[indices]%3==0))|(
                (d<125000.)&(x[indices]%7==0)&(y[indices]%7==0))
        xx.append(x[near]);yy.append(y[near])
    i=np.concatenate(xx); j=np.concatenate(yy)
    data=np.zeros(len(i),VERTEX)
    data['p'][:,0]=i*STEP-SPAN
    data['p'][:,1]=j*STEP-SPAN
    data['p'][:,2]=np.rint((terrain[j,i].astype(float)-32768)*Z_SCALE)
    def gradient(dx,dy):
        a=terrain[np.clip(j+dy,0,N-1),np.clip(i+dx,0,N-1)].astype(float)
        b=terrain[np.clip(j-dy,0,N-1),np.clip(i-dx,0,N-1)].astype(float)
        return (b-a)*Z_SCALE/(2.*STEP)
    nx=gradient(1,0)
    ny=gradient(0,1)
    normals=np.column_stack((nx,ny,np.ones(len(i))))
    data['n']=np.rint(32760*normals/np.linalg.norm(normals,axis=1)[:,None])
    z=data['p'][:,2]*.01+2800.
    slope=np.hypot(nx,ny)
    patch=.55*np.cos(i*.086+j*.035)+.28*np.sin(j*.195)+.17*np.sin(i*.64-j*.36)
    band=np.select([slope>1.50+patch*.24,slope>.99+patch*.16,z<1750.+patch*44.,
                    z<2060.+patch*100.,z<2180.+patch*140.,z<2450.+patch*80.,slope>.7,
                    z>3100.,patch>.2],[0,1,2,3,4,5,6,7,8],default=9)
    data['band']=band.astype(np.uint16)
    return data


def triangles(data):
    xy=data['p'][:,:2].astype(float)
    faces=Delaunay(xy).simplices[:,[0,2,1]]
    # Canonical first vertex and triangle order keep the data stable.
    first=np.argmin(faces,axis=1)
    faces=np.take_along_axis(faces,(np.arange(3)+first[:,None])%3,axis=1)
    faces=faces[np.lexsort((faces[:,2],faces[:,1],faces[:,0]))]
    result=np.zeros(len(faces),FACE)
    result['corners']=faces
    result['band']=np.median(data['band'][faces],axis=1).astype(np.uint32)
    delta=xy[faces[:,1:]]-xy[faces[:,:1]]
    area=delta[:,0,1]*delta[:,1,0]-delta[:,1,1]*delta[:,0,0]
    if not (np.min(area)>0 and np.sum(area)==2.*(SPAN*2)**2):
        raise ValueError('Overlapping, missing or inverted triangles')
    return result


def build(folder):
    receipt=json.loads(RECEIPT.read_bytes())
    profile=json.loads(PROFILE.read_bytes())
    source=folder/'Zermatt_R48_4033.png'
    terrain=load_height(source,N)
    if hashlib.sha256(profile_bytes(PROFILE)).hexdigest()!=receipt['profile_sha256'] or hashlib.sha256(terrain.tobytes()).hexdigest()!=receipt['height_sha256']:
        raise ValueError('Rebuild and recheck the corridor first')
    vertices=select(terrain,profile)
    faces=triangles(vertices)
    if len(vertices)>500000 or len(faces)>1000000:
        raise ValueError('Trial surface over budget')
    out=folder/'R48Ground.r48'
    raw=HEADER.pack(b'R48G',1,len(vertices),len(faces))+vertices.tobytes()+faces.tobytes()
    out.write_bytes(raw)
    metadata=dict(schema=1,vertices=len(vertices),faces=len(faces),source_sha256=receipt['height_sha256'],
                  digest=sha(out),bytes=len(raw),profile_sha256=receipt['profile_sha256'],
                  data_notice='Elevation and route credits in SOURCES.md')
    (folder/'R48Ground.json').write_text(json.dumps(metadata,indent=2)+'\n',encoding='utf8')
    print(metadata)
    return metadata


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('folder',type=Path)
    build(parser.parse_args().folder)
