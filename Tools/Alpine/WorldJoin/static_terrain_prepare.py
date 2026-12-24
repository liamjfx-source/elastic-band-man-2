"""Partition verified 35-degree R48 terrain into static-mesh source tiles."""
import argparse, hashlib,json,math,struct
from pathlib import Path
from collections import defaultdict
import numpy as np
SHA="ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25"
ANGLE=math.radians(35)
C,S=math.cos(ANGLE),math.sin(ANGLE)
Z_OFFSET=121144.66
SRC=(-611944,-451421,600891,896047)
MAIN=(-120000,-25800,240000,126600)
TILE=200000
def clip(poly,axis,edge,greater):
    out=[]
    if not poly:return out
    for a,b in zip(poly,poly[1:]+poly[:1]):
        ia=a[axis]>=edge if greater else a[axis]<=edge
        ib=b[axis]>=edge if greater else b[axis]<=edge
        if ia!=ib:
            t=(edge-a[axis])/(b[axis]-a[axis])
            p=a+t*(b-a);p[axis]=edge;out.append(p)
        if ib:out.append(b)
    return out
def rotate(p):
    q=p.copy();x,y=p[0]-31752.251453488374,p[1]+302000.
    q[0]=45500+x*C-y*S;q[1]=126600+x*S+y*C
    q[3]=p[3]*C-p[4]*S;q[4]=p[3]*S+p[4]*C
    return q
def emit(poly,batches):
    if len(poly)<3:return
    for i in range(1,len(poly)-1):
        tri=np.stack([poly[0],poly[i],poly[i+1]])
        if np.linalg.norm(np.cross(tri[1,:3]-tri[0,:3],tri[2,:3]-tri[0,:3]))<.001:continue
        mid=tri[:,:2].mean(axis=0);key=tuple(np.floor(mid/TILE).astype(int))
        batches[key].append(tri)
def rgbfield(x,y,z,n):
    # same R48Scree appearance with the original source coordinate frame.
    z=2800.+z*.01;x=x*.01;y=y*.01
    up=n[:,2]/32760.;aspect=n[:,1]/32760.
    def ease(a,b,v):
        t=np.clip((v-a)/(b-a),0,1);return t*t*(3-2*t)
    def lerp(a,b,t):return np.asarray(a)+(np.asarray(b)-np.asarray(a))*t[:,None]
    ridge=.45*np.sin(x*.011+y*.007+z*.015)+.31*np.cos(z*.036-x*.018)+.24*np.sin(x*.049-y*.032)
    seam=.46*np.sin(z*.152+y*.084)+.31*np.cos(x*.136-y*.114)+.23*np.sin(z*.265-x*.136+y*.113)
    ledge=ease(.53,.88,up+.066*ridge+.053*seam)
    forest=ease(1680,1930,z+76*ridge)*(1-ease(1975,2250,z+46*seam))
    frost=ease(2030,2450,z-126*ridge-103*aspect+66*seam)
    drift=ease(2500,3380,z+184*ridge+120*seam)
    rock=lerp([71,68,70],[153,143,134],.46+.34*seam+.13*ridge)
    meadow=lerp([94,106,78],[152,160,108],.55+.31*ridge+.14*seam)
    under=lerp([54,75,63],[104,123,86],.52+.25*seam+.22*ridge)
    pasture=lerp(meadow,under,forest)
    ice=lerp([157,178,193],[219,231,241],.55+.23*ridge+.19*seam)
    snow=lerp(ice,[239,243,247],drift*.67)
    rocks=ease(.49,.78,up+.075*seam+.065*aspect+.09*drift)
    srgb=np.clip(lerp(lerp(rock,pasture,ledge),snow,frost*rocks)/255.,0,1)
    return np.where(srgb<=.04045,srgb/12.92,((srgb+.055)/1.055)**2.4)
