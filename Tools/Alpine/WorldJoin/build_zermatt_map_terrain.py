"""Bake a non-authoritative atlas height grid from the pinned Swiss survey.
Native collision remains the safety authority; sentinel cells are outside the preview footprint.
"""
import argparse, struct, math, hashlib, pathlib
C=math.cos(math.radians(35));S=math.sin(math.radians(35)); X0,Y0,STEP,W,H=-1180000,-30000,10000,180,148
MAIN=(-120000,-25800,240000,126600);SOURCE=(-611944,-451421,600891,896047);MISSING=-32768
def world(x,y,z):
    x-=31752.251453488374;y+=302000.
    return 45500.+x*C-y*S,126600.+x*S+y*C,z+121144.66
def allowed(x,y):
    sx=31752.251453488374+(x-45500.)*C+(y-126600.)*S;sy=-302000.-(x-45500.)*S+(y-126600.)*C
    return y>=MAIN[1] and not(MAIN[0]<=x<=MAIN[2] and MAIN[1]<=y<=MAIN[3]) and SOURCE[0]<=sx<=SOURCE[2] and SOURCE[1]<=sy<=SOURCE[3]
def build(source,dest):
    raw=pathlib.Path(source).read_bytes();assert hashlib.sha256(raw).hexdigest()=='ca881be45fa848ed4d3ea371f918a6f32252dc6fea77c72071747062fd194b25'
    magic,version,n,f=struct.unpack_from('<4I',raw);assert (magic,version,n,f)==(0x47383452,1,249966,498922)
    vertices=[world(x,y,z) for x,y,z,*_ in struct.iter_unpack('<iiihhhH',raw[16:16+20*n])]
    grid=[MISSING]*(W*H);ok=[allowed(X0+i*STEP,Y0+j*STEP) for j in range(H) for i in range(W)]
    for i,j,k,_ in struct.iter_unpack('<IIII',raw[16+20*n:]):
        a,b,c=vertices[i],vertices[j],vertices[k];ux,uy=b[0]-a[0],b[1]-a[1];vx,vy=c[0]-a[0],c[1]-a[1];den=ux*vy-uy*vx
        if abs(den)<1:continue
        x0=max(0,math.ceil((min(a[0],b[0],c[0])-X0)/STEP));x1=min(W-1,math.floor((max(a[0],b[0],c[0])-X0)/STEP))
        y0=max(0,math.ceil((min(a[1],b[1],c[1])-Y0)/STEP));y1=min(H-1,math.floor((max(a[1],b[1],c[1])-Y0)/STEP))
        if x0>x1 or y0>y1:continue
        for jj in range(y0,y1+1):
            for ii in range(x0,x1+1):
                idx=jj*W+ii
                if not ok[idx]:continue
                px=X0+ii*STEP-a[0];py=Y0+jj*STEP-a[1];s=(px*vy-py*vx)/den;t=(ux*py-uy*px)/den
                if s>=-1e-6 and t>=-1e-6 and s+t<=1+1e-6:
                    h=round((a[2]+s*(b[2]-a[2])+t*(c[2]-a[2]))/10);assert -32767<h<=32767;grid[idx]=h
    have=sum(x!=MISSING for x in grid);assert have>=10000,(have,sum(ok))
    lines=['// Survey: Federal Office of Topography swisstopo, pinned R48 source. Decimetres; -32768 outside actual terrain.','static constexpr int32 ZGridX=%d,ZGridY=%d,ZGridStep=%d,ZGridW=%d,ZGridH=%d;'%(X0,Y0,STEP,W,H),'static const int16 ZGridSamples[]={']
    for j in range(H):lines.append(','.join(map(str,grid[j*W:(j+1)*W]))+',')
    lines+=['};'];pathlib.Path(dest).write_text('\n'.join(lines)+'\n',encoding='utf-8');print('Grid',W,H,'valid',have,'expected',sum(ok))
if __name__=='__main__':
 p=argparse.ArgumentParser();p.add_argument('source');p.add_argument('dest');a=p.parse_args();build(a.source,a.dest)
