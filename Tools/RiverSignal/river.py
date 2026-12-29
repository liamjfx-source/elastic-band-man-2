"""Penny and the pump station. Original shapes, in metres on Unreal axes."""
from math import sin, cos, tau, radians


def polar(r, a, z):
    return r*cos(a),r*sin(a),z


def wheel(f):
    base,turn,done=f.Mesh(),f.Mesh(),f.Mesh()
    base.tube((0,0,-.02),(0,0,-.004),.61,'navy',48,.586)
    base.hoop((0,0,-.002),.586,.552,.01,'alloy',48)
    base.hoop((0,0,.001),.54,.52,.007,'ice',48)
    for n in range(12):
        a=tau*n/12
        base.tube(polar(.568,a,.002),polar(.568,a,.008),.01,'ocean',6)
        base.box(polar(.484,a,.001),(.034,.011,.01),'gold' if n%3==0 else 'rim',30*n)

    turn.hoop((0,0,.012),.445,.355,.028,'sapphire',48)
    turn.hoop((0,0,.028),.419,.383,.01,'ice',48)
    for n in range(5):
        a=tau*n/5
        turn.box(polar(.223,a,.009),(.299,.072,.021),'ocean',n*72)
        turn.box(polar(.257,a,.021),(.195,.023,.006),'glass',n*72)
        turn.tube(polar(.365,a,.021),polar(.365,a,.037),.018,'bronze',8)
    turn.tube((0,0,0),(0,0,.031),.125,'rim',10,.11)
    turn.tube((0,0,.03),(0,0,.04),.074,'gold',6)
    turn.box((.006,0,.043),(.095,.014,.007),'navy')
    turn.tube((.398,0,.031),(.398,0,.064),.048,'copper',12,.057)
    turn.tube((.398,0,.063),(.398,0,.07),.052,'sun',12,.046)
    done.tube((0,0,0),(0,0,.016),.447,'lagoon',40,.43)
    done.hoop((0,0,.017),.419,.389,.013,'mint',40)
    for a,b in [((-.248,-.012,.032),(-.082,-.183,.032)),
                ((-.082,-.183,.032),(.223,.184,.032))]:
        done.tube(a,b,.037,'mint',10)
        done.tube((a[0],a[1],.019),(a[0],a[1],.057),.036,'mint',10)
    return base,turn,done


def water(f):
    hot,cool=f.Mesh(),f.Mesh()
    # A continuous rim matches the outer edge of the existing red face.
    # Double chevrons point outwards and rise as one while the warning lasts.
    for yaw,length,width in [(0,4.24,3.),(90,3.,4.24),(180,4.24,3.),(270,3.,4.24)]:
        strip=f.Mesh()
        strip.box((length/2-.025,0,.006),(.05,width-.05,.018),'tail')
        strip.box((length/2-.07,0,.006),(.027,width-.15,.017),'carbon')
        number=5 if length>4 else 7
        for i in range(number):
            y=.54*(i-(number-1)*.5)
            for step in range(2):
                point=length*.5-.129-step*.154
                for s in (-1,1):
                    strip.box((point-.052,y+s*.065,.018),(.182,.05,.023),
                              'sun' if step==0 else 'swift',-s*51)
        hot.paste(strip,yaw=yaw)

    cool.slab((0,0,.005),(4.31,3.07,.019),.068,'ceramic',4)
    cool.slab((0,0,.016),(4.23,2.99,.01),.077,'lagoon',4)
    for s in (-1,1):
        for i in range(7):
            y=(i-3)*.416
            cool.slab((s*1.54,y,.023),(.87,.34,.007),.092,'ocean')
            cool.slab((s*1.54,y,.029),(.74,.025,.006),.01,'mist')
            cool.tube((s*2.05,y,.019),(s*2.05,y,.031),.029,'alloy',8)
        for x in (-.84,-.42,0,.42,.84):
            cool.slab((x,s*1.368,.025),(.33,.041,.012),.016,'mint')
    cool.tube((0,-.51,.019),(0,-.51,.024),.612,'lake',44)
    cool.hoop((0,-.51,.026),.61,.562,.008,'mint',44)
    # A matching inlaid silver fish marks where to stand, even after rescue.
    cool.loft([f.ring(f.circle(.265,.147,24),z,.073,-.51) for z in (.025,.032)],'ivory')
    cool.loft([f.ring([(-.338,-.658),(-.127,-.51),(-.338,-.362)],z) for z in (.025,.033)],'ivory')
    cool.tube((.219,-.476,.031),(.219,-.476,.035),.033,'tint',12)
    return hot,cool


