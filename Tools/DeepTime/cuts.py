"""Metric D01 shapes. X fronts a tool, Z follows the handle between grips."""
from math import cos, sin, tau


def fossil(f, which, size):
    m=f.Mesh()
    def p(x,y,z=0):return (x*size,y*size,z*size)
    def vein(a,b,r,paint='ivory'):
        m.tube(p(*a),p(*b),r*size,paint,6)
    if which==0:
        path=[]
        for i in range(35):
            a=tau*i/19
            r=.05+.025*i
            path.append((cos(a)*r,sin(a)*r,.045))
            if i:
                vein(path[-2],path[-1],.061,'gold')
            if i>=19:
                vein(path[i-19],path[-1],.027)
    elif which==1:
        vein((-.98,-.07,.02),(.94,.09,.02),.048,'gold')
        for i in range(8):
            x=-.71+i*.2
            w=.19+.43*sin((i+1)*tau/18)
            for sign in (1,-1):
                a=(x,x*.085,.045)
                b=(x+.17*sign*.35+w*.45,a[1]+sign*w,.045)
                m.tube(p(*a),p(*b),.101*size,'paint',7,.02*size)
                vein((x+.02,a[1],.115),(b[0],b[1],.06),.019,'ochre')
    else:
        for sign in (-1,1):
            outside=[(-.94,0,.03),(-.65,.34*sign,.03),(.15,.47*sign,.03),
                     (.75,.38*sign,.03),(.97,.12*sign,.03),(.83,0,.03)]
            for a,b in zip(outside,outside[1:]):vein(a,b,.052,'gold')
            for i in range(1,5):
                x=outside[i][0]
                vein(((x-.25)*.77,0,.04),outside[i],.026)
            vein((-.62,0,.025),(.75,sign*.21,.025),.023,'copper')
        vein((-.97,0,.061),(.89,0,.061),.053)
    return m


def ridge(f,m,x,y,z,rx,ry,height,phase,base,trim):
    # Broken stone with angular facets, an offset bevel and a clean top.
    n=9
    shape=[]
    for i in range(n):
        a=tau*i/n+phase
        scale=1+.08*sin(4*a+.7)
        shape.append((rx*scale*cos(a),ry*scale*sin(a)))
    m.loft([f.ring(shape,z,x,y,.82),f.ring(shape,z+height*.32,x,y),
            f.ring(shape,z+height*.92,x+.06*rx,y-.04*ry,.86),
            f.ring(shape,z+height,x+.06*rx,y-.04*ry,.74)],(base,base,trim))


def site(f,which,row):
    m=f.Mesh()
    base,cut,top,stripe=(('slate','roof','ash','ice'),('charbrick','timber','bronze','mint'),
                         ('asphalt','brick','joint','sun'))[which]
    # Marker boards, flagged back corners and a single, double or triple
    # set of marks distinguish sites even without colour.
    m.slab((0,0,.009),(1.06,.92,.045),.17,base,4)
    for sign in (-1,1):
        m.slab((0,sign*.443,.044),(.89,.055,.071),.017,'charbrick',2)
        for i in range(5):
            m.box((-.34+.17*i,sign*.443,.082),(.084,.055,.015),stripe,12)
        x=.397
        y=sign*.403
        m.tube((x,y,.018),(x,y,.455),.018,'alloy',8)
        for i in range(which+1):
            z=.415-i*.06
            m.box((x-.055,y,z),(.129,.028,.047),stripe)
        m.tube((x,y,.45),(x,y,.475),.024,'gold',8)
    if which==2:
        for y in (-.302,.302):
            m.box((0,y,.108),(.86,.042,.092),'brick')
            m.box((0,y,.16),(.88,.058,.022),'alloy')
            for x in (-.33,-.1,.1,.33):
                m.box((x,y,.18),(.038,.032,.018),'gold')
    for n in range(12):
        a=tau*n/12
        x=.395*cos(a)
        y=.319*sin(a)
        h=.08+.038*((n+which)%3)
        ridge(f,m,x,y,.021,.131,.096,h,a,cut,base)
    for depth in range(row,3):
        x=.008*(depth-1)
        bottom=.068+(2-depth)*.06
        ridge(f,m,x,0,bottom,.387-.022*(2-depth),.306-.019*(2-depth),
              .072,depth*.61,top if depth==2 else cut,base)
    centre=.261-.06*row
    if row==2:
        m.paste(fossil(f,which,.185),(0,0,centre),14)
    else:
        # An exposed coloured seam, deliberately discontinuous at each cut.
        for i,(x,y) in enumerate(((-.197,-.04),(-.11,.016),(-.018,.041),(.06,-.02),(.17,-.062))):
            colour=('ceramic','ochre','copper')[which]
            m.box((x,y,centre+.006),(.097,.024,.021),colour,(32,17,-41,-25,8)[i])
        for i in range(6-row*3):
            x=.079*(i-2.5)
            y=.117 if i%2 else -.118
            ridge(f,m,x,y,centre-.015,.051,.041,.032+.009*(i%2),i*.43,top,cut)
    return m


