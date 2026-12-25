"""Town interiors for the 1,265 other addresses. No shop or gameplay actors.

Each P02 room layout takes one of four programmes. The district highlights
its own trade, but the address, shopfront style and existing furniture vary
the interior. Local furniture is represented only in the placement schedule.
"""
from math import sin,cos,tau,pi,hypot
from forms import Mesh,ring,rounded
from finish import WARDS
from lamp_street import ink
from starling import foliage,crystal
from shops import quad

# Values are design envelopes for a whole *arrangement* in metres. They
# deliberately do not contain estimates of any third party item's bounds.
BAYS={
    'periodicals':('Filled PrintRack grouping for magazines and atlases',1.89,.88,1.91),
    'posters':('Print rack with specimen cards and posters',1.86,.88,1.92),
    'studio':('Craft table with paper or binding tools',1.91,1.12,1.31),
    'stool':('Low stool beside a compact work table',1.61,1.04,1.24),
    'botany':('Laboratory plant bench with propagated cuttings',2.06,.98,1.66),
    'planters':('Group of leafy planters at different heights',1.51,.92,1.66),
    'gadget':('Laboratory workbench with test instruments',2.04,1.14,1.73),
    'parts':('Metal storage rack with small parts trays',1.92,.92,2.07),
    'chair':('Single reading chair and adjacent floor or table lamp',1.66,1.32,1.62),
    'tea':('Café tea table set with low seating',1.83,1.36,1.13),
    'service':('Tea and ceramics service dresser away from the till',1.99,.92,1.57),
    'screen':('Freestanding television and media console',1.95,.89,1.67),
    'lounge':('Lounge armchair and occasional table',1.76,1.24,1.21),
    'chart':('Chart display rack and maps',1.81,.84,1.91),
    'scope':('Optical instrument with base or workbench',1.77,1.22,1.64),
    'water':('Water sample lab bench and glassware',1.91,1.06,1.61),
    'samples':('Sealed specimen storage on narrow shelving',1.78,.87,1.93),
    'polish':('Jewellers table with magnifier and sample trays',1.75,.96,1.56),
    'case':('Glazed small display case with inserts',1.72,.87,1.49),
    'bakery':('Prepared storefront bread display with matching stock',2.11,.99,1.61),
    'pastry':('Low cake or pastry case with tableware',1.69,.97,1.28),
    'produce':('Low stocked fruit display or crate group',1.92,1.05,1.26),
    'grocery':('Stocked aisle end for packaged groceries',1.93,.94,1.98),
    'repair':('Repair counter with tools, no second checkout',1.98,1.03,1.42),
    'cloth':('Fabric stock rack with folded textiles',1.79,.97,1.97),
    'cutting':('Low textile cutting table with work mat',2.04,1.12,1.12),
}
USE={key:row[0] for key,row in BAYS.items()}

# Grouped by the four original collision layouts. Captions identify the
# exhibit or craft only, with no open signs, price tags or interaction icons.
FAMILIES=(
    ('Wayfinder','periodicals','stool','deepTeal','brass'),
    ('Bindery','studio','posters','mulberry','birch'),
    ('Green room','botany','planters','cedar','oak'),
    ('Signals','gadget','parts','press','nickel'),
    ('Reading room','chair','periodicals','clove','brass'),
    ('Tea garden','tea','service','deepTeal','roseGold'),
    ('Picture house','screen','lounge','nocturne','nickel'),
    ('Cloud lounge','lounge','chart','bayBlue','birch'),
    ('Tide pool','water','samples','ocean','nickel'),
    ('Prism','polish','case','nocturne','brass'),
    ('Seed library','planters','botany','cedar','birch'),
    ('Observatory','scope','chart','vacuum','brightCopper'),
    ('Morning bread','bakery','pastry','warmOak','cotton'),
    ('Orchard','produce','grocery','deepTeal','oak'),
    ('Repair studio','repair','parts','press','brightCopper'),
    ('Loom','cloth','cutting','mulberry','roseGold'),
)
REGIONAL={
    'mills':(1,0,2,3), 'academy':(3,0,3,2), 'pearl':(1,2,1,3),
    'zenith':(3,2,1,2), 'bay':(0,3,0,1), 'kilns':(2,1,2,0),
    'weavers':(1,1,1,3), 'canopy':(2,1,2,1), 'water':(2,3,0,1),
    'port':(0,0,0,0), 'orbit':(3,3,3,2)
}


