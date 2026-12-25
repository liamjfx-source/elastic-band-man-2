"""A recognisable British working city with the Directorate hiding in it.

Each street address has a frontage and roof, distinct from its neighbours.
Private dwellings retain a closed front door. Public street rooms or building
lobbies open into fully modelled spaces when the detailed pass is selected.
"""
from collections import defaultdict
from math import floor,ceil,pi,cos,sin,radians
from forms import Mesh,Parts,ring,rounded,crest
from fixtures import place,bench,terminal,shelf,pod,fixture
from dungeons import bed
from plan import offset

# Street signage avoids duplicated shop rows. No names from another project.
NAMES={
    'chemist':['Moss Pharmacy','Rowan Chemist','Northgate Health','Dispensary'],
    'bakery':['Copper Kettle','Dawn Bakery','Kirk’s Pies','The Loaf'],
    'coin':['Royal Exchange'],
    'shop':['Rowe Outfitters','Wren Hardware','The Toy Box','The Paper Shop'],
    'corner':['Barker’s News','Home Stores','Fold Grocer','Quick Stop'],
    'bank':['King Street Bank','Mutual Society','County Trust','The Vaults'],
    'cinema':['The Empire','Palais Pictures','The Picture House','The Criterion'],
    'pub':['The Last Bell','The Regent','The Copper Stag','Raven & Rose'],
    'arcade':['Crown Arcade','Westgate Games','The Penny Hall','The Pier'],
    'repair':['Brass Motors','Cooper Tyres','Repairs','Service Yard'],
    'lab':['Materials Office','Medical Annex','Testing Centre','Records Unit'],
    'ward':['Outpatients','Blood Bank','Crown Health','Day Surgery'],
    'ministry':['City Services','Census Office','Security Bureau','Public Enquiries'],
    'archive':['Local Studies','Survey Office','Archive','Registry'],
}
SHOPS={'shop','chemist','corner','bakery','pub','bank','cinema','arcade'}
WORKS={'warehouse','furnace','repair','ruin'}
PRIVATE={'terrace'}
HEIGHT=4.02

def fascia(b):
    labels=NAMES.get(b['style'])
    return labels[(b['variant']+b['road'])%len(labels)] if labels else ''

