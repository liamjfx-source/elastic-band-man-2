"""Portable grade/curve integration A/B. Pass private generator path; no map/assets loaded."""
import sys,math,bisect,runpy
from itertools import pairwise
from pathlib import Path
path=Path(sys.argv[1])
sys.path.insert(0,str(path.parent))
from northern_reach_plan import height
gen=runpy.run_path(str(path))
pts=gen['_route'](1450.,height,lambda x,y:-40000.)
pts.append(pts[0])
ds=[0.]
for a,b in pairwise(pts): ds.append(ds[-1]+math.dist(a,b))
def point(d):
 d%=ds[-1];j=bisect.bisect_right(ds,d)
 a,b=pts[j-1:j+1];t=(d-ds[j-1])/(ds[j]-ds[j-1])
 return tuple(a[i]+(b[i]-a[i])*t for i in range(3))
def direction(a,b,n=3):
 return tuple((b[i]-a[i])/max(1e-9,math.dist(a[:n],b[:n])) for i in range(n))
def simulate(fast,dt=.02):
 d=0.;v=415.;peak=down_sum=down_sec=t=0.
 brake_max=0.
 while d<ds[-1] and t<400.:
  g=direction(point(d-30),point(d+150))[2]
  left=ds[-1]-d
  if fast:
   acc=-g*980.665-(28.+.000011*v*v)
   if g>.075 and v<1450.:acc=max(acc,min(300.,(1450.-v)*2.))
   if d<2200.:acc=max(acc,290.)
   allowed=3460.
   for look in (0.,700.,1400.,2100.,2800.):
    p=d+look
    curve=math.dist(direction(point(p-600),point(p),2),direction(point(p),point(p+600),2))/600.
    corner=min(3460.,max(1500.,math.sqrt(1450./max(curve,.000001))))
    allowed=min(allowed,math.sqrt(corner*corner+2.*740.*look))
   allowed=min(allowed,math.sqrt(2.*425.*left))
   if left<2400.:acc=max(acc,42.)
   pre=max(0. if left<2400. else (670. if g>.075 else 610.),min(v+acc*dt,3460.))
   v=max(allowed,pre-850.*dt) if pre>allowed else pre
   brake_max=max(brake_max,(pre-v)/dt)
  else:
   acc=-g*840.-(62.+v*.047)
   if g>.08 and v<1280.:acc=max(acc,250.)
   if d<2200.:acc=max(acc,255.)
   v=max(670. if g>.08 else 610.,min(v+acc*dt,2680.))
   if left<12000.:v=min(v,math.sqrt(415.**2+2.*490.*left))
  if g<-.12: down_sum+=v*dt;down_sec+=dt
  peak=max(peak,v);d=min(d+v*dt,ds[-1]);t+=dt
 assert d==ds[-1] and t<400.
 return t,peak*.036,down_sum/down_sec*.036,(v*.036),brake_max
a=simulate(False);b=simulate(True);coarse=simulate(True,.028)
print('Authored route, terrain-only estimate: %.1fm'% (ds[-1]/100.))
print('version  seconds  peak_kph  avg_downhill_kph  last_sample_kph brake_cm_s2')
print('before',*(round(q,2) for q in a))
print('after ',*(round(q,2) for q in b))
assert b[0]<a[0] and b[1]>a[1] and b[2]>a[2] and b[3]<3. and b[4]<851.
assert abs(b[0]-coarse[0])<1.