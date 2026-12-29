"""Moonbus B01. Original six-seat neighbourhood shuttle for Meridian.

Metres in passenger-cabin space with +X forwards. A single animated frame
slides on the near side. Four tyres take their own Y axle rotation, and
the tiny double-sided route plate fits the T01 stop's existing post.
"""
from math import cos,sin,tau

# Continuous strokes read correctly from either pavement.
SIGNS=(
    (((0,0),(0,1),(.72,1),(1,.79),(.98,.66),(.71,.5),(0,.5)),
     ((.71,.5),(1,.34),(1,.17),(.74,0),(0,0))),
    (((0,1),(0,.24),(.2,.02),(.78,.02),(1,.24),(1,1)),),
    (((1,.92),(.77,1),(.21,1),(0,.8),(0,.67),(.24,.53),(.8,.47),
      (1,.32),(1,.17),(.8,0),(.18,0),(0,.08)),),
)

def line(mesh,pts,r,col,n=7):
    for a,b in zip(pts,pts[1:]):
        mesh.tube(a,b,r,col,n)

def letters(m,x,y,z,side,w,h):
    for j,glyph in enumerate(SIGNS):
        for run in glyph:
            path=[(x+side*(1.54*(j-1)+u-.5)*w/4.08,y,z+(v-.5)*h) for u,v in run]
            line(m,path,h*.081,'ice',7)

def stop(m):
    x,y=-2.87,4.17
    m.slab((x,y,.429),(1.33,.221,.422),.067,'ink')
    for s in (-1,1):
        letters(m,x+s*.147,y+s*.126,.427,s,.76,.238)
        m.box((x-s*.419,y+s*.119,.458),(.233,.035,.157),'mint')
        m.box((x-s*.419,y+s*.143,.479),(.18,.022,.067),'ink')
        for v in (-.080,.080):
            m.tube((x-s*.419+v,y+s*.116,.347),(x-s*.419+v,y+s*.148,.347),.034,'sun',10)

def wheel(m):
    # Rounded tread, concentric rims, gold centre bearing and five swept
    # vanes, on both faces so a single mesh can serve all four corners.
    m.tube((0,-.075,0),(0,.075,0),.350,'carbon',36)
    for s in (-1,1):
        for a,b,r,r2,paint in (
            (.074,.096,.350,.325,'carbon'),(.095,.105,.278,.265,'rim'),
            (.104,.108,.246,.245,'teal'),(.107,.110,.227,.223,'ink'),
            (.109,.118,.096,.081,'gold'),(.117,.120,.052,.048,'mint')):
            m.tube((0,s*a,0),(0,s*b,0),r,paint,32,r2)
        for k in range(5):
            a=k*tau/5
            def point(r,t):
                return (r*cos(a+t),s*.112,r*sin(a+t))
            m.tube(point(.083,0),point(.213,s*.265),.019,'pearl',7,.012)

def interior(m):
    # Five window seats and one wider active seat at the T01 anchor.
    for x,y,w,paint in [(-1.78,-.556,.57,'lagoon'),(-1.78,.556,.57,'lagoon'),
                        (1.024,-.555,.59,'ultra'),(1.024,.555,.59,'ultra'),
                        (-.414,-.715,.496,'teal'),(-.4,0,.686,'gold')]:
        m.slab((x,y,-.613),(.351,w*.68,.532),.094,'ink')
        m.slab((x,y,-.332),(.568,w,.16),.094,paint)
        m.slab((x-.331,y,.005),(.137,w,.71),.061,paint)
        m.slab((x-.342,y,.453),(.128,w*.73,.2),.058,'mist')
        m.box((x-.405,y,.078),(.019,w*.764,.035),'ice')
        m.slab((x-.194,y,-.267),(.27,w*.89,.042),.084,'sofa')
        for side in (-1,1):
            m.slab((x-.067,y+side*w*.47,-.131),(.338,.043,.066),.018,'joint')
    # Recessed route indicators and one uninterrupted handrail past the door.
    for s in (-1,1):
        m.tube((-2.03,.691*s,.884),(2.004,.691*s,.884),.026,'gold',9)
        for x in (-1.98,.43,1.96):
            m.tube((x,.691*s,.88),(x,.691*s,1.077),.017,'rim',7)
        m.box((0,s*.349,1.023),(3.7,.058,.026),'lamp')
    for x in (-1.12,.328):
        m.tube((x,.912,-.922),(x,.912,.886),.022,'gold',9)
    m.slab((2.214,0,-.136),(.275,1.61,.206),.126,'ink')
    for k in range(6):
        m.box((2.079,(k-2.5)*.21,-.116),(.029,.158,.045),'mint' if k==0 else 'ice')