def build(path,out):
    raw=path.read_bytes()
    if hashlib.sha256(raw).hexdigest()!=SHA:raise ValueError("unexpected ground")
    magic,version,n,m=struct.unpack_from('<4I',raw)
    assert (magic,version,n,m)==(0x47383452,1,249966,498922)
    dt=np.dtype([('p','<i4',(3,)),('n','<i2',(3,)),('band','<u2')])
    v=np.frombuffer(raw,dt,n,16);f=np.frombuffer(raw,'<u4',m*4,16+n*20).reshape(-1,4)[:,:3]
    p=v['p'].astype(float);norm=v['n'].astype(float)
    col=rgbfield(p[:,0],p[:,1],p[:,2],norm)
    vfull=np.concatenate((p,norm,col),axis=1)
    rotated=vfull.copy();x=p[:,0]-31752.251453488374;y=p[:,1]+302000
    rotated[:,0]=45500+x*C-y*S;rotated[:,1]=126600+x*S+y*C
    rotated[:,3]=norm[:,0]*C-norm[:,1]*S;rotated[:,4]=norm[:,0]*S+norm[:,1]*C
    srcp=p[f,:2];world=rotated[f,:2]
    inside=(srcp[:,:,0]>=SRC[0])&(srcp[:,:,0]<=SRC[2])&(srcp[:,:,1]>=SRC[1])&(srcp[:,:,1]<=SRC[3])
    off=(srcp[:,:,0].max(1)<SRC[0])|(srcp[:,:,0].min(1)>SRC[2])|(srcp[:,:,1].max(1)<SRC[1])|(srcp[:,:,1].min(1)>SRC[3])
    nc=world[:,:,1].min(1)>=MAIN[3]
    wc=(world[:,:,0].max(1)<=MAIN[0])&(world[:,:,1].min(1)>=MAIN[1])
    ec=(world[:,:,0].min(1)>=MAIN[2])&(world[:,:,1].min(1)>=MAIN[1])
    fast=inside.all(1)&(nc|wc|ec)
    batches=defaultdict(list)
    tri=rotated[f[fast]]
    keys=np.floor(tri[:,:,:2].mean(1)/TILE).astype(int)
    for key in np.unique(keys,axis=0):
        mask=(keys==key).all(1)
        batches[tuple(key)].extend(tri[mask])
    # Only boundary intersections need polygon clipping.
    inside_main=(world[:,:,0]>=MAIN[0])&(world[:,:,0]<=MAIN[2])&(world[:,:,1]>=MAIN[1])&(world[:,:,1]<=MAIN[3])
    offworld=(world[:,:,1].max(1)<MAIN[1])|inside_main.all(1)
    for a in f[~(fast|off|offworld)]:
        poly=[q.copy() for q in vfull[a]]
        for axis,edge,greater in [(0,SRC[0],True),(0,SRC[2],False),(1,SRC[1],True),(1,SRC[3],False)]: poly=clip(poly,axis,edge,greater)
        poly=[rotate(q) for q in poly]
        emit(clip(poly,1,MAIN[3],True),batches)
        poly=clip(clip(poly,1,MAIN[3],False),1,MAIN[1],True)
        emit(clip(poly,0,MAIN[0],False),batches)
        emit(clip(poly,0,MAIN[2],True),batches)
    out.mkdir(exist_ok=False)
    manifest=[]
    for (i,j),rows in sorted(batches.items()):
        aa=np.asarray(rows,dtype=np.float64).reshape(-1,3,9)
        z0=round(float(np.median(aa[:,:,2]))/1000)*1000
        origin=np.array([(i+.5)*TILE,(j+.5)*TILE,z0])
        local=aa.reshape(-1,9)
        xyz=np.rint(local[:,:3]-origin).astype(np.int32)
        unique,idx,inv=np.unique(xyz,axis=0,return_index=True,return_inverse=True)
        faces=inv.reshape(-1,3)
        keep=(faces[:,0]!=faces[:,1])&(faces[:,1]!=faces[:,2])&(faces[:,2]!=faces[:,0])
        faces=faces[keep]
        if not len(faces):continue
        key=f'ZTerrain_{i:+03}_{j:+03}'.replace('+','P').replace('-','N')
        np.savez_compressed(out/(key+'.npz'),pos_cm=unique,tri=faces.astype(np.int32),linear_rgb=local[idx,6:9].astype(np.float32))
        manifest.append(dict(name=key,origin_cm=[float(origin[0]),float(origin[1]),float(origin[2]+Z_OFFSET)],vertices=len(unique),triangles=len(faces)))
    doc=dict(schema=1,geometry="35-degree rigid transform, clipped outside existing EB2 main map; no live use",terrain_sha=SHA,tiles=manifest,
             triangles=sum(a['triangles'] for a in manifest),credit="Federal Office of Topography swisstopo")
    (out/'manifest.json').write_text(json.dumps(doc,indent=2))
    print("Tiles",len(manifest),"Triangles",doc["triangles"])
if __name__=='__main__':
    p=argparse.ArgumentParser(description=__doc__);p.add_argument('ground',type=Path);p.add_argument('out',type=Path);a=p.parse_args();build(a.ground,a.out)
