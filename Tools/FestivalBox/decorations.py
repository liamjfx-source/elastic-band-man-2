"""Woodland F01. Illustrated ornaments facing local +X, in centimetres."""
from math import cos, sin, pi, tau

PAINT={
    'blue':'194660','midnight':'202442','plum':'6c2d57','copper':'d17133',
    'wax':'fff5df','sun':'ffd43c','amber':'f59c24','rose':'ea4e61','light':'ffe4a2',
    'ice':'81f0f9','mint':'51dba3','teal':'16878b','dark':'163d33',
    'fir':'1d7657','pine':'105944','berry':'cc173d','snow':'fffafa',
    'sprout':'afd547','wood':'ab5737','gold':'f5bf58','straw':'e5a666',
    'peach':'ffa399','rust':'de4b1d','ink':'232038','moon':'ffe16a',
    'flame':'ffce67','glow':'fff6c8','pink':'efa9d0'
}
GLOW={'light':.39,'flame':.62,'glow':.84,'moon':.32,'ice':.42,'rose':.08,'mint':.16}


def bead(f,m,at,r,col,n=16,slices=8):
    rings=[]
    for i in range(slices+1):
        a=(-.495+.99*i/slices)*pi
        rings.append(f.ring(f.circle(r[0]*cos(a),r[1]*cos(a),n),
                          at[2]+r[2]*sin(a),at[0],at[1]))
    m.loft(rings,col)


def turn(f,m,zr,color,n=24):
    m.loft([f.ring(f.circle(r,r,n),z) for z,r in zr],color)


def chain(m,points,r,col):
    for a,b in zip(points,points[1:]):
        m.tube(a,b,r,col,7)


def star(m,x,y,z,r,col):
    rim=[]
    for i in range(10):
        a=tau*i/10
        v=r if i%2==0 else .46*r
        rim.append((x,y+v*sin(a),z+v*cos(a)))
    for a,b in zip(rim,rim[1:]+rim[:1]):
        m.face([(x+r*.26,y,z),b,a],col)
        m.face([(x-r*.26,y,z),a,b],col)


def leaf(m,x,y,z,r,col):
    outer=[(-.1,-.95),(.47,-.51),(.78,-.19),(.62,.56),(.2,1.),
           (-.22,.54),(-.65,.34),(-.73,-.15),(-.48,-.62)]
    rim=[(x,y+i*r,z+j*r) for i,j in outer]
    for a,b in zip(rim,rim[1:]+rim[:1]):
        m.face([(x+.16*r,y,z),a,b],col)
        m.face([(x-.16*r,y,z),b,a],col)
    m.tube((x+r*.17,y-r*.09,z-r),(x+r*.17,y+r*.12,z+r*.63),.035*r,'dark',6)


def stand(f,m,col):
    turn(f,m,[(0,18),(2,22),(5,22),(6,16),(11,12),(13,8)],'blue')
    turn(f,m,[(12,8),(35,6),(37,8),(41,8)],col)
    turn(f,m,[(40,11),(45,19),(49,19)],'wax')
    for z,r in ((3.2,22.1),(13,8.2),(34.6,7.4),(46,19.2)):
        turn(f,m,[(z,r),(z+1.55,r)],'gold')


