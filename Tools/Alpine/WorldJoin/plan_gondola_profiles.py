"""Build conservative EB2 game cable profiles from a native survey receipt.
No real-world engineering or service approval; all cabin clearance checks must run again in UE.
"""
import csv, math, json, argparse, hashlib, pathlib, bisect
def read(src):
 out={}
 for r in csv.DictReader(src.open()):
  assert r['ground_match']=='1',(r['key'],r['kind'])
  key=r['key'];d=out.setdefault(key,{'line':[],'station':[]})
  d[r['kind']].append({k:float(r[k]) for k in ['chain_cm','x_cm','y_cm','expected_z_cm','terrain_z_cm','max_pawn_hit_z_cm']})
 return out
def build(key,r):
 line=r['line']; assert len(line)%3==0 and len(r['station'])==50
 center=[line[i+1] for i in range(0,len(line),3)];maxes=[max(v['max_pawn_hit_z_cm'] for v in line[i:i+3]) for i in range(0,len(line),3)]
 d=[v['chain_cm'] for v in center];assert d[0]==0 and all(b>a for a,b in zip(d,d[1:]))
 length=d[-1];ss=[r['station'][:25],r['station'][25:]]
 floor=[max(v['max_pawn_hit_z_cm'] for v in g)+35. for g in ss]; grip=[floor[0]+381.,floor[1]+381.]
 # Three-quarter station support clearances at first/last ten metres, then full cabin clearance.
 clearance=lambda t:381.+min(350.,max(0.,min(t,length-t)*.35))
 ids={0,len(d)-1}
 for a in [2000.,length-2000.]+[i*10000. for i in range(1,int(length//10000)+1) if i*10000.<length-2000.]:
  if 0<a<length:ids.add(min(range(len(d)),key=lambda i:abs(d[i]-a)))
 ids=sorted(ids);heights=[maxes[i]+381.+650. for i in ids];heights[0]=grip[0];heights[-1]=grip[1]
 sag=[min(120.,(d[j]-d[i])/100.) for i,j in zip(ids,ids[1:])]
 def pos(x):
  k=min(len(ids)-2,max(0,bisect.bisect_right([d[i] for i in ids],x)-1));u=(x-d[ids[k]])/(d[ids[k+1]]-d[ids[k]]);return k,u
 for iteration in range(100):
  changed=False
  for ti,x in enumerate(d):
   k,u=pos(x);wanted=maxes[ti]+clearance(x)
   z=heights[k]*(1-u)+heights[k+1]*u-4*sag[k]*u*(1-u)
   deficit=wanted-z
   if deficit>.01:
    candidates=[(k,1-u),(k+1,u)]
    candidates=[(i,w) for i,w in candidates if 0<i<len(ids)-1 and w>.001]
    if not candidates:raise ValueError((key,'station obstructed',ti,deficit))
    i,w=max(candidates,key=lambda q:q[1]);heights[i]+=deficit/w+2.;changed=True
  if not changed:break
 else:raise ValueError((key,'clearance iteration'))
 q=[]
 for i,x in enumerate(d):
  k,u=pos(x);z=heights[k]*(1-u)+heights[k+1]*u-4*sag[k]*u*(1-u)
  assert z+0.1>=maxes[i]+clearance(x)
  q.append({'distance_cm':x,'x_cm':center[i]['x_cm'],'y_cm':center[i]['y_cm'],'ground_cm':center[i]['terrain_z_cm'],'floor_cm':round(z-381.,2)})
 supports=[{'sample':idx,'distance_cm':d[idx],'x_cm':center[idx]['x_cm'],'y_cm':center[idx]['y_cm'],'ground_cm':center[idx]['terrain_z_cm'],'grip_cm':round(h,2),'station':j in (0,len(ids)-1)} for j,(idx,h) in enumerate(zip(ids,heights))]
 return {'key':key,'length_cm':length,'station_floor_cm':floor,'samples':q,'supports':supports,'max_tower_height_cm':round(max(s['grip_cm']-s['ground_cm'] for s in supports if not s['station']),2),'min_measured_cabin_clearance_cm':round(min(q[i]['floor_cm']-maxes[i] for i in range(1,len(q)-1)),2)}
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('survey',type=pathlib.Path);p.add_argument('out',type=pathlib.Path);a=p.parse_args();d=read(a.survey);results=[]
 for k,r in d.items():
  try: x=build(k,r);results.append(x);print(k,len(x['supports']),x['max_tower_height_cm'],x['min_measured_cabin_clearance_cm'])
  except ValueError as e: print('REJECT',e)
 a.out.write_text(json.dumps({'schema':1,'native_survey_sha256':hashlib.sha256(a.survey.read_bytes()).hexdigest(),'routes':results},separators=(',',':')))
