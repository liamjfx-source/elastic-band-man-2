"""Additive Northern Reach for the current Blackwater V2 world. Centimetres."""
from math import exp, sin, cos, hypot
from random import Random
X0,X1,Y0,Y1=-120000,120000,6600,126600
TILE,STEP=30000,600
SNOW=7400
KEYS=((6600,7600),(19500,7600),(31000,12500),(43000,20100),(55000,10400),(68500,14000),(80500,27600),(93800,22800),(108000,37800),(126600,45500))
def smooth(a):
    t=min(1.,max(0.,a))
    return t*t*(3-2*t)
def center(y):
    for (ya,a),(yb,b) in zip(KEYS,KEYS[1:]):
        if y<=yb:return a+(b-a)*smooth((y-ya)/(yb-ya))
    return KEYS[-1][1]
def width(y):
    q=smooth((y-Y0)/4000.)
    return 600+q*(170+125*sin((y-Y0)/13700))
FORK_Y=33000
FORK_X=center(FORK_Y)
def fork_y(x):
    t=min(1,max(0,(FORK_X-x)/(FORK_X+36000.)))
    return FORK_Y+4100*sin(t*8.2)*sin(t*1.570796)+9000*t
def fork_w(x):
    return 430+90*sin(x/4400)
def fork_z(x):
    d=max(0.,FORK_X-x)
    return -110.+.032*d
def raw(x,y):
    def peak(xc,yc,xs,ys,h):
        return h*exp(-((x-xc)/xs)**2-((y-yc)/ys)**2)
    # Moorland -> wooded hills -> two mountain chains, with a broad river valley.
    q=smooth((y-Y0)/6500.)
    ridges=(peak(-35000,60200,24000,19700,12500)+peak(-62500,82000,30000,26500,18400)
        +peak(-8000,106000,18000,21000,10700)+peak(77300,74000,26000,31000,13200)
        +peak(99000,96200,21000,23500,10400))
    spine_x=-44700+.16*(y-75400)
    spire=max(0.,1.-abs(x-spine_x)/12300.-abs(y-75400)/15300.)
    ridges+=14200*spire**1.28
    folds=365*sin(x/7600+y/8100)+240*cos(x/3300-y/3950)+90*sin(x/1770)*cos(y/2000)
    meadow=1-.80*exp(-((x-19200)/13800)**2-((y-15300)/14500)**2)
    h=-8+q*(630+folds+ridges)*meadow
    shelf=1.-smooth((hypot((x-2000)*1.05,(y-54100)*.83)-2050.)/2500.)
    return h+(2250.-h)*shelf
def height(x,y):
    if y<=Y0+1e-6:
        d=abs(x-7600.)
        return -8.-232.*(1.-smooth((d-495.)/105.))
    d=abs(x-center(y))
    width0=width(y)
    h=raw(x,y)
    # Blend into a real concave riverbed below the animated water.
    m=smooth((d-width0*.77)/(width0*.27))
    bank=-8+155*smooth((y-Y0)/2000)
    t=smooth((d-width0)/5100)
    h0=((-240.+(bank+240.)*m)*(1-t)+h*t)
    if -36000<x<FORK_X and abs(y-fork_y(x))<fork_w(x)+2450:
        ds=abs(y-fork_y(x))
        sw=fork_w(x)
        ws=fork_z(x)
        nt=smooth((ds-sw*.67)/(sw*.33))
        bed=ws-125+(215*nt)
        k=smooth((ds-sw)/2100)
        h0=min(h0,bed*(1-k)+h0*k)
    return h0
def paint(x,y,z):
    dx=height(x+180,y)-height(x-180,y)
    dy=height(x,y+180)-height(x,y-180) if y>Y0+180 else 0.
    grade=hypot(dx,dy)/360.
    grain=170*sin(x/2700)+230*sin(y/4200+x/5100)
    snow=smooth((z-SNOW+grain)/2400.)
    rock=smooth((grade-.23)/.42)*.8+smooth((z-4750+grain)/4400)*.33
    return min(1.,rock),snow,0.
