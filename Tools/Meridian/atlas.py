"""Print an overhead design sheet directly from the Meridian layout."""
import json
from html import escape
from pathlib import Path
from math import radians,cos,sin

ART=Path(__file__).resolve().parents[2]/'Art'/'Meridian'
d=json.loads((ART/'Meridian.json').read_text(encoding='utf8'))
page=['<svg xmlns="http://www.w3.org/2000/svg" width="2200" height="1480" viewBox="0 0 2200 1480">']
add=page.append
cream='#eff7ee'
dim='#9fbccb'
gold='#ffce68'
aqua='#68ffe4'
ink='#071421'
pink='#ff8c85'
air=['#79ffe1','#81ccff','#ff95cd','#ffdb73']

def rect(x,y,w,h,fill,r=0):
    add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{fill}" rx="{r}"/>')
def txt(x,y,s,size=21,fill=cream,bold=False,anchor='start',space=0,halo=False):
    sw=' stroke="#0a1726" stroke-width="6" paint-order="stroke" stroke-linejoin="round"' if halo else ''
    style='bold' if bold else 'normal'
    add(f'<text x="{x}" y="{y}" font-family="DejaVu Sans" letter-spacing="{space}" font-size="{size}" font-weight="{style}" fill="{fill}" text-anchor="{anchor}"{sw}>{escape(s)}</text>')
def poly(pts,fill,stroke='none',width=0,closed=False,dash=''):
    path='M'+' '.join('%.1f,%.1f'%p for p in pts)+('Z' if closed else '')
    more=f' stroke-dasharray="{dash}"' if dash else ''
    add(f'<path d="{path}" stroke-width="{width}" stroke="{stroke}" fill="{fill}" stroke-linecap="round" stroke-linejoin="round"{more}/>')
def at(p):
    return (335+p[0]*.48,784+p[1]*.48)
def line(seq,c,w,dash=''):
    poly([at(p) for p in seq],'none',c,w,False,dash)
def badge(x,y,num,colour):
    add(f'<circle cx="{x}" cy="{y}" r="17" fill="{colour}" stroke="{ink}" stroke-width="4"/>')
    txt(x,y+6,str(num),17,ink,True,'middle')
def tower(b):
    x,y=b['at'];u=b['depth']/2;v=b['width']/2
    a=radians(b['yaw']); c=cos(a);s=sin(a)
    return [at((x+i*c-j*s,y+i*s+j*c)) for i,j in ((-u,-v),(-u,v),(u,v),(u,-v))]

rect(0,0,2200,1480,ink)
rect(66,48,50,8,gold)
txt(139,61,'ELASTIC BAND MAN  V2     /     CITY DESIGN     /     01',19,dim,True,space=2)
txt(62,155,'Meridian',81,cream,True)
txt(529,155,'2526',81,aqua)
txt(66,205,'From the old road to the rooftop city',28,cream)
txt(2134,76,'2.64 × 2.08 KM',27,cream,True,'end')
txt(2134,117,'11 neighbourhoods   /   6 destinations',23,dim,False,'end')
txt(2134,155,'40.43 km of street centrelines',23,dim,False,'end')
txt(2134,203,'LOCAL PLAN    ·    SUBJECT TO SITE SURVEY',16,gold,True,'end',1)
rect(65,244,1568,1080,'#0c2031',27)
for i in range(-1,11):
    x=335+i*120
    poly([(x,259),(x,1309)],'none','#173246',1)
for i in range(-4,5):
    y=784+120*i
    poly([(78,y),(1618,y)],'none','#173246',1)
poly([at(p) for p in d['outline']],'#133d41','#28716a',2,True)
for p in d['parks']:
    poly([at(q) for q in p['outline']],'#287455','#58ad77',1,True)
