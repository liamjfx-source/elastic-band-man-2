"""Read-only boundary survey request from exact Zermatt #99 terrain-source tiles.
No Unreal writes. The source visual top is a prediction, never a native floor.
"""
import argparse,hashlib,json,math
from pathlib import Path
import numpy as np
MAIN=(-120000.,-25800.,240000.,126600.)
SHA='ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25'
OFFSETS=(-100000,-50000,-25000,-10000,-2500,-1000,-200,0,200,1000,2500,10000,25000,50000,100000)
# outward-from-donor into Zermatt (+) on each actual clipping line
SIDES=(('north-main',1,MAIN[3],MAIN[0],MAIN[2],(0,1)),
       ('west-main',0,MAIN[0],MAIN[1],MAIN[3],(-1,0)),
       ('east-main',0,MAIN[2],MAIN[1],MAIN[3],(1,0)),
       ('south-cut',1,MAIN[1],-1e9,1e9,(0,1)))
def digest(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def load_tiles(path):
 m=json.loads((path/'manifest.json').read_text());assert m['terrain_sha']==SHA and len(m['tiles'])==55
 tiles=[]
 for item in m['tiles']:
  f=path/(item['name']+'.npz');d=np.load(f);v=d['pos_cm'].astype(float)+item['origin_cm'];t=d['tri']
  assert len(v)==item['vertices'] and len(t)==item['triangles']
  tiles.append((item['name'],v,t,item['origin_cm'],digest(f)))
 assert sum(len(t[2]) for t in tiles)==325716
 return m,tiles
def open_edges(tiles):
 edges=[]
 for _,xyz,q,_,_ in tiles:
  v=np.rint(xyz).astype(np.int64)
  for i,j in ((0,1),(1,2),(2,0)):
   a,b=v[q[:,i]],v[q[:,j]]
   flip=(a[:,0]>b[:,0])|((a[:,0]==b[:,0])&((a[:,1]>b[:,1])|((a[:,1]==b[:,1])&(a[:,2]>b[:,2]))))
   edges.append(np.hstack((np.where(flip[:,None],b,a),np.where(flip[:,None],a,b))))
 unique,count=np.unique(np.concatenate(edges),axis=0,return_counts=True)
 assert not np.any(count>2),'Non-manifold source terrain'
 return unique[count==1]
def edge_value(rows,axis,station):
 j=1-axis;low=np.minimum(rows[:,j],rows[:,j+3]);high=np.maximum(rows[:,j],rows[:,j+3])
 hits=rows[(low<=station)&(high>=station)]
 z=[]
 for e in hits:
  if e[j]==e[j+3]:z.extend([e[2],e[5]])
  else:
   u=(station-e[j])/(e[j+3]-e[j]);z.append(e[2]+u*(e[5]-e[2]))
 return max(z) if z else None
def source_top(tiles,x,y):
 answer=None;point=np.array((x,y))
 for name,xyz,q,_,_ in tiles:
  if np.any(point<xyz[:,:2].min(0)-.1) or np.any(point>xyz[:,:2].max(0)+.1):continue
  v=xyz[q];lo=v[:,:,:2].min(1);hi=v[:,:,:2].max(1)
  # Exact mesh barycentric interpolation, not atlas grid.
  p=v[((lo<=point+.01)&(hi>=point-.01)).all(1)]
  if not len(p):continue
  a,b,c=p[:,0],p[:,1],p[:,2];u=b[:,:2]-a[:,:2];v=c[:,:2]-a[:,:2];w=point-a[:,:2]
  den=u[:,0]*v[:,1]-u[:,1]*v[:,0];ok=np.abs(den)>1e-6
  if not ok.any():continue
  a,b,c,u,v,w,den=[q[ok] for q in (a,b,c,u,v,w,den)]
  f=(w[:,0]*v[:,1]-w[:,1]*v[:,0])/den;g=(u[:,0]*w[:,1]-u[:,1]*w[:,0])/den
  ok=(f>=-1e-6)&(g>=-1e-6)&(f+g<=1+1e-6)
  if not ok.any():continue
  z=float(np.max((a[:,2]+f*(b[:,2]-a[:,2])+g*(c[:,2]-a[:,2]))[ok]))
  if answer is None or z>answer['z_cm']:answer={'z_cm':round(z,3),'tile':name}
 return answer
def build(path,spacing=10000):
 m,tiles=load_tiles(path);boundary=open_edges(tiles);stations=[];probes=[]
 for section,axis,value,lo,hi,normal in SIDES:
  j=1-axis
  mask=(abs(boundary[:,axis]-value)<=1)&(abs(boundary[:,axis+3]-value)<=1)&(boundary[:,j]>=lo-1)&(boundary[:,j]<=hi+1)&(boundary[:,j+3]>=lo-1)&(boundary[:,j+3]<=hi+1)
  edges=boundary[mask];span=edges[:,[j,j+3]].ravel();a,b=float(span.min()),float(span.max())
  positions=set(np.arange(math.ceil(a/spacing)*spacing,b,spacing).tolist()+[a,b])
  if section=='north-main':positions.update([42204.84,45500.,46552.26,47750.,48157.92,48550.])
  if section=='south-cut':positions.update([-120000.])
  for k in sorted(positions):
   z=edge_value(edges,axis,k)
   if z is None:continue
   xy=(k,value) if axis==1 else (value,k)
   sid=f'{section}:{k:.2f}'
   stations.append(dict(id=sid,section=section,edge_xy_cm=xy,edge_z_cm=round(float(z),3),
       inward_to_alpine=normal,visual_only_prediction=True))
   for d in OFFSETS:
    x,y=(xy[0]+normal[0]*d,xy[1]+normal[1]*d)
    probes.append(dict(station=sid,offset_cm=d,x_cm=x,y_cm=y,source_visual=source_top(tiles,x,y)))
 return dict(schema=1,mode='read_only_native_witness',source_terrain_sha=SHA,tiles_manifest_sha=digest(path/'manifest.json'),
             tiles=[dict(name=a,origin_cm=b,source_sha256=c,triangles=len(t)) for a,_,t,b,c in tiles],
             old_rect_cm=MAIN,trace_z_cm=[-150000,380000],stations=stations,probes=probes,
             note='Source visual predicted from pinned tile triangles; native transforms/mesh data and collision must agree. No repair or placement approval.')
if __name__=='__main__':
 p=argparse.ArgumentParser(description=__doc__);p.add_argument('tiles',type=Path);p.add_argument('out',type=Path);p.add_argument('--spacing-cm',type=float,default=10000)
 a=p.parse_args()
 with a.out.open('x',encoding='utf8') as f:json.dump(build(a.tiles,a.spacing_cm),f,indent=2,allow_nan=False);f.write('\n')

