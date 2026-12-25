"""Original adjustable machine for click-targetable combatants.

Meshes share a metre-space pivot at the centre of the native hit volume.
Rotating assemblies are exported separately and parented by the actor.
"""
from math import cos,sin,pi,radians
from forms import Mesh,Parts,ring,circle,rounded,debris,crest

def kit():
    p=Parts()
    body=p['Watch']
    shell=rounded(.77,.84,.19,4)
    body.loft([ring(shell,z,x,0,s) for z,x,s in
               [(-.49,-.05,.42),(-.32,-.02,.85),(-.06,0,1.),(.26,0,.94),(.43,-.04,.65)]],'iron')
    for sign in (-1,1):
        body.slab((-.11,sign*.368,.064),(.51,.173,.38),.065,'bone')
        body.box((.08,sign*.449,.1),(.068,.019,.3),'red')
        for i in range(7):
            body.box((-.305+i*.046,sign*.458,.07),(.023,.019,.136),'black')
        body.tube((-.265,sign*.36,.27),(-.36,sign*.51,.555),.02,'lead',8,.012)
        body.tube((-.36,sign*.51,.547),(-.37,sign*.515,.574),.02,'alarm',7)
    body.tube((0,0,.36),(0,0,.63),.116,'joint',16)
    body.hoop((0,0,-.431),.244,.181,.092,'alloy')
    body.tube((0,0,-.427),(0,0,-.512),.166,'plasma',22,.113)
    for i in range(3):
        a=i*2.*pi/3.+pi
        q=lambda d,z:(d*cos(a),d*sin(a),z)
        body.tube(q(.226,-.236),q(.43,-.39),.079,'steel',8,.068)
        body.tube(q(.43,-.39),q(.48,-.608),.064,'black',8,.047)
        body.tube(q(.48,-.607),q(.384,-.697),.048,'bone',8,.016)
        body.tube(q(.43,-.405),q(.441,-.42),.07,'alarm',8)
    # Azimuth lens. The glowing element, hood and mast turn as a unit.
    lens=p['Lens']
    for x,s,r,col in [(.21,.174,.303,'black'),(.38,.04,.281,'bronze'),
                      (.42,.04,.252,'iron'),(.46,.025,.23,'soot')]:
        lens.tube((x,0,.028),(x+s,0,.028),r,col,24)
    crest(lens,.493,0,.028,.196,1)
    lens.box((.386,0,.319),(.33,.435,.045),'lead')
    ringpart=p['Rotor']
    ringpart.hoop((0,0,.57),.638,.528,.092,'lead',40)
    ringpart.hoop((0,0,.595),.652,.635,.03,'amber',40)
    for i in range(4):
        a=i*90.
        ringpart.box((cos(radians(a))*.35,sin(radians(a))*.35,.573),(.5,.05,.053),'iron',a)
        ringpart.box((cos(radians(a))*.558,sin(radians(a))*.558,.633),(.165,.18,.07),'bone',a)
    armour=p['Armour']
    for sign in (-1,1):
        armour.slab((-.104,.516*sign,.048),(.674,.17,.468),.038,'black')
        armour.box((-.08,.605*sign,.14),(.406,.02,.084),'gold')
        armour.tube((.03,.531*sign,-.127),(.243,.639*sign,-.34),.102,'alloy',10,.055)
        armour.tube((.24,.64*sign,-.34),(.59,.5*sign,-.32),.063,'joint',10,.023)
        armour.tube((.59,.5*sign,-.32),(.647,.43*sign,-.21),.024,'alarm',8,.006)
    armour.hoop((0,0,-.492),.37,.33,.044,'gold')
    return p

