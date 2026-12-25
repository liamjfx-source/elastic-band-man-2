"""Starling's six makers. Original product models in local metres.

Use the same Mesh, palette indices, light mask, UVs and stroke alphabet as P02.
Small pieces are modelled once at the origin and instanced into the static cell
by pose(). There is no gameplay or service code here.
"""
from functools import lru_cache
from math import cos, sin, tau, pi, radians, hypot
from typing import NamedTuple

from forms import Mesh, add, sub, mul, circle, ring, norm, cross
from finish import ribbon
from lamp_street import ink


class Maker(NamedTuple):
    name: str
    owner: str
    product: str
    heading: str
    field: str
    rim: str
    neon: str
    second: str
    stock: tuple
    floor: tuple
    number: int


# The shop, maker, item and order match the existing Kite Post circuit. Signs
# tell the story of one kite without promising an open shop, a price or a quest.
MAKERS = {
    'M0053': Maker('Spool Works', 'Dev', 'Brass bobbin', 'Thread library',
                   'deepTeal', 'brass', 'honey', 'aqua',
                   ('cinema', 'threadBlue', 'rouge', 'saffron', 'lapis', 'cotton'),
                   ('smokeOak', 'darkOak', 'warmOak'), 1),
    'M0628': Maker('Fold and Fly', 'Edie', 'Paper wings', 'Fold lab',
                   'mulberry', 'birch', 'blossom', 'skybeam',
                   ('cotton', 'azalea', 'coral', 'bluePaper', 'butter', 'iris'),
                   ('cherryStone', 'shell', 'pinkClay'), 2),
    'M0446': Maker('Small Print', 'Jo', 'Name plate', 'Type archive',
                   'press', 'nickel', 'jade', 'blossom',
                   ('cyanInk', 'magentaInk', 'saffron', 'cotton', 'verdigris', 'bluePaper'),
                   ('printStone', 'slateTile', 'graphiteTile'), 3),
    'M0823': Maker('Second Hand', 'Wren', 'Copper bells', 'Chime room',
                   'nocturne', 'brightCopper', 'lilac', 'butter',
                   ('brightCopper', 'brass', 'oxidised', 'roseGold', 'nickel', 'copper'),
                   ('umber', 'clove', 'walnut'), 4),
    'M1011': Maker('Sail Loft', 'Els', 'Ribbon tail', 'Sailcloth',
                   'bayBlue', 'oak', 'aqua', 'honey',
                   ('carrot', 'cotton', 'cyanInk', 'saffron', 'ocean', 'rouge'),
                   ('dryTeak', 'sandTeak', 'seaTeak'), 5),
    'M1204': Maker('Sky Glass', 'Nia', 'Sky bead', 'Lens library',
                   'vacuum', 'nickel', 'ember', 'skybeam',
                   ('jadeGlass', 'aqua', 'sunGlass', 'ice', 'irisGlass', 'roseGlass'),
                   ('basalt', 'deepRock', 'lunar'), 6),
}

# Diffuse accents receive just a little reflected colour in the sheltered
# interior. Emission remains in P02's normal material, with no new lights.
PIGMENTS = {
    'deepTeal':'10393e', 'mulberry':'58304e', 'press':'152c38',
    'nocturne':'2c1e40', 'bayBlue':'103361', 'vacuum':'101731',
    'brass':'d79b45', 'brassShade':'815527', 'nickel':'a2bac8', 'roseGold':'e59782',
    'brightCopper':'e5804d', 'chestnut':'8e432c', 'oxidised':'39887e', 'bone':'ffebc5',
    'cotton':'fcefd4', 'saffron':'f5b535', 'cinema':'367175', 'threadBlue':'23abc1',
    'rouge':'cb4350', 'lapis':'4a67ad', 'coral':'fc847b', 'bluePaper':'80c6dc',
    'cyanInk':'1ebbd6', 'magentaInk':'eb458d', 'verdigris':'4ca894', 'carrot':'f67434',
    'jadeGlass':'42d0b7', 'sunGlass':'ff9448', 'irisGlass':'9375dc', 'roseGlass':'dc5b9f',
    'smokeOak':'674331', 'darkOak':'60402e', 'warmOak':'74503c', 'birch':'f9d59c',
    'cherryStone':'d2b9ad', 'shell':'d9c3b8', 'pinkClay':'c7aca6',
    'printStone':'87959a', 'slateTile':'7d8e96', 'graphiteTile':'73858e',
    'umber':'533331', 'clove':'694135', 'walnut':'603931',
    'dryTeak':'ad835b', 'sandTeak':'bb936b', 'seaTeak':'a07952',
    'basalt':'30364c', 'deepRock':'282d42', 'lunar':'343951',
    'lichen':'99b479', 'sprout':'5d9970', 'laurel':'215543', 'mossLine':'bace74',
    'textile':'d2c7ab', 'rubber':'1c2531', 'velvet':'273841', 'cove':'131c25',
    'sandLine':'e4c597', 'halo':'effcff', 'inkLine':'191e2c', 'flame':'ffbc69',
}
BOUNCE = {k:.062 for k in PIGMENTS}
BOUNCE.update(halo=.43, flame=.32, brass=.095, cotton=.095, bone=.126,
              jadeGlass=.24, sunGlass=.25, irisGlass=.23, roseGlass=.22)