def exhibit(f):
    m=f.Mesh()
    for x in (-.214,.214):
        for y in (-.47,.47):
            m.tube((x,y,-.02),(x,y,.76),.037,'timber',8,.026)
            m.tube((x,y,.03),(x,y,.12),.04,'bronze',8)
    m.slab((0,0,.715),(.59,1.11,.09),.06,'oak')
    m.slab((0,0,.775),(.56,1.09,.047),.047,'charbrick')
    m.slab((0,0,.798),(.514,1.04,.027),.036,'cedar')
    for i in range(3):
        y=.334*(i-1)
        m.slab((0,y,.826),(.398,.311,.033),.064,('slate','timber','canopy')[i])
        m.paste(fossil(f,i,.148),(0,y,.847),-9+i*9)
        for j in range(i+1):
            m.box((-.229,y+(j-i/2)*.056,.823),(.032,.035,.018),('ice','mint','sun')[i])
    # Raised lid with a little cross-section of the valley.
    m.slab((.253,0,.964),(.053,1.074,.326),.02,'timber')
    for k in range(23):
        y=(k-11)*.043
        h=.063+.05*sin(k*.52)+.055*(1+cos(k*.23))
        m.box((.218,y,.836+h*.5),(.018,.046,h),'lagoon' if 7<k<16 else 'cedar')
        m.box((.208,y,.836+h),(.019,.046,.017),'mint' if 7<k<16 else 'orchard')
    return m


def tool(f,pick):
    m=f.Mesh()
    low,high=(-.112,.528) if pick else (-.365,.314)
    m.tube((0,0,low),(0,0,high),.017,'oak',12,.021)
    for z in (0,.22):
        m.tube((0,0,z-.065),(0,0,z+.067),.022,'navy',12)
        for offset in (-.063,.058):
            m.tube((0,0,z+offset),(0,0,z+offset+.012),.024,'gold',10)
    if pick:
        m.tube((0,0,.445),(0,0,.538),.044,'bronze',10)
        m.tube((0,0,.50),(.106,0,.51),.041,'slate',8,.028)
        m.tube((.106,0,.51),(.17,0,.49),.028,'alloy',8,.005)
        m.tube((0,0,.5),(-.158,0,.465),.042,'joint',8,.016)
        m.box((-.15,0,.465),(.033,.103,.029),'alloy')
        m.tube((0,-.044,.5),(0,.044,.5),.016,'ice',10)
    else:
        m.tube((0,0,-.391),(0,0,-.297),.029,'bronze',10)
        m.tube((0,-.065,.326),(0,.065,.326),.016,'lagoon',10)
        for sign in (-1,1):
            m.tube((0,0,.266),(0,.063*sign,.326),.011,'bronze',8)
        # Curved pressed metal blade with turned edges and raised spine.
        sections=[]
        for x,w,z in ((.07,.021,-.57),(.032,.097,-.514),(.006,.109,-.39),(0,.033,-.342)):
            profile=[(-.009,-.95*w),(.017,-w),(.025,-.91*w),(.008,-.79*w),
                     (.008,.79*w),(.025,.91*w),(.017,w),(-.009,.95*w)]
            sections.append(f.ring(profile,z,x,0))
        m.loft(sections,('alloy','rim','joint','slate','joint','rim','alloy','slate'))
        m.tube((.021,0,-.354),(.064,0,-.541),.014,'rim',8,.008)
    return m


def make(f):
    result={label+str(j):site(f,i,j) for i,label in enumerate(('Slate','Loam','Track')) for j in range(3)}
    result.update(Exhibit=exhibit(f),SlatePick=tool(f,True),FieldSpade=tool(f,False))
    return result