def edition(b):
    n=int(b['id'][1:])
    v=b['variant']
    base=v%4
    local=REGIONAL[b['ward']][base]
    return base*4+(local if n%3==0 else (local+n//3+v//4+len(b['style']))%4)


def choose(b):
    label,a,bkey,_,_=FAMILIES[edition(b)]
    return label,[(k,BAYS[k][1:]) for k in (a,bkey)]


class Mural:
    """Thin enamel inlays on a rear-wall frame, front normal toward -X."""
    def __init__(self,m,x,scale):
        self.m,self.x,self.scale=m,x,scale

    def face(self,points,tone,level=0):
        pts=list(points)
        # Convex strokes use a clockwise YZ outline. No double-sided cards.
        if sum(a*d-b*c for (a,b),(c,d) in zip(pts,pts[1:]+pts[:1]))>0:
            pts.reverse()
        self.m.face([(self.x-.004*level,u*self.scale,1.64+v) for u,v in pts],tone)

    def line(self,path,width,tone,level=0):
        for (a,b),(c,d) in zip(path,path[1:]):
            u,v=c-a,d-b
            k=width*.5/max(.001,hypot(u,v))
            self.face([(a-k*v,b+k*u),(c-k*v,d+k*u),(c+k*v,d-k*u),(a+k*v,b-k*u)],tone,level)

    def disc(self,u,v,r,tone,level=0):
        self.face([(u+r*cos(j*tau/12)/self.scale,v+r*sin(j*tau/12)) for j in range(12)],tone,level)


def motif(a,index,accent,contrast,rim):
    dot,line,face=a.disc,a.line,a.face
    if index==0:
        pts=[(-1.8,-.48),(-1.2,.34),(-.41,.15),(.12,-.42),(.75,.348),(1.78,.479)]
        line(pts,.046,rim)
        for i,(u,v) in enumerate(pts):
            dot(u,v,.115 if i in (0,5) else .073,accent,1)
            dot(u,v,.031,'cove',2)
    elif index in (1,4):
        if index==1:
            for j in range(10):
                u=(j-4.5)*.324
                h=.416+.181*sin(j*.977)
                line([(u,-.54),(u,h)],.234,(accent,rim,contrast,'nickel')[j%4])
                line([(u-.066,h-.155),(u+.066,h-.155)],.024,'ink',1)
        else:
            for side in (-1,1):
                for j,col in enumerate((rim,contrast,'cotton')):
                    lo=-.58+.191*j
                    face([(0,lo),(side*.466,lo+.288),(side*.466,lo+.483),(0,lo+.151)],col,j)
                    face([(side*.466,lo+.288),(side*1.421,lo+.286),
                          (side*1.46,lo+.481),(side*.466,lo+.483)],col,j)
            dot(0,.463,.106,accent)
    elif index in (2,10,13):
        for j in range(-2,3):
            u=j*.64
            h=.162+.217*cos(j*1.94)
            line([(u,-.58),(u,h+.157)],.038,rim)
            for s in (-1,1):
                v=h-.26+.13*s
                face([(u,v),(u+.24*s,v+.122),(u+.287*s,v+.394),(u+.06*s,v+.263)],
                     'lichen' if s>0 else 'sprout',1)
            if index in (10,13):
                dot(u,h+.146,.12 if index==10 else .219,(accent,'carrot',contrast)[j%3],2)
    elif index==3:
        for j in range(19):
            u=(j-9)*.184
            h=.081+.457*(.50+.50*cos(j*1.739))*(1-abs(u)*.27)
            line([(u,-h),(u,h)],.107,accent if j%3 else contrast)
    elif index==5:
        face([(-.59,-.447),(.59,-.447),(.775,.012),(-.775,.012)],'cotton')
        line([(-1.13,-.565),(1.13,-.565)],.07,rim)
        for s in (-1,0,1):
            line([(s*.304,.131),(s*.31+.078,.319),(s*.304,.564)],.046,accent)
        line([(.724,-.03),(1.01,-.03),(1.01,-.208),(.628,-.276)],.052,'cotton')
    elif index==6:
        for s in (-1,1):
            line([(-1.71,.5*s),(1.71,.5*s)],.089,rim)
            for j in range(-4,5):
                u=j*.352
                line([(u-.066,.5*s),(u+.066,.5*s)],.047,'ink',1)
        face([(-.277,-.318),(.362,0),(-.277,.318)],accent)
    elif index in (7,8):
        dot(.84,.266,.261,contrast)
        for i in range(3):
            line([(j*.206,-.369+i*.194+.127*sin(i+j*.761)) for j in range(-8,9)],
                 .067,(rim,accent,'halo')[i],1+i)
    elif index==9:
        for j in range(-1,2):
            u=j*.97
            top=[(u-.428,.116),(u-.219,.435),(u+.23,.435),(u+.428,.116)]
            for i,col in enumerate((accent,'halo',contrast)):
                face([(u,-.521),top[i],top[i+1]],col)
    elif index==11:
        for j in (-1,1):
            line([(1.65*cos(k*tau/27),.356*sin(k*tau/27)+j*.252*cos(k*tau/27))
                  for k in range(28)],.033,contrast if j>0 else rim,j+1)
        for u,v,col in ((0,0,'butter'),(.74,.407,accent),(-1.52,-.343,'skybeam')):
            dot(u,v,.253 if u==0 else .102,col,3)
    elif index==12:
        face([(-1.19,-.413),(1.19,-.413),(1.363,-.044),(1.012,.264),(.423,.443),
              (-.423,.443),(-1.012,.264),(-1.363,-.044)],'oak')
        for j in (-1,0,1):
            line([(j*.586-.125,-.168),(j*.586+.116,.211)],.071,'cotton',1)
        line([(-1.53,-.542),(1.53,-.542)],.048,accent)
    elif index==14:
        for u,r in ((-.651,.51),(.52,.391),(1.38,.224)):
            dot(u,0,r,rim)
            dot(u,0,r*.61,'ink',1)
            for j in range(8):
                x,y=cos(j*pi/4)/a.scale,sin(j*pi/4)
                line([(u+x*r*.83,y*r*.83),(u+x*r*1.182,y*r*1.182)],r*.205,accent,2)
    else:
        for i in range(4):
            line([(j*.404,-.329+i*.19+.17*sin(j*.97)) for j in range(-4,5)],
                 .121,(contrast,rim,accent,'cotton')[i],i)

def floor_finish(m,b,field,rim,accent):
    # Textiles under the actual furniture, never under or outside the door.
    d,w=b['depth']/2,b['width']/2
    v=b['variant']%4
    if v==0:
        groups=[(-.36*d-.481,.61*w,2.89,4.26)]
    elif v==1:
        groups=[(-.31*d-.37,-.55*w,2.47,4.02),(.55*d-.37,.33*w,2.62,4.82)]
    elif v==2:
        groups=[(-.51*d,s*.64*w,2.779,3.021) for s in (-1,1)]
    else:
        groups=[(-.16*d,s*.67*w,d*.99,1.756) for s in (-1,1)]
    for x,y,depth,width in groups:
        for i,colour in enumerate((rim,field)):
            m.face(ring(rounded(depth-.132*i,width-.132*i,.213,2),.054+.002*i,x,y),colour)
        for s in (-1,1):
            u=y+s*(.5*width-.178)
            quad(m,x-depth*.436,u-.019,x+depth*.436,u+.019,.058,accent)
    for sign in (-1,1):
        y=sign*1.481
        quad(m,-d+.929,y-.046,d*.116,y+.046,.054,rim)
        for j in range(3):
            x=-d+1.214+.463*j
            quad(m,x,y-.029,x+.234,y+.029,.056,accent)


def detail(m,b,index,rim,accent):
    d,w=b['depth']/2,b['width']/2
    v=index//4
    if v in (0,3):
        # Desk. Keep the existing central terminal clear on either layout.
        x,y=(.43*d,-.36*w) if v==0 else (.61*d,0.)
        m.tube((x,y-1.108,1.086),(x,y-1.108,1.306),.111,rim,7,.139)
        foliage(m,(x,y-1.108,1.281),.329,index)
        for j in range(2):
            u=y-.742+.236*j
            m.tube((x,u,1.087),(x,u,1.12),.088,'brass',7)
            if index in (2,13):
                foliage(m,(x,u,1.113),.16,j)
            elif index in (0,1,12,15):
                for i in range(3):
                    m.box((x,u,1.142+.043*i),(.23,.14,.041),
                          (rim,'cotton',accent)[i],7*(i-j))
            else:
                m.tube((x,u,1.114),(x,u,1.332+.082*j),.063,rim,7,.053)
                m.hoop((x,u,1.28),.067,.043,.025,accent,8)
    elif v==1:
        # Both existing circular tables have tops at 770 mm.
        for s in (-1,1):
            x,y=-.55*d,s*.48*w
            if index==5:
                for j in (-1,1):
                    u=y+j*.196
                    m.tube((x,u,.771),(x,u,.799),.133,rim,9)
                    m.tube((x,u,.799),(x,u,.933),.061,'cotton',8,.083)
                    m.tube((x,u,.934),(x,u,.936),.067,'darkOak',8)
            elif index in (4,6):
                for i in range(3):
                    m.box((x,y,.797+i*.052),(.356,.27,.05),
                          (rim,'cotton',accent)[i],s*i*8)
            else:
                m.tube((x,y,.772),(x,y,1.12),.109,'ceramic',7,.084)
                foliage(m,(x,y,1.113),.35,s+3)
    else:
        # The two original plinths keep their sculptures and top surfaces.
        # Hang a miniature mobile over each one outside the existing lights.
        for s in (-1,1):
            x,y=-.51*d,s*.64*w
            top=3.951
            m.tube((x,y,3.929),(x,y,3.96),.053,rim,7,.082)
            m.tube((x,y,2.716),(x,y,top),.014,rim,5)
            if index in (9,11):
                crystal(m,(x,y,2.716),.215,accent,6)
            elif index==10:
                m.tube((x,y,2.521),(x,y,2.78),.133,rim,8,.214)
                foliage(m,(x,y,2.749),.398,2+s)
            else:
                for j in range(2):
                    z=2.749+j*.256
                    r=.307-.084*j
                    m.hoop((x,y,z),r,r-.031,.058,accent,10)
                    m.tube((x-r+.014,y,z),(x+r-.014,y,z),.012,rim,4)


def interior(b,theme):
    m=Mesh()
    i=edition(b)
    label,_,_,field,rim=FAMILIES[i]
    if label!=theme:
        raise ValueError('Changed edition '+b['id'])
    d,w=b['depth']/2,b['width']/2
    seed=int(b['id'][1:])
    band=WARDS[b['ward']][2:4]
    a,c=band if seed%2==0 else band[::-1]
    floor_finish(m,b,field,rim,a)
    x=d-.296
    # Side panels and a feature wall make the interior read across the room.
    width=min(w*1.126,11.94)
    m.box((x,0,1.974),(.051,width,3.376),field)
    m.box((x-.048,0,1.661),(.041,width-.324,1.921),'inkLine')
    motif(Mural(m,x-.081,min(2.53,width*.21)),i,a,c,rim)
    ink(m,x-.067,0,3.115,label,width*.786,.395,'halo')
    for sign in (-1,1):
        y=sign*(width*.5-.114)
        m.box((x-.083,y,1.987),(.094,.05,3.311),rim)
        m.box((x-.055,y*.554,.502),(.047,width*.388,.063),a)
        for j in range(3):
            v=y+sign*(.378+j*.196)
            h=2.86-j*.527+.148*cos(j+seed)
            m.box((x,v,1.95),(.048,.102,h),rim if j!=1 else c)
        # No protruding lamps near either bank of original ceiling fittings.
        y=sign*(w-.279)
        m.box((0,y,2.053),(d*1.36,.071,1.704),field)
        # A single panoramic enamel print wraps the side. The changing
        # roofline and two suspended light paths follow the district colours.
        v=y-sign*.051
        panel=Mesh()
        landscape=Mural(panel,-.018,d*.34)
        for j in range(13):
            s=(j-6)*.282
            h=.45+.186*sin(j*2.14+seed)+.296*cos((j+seed)*.772)
            landscape.face([(s-.137,-.608),(s-.137,h),(s+.124,h+.045),
                            (s+.124,-.608)],(rim,'nickel','inkLine')[(j+seed)%3])
        landscape.disc(.91*sign,.411,.282,c,1)
        for k in range(2):
            landscape.line([(j*.176,-.218+k*.152+.139*sin(j*.409+seed))
                            for j in range(-10,11)],.038,a if k else 'bone',2+k)
        m.paste(panel,(0,v,.412),90*sign)
        m.box((0,sign*1.29,3.895),(d*1.384,.134,.109),field)
        m.box((0,sign*1.29,3.821),(d*1.29,.069,.039),a if sign==1 else 'daylamp')
    detail(m,b,i,rim,c)
    return m