def outside(f,m,glass):
    # Battery pack is narrower than the steering envelope. The higher
    # shoulders bridge over the tyres without putting a solid box through
    # their hubs. The floor sits below those shoulders for the rider's boots.
    m.slab((0,0,-1.12),(4.912,1.38,.308),.385,'ink',5)
    m.slab((0,0,-.982),(4.843,1.61,.087),.384,'ash',4)
    m.slab((0,0,-.91),(2.202,2.094,.143),.086,'slate',4)
    for end in (-1,1):
        m.slab((end*1.75,0,-.716),(1.797,2.151,.137),.464,'ultra',5)
        m.slab((end*2.334,0,-.972),(.543,1.92,.445),.261,'ink',5)
        m.slab((end*2.363,0,-1.013),(.567,1.891,.053),.201,'ice',5)
        for side in (-1,1):
            arc=[(end*1.63+.422*cos(j*tau/40),side*1.089,-1.16+.422*sin(j*tau/40))
                 for j in range(21)]
            line(m,arc,.027,'gold',6)
        # Swept ends, original segmented running lights and a gold visor.
        m.loft([f.ring(f.rounded(d,w,r,5),z,x*end) for x,z,d,w,r in
                ((2.412,-.71,.468,1.645,.216),(2.358,-.34,.604,2.048,.286),
                 (2.327,-.121,.564,1.971,.238))],'shell')
        m.slab((end*2.525,0,-.428),(.263,1.682,.221),.119,'ink',6)
        for k in range(11):
            y=(k-5)*.132
            m.box((end*2.664,y,-.445+.065*(y*y)),(.025,.106,.056),
                  ('ice' if end>0 else 'tail') if k!=5 else 'sun')
        for side in (-1,1):
            line(m,[(2.58*end,.871*side,-.537),(2.472*end,.991*side,-.266),
                    (2.289*end,1.037*side,-.234)],.025,'ice' if end>0 else 'tail')
        m.box((end*2.228,0,.996),(.107,1.373,.202),'ink')
        m.box((end*2.291,0,.991),(.026,1.129,.021),'teal')
        for j in range(6):
            y=(j-2.5)*.218
            m.tube((2.3*end,y,.991),(2.325*end,y,.991),.044,'sun' if j in (0,5) else 'mint',10)
    # Wraparound glazing with bevelled corners. Leave a full opening from
    # sill to ceiling on the right and put the moving aperture on the gate.
    base=[(-2.429,-.724),( -2.214,-1.039),(2.184,-1.039),(2.46,-.737),
          (2.46,.737),(2.184,1.039),(.242,1.039),(-1.042,1.039),(-2.214,1.039),(-2.429,.724)]
    roof=[(x*.926 if abs(x)>1.5 else x,y*.959) for x,y in base]
    for i,(x,y) in enumerate(base):
        j=(i+1)%len(base)
        u,v=roof[i]
        m.tube((x,y,-.184),(u,v,1.07),.043,'shell',9,.035)
        if i==6:continue
        p,q=base[j]
        w,h=roof[j]
        glass.face([(x,y,-.133),(p,q,-.133),(w,h,1.035),(u,v,1.035)],'glass')
        m.tube((x,y,-.163),(p,q,-.163),.046,'ink',9)
        m.tube((u,v,1.015),(w,h,1.015),.046,'ultra',9)
    for side in (-1,1):
        spans=[(-2.239,2.228)] if side<0 else [(-2.239,-1.048),(.248,2.228)]
        for lo,hi in spans:
            x=(lo+hi)*.5
            m.slab((x,1.018*side,-.424),(hi-lo,.103,.547),.05,'teal')
            m.box((x,1.076*side,-.284),(hi-lo,.029,.11),'gold')
            m.box((x,1.076*side,-.59),(hi-lo,.022,.031),'ice')
        m.box((1.206,1.082*side,-.432),(1.47,.041,.286),'ink')
        letters(m,1.206,1.107*side,-.432,side,.87,.186)
        for x in (-1.56,.74,1.69):
            m.tube((x,1.043*side,-.139),(x,1.002*side,1.036),.022,'ink',8)
    shell=[f.ring(f.rounded(d,w,r,6),z) for d,w,r,z in
           ((4.714,2.111,.484,1.037),(4.813,2.171,.474,1.104),
            (4.658,2.082,.495,1.195),(4.457,1.842,.514,1.229))]
    m.loft(shell[:2],'ultra')
    m.band(shell[1],shell[2],'shell')
    m.band(shell[2],shell[3],'gold')
    m.face(shell[3],'ultra')
    for side in (-1,1):
        m.slab((0,.839*side,1.24),(3.479,.044,.018),.016,'ice')
    for i in range(5):
        m.slab(((i-2)*.751,0,1.239),(.651,1.307,.027),.137,'ink')
        for s in (-1,1):
            m.box(((i-2)*.751,s*.317,1.254),(.574,.532,.012),'sapphire')

def entry(m,gate):
    for k in range(3):
        y=.898+k*.093
        m.slab((-.4,y,-.868-k*.183),(1.229,.199,.073),.079,'joint')
        m.box((-.4,y+.089,-.837-k*.183),(1.15,.023,.015),'mint')
    gate.slab((-.4,1.123,-.508),(1.257,.052,.658),.024,'ultra')
    for u in (-1.,.20):
        gate.tube((u,1.117,-.204),(u,1.117,1.035),.024,'shell',8)
    gate.box((-.4,1.116,1.005),(1.228,.047,.062),'shell')
    gate.box((-.4,1.143,-.259),(1.188,.027,.064),'gold')
    gate.box((-.4,1.15,-.748),(1.14,.019,.032),'ice')
    # The gold crescent over a six-station constellation is cut in geometry.
    line(gate,[(-.408+.137*cos(tau*i/28),1.153,-.457+.136*sin(tau*i/28))
               for i in range(4,25)],.019,'sun',7)
    for j in range(6):
        x=-.40+.133*(j-2.5)
        gate.tube((x,1.146,-.656),(x,1.161,-.656),.018,'mint',8)

def make(f):
    f.PAINT.update({'ink':'0b1c35','teal':'017d88','shell':'f3f6ec','ultra':'264ac9'})
    body,glass,gate,tyre,plate=[f.Mesh() for _ in range(5)]
    outside(f,body,glass)
    entry(body,gate)
    interior(body)
    wheel(tyre)
    stop(plate)
    return dict(Moonbus=body,Glass=glass,Gate=gate,Wheel=tyre,Waymark=plate)

