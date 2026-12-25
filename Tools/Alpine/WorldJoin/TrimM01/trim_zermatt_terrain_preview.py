"""Cloud-only reversible Zermatt terrain trim from exact original #99 source tiles.
Creates new NPZ meshes; never modifies originals or Unreal. Skirt/base are VISUAL ONLY.
No native slope/route/transition approval: inspect exact candidate after import.
"""
import argparse,hashlib,json,math
from pathlib import Path
import numpy as np
from shapely import Polygon,polygons,area,intersection,box,constrained_delaunay_triangles,get_parts
from build_zermatt_edge_witness import load_tiles,open_edges,MAIN
from plan_zermatt_trim import project
BASE_Z=-25000.
def sha(p):return hashlib.sha256(p.read_bytes()).hexdigest()
def clip_triangle(rows,ring):
 poly=list(rows)
 for a,b in zip(ring,ring[1:]+ring[:1]):
  if len(poly)<3:return []
  d=np.asarray(b)-a
  inside=lambda q:d[0]*(q[1]-a[1])-d[1]*(q[0]-a[0])
  out=[]
  for x,y in zip(poly,poly[1:]+poly[:1]):
   ix,iy=inside(x),inside(y);ix=max(0.,ix) if abs(ix)<1e-6 else ix;iy=max(0.,iy) if abs(iy)<1e-6 else iy
   if (ix>=0)!=(iy>=0):out.append(x+(y-x)*(ix/(ix-iy)))
   if iy>=0:out.append(y)
  poly=out
 return [np.stack([poly[0],poly[j],poly[j+1]]) for j in range(1,len(poly)-1)]
