"""Build a compact cartographic layer from the same clipped OSM valley geometry.
Map lines show the surveyed ways, not proof all bridges and terrain are walkable.
"""
import argparse,pathlib,math,json,hashlib
C=math.cos(math.radians(35));S=math.sin(math.radians(35))
MAIN=(-120000.,-25800.,240000.,126600.)
def world(x,n):
 y=-n+302000.;x-=31752.251453488374
 return 45500+x*C-y*S,126600+x*S+y*C
def snap(p):return tuple(round(v) for v in p)
def rdp(points,tol):
 if len(points)<=2:return points
 a,b=points[0],points[-1];dx,dy=b[0]-a[0],b[1]-a[1];den=dx*dx+dy*dy
 ds=[]
 for x,y in points[1:-1]:
  u=max(0.,min(1.,((x-a[0])*dx+(y-a[1])*dy)/den)) if den else 0
  ds.append((x-a[0]-u*dx)**2+(y-a[1]-u*dy)**2)
 i=max(range(len(ds)),key=ds.__getitem__)+1
 return rdp(points[:i+1],tol)[:-1]+rdp(points[i:],tol) if ds[i-1]>tol*tol else [a,b]
def clip(a,b):
 dx,dy=b[0]-a[0],b[1]-a[1];ts=[0.,1.]
 for v in (MAIN[0],MAIN[2]):
  if dx and 0<(v-a[0])/dx<1:ts.append((v-a[0])/dx)
 for v in (MAIN[1],MAIN[3]):
  if dy and 0<(v-a[1])/dy<1:ts.append((v-a[1])/dy)
 ts=sorted(set(ts))
 for u,v in zip(ts,ts[1:]):
  m=(u+v)*.5;x,y=a[0]+m*dx,a[1]+m*dy
  if y<MAIN[1] or MAIN[0]<x<MAIN[2] and MAIN[1]<y<MAIN[3]:continue
  q=snap((a[0]+u*dx,a[1]+u*dy));r=snap((a[0]+v*dx,a[1]+v*dy))
  if q!=r:yield q,r
def build(src,dest):
 assert hashlib.sha256(src.read_bytes()).hexdigest()=='64f1e3d5acc7eb884a05ad8d5484ef2b964f02e1b5c0e3112858d0b24fd4b71b'
 doc=json.loads(src.read_text());rows=[];counts=[0,0,0]
 for _id,kind,area,bridge,coords in doc['ways']:
  if area or kind=='wood' or len(coords)<2:continue
  typ=2 if kind in ('river','stream') else 0 if kind=='lane' else 1
  half=480 if kind=='river' else 115 if kind=='stream' else 215 if kind=='lane' else 105 if kind in ('pedestrian','track') else 75
  P=rdp([world(x,y) for x,y in coords],180 if typ==2 else 120 if typ==0 else 250)
  for a,b in zip(P,P[1:]):
   for q,r in clip(a,b):
    rows.append((q,r,half,typ));counts[typ]+=1
 dest.write_text('// OSM way data, ODbL 1.0: https://www.openstreetmap.org/copyright\nstruct FZValleyMapLine {FVector2D A,B;float Half;uint8 Type;};\nstatic const FZValleyMapLine ZValleyMapLines[]={\n'+''.join('{{%d,%d},{%d,%d},%d,%d},\n'%(a[0],a[1],b[0],b[1],h,t) for a,b,h,t in rows)+'};\n',encoding='utf-8')
 print('roads, paths, rivers',counts,'total',sum(counts))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('src',type=pathlib.Path);p.add_argument('dest',type=pathlib.Path);a=p.parse_args();build(a.src,a.dest)