for b in d['buildings']:
    shade=('#cd926c' if b['height']<17 else '#c7cfa1' if b['height']<45 else
           '#64b9bd' if b['height']<100 else '#6197cd' if b['height']<180 else '#a594e0')
    poly(tower(b),shade,'none',0,True)
for r in d['roads']:
    line(r['path'],'#071924',10 if r['kind']=='avenue' else 7)
for r in d['roads']:
    line(r['path'],'#a6c9c6' if r['kind']=='avenue' else '#789fa4',3.7 if r['kind']=='avenue' else 2.3)
line(d['approach'],'#0c1721',12)
line(d['approach'],gold,6,'11 7')
line(d['roads'][0]['path'],gold,5)
for i,r in enumerate(d['air']):
    line(r['path'],'#102135',5,'8 8')
    line(r['path'],air[i],3,'8 8')
txt(92,321,'SOUTH',16,dim,True,space=2)
poly([(94,349),(172,349)],'none',cream,3)
poly([(156,341),(174,349),(156,357)],'none',cream,3)
txt(94,718,'MERIDIAN',19,gold,True,space=1)
txt(94,744,'ROAD',19,gold,True,space=1)
txt(94,838,'Proposed link',18,dim)
for x,y,title in [(170,120,'Old Mills'),(431,382,'Weavers Common'),(558,-531,'Glassworks'),
                  (915,-189,'Lumen Campus'),(955,572,'Rain Gardens'),(1407,-666,'Canopy'),
                  (1483,44,'Pearl Exchange'),(1639,551,'Kite Harbour'),(1948,-487,'Orbital'),
                  (2102,29,'Zenith'),(2366,254,'Daybreak Bay')]:
    xx,yy=at((x,y));txt(xx,yy,title,18,cream,True,'middle',0,True)
for i,h in enumerate(d['hubs']):
    x,y=at(h['centre'])
    badge(x,y,i+1,gold if not h['roof'] else aqua)
poly([(97,1257),(337,1257)],'none',cream,3)
for xx in [97,217,337]:
    poly([(xx,1249),(xx,1265)],'none',cream,2)
for x,s in [(97,'0'),(217,'250'),(337,'500 m')]:
    txt(x,1294,s,16,dim,anchor='middle')
txt(1680,284,'THE JOURNEY',19,gold,True,space=2)
sub=['Garage and charging court','Market hall and street stop','Clinic and 54 m roof pad',
     'Civic exchange and 104 m pad','Harbour and 154 m pad','Observatory and 232 m pad']
for i,h in enumerate(d['hubs']):
    y=347+i*91
    badge(1695,y-4,i+1,gold if not h['roof'] else aqua)
    txt(1734,y+2,h['name'],23,cream,True)
    txt(1734,y+33,sub[i],18,dim)
rect(1677,874,450,2,'#345265')
txt(1680,925,'AIR ROUTES',19,aqua,True,space=2)
for i,r in enumerate(d['air']):
    y=976+49*i
    poly([(1681,y-7),(1730,y-7)],'none',air[i],4,False,'8 7')
    txt(1751,y,r['name'],20)
    txt(2123,y,str(r['height'])+' m',19,dim,True,'end')
txt(1680,1200,'BUILDING HEIGHT',17,dim,True,space=1)
for i,(colour,label) in enumerate(zip(['#cd926c','#c7cfa1','#64b9bd','#6197cd','#a594e0'],
                ['<17','17–45','45–100','100–180','180+'])):
    rect(1679+92*i,1228,84,17,colour,3)
    txt(1721+92*i,1275,label,15,dim,False,'middle')
txt(1679,1310,'Metres above street level',17,dim)
rect(65,1370,2068,2,'#294357')
txt(66,1422,'The gold road leads from brick workshops through planted terraces to the high city.',22,cream)
txt(2134,1422,'DESIGN DATA   /   UE 5.9',17,dim,True,'end',1)
add('</svg>')
(ART/'Meridian.svg').write_text('\n'.join(page)+'\n',encoding='utf8')