def crowns():
    """Five interchangeable, balanced assemblies on the same bearing.

    Each silhouette indicates the logic of the next attack. The moving
    parts sit above the antennas, supported by the existing optic spindle.
    """
    parts=Parts()
    for name in ('Hands','Array','Coil','Mortar','Director'):
        m=parts['Rig'+name]
        m.tube((0,0,.535),(0,0,.672),.161,'black',18,.143)
        m.tube((0,0,.624),(0,0,.713),.148,'bronze',18,.125)
        m.hoop((0,0,.651),.214,.123,.029,'amber',20)
    # A clockwork escapement with two unlike hands and brass counterweights.
    m=parts['RigHands']
    m.hoop((0,0,.679),.764,.694,.084,'brass',48)
    m.hoop((0,0,.651),.774,.742,.027,'lamp',48)
    for i in range(12):
        a=i*pi/6
        m.box((.684*cos(a),.684*sin(a),.742),(.16,.064,.078 if i%3 else .144),
              'bone' if i%3 else 'gold',i*30.)
    for a,length,z in [(0,.987,.758),(130,.628,.824)]:
        u,v=cos(radians(a)),sin(radians(a))
        m.box((u*(length-.28)/2,v*(length-.28)/2,z),(length+.28,.098,.064),'lead',a)
        m.tube((u*.115,v*.115,z+.033),(u*length,v*length,z+.033),.039,'amber',7,.012)
        m.tube((-u*.234,-v*.234,z-.04),(-u*.234,-v*.234,z+.04),.117,'brass',12)
    m.tube((0,0,.659),(0,0,.907),.095,'gold',16,.05)
    # Sweeping transmitter aerial with a small concave dish at either end.
    m=parts['RigArray']
    m.box((0,0,.697),(.12,1.264,.138),'alloy')
    for side in (-1,1):
        y=side*.59
        m.tube((0,y,.711),(0,y,.894),.085,'joint',10)
        dish=circle(.312,.312,24)
        m.loft([ring(dish,.826,0,y,.29),ring(dish,.856,0,y,.54),ring(dish,.969,0,y)],'bone',False)
        m.loft([ring(dish,.97,0,y),ring(dish,.884,0,y,.54),ring(dish,.862,0,y,.28)],'marine',False)
        m.hoop((0,y,.974),.317,.283,.041,'plasma',24)
        for i in range(3):
            a=i*2*pi/3.
            m.tube((.284*cos(a),y+.284*sin(a),.976),(0,y,1.132),.014,'brass',6)
        m.tube((0,y,1.09),(0,y,1.179),.058,'alarm',9)
    # High-voltage induction coils on opposed insulated arms.
    m=parts['RigCoil']
    for i in range(3):
        z=.69+i*.135
        r=.785-.129*i
        m.hoop((0,0,z),r,r-.081,.067,'bronze',36)
        m.hoop((0,0,z+.044),r-.022,r-.069,.03,'plasma',36)
        for j in range(3):
            a=j*120+i*32.
            m.box((r*.46*cos(radians(a)),r*.46*sin(radians(a)),z),(r*.986,.048,.056),'tile',a)
    m.tube((0,0,.671),(0,0,1.027),.12,'lead',14,.085)
    m.tube((0,0,1.02),(0,0,1.129),.093,'plasma',12,.047)
    # Four inclined ceramic launch mouths, visible from lower decks.
    m=parts['RigMortar']
    for j in range(4):
        a=pi*.25+j*pi*.5
        def p(r,z):return (r*cos(a),r*sin(a),z)
        m.tube(p(.075,.676),p(.454,.686),.092,'joint',9)
        m.tube(p(.42,.658),p(.697,.998),.122,'iron',12,.164)
        m.tube(p(.647,.937),p(.719,1.026),.185,'rust',12)
        m.tube(p(.719,1.026),p(.72,1.028),.136,'soot',12)
        m.tube(p(.72,1.028),p(.725,1.034),.084,'ember',12)
    # Director Zero's black cross and four lacquered signal blades.
    m=parts['RigDirector']
    for i in range(4):
        a=i*pi/2
        m.box((.482*cos(a),.482*sin(a),.69),(.892,.16,.127),'black',i*90)
        m.box((.553*cos(a),.553*sin(a),.75),(.706,.056,.052),'alarm',i*90)
        m.tube((.65*cos(a),.65*sin(a),.667),(.825*cos(a),.825*sin(a),1.094),.126,'dried',4,.064)
        m.tube((.825*cos(a),.825*sin(a),1.094),(.866*cos(a),.866*sin(a),1.195),.064,'gold',4,.014)
    m.tube((0,0,.654),(0,0,1.21),.104,'black',8,.04)
    m.tube((0,0,1.21),(0,0,1.365),.04,'alarm',8,.022)
    return parts

def effects():
    items=Parts()
    for label,col in [('Amber','amber'),('Flash','core'),('Melt','lava'),('Caustic','toxic'),('Clear','exit')]:
        items[label].box((0,0,0),(1,1,1),col)
    # A complete disk has no gaps between visual spokes. Match the test
    # radius exactly with a radius-one mesh; height is centred on the pivot.
    for name,col in [('WarnDisc','amber'),('HitDisc','core')]:
        items[name].tube((0,0,-.5),(0,0,.5),1.,col,64)
    for i,(label,palette) in enumerate([
         ('Ash',('ash','soot','ash','basalt')),('Fume',('ash','fume','pumice','fume')),
         ('Clast',('lava','clinker','ember','basalt','lava')),('Spark',('core','ember','alarm'))]):
        m=items[label]
        debris(m,(0,0,0),(.5,.47,.53),300+i,palette)
        if label in ('Ash','Fume'):
            for k in range(4):
                debris(m,(.29*cos(k*1.571),.29*sin(k*1.571),.15*(-1)**k),
                       (.28,.26,.24),85+k,palette)
    return items

def models():
    return {**kit(),**crowns(),**effects()}