def egg(f,index,with_stand=True):
    m=f.Mesh()
    if with_stand: stand(f,m,['amber','rose','teal'][index])
    base=47 if with_stand else 0
    colours=['sun','peach','mint']
    # The widest latitude sits below the waist.
    skin=[]
    for i in range(21):
        a=pi*(i/20-.5)*.993
        r=18.7*cos(a)*(1.-.17*sin(a))
        skin.append(f.ring(f.circle(r,r,28),base+25+25*sin(a)))
    for i,(p,q) in enumerate(zip(skin,skin[1:])):
        paint=colours[index]
        if i in (3,4,14,15):paint=['ink','rust','teal'][index]
        elif i in (5,13): paint='wax'
        m.band(p,q,paint)
    m.face(skin[-1],'wax')
    m.face(skin[0][::-1],colours[index])
    for half in (0,180):
        motif=f.Mesh()
        z=base+23.4
        bead(f,motif,(17.,0,z),(3.5,12.6,12.6),'wax')
        if index==0:
            for sign in (-1,1):
                bead(f,motif,(20.1,5.3*sign,z+3),(1.,4.8,5.5),'ice')
                motif.tube((20.1,0,z+3),(20.4,sign*3.7,z+9.),.42,'ink',5)
            bead(f,motif,(21.,0,z),(1.42,4.45,7.4),'ink')
            for k in (-3.8,1.):
                bead(f,motif,(22.17,0,z+k),(.62,3.93,1.34),'sun')
        elif index==1:
            bead(f,motif,(20.6,0,z),(1.45,5.2,5.2),'amber')
            for j in range(9):
                a=tau*j/9
                motif.tube((20.6,6.4*cos(a),z+6.4*sin(a)),(20.6,10*cos(a),z+10*sin(a)),.92,'rust',5,.35)
        else:
            leaf(motif,20.9,0,z,10.,'fir')
        m.paste(motif,yaw=half)
    return m


def lantern(f,i):
    m=f.Mesh()
    base=['midnight','teal','plum'][i]
    stand(f,m,'copper')
    turn(f,m,[(49,17),(53,22),(84,22),(89,17)],base,12)
    for j in range(12):
        a=tau*j/12
        m.tube((21.9*cos(a),21.9*sin(a),53),(21.9*cos(a),21.9*sin(a),84),.93,'copper',6)
    for angle in (0,90,180,270):
        face=f.Mesh()
        bead(f,face,(21.8,0.,69),(1.75,12.8,13.5),'ink')
        if i==0:
            bead(f,face,(23.8,0.,69),(1.42,9.2,9.2),'moon')
            bead(f,face,(24.8,3.4,71.3),(1.5,7.76,7.76),'ink')
            star(face,26.3,6,72,3.5,'glow')
        elif i==1:leaf(face,24,0,69,10,'mint')
        else:star(face,24.,0.,69.,11.,'glow')
        m.paste(face,yaw=angle)
    for z in (50,85):
        turn(f,m,[(z,21),(z+1.5,22.5),(z+2.4,21)],'flame')
    turn(f,m,[(88,23),(91,22),(97,6),(99,3)],'copper',12)
    chain(m,[(0,6*cos(pi*j/10),97+8*sin(pi*j/10)) for j in range(11)],1.08,'gold')
    return m

def basket(f):
    m=f.Mesh()
    # Wicker basket with a folded lining and striped handle.
    for i in range(11):
        w=27+i*.75
        rings=[f.ring(f.circle(w+.48*cos(j*pi),w*.69,30),i*2.95+j*1.46)
               for j in range(3)]
        m.loft(rings,'wood' if i%3==0 else 'straw')
    for j in range(22):
        a=tau*j/22.
        m.tube((27.4*cos(a),18.8*sin(a),.4),(35.25*cos(a),24.35*sin(a),32),
               1.07,'copper',7)
    chain(m,[(0.,33.*cos(j*pi/22),29.+51*sin(j*pi/22)) for j in range(23)],2.12,'straw')
    bead(f,m,(0,0,31),(31.,22.,6.2),'rose')
    for i,(x,y,z,angle) in enumerate([(0.,-17.,27.,-21.),(-12.,0.,31.,0.),(8.,12.,28.,20.)]):
        piece=egg(f,i,False)
        piece.points=[(a*.59,b*.59,c*.59) for a,b,c in piece.points]
        m.paste(piece,(x,y,z),angle)
    m.slab((34,0,29),(2.2,21.,6.),1.,'teal')
    star(m,36.,0,29.,7.,'gold')
    return m


