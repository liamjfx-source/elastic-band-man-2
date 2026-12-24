"""Eastward expansion: continuous extension of Northern Reach, cm."""
import math, random, sys
from pathlib import Path
sys.path.insert(0,str(Path(__file__).resolve().parent))
import northern_reach_plan as north
S=north.smooth
X0,Y0,X1,Y1=120000,6600,240000,126600
STEP=600
TILE=30000
ZONES={"Meridian Spires":(152000,24400,1100),"Copper Dunes":(211000,40100,780),
       "Cedar Lantern Valley":(160000,64000,1450),"Stonewatch":(158500,97000,2780)}
FF=north.height(X0,19200)
PATHS=(
("Meridian Road",((120000,19200,FF),(128400,19200,790),(138200,20600,920),(143000,24400,1020),(152000,24400,1100)),340,"asphalt"),
("Cedar Ridgeway",((145000,24400,1050),(145600,34000,1250),(151800,40800,1500),(153100,48400,1600),(158800,56200,1430),(160000,64000,1450)),255,"gravel"),
("Stonewatch Trail",((160000,64000,1450),(158400,72800,1750),(151700,79400,2280),(154300,88200,2700),(158500,97000,2780)),245,"gravel"),
("Dune Highway",((153100,48400,1600),(163000,47400,1750),(174600,42500,1700),(184600,41000,1290),(195000,40500,940),(202200,40100,810),(211000,40100,780)),290,"sandroute"),
)
SEGS=[(u,v,w) for _,nodes,w,_ in PATHS for u,v in zip(nodes,nodes[1:])]
def nearest(x,y):
    bd=1e20; target=0.
    for (ax,ay,az),(bx,by,bz),w in SEGS:
        dx,dy=bx-ax,by-ay
        t=max(0.,min(1.,((x-ax)*dx+(y-ay)*dy)/(dx*dx+dy*dy)))
        dist=(x-ax-t*dx)**2+(y-ay-t*dy)**2
        if dist<bd:bd=dist;target=az+(bz-az)*t
    return math.sqrt(bd),target
def desert(x,y):
    return S((x-181000+4900*math.sin(y/10300))/18000)*S((82800-y)/15000)
def lake(x,y):
    d=math.hypot((x-168300)/3100.,(y-65100)/2450.)
    return d+.05*math.sin(y/430.)+.045*math.cos(x/510.)
def height(x,y):
    dx=x-X0
    edge=north.height(X0,y)
    if dx<.01:return edge
    def p(cx,cy,h,sx,sy):return h*math.exp(-((x-cx)/sx)**2-((y-cy)/sy)**2)
    arid=desert(x,y)
    dalt=arid*(420+710*(.5+.5*math.sin(x/3950.+y/7900.))**1.4+280*math.sin(y/1820.+x/5100.))
    mes=p(225500,52500,4100,9200,6300)+p(230000,62400,7800,11000,8900)
    z=490+math.sin(x/9900+y/9100)*405+math.sin(x/3570-y/2550)*164+dalt+arid*mes
    z+=p(138000,66400,5200,12500,22400)+p(184000,82400,4100,13500,17700)
    z+=p(163000,110100,8800,21000,14900)+p(216500,106000,6700,24000,22500)
    a=S(dx/24500.)
    z=edge*(1-a)+z*a
    dist,grade=nearest(x,y)
    blend=(1-S((dist-410.)/2850.))*S(dx/3600.)
    z+=(grade-z)*blend
    for cx,cy,h in ZONES.values():
        q=1-S((max(abs(x-cx),abs(y-cy))-4350.)/4000.)
        if q>0:z+=(h-z)*q
    ell=lake(x,y)
    if ell<1.5:
        blend_lake=1.-S((ell-1.17)/.33)
        zs=1230+S((ell-.83)/.40)*390
        z+=(zs-z)*blend_lake
    return z
def paint(x,y,z):
    if x<=X0+1e-6:return north.paint(X0,y,z)
    grade=math.hypot(height(x+190,y)-height(x-190,y),height(x,y+190)-height(x,y-190))/380.
    snow=S((z-9150.)/1900.)
    stone=.04+.78*S((grade-.28)/.34)
    return stone,snow,desert(x,y)
