"""Output the two cartography plates directly from the authored game data."""
from html import escape
from pathlib import Path
from math import sin,cos,radians,pi
import json

ART=Path(__file__).resolve().parents[2]/'Art'/'Calderwick'
d=json.loads((ART/'Calderwick.json').read_text(encoding='utf8'))
b=json.loads((ART/'Below.json').read_text(encoding='utf8'))
page=[]
add=page.append
ink='#10171f'
cream='#f9ead3'
gold='#ffc669'
dim='#a8b7bb'
hot='#ff6953'
blue='#71ded7'
def rect(x,y,w,h,fill,r=0):
    add(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" fill="{fill}" rx="{r}"/>')
def txt(x,y,s,size=21,fill=cream,bold=False,anchor='start',space=0,halo=False):
    sw=' stroke="#0c141c" stroke-width="6" paint-order="stroke" stroke-linejoin="round"' if halo else ''
    style='bold' if bold else 'normal'
    add(f'<text x="{x}" y="{y}" font-family="DejaVu Sans" letter-spacing="{space}" font-size="{size}" font-weight="{style}" fill="{fill}" text-anchor="{anchor}"{sw}>{escape(s)}</text>')
def poly(pts,fill,stroke='none',width=0,closed=False,dash=''):
    path='M'+' '.join('%.1f,%.1f'%p for p in pts)+('Z' if closed else '')
    more=f' stroke-dasharray="{dash}"' if dash else ''
    add(f'<path d="{path}" stroke-width="{width}" stroke="{stroke}" fill="{fill}" stroke-linecap="round" stroke-linejoin="round"{more}/>')
def at(p):
    return (350+p[0]*.54,832+p[1]*.54)
def line(seq,c,w,dash=''):
    poly([at(p) for p in seq],'none',c,w,False,dash)

def tower(b):
    x,y=b['at'];u=b['depth']/2;v=b['width']/2
    a=radians(b['yaw']); c=cos(a);s=sin(a)
    return [at((x+i*c-j*s,y+i*s+j*c)) for i,j in ((-u,-v),(-u,v),(u,v),(u,-v))]


def disk(x,y,r,c,edge=ink,w=0):
    add(f'<circle cx="{x}" cy="{y}" r="{r}" fill="{c}" stroke="{edge}" stroke-width="{w}"/>')
def badge(x,y,n,c):
    disk(x,y,17,c,ink,4)
    txt(x,y+6,'%02d'%n,16,ink,True,'middle')
def page_top(n,title,sub,stats):
    page.clear()
    add('<svg xmlns="http://www.w3.org/2000/svg" width="2400" height="1600" viewBox="0 0 2400 1600">')
    rect(0,0,2400,1600,ink)
    # The broken seal belongs to the Directorate.
    disk(119,122,55,'none',hot,10)
    rect(107,53,24,138,ink)
    rect(113,74,12,96,cream)
    txt(215,73,'ELASTIC BAND MAN    /    HOSTILE CITY                                      '+n+'   /   02',
        18,dim,True,space=2)
    txt(210,158,title,80,cream,True)
    txt(214,206,sub,23,dim)
    for i,(num,cap,tint) in enumerate(stats):
        x=1496+i*288
        txt(x,121,num,50,tint,True)
        txt(x,167,cap,17,cream,True,space=1)
    rect(62,238,2276,2,'#39444a')
def finish(name,summary):
    rect(62,1476,2276,2,'#39444a')
    txt(63,1535,summary,22,cream)
    txt(2336,1535,'AUTHORING PLAN    /    UE 5.9     •     NATIVE FIT PENDING',16,dim,True,'end',1)
    add('</svg>')
    (ART/(name+'.svg')).write_text('\n'.join(page)+'\n',encoding='utf8')

def street_plate():
    page_top('01','Calderwick','From the freight quarter to Crown Fell',
             [('5.49 km²','ENVELOPE',gold),('1,277','BUILDING SITES',cream),('49.77 km','STREETS',cream)])
    rect(62,273,1746,1154,'#17232c',20)
    for i in range(-2,11):
        x=350+i*135
        poly([(x,289),(x,1412)],'none','#22323a',1)
    for i in range(-4,5):
        y=832+135*i
        poly([(76,y),(1796,y)],'none','#22323a',1)
    poly([at(p) for p in d['outline']],'#283740','#617078',1.4,True)
    for pool in d['basins']+d['parks']:
        poly([at(p) for p in pool['outline']],'#338590' if pool in d['basins'] else '#446f5a','none',0,True)
    for h in d['hubs']:
        poly([at(p) for p in h['reserved']],'#824941',gold,1.75,True)
    for building in d['buildings']:
        colour=('#c6987d' if building['height']<13 else '#e3d7ba' if building['height']<22 else
                '#8ca8b2' if building['height']<40 else '#c47568' if building['height']<72 else hot)
        poly(tower(building),colour,'none',0,True)
    x,y,r=d['cone']
    for k in range(19):
        points=[]
        for n in range(120):
            a=n*2*pi/120
            radius=(r-18*k)*(1-(.03+.07*k/19)*(.95+.42*sin(7*a+k*.19)+.35*cos(12*a)+.18*sin(17*a-k*.15)))
            points.append(at((x+radius*cos(a),y+radius*sin(a))))
        poly(points,('#312d33' if k<13 else '#572d29') if k<18 else '#f05d36',
             '#704941' if k<14 else '#c16a4a',1.6,True)
    for a in [2.64,3.58,1.19]:
        pts=[(x+(57+q*17)*cos(a+.123*sin(q*.46)),y+(57+q*17)*sin(a+.123*sin(q*.46))) for q in range(19)]
        line(pts,'#842820',10);line(pts,'#ff7539',6);line(pts,gold,2)
    for road in d['roads']:
        line(road['path'],'#17242d',11.3 if road['kind']=='avenue' else 8.6)
    for road in d['roads']:
        line(road['path'],'#decdc0' if road['kind']=='avenue' else '#82939d',3.9 if road['kind']=='avenue' else 2.4)
    line(d['roads'][0]['path'],gold,5.5)
    # The longer new road needs its own scale. Keep the city sheet at
    # the previous scale and print a complete location key on the left.
    line([p for p in d['approach'] if p[1]<770],gold,5,'10 7')
    route=[(250+x*.174,445+y*.174) for x,y in d['approach']]
    rect(87,418,197,340,'#10171f',9)
    poly(route,'none',gold,3)
    for point in [route[0],route[-1]]:disk(*point,4,cream)
    txt(203,475,'City',15,cream)
    txt(98,714,'Boulevard',15,cream)
    txt(98,739,'Full approach',14,dim)
    for p in b['targets']:disk(*at(p),5,hot,ink,1.5)
    for x,y,name in [(173,104,'Ferry Gate'),(443,-476,'Penny Fold'),(594,372,'Chapel Cross'),
         (863,-668,'St Anne’s'),(827,-120,'Looking Glass'),(1087,202,'Queen’s Square'),
         (1263,804,'Southbank'),(1468,-677,'Thorn College'),(1509,-375,'The Directorate'),
         (1712,538,'Brass Docks'),(2092,534,'Kiln End'),(2137,74,'Crown Fell')]:
        txt(*at((x,y)),name,19,cream,True,'middle',0,True)
    for i,h in enumerate(d['hubs']):
        xy=at(h['centre'])
        badge(*xy,i+1,hot if h['roof'] else blue)
        if h['id']=='caldera':disk(*xy,22,'none',blue,3)
    txt(95,350,'TO THE CITY',16,dim,True,space=2)
    poly([(96,378),(211,378),(194,369)],'none',gold,3)
    poly([(211,378),(194,387)],'none',gold,3)
    txt(94,848,'HOSTILE',17,gold,True,space=2)
    txt(94,877,'BOULEVARD',17,gold,True,space=2)
    txt(94,913,'Approach',17,dim)
    txt(94,942,'continues',17,dim)
    for i in range(2):rect(101+i*135,1327,135,9,(cream if i==0 else '#657277'))
    for i,s in enumerate(['0','250','500 m']):txt(102+i*135,1372,s,17,cream,anchor='middle')
    txt(1854,317,'CITY DIRECTORY',20,gold,True,space=2)
    desc=['Ration Cellars','The Drowned Baths','The Last Platform','76 m  /  The Broadcaster',
        'White Ward','The Under Court','118 m  /  The Timekeeper','Rootworks',
        '264 m  /  Director Zero','152 m  /  Coil Marshal','Salt & Copper','185 m  /  Vault to −124 m']
    for i,h in enumerate(d['hubs']):
        y=374+i*76
        badge(1871,y-5,i+1,hot if h['roof'] else blue)
        txt(1908,y,h['name'],22,cream,True)
        txt(1908,y+29,desc[i],18,dim)
    rect(1854,1286,476,2,'#465055')
    for i,(c,s) in enumerate([(blue,'Underground entrance'),(hot,'Rooftop encounter')]):
        disk(1866,1330+43*i,8,c)
        txt(1888,1337+43*i,s,19,cream)
    txt(1855,1416,'Small red dots mark eruption zones.',17,dim)
    finish('Calderwick','12 neighbourhoods     /     Same footprint as Meridian     /     Existing city retained')

def below_plate():
    page_top('02','Beneath Calderwick','Follow the public lift or find the hidden shaft.',
             [('8','DUNGEONS',blue),('96','ROOMS',cream),('−124 m','DEEPEST VAULT',hot)])
    for i in range(8):
        a,c=b['levels'][2*i:2*i+2]
        x=64+(i%4)*574
        y=273+(i//4)*544
        rect(x,y,550,524,'#1b2a33',15)
        port=b['ports'][6+3*i]
        title=port['toB'].split(' • ')[0]
        txt(x+25,y+46,title,26,cream,True)
        txt(x+25,y+82,port['toA'],19,dim)
        for j,hall in enumerate((a,c)):
            k=x+145+j*263
            txt(k,y+133,str(hall['z']).replace('-','−')+' m',18,blue,True,'middle')
            pos={r['id']:(k+r['xy'][0]*2.15,y+263+r['xy'][1]*2.15) for r in hall['rooms']}
            for link in hall['links']:
                poly([pos[link['src']],pos[link['dst']]],'none','#85929b',8)
            for room in hall['rooms']:
                u,v=pos[room['id']]
                s=room['size']*2.1
                role=room['role']
                key,c1={'valve':('V','#669d9d'),'gallery':('!',gold),'archive':('R','#bbabcc'),
                        'vault':('H',blue),'custodian':('B' if j else 'G',hot),'access':('L',cream)}[role]
                rect(u-s/2,v-s/2,s,s,c1,4)
                txt(u,v+6,key,17,ink,True,'middle')
            txt(k,y+415,hall['name'],17,cream,True,'middle')
        target=b['units'][5+4*i+3]
        rect(x+25,y+449,500,1,'#40515a')
        txt(x+25,y+494,target['name'],21,hot,True)
        txt(x+525,y+494,'LV '+str(target['level']),20,cream,True,'end')
    for i,(key,what,col) in enumerate([('L','Lift',cream),('H','Hatch',blue),('V','Shut-off','#669d9d'),
           ('!','Hazard',gold),('R','Recorder','#bbabcc'),('G','Guard',hot),('B','Boss',hot)]):
        x=69+i*324
        rect(x,1389,37,37,col,4)
        txt(x+18,1415,key,18,ink,True,'middle')
        txt(x+54,1415,what,20,cream)
    finish('Below','Plans face each building’s rear wall. The gallery and its bypass stay open at any skill level.')
street_plate()
below_plate()
