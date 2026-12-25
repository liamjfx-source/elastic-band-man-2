"""Original public cycle help post. Local +X is the front. Authored in cm."""
from math import cos,sin,pi,tau

PAINT={
 'rim':'c9e3ef','ice':'cafffa','ink':'152432','glass':'204457',
 'mid':'0e3865','marine':'155486','sea':'139ea8','fern':'88dcab',
 'beam':'8ff7ff','blue':'2493fb','stop':'e65046','amber':'ffb631',
 'hi':'e1fb71','dark':'202537','gold':'ffd561','brass':'bb7429','sun':'fff0c1',
 'rubber':'202938','seal':'456376','wire':'eb654f','steel':'93b0c4',
 'smile':'fff8ea','skin':'c78359','rose':'ffa289','cap':'121f39'}
GLOW={'ice':.47,'beam':.82,'amber':.41,'hi':.13,'sun':.57,'blue':.25,'smile':.1}

def line(m,ps,r,c,n=7):
    for a,b in zip(ps,ps[1:]):m.tube(a,b,r,c,n)

def dial(m,x,y,z,r,c,d=1.25):
    m.tube((x,y,z),(x+d,y,z),r,c,22)

def wheel(m,x,y,z,r,c):
    line(m,[(x,y+r*cos(a*tau/20),z+r*sin(a*tau/20)) for a in range(21)],.76,c,6)

def bicycle(m,x,z,col):
    for y in (-11.5,11.5):wheel(m,x,y,z,6.85,col)
    for p in [[(-11.5,0),(0,0),(7,9),(-4,9),(-11.5,0)],
              [(-4,12),(0,0)],[(11.5,0),(6,13),(9,13)],[(-7,12),(-2,12)]]:
        line(m,[(x,y,z+h) for y,h in p],.84,col)
    dial(m,x-.5,0,z,2,col)

def casing(f,m):
    m.slab((0,0,2.6),(48,74,5.2),9,'ink')
    m.slab((0,0,6.2),(40,67,3.1),7,'steel')
    m.slab((0,0,12.5),(36,64,11.5),9,'mid')
    for s in (-1,1):
        for q in (-1,1):m.tube((18*q,29*s,5.),(18*q,29*s,7.7),1.8,'rim',6)
    m.loft([f.ring(f.rounded(d,w,7,6),z) for z,d,w in
            [(17,34,62),(26,23,51),(95,23,51),(137,28,60),(146,32,61)]],'marine')
    for s in (-1,1):
        for q in (-1,1):
            line(m,[(15*q,24*s,18),(10.7*q,20*s,26),(10.7*q,20*s,95),
                    (13.35*q,23*s,138),(15*q,24*s,145)],1.34,'steel')
            line(m,[(11.77*q,17*s,28),(11.77*q,17*s,92)],.59,'beam')
    for angle in (0,180):
        sign=f.Mesh()
        sign.slab((12.25,0,117.),(6.,53.,34.),2.5,'mid')
        sign.slab((15.3,0,117.),(1.1,48.,28.),.48,'glass')
        bicycle(sign,16.5,114,'ice')
        for i in range(10):
            for j in range(2):
                sign.box((14.9,-22.5+i*5,136+4*j),(2.8,4.95,3.96),'hi' if (i+j)%2 else 'blue')
        sign.slab((11.75,0,53.),(2.1,27,47.),1,'ink')
        for z in range(34,48,3):
            sign.box((13.,0,z),(1.2,18.,1.1),'seal')
        m.paste(sign,yaw=angle)

def grace(m):
    # Enamel call plaque. Uniform cap, chequered ribbon, ear set and smile.
    dial(m,12.6,0,62.5,11.7,'steel')
    dial(m,13.55,0,62.5,10.78,'glass')
    dial(m,14.6,0,62,8.67,'cap')
    dial(m,15.25,0,61,7.14,'skin')
    m.slab((16.36,0,67.8),(2.63,17.7,3.6),1.2,'cap')
    for i in range(8):
        m.box((17.5,-7.+2*i,67.9),(.53,2.,1.77),'smile' if i%2 else 'ink')
    m.slab((17.85,0,66.35),(2.52,14.25,1.18),1.03,'mid')
    dial(m,17.81,0,69.1,1.82,'gold',.66)
    for s in (-1,1):
        dial(m,16.44,2.86*s,61.7,.89,'ink',.46)
        dial(m,16.44,4.5*s,59.65,1.,'rose',.52)
        m.slab((14.97,8.5*s,61.44),(4.7,2.3,5.97),1.09,'ice')
    line(m,[(16.9,-2.07,59.1),(16.9,-1.22,58.32),(16.9,.95,58.3),(16.9,2.06,59.27)],.45,'smile')
    line(m,[(16.,8.5,60.),(17.,7.25,57.34),(17.,4.,57.)],.61,'ink')
    dial(m,16.82,3.83,57.,1.12,'smile',.62)

