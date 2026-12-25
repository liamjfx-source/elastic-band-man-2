"""The sky fair. All icons, plates and kinetic compositions are local geometry.

An optical rail throws a sliced field into the space between the ceramic
outriggers. The relief, ribs, handle, product and orbital highlights live at
different depths. The wordmarks and wayfinding remain solid and stationary.
"""
from math import sin, cos, pi, tau, radians, hypot
from typing import NamedTuple
from prism import Art, Panel, circle, rounded, arc


class Studio(NamedTuple):
    name:str
    line:str
    icon:str
    base:str
    light:str
    foil:str
    shape:int


STUDIOS=(
    Studio('FIZZLET','CITRUS CLOUD','soda','rust','gold','mint',0),
    Studio('SKIPJET','ZERO G WHEELS','boot','marine','lime','neon',1),
    Studio('MOONMELT','BERRY ICE','ice','plum','pink','warm',2),
    Studio('ECHOBAY','SOUND LAB','phones','aubergine','violet','neon',3),
    Studio('BUDLAB','GROW A SKY','sprout','fern','mint','lime',4),
    Studio('KITEKO','PAPER RACERS','koi','rust','salmon','cream',5),
    Studio('BITBURST','PLAY TOGETHER','bot','blueberry','lime','pink',3),
    Studio('RINGRUN','ORBIT CLUB','planet','marine','neon','gold',1),
    Studio('SUNSPOON','MORNING ORBITS','bowl','plum','gold','salmon',0),
    Studio('IRISCOPE','SEE THE STARS','lens','aubergine','neon','violet',4),
    Studio('SKYSKIM','CLOUD SURF','glider','marine','mint','laser',5),
    Studio('POCKET NOVA','MAKE A WISH','comet','rust','warm','pink',2),
)
# Original Starling maker identities from #192, in the actual Kite Post order.
BOUTIQUE={
    'M0053':Studio('SPOOL WORKS','DEV   BRASS BOBBIN','spool','marine','gold','neon',3),
    'M0628':Studio('FOLD AND FLY','EDIE   PAPER WINGS','fold','plum','pink','laser',5),
    'M0446':Studio('SMALL PRINT','JO   NAME PLATE','press','fern','mint','pink',0),
    'M0823':Studio('SECOND HAND','WREN   COPPER BELLS','bell','aubergine','violet','gold',2),
    'M1011':Studio('SAIL LOFT','ELS   RIBBON TAIL','sail','marine','neon','gold',1),
    'M1204':Studio('SKY GLASS','NIA   SKY BEAD','bead','blueberry','salmon','neon',4),
}


