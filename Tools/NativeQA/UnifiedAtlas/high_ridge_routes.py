"""High Ridge path layout, relative to actual existing Northern Reach coordinates (cm)."""
import math
from collections import Counter

MAIN=((-37500,61200),(-35600,64200),(-34300,67900),(-33400,71700),(-31400,74800),
      (-29300,77200),(-27000,79000),(-24800,79300),(-22400,77000),(-20000,73000),
      (-18100,70400),(-15800,69400),(-13700,71600),(-11500,74000),(-9400,74300),
      (-7550,72000),(-5900,67800),(-4500,64000),(-3300,60600),(-1700,58700),(420,58010))
# ID, displayed name, difficulty, core half-width, terrain-guided path.
RUNS=(
 ('G1','Learner Meadow','GREEN',440,((-4820,64900),(-4870,62750),(-4460,61200),(-3880,59900),(-3470,58000),(-2380,56300))),
 ('G2','Pine Nursery','GREEN',405,((-7200,68100),(-6930,65800),(-6410,63800),(-5840,61800),(-5510,59700),(-5430,57700),(-4490,55300))),
 ('B1','Larch Cruise','BLUE',480,((-13200,72100),(-11900,72700),(-9850,71900),(-8360,70000),(-7440,68800),(-7200,68100))),
 ('B2','Glacier Traverse','BLUE',510,((-20000,73000),(-18500,69600),(-17000,66200),(-15150,63700),(-13900,62880))),
 ('B3','Silver Ridge','BLUE',455,((-24800,79300),(-23200,80800),(-20200,81200),(-17000,80550),(-13900,79000),(-11200,77350),(-10400,76650))),
 ('R1','Eagle Hollow','RED',435,((-33200,72200),(-32200,75000),(-29750,77700),(-27200,79600),(-25500,79520))),
 ('R2','Quartz Bowl','RED',470,((-31200,74800),(-28600,73600),(-26250,73100),(-23900,72700),(-21850,72000),(-20700,73070))),
 ('K1','White Fang','BLACK',470,((-37500,61200),(-35300,58600),(-32300,56300),(-29700,55100),(-26500,54000),(-22600,53900),(-18900,54000),(-15400,53900),(-12100,53650),(-9500,52850),(-6290,51890))),
 ('K2','Raven Face','BLACK',430,((-34400,67900),(-32800,67100),(-29600,65500),(-26100,63600),(-22500,62500),(-18000,62500),(-14100,61000),(-10500,59100),(-8070,57100))),
)
# Access & walk-back links, separate from numbered pistes. Heavily shared parts
# are kept in one ribbon; Y=58010 connection intentionally meets the existing runout.
LINKS=(
 ('A1','Village Return',340,((-8070,57100),(-6630,56240),(-4490,55300),(-3370,55560),(-2380,56300),(-1350,57450),(420,58010))),
 ('A2','White Fang Exit',270,((-6290,51890),(-6730,53300),(-6630,54900),(-6630,56240))),
 ('A3','Beginner Tow Upper',205,((-5350,64600),(-5140,64780),(-4820,64900))),
 ('A4','Beginner Tow Base',215,((-2700,56000),(-2530,56120),(-2380,56300))),
 ('A5','Upper Ridge Link Lower',250,((-10400,76650),(-10500,76900),(-10850,77140),(-11200,77350))),
 ('A6','Upper Ridge Link Top',245,((-25400,80820),(-24690,80900),(-23200,80800))),
 ('A7','Glacier Walk-Off',270,((-13900,62880),(-12700,63950),(-10500,65000),(-8430,65100),(-6800,65100))),
 ('A8','Quartz Return Merge',230,((-20700,73070),(-20000,73000))),
)

def unit(x,y):
 d=math.hypot(x,y)
 if d<1.e-7:raise ValueError('Zero-length control segment')
 return x/d,y/d

def frames(points,step=135.):
    """Clamped Catmull-Rom directions; smoother than a sequence of hard corners."""
    if len(points)<2:raise ValueError('At least two points')
    out=[]
    for i,(a,b) in enumerate(zip(points,points[1:])):
        p=points[max(i-1,0)];q=points[min(i+2,len(points)-1)]
        ta=unit(b[0]-p[0],b[1]-p[1]);tb=unit(q[0]-a[0],q[1]-a[1])
        d=math.dist(a,b)
        N=max(2,math.ceil(d/step))
        for j in range(N):
            t=j/N;t2=t*t;t3=t*t2
            out.append(tuple((2*t3-3*t2+1)*a[k]+(t3-2*t2+t)*ta[k]*d*.71+
                             (-2*t3+3*t2)*b[k]+(t3-t2)*tb[k]*d*.71 for k in (0,1)))
    out.append(points[-1]);s=0.;rows=[]
    for i,(x,y) in enumerate(out):
        a=out[max(i-1,0)];b=out[min(i+1,len(out)-1)]
        tx,ty=unit(b[0]-a[0],b[1]-a[1])
        if i:s+=math.dist(out[i-1],(x,y))
        rows.append((x,y,-ty,tx,s))
    return rows

def audit(terrain):
    info=[]
    for code,name,grade,half,xy in RUNS:
        p=frames(xy)
        h=[terrain.height(x,y) for x,y,*_ in p]
        grades=[(a-b)/(q[-1]-r[-1]) for a,b,r,q in zip(h,h[1:],p,p[1:])]
        n=max(1,round(1120./135.))
        rolling=[sum(grades[i:i+n])/n for i in range(len(grades)-n+1)]
        display=Counter(x[2] for x in RUNS)
        assert display=={'GREEN':2,'BLUE':3,'RED':2,'BLACK':2}
        assert p[-1][-1]>7500 and h[0]-h[-1]>800
        assert all(x<-4450 or y<62550 for x,y,*_ in p),code
        info.append(dict(code=code,name=name,grade=grade,length_m=round(p[-1][-1]/100.,1),
            drop_m=round((h[0]-h[-1])/100.,1),primary_max_grade_pct=round(max(rolling)*100.,1),
            max_short_grade_pct=round(max(grades)*100.,1),low_short_grade_pct=round(min(grades)*100.,1)))
    return info