def build(src,planfile,out):
 plan=json.loads(planfile.read_text());assert plan['status']=='proposal only' and plan['buffer_cm']==30000
 p=Polygon(plan['options']['active']['polygon_world_cm']);assert p.is_valid
 assert p.area/p.convex_hull.area>.999999
 ring=list(p.exterior.coords)[:-1]
 if not p.exterior.is_ccw:ring.reverse()
 srcmanifest,source=load_tiles(src);manifest=[];retained=[];orig_count=0;real_count=0
 out.mkdir(exist_ok=False)
 for name,v,t,origin,ds in source:
  d=np.load(src/(name+'.npz'));rgb=d['linear_rgb'];full=np.hstack((v,rgb));tri=polygons(v[t][:,:,:2])
  old_area=area(tri);cut=area(intersection(tri,p));keep=cut>1e-6;whole=keep&(cut>=old_area-1e-6);partial=keep&~whole
  if not keep.any():continue
  alltri=[full[q] for q in t[whole]]
  for q in t[partial]:alltri.extend(clip_triangle(full[q],ring))
  arr=np.asarray(alltri,dtype=float).reshape(-1,3,6);local=arr.reshape(-1,6)
  pos=np.rint(local[:,:3]-origin).astype(np.int32);uniq,idx,inv=np.unique(pos,axis=0,return_index=True,return_inverse=True)
  q=inv.reshape(-1,3);good=(q[:,0]!=q[:,1])&(q[:,1]!=q[:,2])&(q[:,2]!=q[:,0]);q=q[good]
  # Quantization may collapse sub-centimetre clipped fragments; retain no degenerate faces.
  cross=np.cross(uniq[q[:,1]].astype(float)-uniq[q[:,0]],uniq[q[:,2]].astype(float)-uniq[q[:,0]])
  q=q[np.linalg.norm(cross,axis=1)>.001];new='ZTrim_'+name[9:];f=out/(new+'.npz')
  np.savez_compressed(f,pos_cm=uniq,tri=q.astype(np.int32),linear_rgb=local[idx,3:6].astype(np.float32))
  manifest.append(dict(name=new,source_tile=name,origin_cm=origin,vertices=len(uniq),triangles=len(q),visual_only=False,sha256=sha(f)))
  retained.append((new,uniq.astype(float)+origin,q,origin,sha(f)));orig_count+=len(t);real_count+=len(q)
 # Closure uses actual retained mesh boundary only. No other terrain or city is touched.
 # Deliberate visual-only seam walls; a native graded collision transition is separate.
 edges=open_edges(retained);side=[];skipped=0
 for e in edges:
  a=e[:3].astype(float);b=e[3:].astype(float)
  # Keep the native river/ramp mouth and its same-pawn route completely unobstructed.
  if abs(a[1]-126600)<=1 and abs(b[1]-126600)<=1 and max(a[0],b[0])>=40000 and min(a[0],b[0])<=50000:
   skipped+=1;continue
  lo=np.array([a[0],a[1],min(BASE_Z,a[2]-100.)]);hi=np.array([b[0],b[1],min(BASE_Z,b[2]-100.)])
  side.extend([[a,b,hi],[a,hi,lo],[a,hi,b],[a,lo,hi]]) # two-sided visual curtain
 # Terrain underside closes against the original source footprint, not guessed ground.
 # Clip atlas polygon to original hard clipping policy in the original projection.
 source_corners=[project(q) for q in [(-611944,-451421),(600891,-451421),(600891,896047),(-611944,896047)]]
 footprint=Polygon(source_corners).intersection(p).intersection(box(-2000000,MAIN[1],2000000,2000000)).difference(box(*MAIN))
 bottom=[]
 for f in get_parts(footprint):
  if f.geom_type!='Polygon':continue
  for tri in get_parts(constrained_delaunay_triangles(f)):
   pts=list(tri.exterior.coords)[:3];row=[[x,y,BASE_Z] for x,y in pts];bottom.extend([row,row[::-1]])
 def closure(name,rows):
  if not rows:return
  ar=np.asarray(rows,dtype=float).reshape(-1,3);origin=np.rint(ar.mean(0)/1000)*1000
  xyz=np.rint(ar-origin).astype(np.int32);u,idx,inv=np.unique(xyz,axis=0,return_index=True,return_inverse=True)
  q=inv.reshape(-1,3);q=q[(q[:,0]!=q[:,1])&(q[:,1]!=q[:,2])&(q[:,2]!=q[:,0])]
  # Dark stone/subsoil; side pixels are visual previews, not walkable fills.
  colors=np.repeat([[.16,.15,.135]],len(u),axis=0).astype(np.float32)
  f=out/(name+'.npz');np.savez_compressed(f,pos_cm=u,tri=q.astype(np.int32),linear_rgb=colors)
  manifest.append(dict(name=name,origin_cm=origin.tolist(),vertices=len(u),triangles=len(q),visual_only=True,sha256=sha(f)))
 closure('ZTrim_Closure_Sides',side);closure('ZTrim_Closure_Base',bottom)
 # All source visual surfaces remain after the trim inside this envelope. Original
 # source vertices only, newly clipped intersections convex-interpolated and rounded.
 doc=dict(schema=1,geometry='isolated ACTIVE terrain retention preview; visual skirts no collision; true graded native seam pending',
   terrain_sha=srcmanifest['terrain_sha'],source_manifest_sha=sha(src/'manifest.json'),retention_plan_sha=sha(planfile),
   tiles=manifest,terrain_tiles=sum(not x['visual_only'] for x in manifest),visual_closure_tiles=sum(x['visual_only'] for x in manifest),
   triangles=sum(x['triangles'] for x in manifest),terrain_triangles=real_count,
   boundary_edges=len(edges),ramp_river_open_edges=skipped,visual_base_cm=BASE_Z,
   exact_old_world_exclusion_cm=MAIN,polygon_world_cm=plan['options']['active']['polygon_world_cm'],
   credit=srcmanifest['credit'])
 (out/'manifest.json').write_text(json.dumps(doc,indent=2,allow_nan=False)+'\n',encoding='utf8')
 print('Terrain',doc['terrain_tiles'],'trimmed triangles',real_count,'visual closure',doc['visual_closure_tiles'],'open edge',len(edges),'protected ramp mouth',skipped)
if __name__=='__main__':
 a=argparse.ArgumentParser(description=__doc__)
 for n in ('source','plan','out'):a.add_argument(n,type=Path)
 q=a.parse_args();build(q.source,q.plan,q.out)