def pump(f,m):
    # Fixed pressure tube and an open hook for the hose.
    m.slab((2,-34,15),(23,24,5),2.3,'ink')
    m.tube((2,-35,16),(2,-35,69),5.43,'steel',16)
    for z in (19.,63.5):m.tube((2,-35,z),(2,-35,z+4.5),6.1,'sea',16)
    m.tube((2,-35,67),(2,-35,86),2.17,'rim',12)
    m.tube((-14,-35,86),(18,-35,86),2.67,'rubber',12)
    for s in (-1,1):
        m.tube((2+s*7,-35,86),(2+s*15.66,-35,86),3.1,'hi',12)
    dial(m,6,-35,54,7.5,'ink',3.1)
    dial(m,8.91,-35,54,6.34,'smile',.78)
    line(m,[(9.86,-35,54),(9.86,-31,56)],.71,'stop')
    hose=[(-2.,-39.,27.),(-1.,-47.,21.)]
    hose.extend([(-2.,-51.-3.*sin(pi*i/7),24+6*i) for i in range(8)])
    hose.extend([(-2.,-48.,71.),(-2.,-44.,72.),(1.,-42.,64.)])
    line(m,hose,1.53,'rubber')
    m.tube((1,-42,64),(2,-42,60),2.53,'brass',8)

def bell(f,m,empty):
    m.slab((16.5,0,81),(13,22,4.8),2,'rim')
    m.tube((18,0,83),(18,0,85),8.82,'ink',20)
    if empty:
        m.tube((18,0,84.),(18,0,86),5.8,'stop',16)
        dial(m,12.,0,92.,5.66,'amber')
        m.box((13.65,0,92),(1.,7.7,1.78),'ink')
        return
    m.loft([f.ring(f.circle(r,r,24),z,18,0) for z,r in
            [(84.,8.7),(85.66,9.8),(87.,8.6),(91.,7.7),(94.,5.6),(95.,2.4)]],'gold')
    m.tube((18.,0.,95.),(18.,0.,97.),1.5,'brass',8)
    line(m,[(18.,-6.,85.),(18.,-12.,86.),(19.,-12.,90.)],1.,'seal')
    dial(m,18.,-12.,90.,2.77,'brass',3.)

def lantern(f,m,state):
    glow=['seal','beam','amber'][state]
    m.slab((0,0,146),(35,67,6),12,'ink',6)
    m.slab((0,0,154.5),(30,62,12.),12,glow,7)
    m.slab((0,0,161),(34,65,3.4),11,'rim',6)
    m.slab((0,0,164),(32,61,4),11,'mid',6)
    for side in (-1,1):
        m.tube((0.,side*22.,166.),(0.,side*22.,168.),4.27,glow,14)
    if state==2:
        for q in (-1,1):
            for pts in [[(-4,160.),(3,156.),(-2,154.),(5.,149.)],[(3,156.),(8.,154.),(11.,155.)]]:
                line(m,[(15.48*q,y,z) for y,z in pts],.95,'ink')
        for i in range(3):
            line(m,[(16,-11.+i*8.,163.),(17,-6.+i*8.,167.)],1.87,'stop')
    elif state==1:
        for side in (-1,1):
            for k in (-1,0,1):m.box((15.21*side,k*7,154),(1.86,1.61,8),'sun')

def make(f):
    meshes={}
    for state,key in enumerate(('Rest','Lit','Broken')):
        top=f.Mesh()
        casing(f,top)
        grace(top)
        pump(f,top)
        lantern(f,top,state)
        for empty in (False,True):
            m=f.Mesh()
            m.paste(top)
            bell(f,m,empty)
            m.points=[(.01*x,.01*y,.01*z) for x,y,z in m.points]
            meshes[key+('Empty' if empty else '')]=m
    return meshes

