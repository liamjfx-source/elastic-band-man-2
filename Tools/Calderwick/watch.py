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

def effects():
    items=Parts()
    for label,col in [('Amber','amber'),('Flash','core'),('Melt','lava'),('Caustic','toxic'),('Clear','exit')]:
        items[label].box((0,0,0),(1,1,1),col)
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
    return {**kit(),**effects()}