def colours(b):
    v=b['variant']
    style=b['style']
    wall=('brick','smog','terracotta','barn','buff','brick','ashlar','smog')[v%8]
    trim=('green','navy','dried','petrol','iron','green','bronze','walnut')[(v//2+b['road'])%8]
    if style in ('ward','lab'):wall,trim=('bone','chalk','tile')[v%3],'petrol'
    if style=='ministry':wall,trim=('iron','lead','black')[v%3],'red'
    if style=='bank':wall,trim='stone','bronze'
    if style in WORKS:trim=['lead','rust','joint','rail'][v%4]
    return wall,trim

def lintel(q,b,detail):
    d,w=b['depth']/2,b['width']/2
    style=b['style']
    v=b['variant'];face,trim=colours(b)
    s,m,g=q['Structure'],q['Detail'],q['Glass']
    back=q['Brick'] if face in ('brick','smog','terracotta','barn') else s
    s.box((0,0,-.072),(2*d,2*w,.256),'stone')
    door=1.42 if style not in WORKS else 2.34
    # A blocked private entrance is expressed by a real door and letter plate.
    enter=detail and style not in PRIVATE
    if not enter:
        back.box((0,0,2.041),(2*d,2*w,3.97),face)
        for sign in (-1,1):
            m.box((-d-.027,sign*(w+door)/2,1.801),(.051,w-door-.516,2.221),'tint')
            m.box((-d-.056,sign*(w+door)/2,.62),(.094,w-door-.263,.148),trim)
        m.box((-d-.052,0,1.406),(.094,1.483,2.714),trim)
        m.box((-d-.107,0,1.237),(.038,.46,.117),'brass')
        m.box((-d-.134,.489,1.121),(.065,.118,.152),'brass')
    else:
        back.box((d-.113,0,2.042),(.226,2*w,3.98),face)
        for sign in (-1,1):
            back.box((0,sign*(w-.12),2.042),(2*d,.24,3.98),face)
            dy=sign*(w+door)/2
            span=w-door
            s.box((-d+.109,dy,.278),(.218,span,.444),trim)
            g.box((-d+.084,dy,1.867),(.074,span,2.736),'glass')
            for j in range(4):
                m.box((-d+.024,sign*(door+j*(w-door)/3.),1.848),(.167,.11,2.774),trim)
            m.box((-d,dy,2.739),(.157,span,.078),trim)
        s.box((-d+.11,0,3.621),(.22,2*w,.802),face)
        for x in (-d*.47,d*.42):
            for sign in (-1,1):
                fixture(m,x,w*.46*sign,4.025,min(3.5,d*.55),'lamp' if v%3 else 'office')
    s.box((0,0,4.176),(2*d+.14,2*w+.14,.322),trim)
    m.box((-d-.164,0,3.656),(.31,2*w-.213,.781),trim)
    if style in SHOPS:
        for j in range(9):
            m.box((-d-.611,(j-4)*(2*w-.58)/9,3.165),(.984,(2*w-.58)/9,.085),
                  'cream' if j%2 and style in ('bakery','corner','arcade') else trim)
        for sign in (-1,1):m.box((-d-.318,sign*(w-.57),3.59),(.084,.109,.524),'lamp')
    if style in ('lab','ministry','archive'):
        # The Directorate seal also appears on small buildings off the main route.
        crest(m,-d-.329,w-.911,3.677,.307)
        m.box((-d-.45,-w+.44,3.095),(.655,.261,.204),'iron')
        m.box((-d-.781,-w+.44,3.095),(.04,.188,.112),'alarm')
    if not enter:return
    p=Parts()
    u,t=p['Structure'],p['Detail']
    # Real furniture behind street glazing. A clear central aisle reaches the back desk.
    if style in SHOPS or style in ('lab','archive','studio','ministry','ward'):
        terminal(p,d-1.5,0,'ward' if style in ('ward','lab','chemist') else 'office')
    for side in (-1,1):
        y=side*(w-2.36)
        if style in ('shop','archive','chemist','corner','bakery'):
            shelf(p,d*.31,y,min(w*.53,3.18),style in ('chemist','bakery'))
            u.box((-d+1.396,y,.482),(1.416,2.517,.964),'oak' if side==1 else 'green')
            for j in range(4):t.box((-d+1.39,y-.946+.624*j,1.107),(.823,.489,.276),
                                  ('leaf','red','linen','gold')[(v+j)%4])
        elif style=='pub':
            bench(u,-d*.44,y,0,2.95,'dried',180)
            u.tube((-.21*d,y,.026),(-.21*d,y,.772),.134,'iron',7)
            u.tube((-.21*d,y,.773),(-.21*d,y,.867),.716,'oak',10)
            t.tube((-.21*d,y,.867),(-.21*d,y,1.03),.075,'brass',7)
        elif style=='lab':pod(p,-d*.44,y,3.544,False)
        elif style=='ward':bed(p,-d*.33,y)
        elif style in WORKS:
            for j in range(2):
                x=d*(.51 if j else -.51)
                u.box((x,y,.757),(1.94,2.334,1.514),'iron' if j else 'buff')
                t.box((x,y,1.517),(1.989,.211,.026),'red' if style=='furnace' else 'iron')
        elif style in ('arcade','cinema'):
            for j in range(3):
                x=-d*.654+j*2.4
                u.box((x,y,.574),(.96,1.319,1.148),'dried')
                u.box((x+.141,y,1.587),(.673,1.281,.879),'iron')
                t.box((x-.21,y,1.65),(.036,1.103,.555),'plasma' if j%2 else 'amber')
        else:
            bench(u,-d*.32,y,0,3.553,'teak' if side>0 else 'green')
            u.box((d-.235,y,1.39),(.149,1.214,2.78),trim)
            t.box((d-.324,y,.969),(.04,.24,.104),'brass')
    place(q,p,(0,0,.056))

def mass(q,b,detail):
    d,w=b['depth']/2,b['width']/2
    style,v,z=b['style'],b['variant'],b['height']
    s,m=q['Structure'],q['Detail']
    wall,trim=colours(b)
    private=style in PRIVATE
    low=4.337
    tall=style in ('ministry','studio','flats','lab','ward','bank')
    folded=style in WORKS
    if z>low+.79:
        if tall:
            inset=min(1.78,z*.023)
            p=rounded(2*d-.22,2*w-.22,.45 if v%2 else 1.57,2)
            a=ring(p,low);c=ring(p,z)
            mat=('sky','marine','lead','mirror')[v%4] if style!='ministry' else 'black'
            q['Facade'].band(a,c,mat,panels=True)
            for sign in (-1,1):
                for j in range(4):
                    y=w*(-.936+.624*j)
                    m.box((sign*(d-.1),y,(z+low)/2),(.508,.456,z-low),wall)
            if detail:
                for i in range(1,b['floors']-1,2 if v%3 else 3):
                    level=low+i*3.4
                    m.box((0,0,level),(d*2+.231,w*2+.234,.233),trim if i%3 else wall)
            s.box((0,0,z+.145),(2*d+.214,2*w+.214,.297),'lead')
            s.box((1,1,z+.551+inset*.5),(d*.796,w*.644,inset+.592),trim)
            if style=='ministry':
                crest(m,-d-.312,.0,z-4.32,2.253)
                m.tube((1.,1.,z+.87),(1.,1.,z+7.523),.135,'iron',7,.042)
                m.tube((1.,1.,z+7.52),(1.,1.,z+7.988),.055,'alarm',7)
            return
        # Upper residential floors sit on real lintels, with differently lit bays.
        brick=q['Brick'] if wall in ('brick','smog','terracotta','barn') else s
        brick.box((0,0,(z+low)/2),(d*2,w*2,z-low),wall)
        for j in range(b['floors']-1):
            h=low+1.82+j*3.4
            span=4 if w<9.5 else 5
            for k in range(span):
                y=w*(-1.+(k+.5)*2/span)
                pane='tint' if (v+k+j)%3 else 'mirror'
                # Assign the day/night facade shader only to glazing.
                for side in ((-1,1) if detail else (-1,)):
                    near=d*side
                    corners=[(near+side*.051,y+side*u,h+v2) for u,v2 in ((-.841,-.966),(.841,-.966),(.841,.966),(-.841,.966))]
                    uv=[(.114+u*1.95+k*2.18,.53+v2*2.33+j*3.4) for u,v2 in ((0,0),(1,0),(1,1),(0,1))]
                    q['Facade'].face(corners,pane,uv)
                    if detail:m.box((near+side*.101,y,h-1.),(.221,1.88,.116),'stone')
    if tall:return
    z=max(z,low)
    if style in ('cinema','archive','ruin','arcade'):
        s.box((0,0,z+.125),(d*2+.32,w*2+.32,.26),'lead')
        if style=='cinema':
            m.box((-d-.16,-w+.611,z-.128),(.512,1.55,5.981),'red')
            for k in range(6):m.box((-d-.437,-w+.611,z-2.+k*.75),(.064,.937,.109),'lamp')
        if style=='ruin':
            for k in range(5):s.box((d-1.,(k-2)*2.,z+.372),(.403,1.55,.908+k%2),'smog')
        return
    # Tiled ridges, chimney pots, vent stacks and sawtooth clerestories.
    count=3 if folded else 1
    for k in range(count):
        x0=-d+2*d*k/count;x1=x0+2*d/count
        apex=x0+(x1-x0)*(.774 if folded else .5)
        h=z+(1.951 if folded else 2.712)
        for side in (-1,1):
            pts=[(x0,w*side,z),(x1,w*side,z),(apex,w*side,h)]
            s.face(pts if side<0 else pts[::-1],wall)
        for a,bx,za,zb in [(x0,apex,z,h),(apex,x1,h,z)]:
            s.face([(a,-w,za),(bx,-w,zb),(bx,w,zb),(a,w,za)],
                   'tint' if folded and za>zb else 'slate' if v%3 else 'lead')
        m.box((apex,0,h),(.19,w*2+.08,.132),'rail')
    if not folded:
        s.box((-.76,w-1.24,z+2.848),(.94,1.421,1.96),wall)
        for i in (-1,1):m.tube((-.75,w-1.24+i*.337,z+3.79),(-.75,w-1.24+i*.337,z+4.315),.167,'terracotta',7)
    elif style=='furnace':
        top=z+9.+v*.92
        s.tube((.5*d,.6*w,z),(.5*d,.6*w,top),1.24,'brick',12,.77)
        m.hoop((.5*d,.6*w,top-.15),.862,.706,.26,'alarm',12)

def house(b,detail):
    q=Parts()
    lintel(q,b,detail)
    mass(q,b,detail)
    return q

def ground_open(b,preview):
    return b['style'] not in PRIVATE and (not preview or b['road']==0)

def blocks(data,preview,labels,lights):
    width=350 if preview else 197
    cells=defaultdict(list)
    for i,b in enumerate(data['buildings']):
        cells[(floor(b['at'][0]/width),floor(b['at'][1]/width))].append((i,b))
    for (i,j),group in sorted(cells.items()):
        p=Parts()
        for ix,b in group:
            a=b['yaw'];k=b['style']
            detail=not preview or ground_open(b,preview)
            place(p,house(b,detail),(*b['at'],0),a)
            if fascia(b) and (b['road']==0 or ix%7==1):
                labels.append([fascia(b),[*offset(b['door'],a,-.332),3.608],a+180,.376])
            if detail and k not in PRIVATE and (b['road']==0 or ix%13==0):
                pos=offset(b['at'],a,-b['depth']*.235,b['width']*.23)
                lights.append([b['id'],[*pos,3.69],3600,1370,800])
        yield f'Street_{i:02}_{j+8:02}',((i+.5)*width,(j+.5)*width,0),p