def tile(i,j):
    xx=X0+TILE*i;yy=Y0+TILE*j
    ox,oy=xx+TILE/2,yy+TILE/2
    pts=[];colors=[];faces=[]
    n=TILE//STEP+1
    for b in range(n):
        for a in range(n):
            x=xx+a*STEP;y=yy+b*STEP; z=height(x,y)
            pts.append((x-ox,y-oy,z));colors.append(paint(x,y,z))
    for j in range(n-1):
        for i in range(n-1):
            a=j*n+i;b=a+1;c=a+n;d=c+1
            faces.extend(((a,c,b),(b,c,d)))
    return (ox,oy,0.),pts,colors,faces
def sampled(x,y):
    lx=X0+math.floor((x-X0)/STEP)*STEP
    ly=Y0+math.floor((y-Y0)/STEP)*STEP
    ax=(x-lx)/STEP;ay=(y-ly)/STEP
    a=height(lx,ly);b=height(lx+STEP,ly);c=height(lx,ly+STEP);d=height(lx+STEP,ly+STEP)
    if ax+ay<=1:return a+(b-a)*ax+(c-a)*ay
    return d+(c-d)*(1-ax)+(b-d)*(1-ay)
def ribbon(nodes,half):
    ox,oy,_=nodes[0]
    edges=[]
    for k,(a,b) in enumerate(zip(nodes,nodes[1:])):
        ax,ay,_=a;bx,by,_=b
        n=math.ceil(math.hypot(bx-ax,by-ay)/220.)
        for j in range(n+int(k==len(nodes)-2)):
            t=j/n; edges.append((ax+(bx-ax)*t,ay+(by-ay)*t))
    pts=[];faces=[]
    for i,(x,y) in enumerate(edges):
        pre=edges[max(0,i-1)]; post=edges[min(len(edges)-1,i+1)]
        dx,dy=post[0]-pre[0],post[1]-pre[1]; length=math.hypot(dx,dy)
        for k in (-1,1):
            xx=max(X0,x-half*k*dy/length); yy=y+half*k*dx/length
            pts.append((xx-ox,yy-oy,sampled(xx,yy)+9))
    for a in range(0,len(pts)-2,2):
        faces.extend(((a,a+1,a+2),(a+1,a+3,a+2)))
    return (ox,oy,0.),pts,[(0.,0.,0.)]*len(pts),faces
def pond():
    x,y=168300,65100
    v=[(0.,0.,1415.)]
    for a in range(100):
        f=2*math.pi*a/100
        rr=.99+.055*math.sin(3*f)+.025*math.cos(7*f)
        v.append((3100*rr*math.cos(f),2450*rr*math.sin(f),1415.))
    return (x,y,0.),v,[(0.,0.,0.)]*len(v),[(0,(i+1)%100+1,i+1) for i in range(100)]
def foliage():
    f={k:[] for k in "ABD"}
    rr=random.Random(20261220)
    for y0 in range(Y0+1000,Y1-1000,1550):
        for x0 in range(X0+1200,X1-1100,1550):
            x=x0+rr.randrange(-650,650);y=y0+rr.randrange(-650,650)
            if desert(x,y)>.42 or lake(x,y)<1.38 or nearest(x,y)[0]<680:continue
            if any(max(abs(x-cx),abs(y-cy))<4400 for cx,cy,_ in ZONES.values()):continue
            z=sampled(x,y);p=.24+.25*math.exp(-((x-161000)/14000)**2-((y-63000)/24000)**2)
            if z>8700 or rr.random()>p:continue
            k=rr.choice("ABDDD" if 54000<y<75000 else "AABD")
            f[k].append((x,y,z,rr.uniform(.75,1.28),rr.randrange(-180,180)))
    return f
def check():
    for j in range(201):
        y=Y0+STEP*j
        assert height(X0,y)==north.height(X0,y)
    for name,(x,y,z) in ZONES.items():
        assert abs(height(x,y)-z)<.01,name
        assert x>121000 and y>=Y0 and y<=Y1
    for name,nodes,w,_ in PATHS:
        assert w>=245 and len(ribbon(nodes,w)[3])>64,name
        for (x0,y0,z0),(x1,y1,z1) in zip(nodes,nodes[1:]):
            assert abs(z1-z0)/math.hypot(x1-x0,y1-y0)<.20,name
    assert height(168300,65100)<1320 and desert(215000,35000)>.95
    assert sum(map(len,foliage().values()))>450
    return dict(regions=list(ZONES),new_area_km2=(X1-X0)*(Y1-Y0)/1e10,trees=sum(map(len,foliage().values())),seam_exact_samples=201,paths=len(PATHS))
if __name__=="__main__":
    import json
    print(json.dumps(check()))
