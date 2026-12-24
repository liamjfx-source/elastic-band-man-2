"""Adapt surveyed OSM draped valley layers to the measured 35 degree EB2 region.
Visual geometry only; collision and bridges are tested separately. Clip out donor world.
"""
import json, math, numpy as np, hashlib, sys
from pathlib import Path
from collections import defaultdict
from static_terrain_prepare import clip,MAIN,C,S,Z_OFFSET
LAYERS=['trail','lane','pedestrian','square','bank','water','bridge']
def world(a):
 p=a.astype(float)*[100.,-100.,100.];x=p[...,0]-31752.251453488374;y=p[...,1]+302000.
 q=p.copy();q[...,0]=45500+x*C-y*S;q[...,1]=126600+x*S+y*C;q[...,2]+=Z_OFFSET;return q
def lin(s):
 v=np.array(tuple(bytes.fromhex(str(s))),float)/255.;return np.where(v<=.04045,v/12.92,((v+.055)/1.055)**2.4)
def build(src,out):
 d=np.load(src,allow_pickle=False); assert d['routes'].shape==(52052,3,3)
 out.mkdir(exist_ok=False);manifest=[];off=0
 for j,row in enumerate(d['layers']):
  count=int(row[1]);p=world(d['routes'][off:off+count]);off+=count; batches=defaultdict(list)
  def emit(poly):
   for i in range(1,len(poly)-1):
    q=np.stack([poly[0],poly[i],poly[i+1]])
    if np.linalg.norm(np.cross(q[1]-q[0],q[2]-q[0]))<.01:continue
    key=tuple(np.floor(q[:,:2].mean(0)/200000).astype(int));batches[key].append(q)
  for t in p:
   if (t[:,1]>=MAIN[3]).all() or ((t[:,0]<=MAIN[0]).all() and (t[:,1]>=MAIN[1]).all()) or ((t[:,0]>=MAIN[2]).all() and (t[:,1]>=MAIN[1]).all()):emit(list(t));continue
   if ((t[:,0]>=MAIN[0])&(t[:,0]<=MAIN[2])&(t[:,1]>=MAIN[1])&(t[:,1]<=MAIN[3])).all() or (t[:,1]<MAIN[1]).all():continue
   poly=list(t.copy());emit(clip(poly,1,MAIN[3],True));poly=clip(clip(poly,1,MAIN[3],False),1,MAIN[1],True);emit(clip(poly,0,MAIN[0],False));emit(clip(poly,0,MAIN[2],True))
  for (i,k),arr in sorted(batches.items()):
   p=np.asarray(arr).reshape(-1,3);origin=np.array([(i+.5)*200000,(k+.5)*200000,round(float(np.median(p[:,2]))/1000)*1000]);pos=np.rint(p-origin).astype('int32');u,inv=np.unique(pos,axis=0,return_inverse=True);faces=inv.reshape(-1,3);faces=faces[(faces[:,0]!=faces[:,1])&(faces[:,0]!=faces[:,2])&(faces[:,1]!=faces[:,2])];
   if not len(faces):continue
   name=f'ZValley_{LAYERS[j]}_{i:+03}_{k:+03}'.replace('+','P').replace('-','N')
   np.savez_compressed(out/(name+'.npz'),pos_cm=u,tri=faces,linear_rgb=np.tile(lin(d['dyes'][j]),(len(u),1)))
   manifest.append(dict(name=name,layer=LAYERS[j],origin_cm=origin.tolist(),vertices=len(u),triangles=len(faces),visual_only=True))
 docs=dict(schema=1,source='OSM ways draped on exact Swiss terrain; bridge visuals not physical decks',credit='© OpenStreetMap contributors, ODbL 1.0; Federal Office of Topography swisstopo',tiles=manifest,triangles=sum(t['triangles'] for t in manifest));(out/'manifest.json').write_text(json.dumps(docs,indent=2));print(len(manifest),docs['triangles'])
if __name__=='__main__':build(Path(sys.argv[1]),Path(sys.argv[2]))
