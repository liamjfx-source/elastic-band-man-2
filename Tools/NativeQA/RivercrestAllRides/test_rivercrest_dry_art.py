"""Portable offline extraction fixture for exact staging receipt/tag gates."""
import ast,json,math,re,sys
from pathlib import Path
from types import SimpleNamespace
from collections import Counter
from rivercrest_movable_layout import (_DryAssembly,_dry_tea,_dry_bump,_dry_swings,_dry_express,_dry_viking,
 _dry_drop,_dry_scramble,_dry_rocket,_dry_spiral,_dry_kites,_dry_airship,_dry_ghost)
S=Path(__file__).resolve().parent
module=ast.parse((S/'BuildRivercrestAllRides.py').read_text(encoding='utf-8-sig'))
wanted={'polar','spline','configuration','fmt','register','art_xyz'}
small=[n for n in module.body if (isinstance(n,ast.FunctionDef) and n.name in wanted) or
   (isinstance(n,ast.Assign) and any(isinstance(t,ast.Name) and t.id=='rows' for t in n.targets))]
class FakeActor:
    def __init__(self,label,tags=()): self.label=label;self.tags=list(tags)
    def get_actor_label(self): return self.label
    def actor_has_tag(self,x):return x in self.tags
    def set_actor_enable_collision(self,x): assert x is False
gates=[]
def actor(cls,label,board,key,tags=()):
    a=FakeActor(label,['RideId='+key,*tags]);gates.append((board,a));return a
RIDE='EBM_RIVERCREST_DRY_RIDE';evidence=[]
u=SimpleNamespace(Name=str,TargetPoint=object)
exec(compile(ast.Module(body=small,type_ignores=[]),'recipe subset','exec'),globals())
for key,legacy,name,mode,x,y,hy,side,render in rows:
 z=1360.+len(gates)*117.
 f=_DryAssembly('testF');m=_DryAssembly('testM')
 render(f,m,x,y,z)
 pivot,seat,path,closed,axis,height=configuration(key,x,y,z,f)
 fk=[FakeActor('station '+k) for k,(vs,ts) in f.parts.items() if ts]
 mk=[FakeActor('mobile '+k) for k,(vs,ts) in m.parts.items() if ts]
 for a in (f,m):
   for k,(vs,ts) in a.parts.items():
    assert vs and ts and all(math.isfinite(w) for v in vs for w in v), (key,k)
    assert all(0<=i<len(vs) for ijk in ts for i in ijk),(key,k)
 q=y+side*(hy-244.)
 board=(x,q,z+3.);exit=(x+188.,q-side*89.,z+3.)
 assert math.dist(board,exit)>120.
 register(key,name,mode,board,exit,pivot,seat,path,closed,axis,height,fk,mk)
 read=[t for t in gates[-1][1].tags if t.startswith('RidePoint=')]
 if closed and path:
  assert path[-1]!=path[0] and read[-1].split(':')[-1]==read[0].split(':')[-1]
 elif path:assert read[-1]!=read[0]
 if mode in ('drive','train','slide','darkride'):assert len(read)>=40
 assert abs(math.hypot(*axis)-1.)<1e-8
# Original CC0 articulation metadata is derived from local assets only.
m_cache=S/'PrivateArticulationCache'/'ArticulationManifest.json'
if not m_cache.exists():m_cache=S/'ArticulationFixture.json'
split=json.loads(m_cache.read_text())
for key,name,mode in (('SummitWheel','Summit Wheel','wheel'),('CloudCarousel','Cloud Carousel','spin')):
 parts=split[key]['parts']
 assert bool(re.fullmatch('[0-9a-f]{64}',split[key]['sha256']))
 assert len(parts)==(12 if mode=='wheel' else 2)
 assert len({v[0] for v in parts})==len(parts)
 assert sum(p[2] for p in parts)==(10 if mode=='wheel' else 0)
 b=(23000.,64100.,1611.)
 register(key,name,mode,b,(b[0]-140,b[1],b[2]),(b[0]+900.,b[1],b[2]+1200.),(b[0]+900.,b[1],b[2]+150.),[],False,
     (1.,0.,0.) if mode=='wheel' else (0.,0.,1.),None,[FakeActor('fixed')],[FakeActor(p[0],['RideUpright'] if p[2] else []) for p in parts[1:]])
assert len(gates)==len(evidence)==14 and len({p['id'] for p in evidence})==14
assert Counter(q['profile'] for q in evidence)=={'spin':6,'swing':2,'drive':1,'train':1,'tower':1,'slide':1,'darkride':1,'wheel':1}
for _,a in gates:
 assert len(a.tags)==len(set(a.tags)) and all(len(t)<125 for t in a.tags)
 for field in ('RideId','RideName','RideProfile','RideCenter','RideExit','RideSeat','RideAxis'):
  assert len([t for t in a.tags if t.startswith(field+'=')])==1,(a.label,field)
 assert RIDE in a.tags
print('RIVERCREST_ALL_RIDES_PORTABLE_PASS',len(gates),'gates;',
      sum(r['moving_meshes'] for r in evidence),'mobile groups;',
      sum(r['path_samples'] for r in evidence),'path path samples;',
      sum(r['wheel_upright_cabins'] for r in evidence),'upright gondolas')