def pose(to, src, pos, size=1., *, yaw=0., pitch=0., roll=0.):
    """Copies use positive scales and a rotation with positive determinant."""
    sx, sy, sz = (size,)*3 if isinstance(size, (float, int)) else size
    if min(sx, sy, sz) <= 0:
        raise ValueError('Mirror the drawing, never reverse mesh winding')
    a,b,c = map(radians, (yaw,pitch,roll))
    ca,sa,cb,sb,cc,sc = cos(a),sin(a),cos(b),sin(b),cos(c),sin(c)
    x0,y0,z0 = pos
    base = len(to.points)
    for x,y,z in src.points:
        u,v,w = x*sx, y*sy, z*sz
        v,w = cc*v-sc*w, sc*v+cc*w
        u,w = cb*u+sb*w, cb*w-sb*u
        to.points.append((x0+ca*u-sa*v, y0+sa*u+ca*v, z0+w))
    to.faces.extend((i+base,j+base,k+base) for i,j,k in src.faces)
    to.colours.extend(src.colours)
    to.uv.extend(src.uv)


def turned(m, centre, profile, sides=16, phase=0.):
    """A turned object with a hollow mouth or arbor. Each row colours the
    surface running from its (radius, height) to the next profile row."""
    x,y,z = centre
    def loop(row):
        r,h,_ = row
        return [(x+r*cos(phase+tau*i/sides), y+r*sin(phase+tau*i/sides), z+h)
                for i in range(sides)]
    section = [loop(row) for row in profile]
    for j, (_,_,tint) in enumerate(profile):
        m.band(section[j],section[(j+1)%len(section)],tint)


def plaque(m, x, y, z, width, height, thick, radius, colour):
    # Front faces into the room, along -X.
    shape = Mesh()
    shape.slab((0.,0.,0.), (height,width,thick), radius, colour, 3)
    pose(m,shape,(x,y,z),pitch=-90.)


def enamel(m, x, y, z, r, line, tone, sides=32):
    shape = Mesh()
    shape.hoop((0,0,0),r,r-line,.008,tone,sides)
    pose(m,shape,(x,y,z),pitch=-90.)


def silk(m, left, right, colours, reverse=None):
    """Pleated fabric with an authored back, separate folds and selvedges."""
    for i in range(1,len(left)):
        quad = [left[i-1],right[i-1],right[i],left[i]]
        tint = colours[(i-1)%len(colours)]
        m.face(quad,tint)
        # Same diagonal under back-face culling.
        m.face([quad[0],quad[3],quad[2],quad[1]],reverse or tint)