def reg(a,b,step):
    return sorted(set([a,b]+list(range(a,b,step))))
def grid(ix,iy):
    xx=X0+TILE*ix; yy=Y0+TILE*iy
    xs=reg(xx,xx+TILE,STEP);ys=reg(yy,yy+TILE,STEP)
    xs=sorted(set(xs+[v for v in (7000,7100,7600,8100,8200) if xx<v<xx+TILE]))
    ox=xx+TILE/2;oy=yy+TILE/2; pts=[];co=[];faces=[]
    for y in ys:
        for x in xs:
            z=height(x,y);pts.append((x-ox,y-oy,z));co.append(paint(x,y,z))
    n=len(xs)
    for j in range(len(ys)-1):
        for i in range(n-1):
            a=j*n+i; b=a+1; c=a+n; d=c+1
            faces.extend(((a,b,c),(b,d,c)))
    return (ox,oy,0),pts,co,faces
def water(which):
    pts=[]; faces=[]
    if which=="main":
        ox,oy=7600,Y0
        for y in reg(Y0,Y1,300):
            x=center(y);d=width(y)*.96
            pts.extend(((x-d-ox,y-oy,-110),(x+d-ox,y-oy,-110)))
    else:
        ox,oy=0,FORK_Y
        for x in reg(-35990,round(FORK_X+100),250):
            y=fork_y(x);d=fork_w(x)*.88;z=fork_z(x)
            pts.extend(((x,y-d-oy,z),(x,y+d-oy,z)))
    for i in range(0,len(pts)-2,2):
        faces.extend(((i,i+1,i+2),(i+1,i+3,i+2)) if which=="main"
                     else ((i,i+2,i+1),(i+1,i+2,i+3)))
    return (ox,oy,0.),pts,[(0.,0.,0.)]*len(pts),faces
def foliage():
    rng=Random(519420); out={s:[] for s in "ABCD"}
    for y0 in range(Y0+1350,Y1-1100,1750):
        for x0 in range(X0+1200,X1-1100,1750):
            x=x0+rng.uniform(-770,770);y=y0+rng.uniform(-770,770)
            z=height(x,y)
            d=abs(x-center(y))-width(y)
            along=abs(y-fork_y(x))-fork_w(x) if -37000<x<FORK_X else 10000
            if abs(x-2000)<3150 and abs(y-54100)<3150:continue
            if min(d,along)<660 or paint(x,y,z)[1]>.15 or z<5:continue
            reserve=8500<x<28500 and y<19800
            regional=.5+.23*sin(x/6800)*cos(y/6200)+.13*sin(x/2300-y/3310)
            prob=(.10 if reserve else regional) * (1 if z<5800 else .59)
            by_water=min(d,along)<2500
            if rng.random()>min(.93,prob+(.22 if by_water else 0.)):continue
            t=rng.choice("AAAB" if by_water else "BCDD" if z>4700 else "ABCD")
            out[t].append((x,y,z,rng.uniform(.74,1.28),rng.uniform(-180,180)))
    return out
def check():
    assert height(6000,Y0)==-8 and height(7600,Y0)==-240
    assert center(Y0)==7600 and width(Y0)==600
    assert height(center(90000),90000)<-110
    assert height(-62500,82000)>16000 and paint(-62500,82000,height(-62500,82000))[1]>.9
    assert 2350<sum(map(len,foliage().values()))<7000
    f=grid(4,0);g=grid(5,0)
    def edge(tile,x):
        p,vs,_,_=tile
        return sorted([(y+p[1],z) for a,y,z in vs if a+p[0]==x])
    assert edge(f,30000)==edge(g,30000)
    return {"footprint_km2":(X1-X0)*(Y1-Y0)/1e10,"tree_count":sum(map(len,foliage().values())),
            "existing_river_seam_cm":[7000,8200,Y0,-110],"highest_named_sample_m":round(height(-44700,75400)/100,1),"village_shelf_cm":[2000,54100,2250]}
if __name__=="__main__":
    import json
    print(json.dumps(check()))