def pumpkin(f):
    m=f.Mesh()
    turn(f,m,[(0,26),(4,32),(8,30),(12,24)],'midnight')
    turn(f,m,[(5,32.1),(6.1,32.1)],'flame')
    for j in range(12):
        a=tau*j/12
        bead(f,m,(19.*cos(a),19.*sin(a),32.),(13.3,13.3,24.5),'rust' if j%2 else 'copper')
    turn(f,m,[(48,21),(57,15),(64,13)],'plum')
    bead(f,m,(0,0,79),(24.5,27.,22.5),'ink',22,12)
    for s in (-1,1):
        m.tube((-3,16*s,91),(-2,23*s,111),10.7,'ink',4,.8)
        m.tube((4,16*s,93),(2.6,22*s,107),5.6,'rose',4,.3)
        bead(f,m,(22.,10*s,80),(2.28,4.15,6.3),'glow')
        bead(f,m,(24.21,9.65*s,81),(.71,1.4,4.45),'ink')
        for j in (-1,1):
            m.tube((22,6*s,73+j*2),(19.2,32*s,72+j*6),.5,'gold',5,.23)
        for r in range(8):
            a=pi*(.07+r*.12)
            bead(f,m,(31.4,s*13.*cos(a),33.-7.6*sin(a)),(1.2,1.1,1.1),'light',10,4)
    bead(f,m,(24.6,0,74),(2.1,3.2,2.2),'peach')
    star(m,28.,0,61,6,'moon')
    return m


def fir(f,finished):
    m=f.Mesh()
    turn(f,m,[(0,17),(5,21),(23,23),(25,21)],'wood',14)
    turn(f,m,[(18,23),(21,23)],'gold')
    m.tube((0,0,14),(0,0,119),5.3,'dark',10)
    for i in range(5):
        z=27.+i*21.
        r=41.-i*6.
        outer=[]
        for j in range(32):
            a=tau*j/32+i*.35
            span=r*(1.065 if j%2 else .79)
            outer.append((span*cos(a),span*sin(a),z+(-3 if j%2 else 4)))
        top=f.ring(f.circle(r*.19,r*.19,32),z+30.)
        top=[(x*cos(i*.35)-y*sin(i*.35),x*sin(i*.35)+y*cos(i*.35),h) for x,y,h in top]
        m.band(outer,top,'pine' if i%2 else 'fir')
        m.band([(x*.85,y*.85,h-4) for x,y,h in outer],outer,'dark')
        for j in range(1,32,4):
            x,y,h=outer[j]
            bead(f,m,(x*.914,y*.914,h+3.),(2.5,2.5,3.4),
                 ['ice','rose','light','glow'][(j//4+i)%4] if finished else 'gold',10,5)
        if finished:
            chain(m,[(x*.877,y*.877,h+4.) for x,y,h in outer+[outer[0]]],.49,'straw')
            for j in range(1,32,8):
                x,y,h=outer[j]
                bead(f,m,(x*.64,y*.64,h+16),(5.35,5.35,2.5),'snow',11,5)
    if finished:
        star(m,0,0,147.,15.,'glow')
        for i,(x,y,s) in enumerate([(27,9,17),(17,-22,15),(-27,0,13)]):
            m.slab((x,y,s*.5),(s,s,s),1.4,['berry','teal','blue'][i])
            m.box((x,y,s*.5),(s+.5,s*.21,s+.5),'gold')
            m.box((x,y,s*.5),(s*.21,s+.5,s+.5),'gold')
    return m


def make(f):
    parts={key:egg(f,i) for i,key in enumerate(('Bee','Sun','Leaf'))}
    parts.update({key:lantern(f,i) for i,key in enumerate(('MoonLamp','LeafLamp','StarLamp'))})
    parts.update({'LittleFir':fir(f,False),'SpringBasket':basket(f),'Jack':pumpkin(f),'StarFir':fir(f,True)})
    for m in parts.values():
        m.points=[(x*.01,y*.01,z*.01) for x,y,z in m.points]
    return parts

