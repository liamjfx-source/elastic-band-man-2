"""Split the original cached CC0 Grab3D ride GLBs into exact-art motion groups.
No download; give the original Saved/ValleyParkAssets directory and a scratch output.
"""
import collections,hashlib,json,math,struct,sys
from pathlib import Path
FMT={5120:('b',1),5121:('B',1),5122:('h',2),5123:('H',2),5125:('I',4),5126:('f',4)}
COUNT={'SCALAR':1,'VEC2':2,'VEC3':3,'VEC4':4}
def load(p):
 b=p.read_bytes();n=struct.unpack_from('<I',b,12)[0]
 return json.loads(b[20:20+n]),b[n+28:],hashlib.sha256(b).hexdigest()
def seq(d,data,k):
 a=d['accessors'][k];v=d['bufferViews'][a['bufferView']]
 f,z=FMT[a['componentType']];n=COUNT[a['type']]
 start=v.get('byteOffset',0)+a.get('byteOffset',0);stride=v.get('byteStride',n*z)
 return [struct.unpack_from('<'+f*n,data,start+j*stride) for j in range(a['count'])]
def flat_parts(d):
 answer=[]
 def visit(i,parent):
  node=d['nodes'][i]
  assert not any(k in node for k in ('matrix','rotation','scale','skin'))
  offset=tuple(a+b for a,b in zip(parent,node.get('translation',(0,0,0))))
  if 'mesh' in node:answer.append((node['name'],d['meshes'][node['mesh']]['primitives'],offset))
  for child in node.get('children',()):visit(child,offset)
 for root in d['scenes'][d.get('scene',0)]['nodes']:visit(root,(0,0,0))
 return answer
def get_cabins(d,data,p):
 """Classify connected gondola pieces by measured component bounds, preserving every triangle."""
 vs=seq(d,data,p['attributes']['POSITION']); ix=[i[0] for i in seq(d,data,p['indices'])]
 f=list(range(len(vs)))
 def root(j):
  while f[j]!=j:f[j]=f[f[j]];j=f[j]
  return j
 memo={}
 for k,v in enumerate(vs):
  key=tuple(round(q,4) for q in v)
  if key in memo:f[k]=memo[key]
  else:memo[key]=k
 for i,j,k in zip(ix[::3],ix[1::3],ix[2::3]):
  a=root(i);f[root(j)]=a;f[root(k)]=a
 groups=collections.defaultdict(list)
 for k,v in enumerate(vs):groups[root(k)].append(v)
 hinges=[(4.6*math.sin(i*math.tau/10),7.-4.6*math.cos(i*math.tau/10),0.) for i in range(10)]
 labels={}
 for k,g in groups.items():
  lo=[min(p[i] for p in g) for i in range(3)]
  hi=[max(p[i] for p in g) for i in range(3)]
  x,y,z=((a+b)*.5 for a,b in zip(lo,hi))
  if hi[0]-lo[0]>1.5 or hi[1]-lo[1]>2.2 or max(abs(hi[2]),abs(lo[2]))>.72:continue
  cand=[i for i,(X,Y,Z) in enumerate(hinges) if abs(x-X)<.73 and -2.04<y-Y<.075]
  if cand:labels[k]=min(cand,key=lambda i:(hinges[i][0]-x)**2+.32*(hinges[i][1]-y-1.)**2)
 # Two station gate fittings sit beneath the lowest gondola; keep them bolted down.
 labels={k:v for k,v in labels.items() if not (v==0 and len(groups[k])==100)}
 splits=collections.defaultdict(list)
 for a,b,c in zip(ix[::3],ix[1::3],ix[2::3]):
  k=labels.get(root(a),-1)
  assert labels.get(root(b),-1)==k and labels.get(root(c),-1)==k
  splits[k].extend((a,b,c))
 assert len(splits)==11 and sum(map(len,splits.values()))==len(ix)
 assert min(len(splits[i]) for i in range(10))>300
 # Guard accidental fixture migration after vendor-cache changes.
 assert len(splits[-1])>3500 and max(len(splits[i]) for i in range(10))<5300
 return hinges,splits

