"""Generate source-only map quadrilaterals from the exact surveyed native building geometry.
The minimum-area rectangles are footprint extents, not invented building positions.
"""
import argparse, hashlib, json, math, pathlib, struct, zipfile
C=math.cos(math.radians(35)); S=math.sin(math.radians(35))
def world(x,y,z):
    x=x/10.-31752.251453488374;y=-y/10.+302000.
    return 45500.+x*C-y*S,126600.+x*S+y*C,z/10.+121144.66
def hull(points):
    p=sorted(set(points))
    def cross(o,a,b):return (a[0]-o[0])*(b[1]-o[1])-(a[1]-o[1])*(b[0]-o[0])
    l=[];u=[]
    for q in p:
        while len(l)>=2 and cross(l[-2],l[-1],q)<=0:l.pop()
        l.append(q)
    for q in reversed(p):
        while len(u)>=2 and cross(u[-2],u[-1],q)<=0:u.pop()
        u.append(q)
    return l[:-1]+u[:-1]
def box(points):
    h=hull(points); best=None
    for a,b in zip(h,h[1:]+h[:1]):
        dx,dy=b[0]-a[0],b[1]-a[1];n=math.hypot(dx,dy);ux,uy=dx/n,dy/n;vx,vy=-uy,ux
        u=[x*ux+y*uy for x,y in h];v=[x*vx+y*vy for x,y in h];lo,hi=min(u),max(u);lv,hv=min(v),max(v);area=(hi-lo)*(hv-lv)
        if best is None or area<best[0]:best=(area,[(i*ux+j*vx,i*uy+j*vy) for i,j in ((lo,lv),(hi,lv),(hi,hv),(lo,hv))])
    assert best and best[0]>0;return best[1]
def build(zmt,fbx,out):
    with zipfile.ZipFile(zmt) as f:raw=f.read('ZermattTownShells.zmt')
    assert hashlib.sha256(raw).hexdigest()=='47b7bf158e6d0a1cdf3590b5da514641eca23e87d6087f04e14d9513e28a5442'
    with zipfile.ZipFile(fbx) as f:doc=json.loads(f.read('manifest.json'))
    accepted={int(i) for t in doc['tiles'] for i in t['group_ids']};assert len(accepted)==1283
    magic,version,n,nt,nw,colors=struct.unpack_from('<4s5I',raw);assert (magic,version,n,nt,nw,colors)==(b'ZMT1',1,1309,293134,52684,21)
    off=24+colors*3+(-colors*3)%4; data=off+n*12;rows=[]
    for i in range(n):
        gid,start,count=struct.unpack_from('<III',raw,off+i*12)
        if gid not in accepted:continue
        pts=[world(x,y,z) for x,y,z in struct.iter_unpack('<iii',raw[data+start*36:data+(start+count)*36])]
        rect=box([(x,y) for x,y,z in pts]);z=min(p[2] for p in pts)
        rows.append((gid,rect,z))
    assert len(rows)==len(accepted)
    lines=['// Swiss actual building geometry, swisstopo; ODbL route context. Rotated 35-degree fit.','struct FZermattMapBuilding { int32 Id; FVector2D Corners[4]; double Z; };','static const FZermattMapBuilding ZermattMapBuildings[]={']
    for gid,rect,z in rows:lines.append('{'+str(gid)+', {'+','.join('{%.2f,%.2f}'%p for p in rect)+'},%.2f},'%z)
    lines.append('};');pathlib.Path(out).write_text('\n'.join(lines)+'\n',encoding='utf-8');print('Actual buildings',len(rows))
if __name__=='__main__':
    p=argparse.ArgumentParser();p.add_argument('zmt');p.add_argument('fbx');p.add_argument('out');a=p.parse_args();build(a.zmt,a.fbx,a.out)
