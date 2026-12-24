"""Measured pre-placement terrain survey of ten OSM lift lines.
Not a tower design or native service acceptance; use the same world join and source mesh.
"""
import argparse, hashlib, json, math, struct
from pathlib import Path
from collections import defaultdict
import numpy as np
SOURCE_HASH="ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25"
C=math.cos(math.radians(35)); S=math.sin(math.radians(35))
def world(x,y,z):
    x-=31752.251453488374;y+=302000.
    return [45500+x*C-y*S,126600+x*S+y*C,z+121144.66]
class Ground:
    def __init__(self, path):
        data=path.read_bytes();assert hashlib.sha256(data).hexdigest()==SOURCE_HASH
        magic,version,n,f=struct.unpack_from('<IIII',data);assert (magic,version,n,f)==(0x47383452,1,249966,498922)
        v=np.frombuffer(data,dtype=np.dtype([('xyz','<i4',(3,)),('n','<i2',(3,)),('kind','<u2')]),count=n,offset=16)['xyz'].astype(float)
        tri=np.frombuffer(data,dtype='<u4',count=4*f,offset=16+20*n).reshape(-1,4)[:,:3]
        self.t=v[tri];self.bins=defaultdict(list)
        lo=np.floor(self.t[:,:,:2].min(1)/10000).astype(int);hi=np.floor(self.t[:,:,:2].max(1)/10000).astype(int)
        for i,(a,b) in enumerate(zip(lo,hi)):
            for x in range(a[0],b[0]+1):
                for y in range(a[1],b[1]+1): self.bins[x,y].append(i)
    def z(self,x,y):
        b=self.bins.get((math.floor(x/10000),math.floor(y/10000)))
        if not b:return None
        t=self.t[b];a=t[:,0];u=t[:,1]-a;v=t[:,2]-a
        d=u[:,0]*v[:,1]-u[:,1]*v[:,0];good=np.abs(d)>1e-8
        s=np.divide((x-a[:,0])*v[:,1]-(y-a[:,1])*v[:,0],d,out=np.zeros_like(d),where=good)
        p=np.divide(u[:,0]*(y-a[:,1])-u[:,1]*(x-a[:,0]),d,out=np.zeros_like(d),where=good)
        mask=good&(s>=-1e-8)&(p>=-1e-8)&(s+p<=1+1e-8)
        if not mask.any():return None
        return float(np.max((a[:,2]+s*u[:,2]+p*v[:,2])[mask]))
def survey(ground, doc):
    routes=[]
    for w in doc['ways']+doc['mixed_ways']:
        xy=np.array(w['xy_cm'],float)
        if w.get('reverse_for_trip'):xy=xy[::-1]
        chain=np.r_[0,np.cumsum(np.linalg.norm(np.diff(xy,axis=0),axis=1))]
        ds=np.unique(np.r_[np.arange(0,chain[-1],1000),chain])
        samples=[];missing=0
        for d in ds:
            i=min(len(xy)-2,max(0,int(np.searchsorted(chain,d,side='right')-1)))
            a,b=xy[i:i+2];vec=(b-a)/np.linalg.norm(b-a);normal=np.array([-vec[1],vec[0]])
            q=a+vec*(d-chain[i]); heights=[ground.z(*(q+j*normal)) for j in (-500,0,500)]
            if any(z is None for z in heights):missing+=1
            z=heights[1]
            samples.append({'distance_cm':round(float(d),2),'source_xy_cm':q.round(2).tolist(),'world_center_cm':None if z is None else [round(a,2) for a in world(*q,z)],'cross_ground_cm':[None if z is None else round(z+121144.66,2) for z in heights]})
        endpoints=[]
        for endpoint,sign,label in [(0,1,w['from']),(-1,-1,w['to'])]:
            p=xy[endpoint]; direction=xy[(1 if endpoint==0 else -2)]-p;direction/=np.linalg.norm(direction)
            normal=np.array([-direction[1],direction[0]]);grid=[]
            for run in (-1000,-500,0,500,1000):
                for side in (-600,-300,0,300,600):
                    q=p+run*direction+side*normal; z=ground.z(*q);grid.append(None if z is None else [round(a,2) for a in world(*q,z)])
            vals=[a[2] for a in grid if a is not None]
            endpoints.append({'label':label,'ground_samples':grid,'covered':len(vals),'grade_range_cm':round(max(vals)-min(vals),2) if vals else None})
        routes.append(dict(key=w['key'],from_station=w['from'],to_station=w['to'],plan_m=round(chain[-1]/100,2),reference_seconds=w.get('reference_seconds'),samples=samples,missing_samples=missing,endpoints=endpoints))
    return {'schema':1,'status':'TERRAIN_ONLY_NATIVE_BUILDING_CLEARANCE_AND_STATION_FIT_PENDING','source_hash':SOURCE_HASH,'routes':routes}
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('ground',type=Path);p.add_argument('gondolas',type=Path);p.add_argument('out',type=Path);a=p.parse_args()
    result=survey(Ground(a.ground),json.loads(a.gondolas.read_text()))
    a.out.write_text(json.dumps(result,separators=(',',':')))
    for s in result['routes']:
        print(s['key'],s['plan_m'],len(s['samples']),s['missing_samples'],[(e['label'],e['covered'],e['grade_range_cm']) for e in s['endpoints']])