def write(base,data,name,slices,origin,out):
 d=json.loads(json.dumps(base))
 a_data=bytearray(data); pp=[]
 # Original atlas images, texcoords and all author materials remain embedded.
 # A component is copied around its true local hinge, not the origin of the ride.
 def addrows(typ,ctype,rows,normal=None):
  f,z=FMT[ctype];n=COUNT[typ]
  a_data.extend(b'\0'*((-len(a_data))%4)); off=len(a_data)
  for row in rows:a_data.extend(struct.pack('<'+f*n,*row))
  view=len(d['bufferViews'])
  d['bufferViews'].append(dict(buffer=0,byteOffset=off,byteLength=n*z*len(rows)))
  v=dict(bufferView=view,type=typ,componentType=ctype,count=len(rows))
  if normal is not None:v['normalized']=normal
  if typ=='VEC3' and ctype==5126:
   v['min']=[min(s[i] for s in rows) for i in range(3)];v['max']=[max(s[i] for s in rows) for i in range(3)]
  j=len(d['accessors']);d['accessors'].append(v);return j
 for p,shift,idx0 in slices:
  idx_attr=seq(base,data,p['indices']) if idx0 is None else [(a,) for a in idx0]
  used=list(dict.fromkeys(k[0] for k in idx_attr)); lookup={i:j for j,i in enumerate(used)}
  r=dict(p);r['attributes']={}
  for label,i in p['attributes'].items():
   a=base['accessors'][i];full=seq(base,data,i)
   z=[full[j] for j in used]
   if label=='POSITION':
    assert a['componentType']==5126
    z=[tuple(v+s-o for v,s,o in zip(row,shift,origin)) for row in z]
   r['attributes'][label]=addrows(a['type'],a['componentType'],z,a.get('normalized'))
  r['indices']=addrows('SCALAR',5125 if len(used)>65535 else 5123,[(lookup[j[0]],) for j in idx_attr])
  pp.append(r)
 d['meshes']=[dict(name=name,primitives=pp)];d['nodes']=[dict(mesh=0,name=name)]
 d['scenes']=[dict(nodes=[0])];d['scene']=0;d.pop('animations',None)
 a_data.extend(b'\0'*((-len(a_data))%4));d['buffers'][0]['byteLength']=len(a_data)
 js=json.dumps(d,separators=(',',':')).encode();js+=b' '*((-len(js))%4)
 blob=struct.pack('<4sIIII',b'glTF',2,28+len(js)+len(a_data),len(js),0x4e4f534a)+js+struct.pack('<II',len(a_data),0x004e4942)+a_data
 (out/(name+'.glb')).write_bytes(blob)

def prepare(src,out):
 out.mkdir(parents=True,exist_ok=True); result={}
 d,b,sha=load(src/'GrabWheel.glb')
 parts=flat_parts(d)
 n,body,offset=next(q for q in parts if q[0]=='ferris-wheel_body'); assert len(body)==1
 hinges,splits=get_cabins(d,b,body[0])
 rotor_slices=[(p,q,None) for n,k,q in parts if 'rotor' in n for p in k]
 wheel=[('RWFixed',(0.,0.,0.),False),('RWRotor',(0.,7.,offset[2]),False)]
 write(d,b,'RWFixed',[(body[0],offset,splits[-1])],wheel[0][1],out)
 write(d,b,'RWRotor',rotor_slices,wheel[1][1],out)
 for i,h in enumerate(hinges):
  origin=tuple(a+b for a,b in zip(h,offset))
  name='RWCabin%02d'%i
  write(d,b,name,[(body[0],offset,splits[i])],origin,out)
  wheel.append((name,origin,True))
 result['SummitWheel']=dict(asset='GrabWheel.glb',sha256=sha,parts=wheel)
 d,b,sha=load(src/'GrabCarousel.glb'); parts=flat_parts(d)
 stationary=[(p,q,None) for n,k,q in parts if n=='carousel_body' for p in k]
 rotation=[(p,q,None) for n,k,q in parts if 'spin' in n for p in k]
 assert stationary and rotation
 base=(0.,0.,0.)
 write(d,b,'CCFixed',stationary,base,out);write(d,b,'CCTurntable',rotation,base,out)
 result['CloudCarousel']=dict(asset='GrabCarousel.glb',sha256=sha,
        parts=[('CCFixed',base,False),('CCTurntable',base,False)])
 (out/'ArticulationManifest.json').write_text(json.dumps(result,indent=2),encoding='utf-8')
 return result

if __name__=='__main__':
 a=prepare(Path(sys.argv[1]),Path(sys.argv[2]))
 print('RIVERCREST_ARTICULATED_GLB_PASS',[(k,len(v['parts'])) for k,v in a.items()])
