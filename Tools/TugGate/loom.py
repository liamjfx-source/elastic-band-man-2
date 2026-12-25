"""The camp loom. Metric source. Players enter from -X and roll towards +X."""
from math import cos, sin, tau


def strand(m, points, radius, shade, sides=7):
    for p,q in zip(points,points[1:]):
        m.tube(p,q,radius,shade,sides)


def rim(m,x,y,z,r,thickness,shade,n=28):
    points=[(x,y+r*cos(tau*i/n),z+r*sin(tau*i/n)) for i in range(n+1)]
    strand(m,points,thickness,shade,8)


def arch(f):
    m=f.Mesh()
    # Oak ribs on broad padded shoes. Nothing at the foot of the tunnel.
    for sign in (-1,1):
        y=1.28*sign
        m.slab((0,y,.525),(1.795,.277,1.12),.073,'lake')
        m.slab((0,y,.049),(1.84,.32,.156),.062,'slate')
        m.slab((0,y,.131),(1.806,.31,.05),.056,'ochre')
        for j in range(5):
            x=(j-2)*.35
            m.slab((x,y,.634),(.31,.30,.94),.023,'timber' if j%2 else 'oak',2)
            for side in (-1,1):
                for z in (.231,.987):
                    m.tube((x,y+side*.145,z),(x,y+side*.16,z),.029,'bronze',8)
        for x in (-.846,.846):
            m.slab((x,y,.633),(.12,.295,.95),.04,'canopy')
            for j in range(3):
                z=.441+j*.154
                m.tube((x,y-.075,z-.07),(x,y+.075,z+.07),.067,'paint' if j==1 else 'swift')
    m.slab((0,0,1.661),(1.79,2.864,1.107),.099,'cedar')
    m.slab((0,0,1.127),(1.796,2.872,.056),.066,'bronze')
    m.slab((0,0,2.215),(1.83,2.885,.105),.089,'timber')
    m.slab((0,0,2.272),(1.856,2.91,.048),.079,'ochre')
    # Woven canopy with gold ladder stitching along the verge.
    for j in range(13):
        y=(j-6)*.217
        m.slab((0,y,2.3),(1.79,.203,.064),.033,('lagoon','canopy','sky','sapphire')[j%4],3)
        for e in (-1,1):
            m.box((e*.813,y,2.337),(.058,.113,.013),'gold',e*26)
    for end in (-1,1):
        x=.903*end
        m.slab((x,0,1.657),(.045,2.645,.929),.015,'canopy',2)
        for sign in (-1,1):
            # Backlit arrows radiate from the spindle.
            for i in range(3):
                y=sign*(.61+.241*i)
                a=x+end*.031
                strand(m,[(a,y+sign*.12,1.87),(a,y,1.695),(a,y+sign*.12,1.52)],
                       .037,'lamp' if i==0 else 'ochre')
            y=sign*1.318
            m.tube((x,y,1.122),(x,y,2.17),.052,'gold')
            for z in (1.163,2.132):
                m.tube((x,y,z-.046),(x,y,z+.046),.068,'slate')
        if end<0:
            m.tube((x,0,1.51),(x-.059,0,1.51),.282,'bronze',32)
            m.tube((x-.057,0,1.51),(x-.082,0,1.51),.211,'graphite',32)
            rim(m,x-.085,0,1.51,.206,.023,'sun')
        else:
            # A little rising sun on the exit face.
            m.tube((x,0,1.619),(x+.05,0,1.619),.249,'gold',30)
            for j in range(6):
                y=(j-2.5)*.159
                z=1.369+.034*cos(j*1.57)
                m.tube((x+.073,y-.10,z),(x+.073,y+.10,z-.034*sin(j*1.57)),.045,'sky')
    return m


def screen(f):
    m=f.Mesh()
    for i in range(8):
        z=.079+.133*i
        m.slab((0,0,z),(.119,2.221,.13),.04,('lagoon','lake')[i%2])
        for end in (-1,1):
            for side in (-1,1):
                y=side*(.14+.067*abs(3.5-i))
                m.box((end*.062,y,z),(.022,.132,.117),'sun' if i in (3,4) else 'oak')
                m.box((end*.063,side*.981,z),(.016,.063,.129),'copper')
    m.tube((0,-1.118,.052),(0,1.118,.052),.07,'slate',12)
    return m


def grip(f):
    m=f.Mesh()
    rim(m,0,0,0,.266,.061,'gold',32)
    rim(m,-.047,0,0,.273,.018,'sun',32)
    for j in range(3):
        a=tau*(j+.25)/3
        m.tube((0,0,0),(0,.239*cos(a),.239*sin(a)),.044,'ochre',8)
    m.tube((.054,0,0),(-.06,0,0),.107,'gold',18)
    m.tube((-.06,0,0),(-.079,0,0),.071,'sun',16)
    return m


def helix(f):
    m=f.Mesh()
    m.tube((0,0,0),(-.36,0,0),.024,'plum',8)
    for n,paint in enumerate(('swift','paint')):
        points=[(-.36*j/64,.061*cos(tau*(j/16+n*.5)),.061*sin(tau*(j/16+n*.5))) for j in range(65)]
        strand(m,points,.016,paint)
    return m


def arrows(f):
    m=f.Mesh()
    for sign in (-1,1):
        for j in range(4):
            y=sign*1.109
            x=j*.407-.659
            strand(m,[(x,y,.31),(x+.226,y,.532),(x,y,.754)],.029,'mint')
        for end in (-1,1):
            x=.982*end
            y=sign*.826
            for z in (1.41,1.643):
                strand(m,[(x,y-.117,z),(x,y,z-.146),(x,y+.117,z)],.045,'mint')
    return m


def ribbon(f):
    m=f.Mesh()
    m.tube((0,0,2.28),(0,0,2.871),.037,'slate')
    for side in (-1,1):
        m.tube((0,side*.041,2.786),(0,side*.328,2.365),.119,'sapphire',9,.084)
        m.tube((0,0,2.805),(side*.045,0,2.805),.322,'swift',32)
        rim(m,side*.047,0,2.805,.279,.036,'gold')
        pts=[]
        for i in range(11):
            a=tau*i/10
            r=.216 if i%2==0 else .11
            pts.append((side*.077,r*sin(a),2.805+r*cos(a)))
        strand(m,pts,.029,'sun')
    return m


def make(f):
    return {name:fn(f) for name,fn in (('Arch',arch),('Curtain',screen),('Grip',grip),
            ('Spiral',helix),('Go',arrows),('Ribbon',ribbon))}