def graphic(p,model):
    """Two metre radius virtual product volume on the master drawing."""
    mode=model.icon
    a,b=model.light,model.foil
    d,r,l,f=p.disc,p.box,p.line,p.face
    if mode=='soda':
        # Raised aluminium can, elliptical top and citrus wheel.
        r(-.24,-.04,1.51,2.94,'foil',.181,.34,.108)
        r(-.24,-.04,1.52,2.42,'tangerine',.198,.12)
        d(-.24,1.31,.69,'pearl',.212,22,.21,.035)
        r(-.26,1.31,.42,.13,'case',.231,.052)
        f([(-.99,-.15),(.51,.84),(.51,.23),(-.99,-.77)],'cream',.216)
        d(.54,-.63,.86,'cream',.258,24,1.,.052)
        for j in range(8):
            f([(.54,-.63)]+arc(.54,-.63,.724,.724,j*45+3,j*45+42,3),
              'squash' if j%2 else a,.271)
        for i,(y,z) in enumerate(((1.07,.67),(1.35,1.19),(.89,1.42),(-1.31,.81))):
            p.halo(y,z,.09+.034*(i%3),.047,b,.304,10)
    elif mode=='boot':
        p.solid([(-1.28,-.46),(-1.22,1.36),(-.29,1.26),(.09,.55),(-.21,-.49)],'blue',.18,.08)
        p.solid([(-1.38,-.56),(-1.18,.39),(-.27,.62),(1.55,-.14),(1.58,-.53)],
                'pearl',.236,.086)
        l([(-1.22,.03),(-.71,-.26),(.52,.09)],.17,a,.271,3)
        r(.06,-.63,3.24,.19,b,.261,.091)
        for x in (-1.02,0,1.02):
            d(x,-1.04,.42,'black',.239,16,1.,.135)
            p.halo(x,-1.04,.304,.096,a,.279,16,mode=3)
            d(x,-1.04,.11,'white',.291,10)
        for i in range(3):l([(-.76+.21*i,.61-.136*i),(-.58+.21*i,.91-.135*i)],.075,'cream',.282)
    elif mode=='ice':
        p.solid([(-.93,.17),(.93,.17),(0,-1.72)],'rind',.191,.105)
        for j in range(4):
            x=.15+j*.15
            l([(-x,-1.69+2.03*x),(x*.41,-1.69+.91*x)],.051,'squash',.214)
            l([(x,-1.69+2.03*x),(-x*.41,-1.69+.91*x)],.047,'squash',.214)
        for j,(y,z,c) in enumerate(((-.58,.41,'pink'),(.58,.44,'mint'),(0,1.,'cream'))):
            d(y,z,.672,c,.231+j*.033,22,1.,.05)
            l(arc(y,z,.456,.456,61,144,6),.081,'white',.245+j*.033)
        for j,x in enumerate((-.74,-.36,.08,.52)):
            r(x,-.046,.201,.34+.134*(j%2),'pink' if j<2 else 'mint',.317,.099)
        d(.27,1.62,.182,'tomato',.337,14)
    elif mode=='phones':
        l(arc(0,.02,1.24,1.34,-12,192,24),.313,'foil',.19)
        l(arc(0,.02,1.24,1.34,-12,192,24),.125,a,.207,3)
        for s in (-1,1):
            r(s*1.20,-.40,.65,1.42,'case',.239,.296,.11)
            r(s*1.10,-.40,.28,1.24,b,.26,.125)
        for j in range(9):
            r((j-4)*.182,-.20,.088,.36+abs(sin(j*1.23))*.91,a if j%2 else 'white',.269,.035,mode=2)
    elif mode=='sprout':
        p.solid([(-1.18,-.37),(1.18,-.37),(.75,-1.51),(-.75,-1.51)],'pearl',.179,.123)
        r(0,-.47,2.39,.239,b,.218,.115)
        l([(0,-.48),(.05,.44),(.36,.97)],.111,a,.222)
        for s in (-1,1):
            o=.52 if s>0 else .12
            p.solid([(0,o),(.22*s,o+.66),(1.39*s,o+1.01),(1.25*s,o+.29),(.46*s,o-.12)],
                    'celadon' if s>0 else 'lime',.237,.063)
            l([(.15*s,o+.09),(1.02*s,o+.69)],.062,'fern',.258)
        p.star(0,-.99,.288,'jade',.258)
    elif mode in ('koi','fold','glider'):
        # Faceted paper and flight surfaces. Different silhouettes share
        # only the swept diagonal and the two-tone foil.
        if mode=='koi':
            p.solid([(-1.,-.12),(.02,.84),(.98,.76),(1.64,.2),(.77,-.59),(.05,-.78)],'cream',.192,.104)
            for s in (-1,1):
                f([(-.69,.01),(-1.66,1.01*s),(-1.42,-.12*s)],a,.238)
                f([(-.47,.13),(.21,1.32*s),(.53,.22*s)],'tomato',.209)
            for j in range(3):l(arc(-.20+.33*j,.036,.27,.485,-70,70,7),.126,'salmon',.247)
            d(.97,.21,.157,'black',.261,12)
            d(1.01,.27,.05,'white',.28,8)
        elif mode=='fold':
            p.solid([(-1.74,.14),(1.63,1.36),(-.47,-.54)],'cream',.19,.082)
            p.solid([(-.42,-1.36),(-.47,-.54),(1.63,1.36)],b,.226,.066)
            p.solid([(-.24,-.32),(.77,-1.24),(1.63,1.36)],a,.259,.082)
            l([(-1.40,-.56),(-.82,-.41)],.077,b,.271)
        else:
            for s in (-1,1):
                p.solid([(s*.06,-.73),(s*1.76,-.98),(s*.48,.78),(s*.08,1.51)],a,.216,.091)
                l([(s*.31,-.49),(s*1.13,-.71),(s*.35,.32)],.096,'blue',.257)
            r(0,.06,.43,2.30,'pearl',.264,.18,.099)
            p.halo(0,-1.27,.33,.074,b,.283,18,.51,3)
    elif mode=='bot':
        r(0,.09,2.92,2.12,'pearl',.17,.53,.139)
        r(0,.12,2.55,1.61,'black',.211,.44)
        for s in (-1,1):
            r(s*1.48,.09,.35,.8,b,.235,.136,.072)
            r(s*.58,.24,.28,.53,a,.269,.117)
            r(s*.72,-1.18,.69,.312,'foil',.227,.143,.064)
        l([(-.39,-.19),(-.20,-.36),(.20,-.36),(.39,-.19)],.086,'white',.276)
        l([(0,1.14),(.27,1.51)],.083,'pearl',.195)
        d(.29,1.53,.154,'pink',.269,14)
    elif mode in ('planet','bead','lens'):
        d(0,0,1.34,'blue' if mode!='bead' else 'pinkGlass',.174,26,1.,.095,mode=4)
        if mode=='lens':
            for i in range(7):
                def xy(k,r):return (r*cos((i+k)*tau/7),r*sin((i+k)*tau/7))
                f([xy(0,1.36),xy(1,1.36),xy(2,.67),xy(1,.67)],a if i%2 else b,.216)
            d(0,0,.58,'black',.238,20)
            d(-.19,.17,.174,'white',.263,16)
            p.halo(0,0,1.59,.063,b,.244,30,mode=3)
        elif mode=='bead':
            for j in range(8):
                pair=arc(0,0,1.47,1.47,j*45,(j+1)*45,1)
                f(pair+[(0,-.52)],('neon','violet','petal','laser')[j%4],.21)
            p.halo(0,.49,.405,.123,'white',.265,20,.64)
            d(0,.49,.31,'marine',.253,16,.64)
            p.star(-.96,.91,.413,'cream',.283)
        else:
            l(arc(0,0,1.02,1.02,34,133,10),.106,b,.197)
            pts=[(y,z+y*.30) for y,z in arc(0,0,1.85,.47,147,392,26)]
            l(pts,.122,a,.245,3)
            d(1.46,1.06,.207,'gold',.289,15)
            p.star(-.57,.21,.488,'white',.271)
    elif mode=='bowl':
        for i in range(9):
            y=(i%5-2)*.57+(.13 if i>4 else 0)
            z=.27+(i//5)*.61+.177*sin(i*2.37)
            p.halo(y,z,.26,.132,(a,b,'mint')[i%3],.193+.009*i,14)
        p.solid([(-1.6,.13),(1.6,.13),(.96,-1.18),(.52,-1.45),(-.52,-1.45),(-.96,-1.18)],
                'pearl',.298,.087)
        r(0,-.1,3.10,.23,a,.313,.083)
        p.star(0,-.82,.39,'tomato',.329)
    elif mode=='comet':
        for i,col in enumerate(('salmon','pink','gold','cream')):
            l([(-1.55,-1.39+.275*i),(-.4,-.65+.275*i),(.44,.41)],.179,col,.207+i*.009,3)
        p.star(.46,.51,1.215,a,.282)
        p.star(.46,.51,.57,'white',.299)
        p.star(1.29,-.9,.29,b,.293)
    elif mode=='spool':
        r(0,0,1.84,2.19,'rind',.205,.19,.116)
        for i in range(9):l([(-.92,-.87+.211*i),(.92,-.69+.211*i)],.105,b,.231,3)
        for s in (-1,1):r(0,s*1.12,2.41,.385,a,.254,.189,.126)
        l([(.83,.2),(1.27,.55),(1.5,.045),(1.33,-.53)],.08,'cream',.316)
    elif mode=='press':
        for j,(x,z,t,c) in enumerate(((-.37,-.33,.17,b),(.29,.23,.232,a))):
            r(x,z,2.23,2.04,c,t,.126,.072)
            p.text(x,z,1.45,1.49,'P' if j else 'S','ink',t+.02,2)
        l([(-1.43,.92),(-1.43,1.36),(-.97,1.36)],.095,'cream',.246)
    elif mode=='bell':
        d(0,1.17,.27,b,.187,16)
        d(0,-.98,.39,'squash',.196,18)
        p.solid([(-1.31,-.91),(-.74,.84),(-.35,1.09),(.34,1.09),(.74,.84),(1.31,-.91)],
                b,.229,.096)
        r(0,-.82,2.91,.258,'cream',.25,.126)
        for s in (-1,1):l([(1.27*s,.89),(1.55*s,.45),(1.66*s,.02)],.113,a,.28)
        l([(-.74,-.39),(-.41,.62)],.145,'white',.296)
    elif mode=='sail':
        for s in (-1,1):
            p.solid([(.08*s,1.67 if s<0 else .98),(.09*s,-.58),(1.43*s,-.32)],a if s<0 else b,.239,.082)
        for k,c in enumerate(('white','laser')):
            l([(x*.315,-.91+.143*sin(x*1.18)-.33*k) for x in range(-5,6)],.117,c,.268,3)
    else:raise ValueError('Missing sculpt '+mode)

def ticker(p,a,b,variant):
    """A colour-coded equaliser, split orbital or stacked flight tiles."""
    if variant%3==0:
        for i in range(17):
            h=.14+.39*(.5+.5*sin(i*1.6+.39))**2
            p.box(-.86+.386*i,-1.56,.25,h,a if i%4 else b,.167,.045,mode=2)
    elif variant%3==1:
        for i in range(7):
            x=-1.+i*.91
            p.face([(x,-1.79),(x+.62,-1.79),(x+.83,-1.36),(x+.21,-1.36)],
                   a if i<4 else b,.166,3)
    else:
        p.line([(-.93,-1.58),(5.16,-1.58)],.082,b,.148,3)
        for i in range(5):
            p.disc(-.74+i*1.414,-1.58,.182 if i==3 else .11,a if i%2 else 'white',.176,10)


def campaign(studio,span):
    """Optical sculpture. Drawing fits a 12.8 by 5.6 envelope."""
    m=Art()
    k=span/12.8
    p=Panel(m,(0.,0.,0.),k)
    a,b,h=studio.light,studio.foil,studio.shape
    # The silhouettes are physical. In particular the orbital, swept and
    # twin-fin signs keep their open negative space around the projection.
    if h==0:
        form=[(-4.3,-2.24),(5.21,-2.24),(6.18,-1.16),(5.64,1.54),
              (4.79,2.23),(-4.17,2.23)]
    elif h==1:
        form=[(-4.76,-2.07),(4.92,-2.07),(6.26,2.15),(-3.56,2.15)]
    elif h==2:
        form=rounded(1.66,0.,8.95,4.36,2.,5)
    elif h==3:
        form=[(-4.4,-1.18),(-3.17,-2.28),(5.3,-2.28),(6.11,-1.38),(6.11,1.75),
              (5.54,2.31),(-3.57,2.31),(-4.4,1.49)]
    elif h==4:
        form=rounded(1.3,0.,9.55,4.45,.44)
    else:
        form=[(-4.99,-2.19),(5.08,-2.19),(6.20,.22),(5.12,2.21),(-4.04,1.88)]
    # Structural spine, deep edge return, optical diffuser and stand-off rim.
    p.box(0,-.06,10.14,.36,'case',-.17,.14,.085)
    p.solid(form,studio.base,.0,.185,'foil',1)
    p.line(form+[form[0]],.075,a,.026,3)
    p.line([(-.91,1.793),(3.47,1.793),(3.75,1.486),(5.,1.486)],.065,b,.052)
    for j in range(3):
        p.box(4.12+.33*j,1.79,.19,.145,'white' if j==2 else a,.062,.036)
    # Split optical barrel with three relief levels. Sliced luminous film
    # and travelling highlights are animated by the material, never a tick.
    q=Panel(m,(0.,-3.715*k,.0),k)
    q.disc(0,0,2.25,'black',.047,32,1.,.233,'side')
    q.disc(0,0,2.05,'gel' if h%2 else 'iceGlass',.065,32,mode=1)
    q.disc(0,0,1.952,studio.base,.076,32)
    q.disc(0,0,1.915,b,.097,30,mode=4)
    q.halo(0,0,2.154,.118,a,.111,32,mode=3)
    for j in range(3):
        path=arc(0,0,2.435,2.435,9+120*j+h*11,84+120*j+h*11,11)
        q.line(path,.147,b if j==1 else a,.119,3)
        # Ring end caps lift the outer rail in front of its diffuser.
        for tip in (path[0],path[-1]):
            q.disc(*tip,.112,'white',.15,10,1.,.083)
    for j in range(6):
        angle=tau*j/6+.44
        pos=(2.26*cos(angle),2.26*sin(angle))
        q.line([(pos[0]*.94,pos[1]*.94),
               (pos[0]*1.078,pos[1]*1.078)],.106,'foil',.109)
    graphic(q,studio)
    q.line(arc(0,0,2.021,2.021,192,268,12),.049,'white',.359,3)
    q.star(1.32,1.30,.294,'white',.364)
    # Main raised lettering and an independent condensed, static descriptor.
    swept=.18 if h in (1,5) else -.07 if h==3 else 0.
    name=studio.name
    p.text(2.37,.54,6.58,1.672,name,'black',.067,2,swept,.042,10.,.76)
    p.text(2.37,.627,6.52,1.645,name,'white',.134,2,swept,.067,10.,.76)
    p.box(2.35,-.672,6.62,.764,'black',.066,.19,.049)
    p.text(2.35,-.669,6.16,.506,studio.line,b,.115,1,0.,0.,9.85,.78)
    ticker(p,a,b,h)
    return m


def blade(studio,height):
    """A double-sided blade seen along the street, with no new post."""
    m=Art()
    k=height/4.7
    m.slab((0.,0.,0.),(.147,1.29*k,height-.06),.067,'case',2)
    for s in (0,180):
        face=Art()
        p=Panel(face,(-.077,0.,0.),k)
        p.box(0,0,1.31,4.63,studio.base,.036,.6,.048,'foil',1)
        p.line([(0,-1.985),(.42,-1.57),(.42,.96)],.076,studio.light,.053,3)
        p.line([(-.423,.98),(-.423,-1.556),(0,-1.985)],.076,studio.foil,.054)
        p.disc(0,1.49,.545,'black',.071,16)
        p.halo(0,1.49,.525,.067,studio.light,.076,18)
        p.star(0,1.49,.375,'white',.08)
        monogram=''.join(w[0] for w in studio.name.split())
        if len(monogram)==1:monogram=studio.name[:2]
        for i,ch in enumerate(monogram[:3]):
            p.text(0,.47-.749*i,.682,.74,ch,'white',.092,2,depth=.034)
        if len(monogram)==2:
            p.line([(-.24,-1.09),(0,-1.35),(.24,-1.09)],.091,studio.light,.122,3)
        m.paste(face,yaw=s)
    return m