def crystal(m, p, r, tint, n=9):
    x,y,z=p
    tiers=[]
    for i,(h,k) in enumerate(((-.98,.19),(-.48,.82),(.07,1.),(.65,.75),(.96,.33))):
        tiers.append([(x+r*k*cos(a), y+r*k*sin(a), z+h*r)
                      for a in (tau*(j+.28*(i%2))/n for j in range(n))])
    m.face(tiers[0][::-1],'ink')
    for j in range(4):
        colours=[tint]*n
        colours[1]='ice' if j==3 else 'nickel'
        colours[n//2]='halo' if j==3 else 'ocean' if j==0 else tint
        colours[(n//2+1)%n]='cove' if j==0 else 'aqua' if j==2 else tint
        m.band(tiers[j],tiers[j+1],tuple(colours))
    m.face(tiers[-1],'halo')


def bobbin(m, tint, fine):
    n=18 if fine else 8
    turned(m,(0,0,0),[
        (.42,-.50,'brassShade'),(.49,-.47,'brass'),(.49,-.38,'bone'),
        (.42,-.35,'brassShade'),(.325,-.35,tint),(.325,.35,'brassShade'),
        (.42,.35,'brass'),(.49,.38,'brass'),(.49,.47,'bone'),(.42,.50,'brass'),
        (.132,.50,'brassShade'),(.132,-.50,'brass')],n)
    if fine:
        pts=[(.335*cos(i*tau/16),.335*sin(i*tau/16),-.32+.64*i/128) for i in range(129)]
        ribbon(m,pts,.019,'cotton',4)
        for side in (-1,1):
            m.hoop((0,0,side*.504),.367,.33,.01,'brassShade',20)
            for j in range(8):
                a=tau*j/8
                x,y=.257*cos(a),.257*sin(a)
                m.tube((x,y,side*.499),(x,y,side*.508),.036,'cove',6)
    else:
        m.hoop((0,0,.16),.332,.31,.054,'cotton',8)


def glider(m,tint,fine):
    # A nose, paired raised folds, two winglets and a visible folded keel.
    tip=(.62,0,.165)
    for sign in (-1,1):
        root=(-.45,0,-.164)
        seam=(-.32,.085*sign,.072)
        outer=(-.56,.57*sign,.154)
        edge=(-.49,.64*sign,.251)
        for a,b,col in ((root,seam,'lapis'),(seam,outer,tint),(outer,edge,'cotton')):
            m.face([a,b,tip],col)
            m.face([b,a,tip],col)
        if fine:
            m.tube(seam,tip,.012,'halo',5)
            m.tube(outer,tip,.009,'gold',5)
            m.tube(root,seam,.011,'cotton',4)


def plate(m,tint,fine):
    plaque(m,0,0,0,.99,.465,.072,.086,'brass')
    plaque(m,-.04,0,0,.925,.405,.016,.062,tint)
    for side in (-1,1):
        m.tube((-.047,.371*side,0),(-.061,.371*side,0),.036,'inkLine',7)
    if fine:
        ink(m,-.052,0,0,'STARLING',.62,.17,'halo')
    else:
        m.face([(-.051,-.25,-.03),(-.051,-.25,.03),(-.051,.25,.03),(-.051,.25,-.03)],'bone')


def bell(m,tint,fine):
    # Open cast bell, turned rim, stem and visible suspended clapper.
    n=20 if fine else 9
    turned(m,(0,0,0),[
        (.46,-.353,'chestnut'),(.49,-.322,'bone'),(.47,-.291,tint),
        (.364,-.21,tint),(.275,.17,tint),(.222,.27,'brightCopper'),
        (.09,.343,'brass'),(.044,.343,'chestnut'),(.048,.26,'chestnut'),
        (.216,.141,'chestnut'),(.314,-.239,'chestnut'),(.428,-.353,'brass')],n)
    m.tube((0,0,.407),(0,0,-.424),.036,'brassShade',6)
    m.tube((0,0,-.454),(0,0,-.361),.077,'brass',8,.095)
    if fine:
        enamel(m,0,0,.425,.096,.026,'brass',16)
        m.hoop((0,0,-.218),.374,.326,.026,'gold',22)
        m.hoop((0,0,.163),.289,.251,.022,'gold',22)


def bolt(m,tint,fine):
    # A roll cut on the bias with cloth peeling off its outer seam.
    turned(m,(0,0,0),[(.30,-.47,tint),(.30,.47,'textile'),(.092,.47,'timber'),
                     (.092,-.47,'textile')],12 if fine else 7)
    a=[(-.30,0,-.445),(-.364,.23,-.39),(-.323,.51,-.333),(-.392,.70,-.391)]
    b=[(x,y,z+.88) for x,y,z in a]
    silk(m,a,b,[tint])
    if fine:
        ribbon(m,b,.013,'cotton',5)
        for j in range(3):
            m.hoop((0,0,.472),.267-.048*j,.25-.048*j,.005,'oak',18)
        m.hoop((0,0,0),.323,.293,.139,'bone',14)


def gem(m,tint,fine):
    crystal(m,(0,0,.02),.375,tint,10 if fine else 6)
    m.tube((0,0,-.44),(0,0,-.305),.096,'brass',6)
    m.hoop((0,0,-.438),.234,.063,.074,'brass',9)
    if fine:
        enamel(m,0,0,.005,.475,.024,'brass',24)


@lru_cache(maxsize=96)
def model(number,tint,fine=False):
    m=Mesh()
    (bobbin,glider,plate,bell,bolt,gem)[number-1](m,tint,fine)
    return m


def foliage(m, origin, size, seed, *, trails=False):
    """Veined, creased leaves rather than intersecting flat leaf cards."""
    x,y,z=origin
    for i in range(9 if trails else 6):
        a=seed*.91+i*2.4
        u,v=cos(a),sin(a)
        h=size*(.61+.31*cos(4*i+seed))
        f=size*(.37+.18*sin(2*i+seed))
        span=size*(.10+.03*sin(i))
        root=(x,y,z)
        tip=(x+f*u,y+f*v,z+h*(1.05 if i%3 else .55))
        peak=(x+f*u*.51,y+f*v*.51,z+h*.82)
        left=(peak[0]-v*span,peak[1]+u*span,peak[2]-.08*size)
        right=(peak[0]+v*span,peak[1]-u*span,peak[2]-.08*size)
        for s,t in ((left,'laurel'),(right,('sprout','lichen','mossLine')[i%3])):
            for face in ([root,peak,s],[s,peak,tip]):
                m.face(face,t)
                m.face(face[::-1],t)
    if trails:
        for i in range(3):
            a=seed+i*2.09
            pts=[(x+.3*size*cos(a+j*.33),y+.36*size*sin(a+j*.21),z-j*.13*size)
                 for j in range(6)]
            ribbon(m,pts,.008,'laurel',4)
            for j,p in enumerate(pts[1:]):
                q=add(p,(.08*cos(a),.08*sin(a),-.064))
                r=add(p,(.04*sin(a),-.04*cos(a),-.01))
                m.face([p,q,r],'sprout')
                m.face([r,q,p],'sprout')