def penny(f):
    m=f.Mesh()
    # Rolled-tin sides. The two hoops at the gills follow the body taper.
    def section(x,ry,rz,z=0):
        return [(x,y,z+h) for y,h in f.circle(ry,rz,20)]
    m.loft([section(*v) for v in [(-.244,.016,.021),(-.182,.033,.046),
        (-.107,.061,.077),(-.029,.079,.101),(.064,.084,.108),(.142,.073,.088),
        (.207,.047,.055,-.003),(.232,.022,.022,-.005)]],
        ('skylark','alloy','ocean','lake','navy','navy','lake','ocean','alloy','skylark',
         'ivory','ivory','pearl','chalk','bronze','bronze','chalk','pearl','ivory','ivory'))
    for x,y,z in [(.076,.085,.109),(.093,.083,.106),(-.175,.038,.053)]:
        m.loft([section(x-.004,y,z),section(x+.004,y,z)],'gold',False)
    # The little brass double-loop key is vertical, centred over the dorsal seam.
    m.tube((-.034,0,.079),(-.034,0,.124),.019,'copper',12)
    m.tube((-.034,0,.122),(-.034,0,.174),.009,'gold',10)
    for sign in (-1,1):
        for i in range(16):
            def key(j):
                a=tau*j/16
                return -.034+.029*(sign+cos(a)),0,.17+.029*sin(a)
            m.tube(key(i),key(i+1),.0052,'gold',8)
        def disk(x,y,z,y2,r,col,r2=None):
            m.tube((x,sign*y,z),(x,sign*y2,z),r,col,16,r2)
        disk(.143,.045,.021,.077,.036,'copper',.031)
        disk(.143,.076,.021,.084,.027,'tint',.024)
        disk(.15,.083,.028,.085,.007,'ice')
        for row in range(3):
            for j in range(4):
                x=.047-.042*j-(row%2)*.017
                a=abs(x-.01)
                y=.081-.135*a-.65*a*a
                y-=.005*abs(row-1)
                disk(x,y-.012,.029*(row-1),y+.003,.009,'mint' if (row+j)%3==0 else 'gold',.007)
        # Side fins and bent smile, readable from either side.
        for i in range(4):
            m.tube((.068,sign*.067,-.031),(-.037+.018*i,sign*(.126-.006*i),-.058-.012*i),
                   .011,'lagoon' if i else 'gold',9,.004)
        m.tube((.19,sign*.051,-.012),(.218,sign*.033,-.025),.0035,'navy',8)
        m.tube((.218,sign*.033,-.025),(.225,0,-.026),.0035,'navy',8)
    m.tube((-.24,0,-.027),(-.24,0,.027),.017,'copper',12)
    tail=f.Mesh()
    # Hinge at the mesh origin. The fan is genuinely separate for the yaw joint.
    for sign in (-1,1):
        def fan(x,w,z,h):
            return [(x,y,sign*z+a) for y,a in f.circle(w,h,12)]
        tail.loft([fan(-.143,.004,.092,.006),fan(-.116,.009,.067,.034),
                   fan(-.067,.013,.03,.026),fan(-.009,.015,.01,.015)],'lagoon')
        for j,col in enumerate(('alloy','gold','ice')):
            tail.tube((-.012,0,.01*sign),(-.123-j*.009,0,(.042+j*.03)*sign),
                      .011,col,8,.004)
        tail.tube((0,0,.025*sign),(0,0,.031*sign),.013,'gold',8)
    return m,tail


def make(f):
    base,turn,lock=wheel(f)
    hot,cool=water(f)
    body,fin=penny(f)
    return dict(Plinth=base,Handwheel=turn,Lock=lock,Warning=hot,Cover=cool,Penny=body,Fin=fin)

