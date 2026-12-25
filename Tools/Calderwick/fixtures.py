"""Original fitted props shared by offices, labs and the underground vaults."""
from math import pi,tau,cos,sin
from forms import Parts, Mesh, crest, ring,circle

def place(target,source,xyz=(0,0,0),yaw=0):
    for name,mesh in source.items():target[name].paste(mesh,xyz,yaw)

def fixture(m,x,y,z,run=2.6,colour='office',yaw=0):
    # z is the measured underside of the supporting ceiling.
    m.box((x,y,z-.078),(run,.375,.156),'rail',yaw)
    m.box((x,y,z-.165),(run-.115,.266,.054),colour,yaw)
    for j in (-1,0,1):
        a=yaw*pi/180
        m.box((x+j*run*.32*cos(a),y+j*run*.32*sin(a),z-.195),(.032,.338,.022),'steel',yaw)

def terminal(kit,x,y,style='office',length=2.65):
    m,d=kit['Structure'],kit['Detail']
    m.box((x,y,.49),(.79,length,.98),'tile' if style=='ward' else 'steel')
    m.box((x,y,1.019),(.91,length+.086,.078),'bone')
    d.box((x-.411,y,.885),(.06,length-.03,.08),'iron')
    for j in (-1,1):
        for k in range(3):
            d.box((x-.415,y+j*.51,.23+k*.226),(.055,.922,.202),'lead')
            d.box((x-.458,y+j*.51,.25+k*.226),(.054,.351,.033),'alloy')
    d.box((x+.191,y,1.264),(.16,.128,.428),'lead')
    d.slab((x+.144,y,1.535),(.151,.89,.546),.039,'black')
    d.box((x+.063,y,1.55),(.017,.815,.43),'marine')
    for k in range(5):
        d.box((x+.052,y-.06,1.652-k*.048),(.009,.22+k*.068,.01),'exit' if k else 'signal')
    d.box((x-.227,y,1.089),(.21,.701,.055),'iron')
    if style=='ward':
        # Distinctive microscope arm, tray and sample carousel.
        v=y+.84
        d.slab((x,v,1.104),(.35,.28,.091),.048,'chalk')
        d.tube((x+.104,v,1.13),(x+.104,v,1.444),.04,'lead',8)
        d.tube((x+.104,v,1.43),(x-.057,v,1.475),.048,'bone',8)
        d.tube((x-.05,v,1.364),(x-.05,v,1.51),.05,'iron',9)
        d.tube((x-.05,v,1.51),(x-.156,v,1.63),.032,'soot',8)
        d.box((x-.04,v,1.262),(.2,.19,.024),'slate')
    else:
        d.box((x,y+.86,1.24),(.285,.252,.36),'lead')
        d.box((x-.15,y+.86,1.32),(.026,.188,.078),'alarm' if style=='security' else 'exit')

def pod(kit,x,y,h=4.33,sample=True):
    m,g,d=kit['Structure'],kit['Glass'],kit['Detail']
    # Armoured top and bottom, translucent chamber and independent inspection rings.
    for z,depth,rad,col in [(0,.34,1.19,'iron'),(.34,.26,1.05,'bone'),
             (h-.62,.35,1.08,'rail'),(h-.27,.27,.92,'bone')]:
        m.tube((x,y,z),(x,y,z+depth),rad,col,20)
    g.tube((x,y,.6),(x,y,h-.62),.903,'glass',24)
    for z in (.635,h-.68):
        d.hoop((x,y,z),.935,.804,.064,'plasma',24)
    for j in range(4):
        a=j*pi/2+pi*.25
        sx=x+.94*cos(a);sy=y+.94*sin(a)
        d.tube((sx,sy,.55),(sx,sy,h-.6),.085,'zinc',7)
    if sample:
        for j,col in enumerate(('blue','red','amber')):
            d.hoop((x+.15*cos(j*3),y+.135*sin(j),h*.38+.36*j),.413,.368,.09,col,28)
    d.box((x-1.1,y,.61),(.205,.53,.423),'iron')
    d.box((x-1.208,y,.67),(.024,.3,.158),'plasma')

def travel(kit,x,y,style='lift',yaw=0):
    # The centre of the service pad is kept free at every elevation. The
    # same footprint is used in both directions by the runtime floor query.
    q=Parts()
    d,m=q['Detail'],q['Structure']
    if style=='lift':
        for sign in (-1,1):
            m.box((.61,sign*1.83,1.53),(2.73,.22,3.06),'steel')
            d.box((-.77,sign*1.84,1.76),(.042,.157,2.21),'exit')
            d.box((1.2,sign*1.69,1.22),(.35,.072,.704),'black')
            d.box((1.2,sign*1.636,1.29),(.24,.059,.147),'lamp')
        m.box((1.86,0,1.53),(.23,3.48,3.06),'lead')
        m.box((.54,0,3.168),(2.89,3.99,.219),'slate')
        fixture(d,.44,0,3.054,1.93,'office',90)
        for i in (-1,1):d.box((1.722,i*.824,1.443),(.056,1.61,2.882),'zinc')
        d.box((-.94,0,2.93),(.047,2.39,.128),'exit')
    else:
        for j in range(11):d.box((0,-1.09+.218*j,.019),(2.32,.118,.035),'iron')
        for j in (-1,1):
            d.box((j*1.24,0,.028),(.148,2.55,.049),'bronze')
            d.box((0,j*1.24,.028),(2.32,.14,.049),'lead')
            m.tube((1.19,.61*j,.015),(1.19,.61*j,1.02),.047,'amber',8)
        for i in range(4):
            d.tube((1.19,-.61,.21*i+.16),(1.19,.61,.21*i+.16),.036,'steel',7)
    d.hoop((0,0,.047),1.016,.961,.014,'exit' if style=='lift' else 'amber',24)
    place(kit,q,(x,y,0),yaw)

def bench(m,x,y,z,width,colour='teak',yaw=0):
    q=Mesh()
    for side in (-1,1):
        q.box((0,side*(width*.5-.178),.23),(.51,.085,.46),'iron')
    q.box((0,0,.466),(.61,width,.099),colour)
    q.box((.258,0,.761),(.11,width,.536),colour)
    m.paste(q,(x,y,z),yaw)

def valve(kit,x,y):
    m,d=kit['Structure'],kit['Detail']
    m.box((x+1.2,y,.966),(.52,1.8,1.932),'green')
    d.box((x+.921,y,1.43),(.075,1.5,.38),'soot')
    for j in range(5):
        d.box((x+.869,y-.509+j*.259,1.43),(.046,.13,.17),'alarm' if j==0 else 'alloy')
    for i in range(16):
        pt=lambda k:(x+.741,y+.32*cos(k*tau/16),.85+.32*sin(k*tau/16))
        d.tube(pt(i),pt(i+1),.033,'red',6)
    d.tube((x+.66,y,.85),(x+1.,y,.85),.076,'joint',8)
    d.tube((x+.738,y-.307,.85),(x+.738,y+.307,.85),.025,'lead',7)
    d.tube((x+.738,y,.53),(x+.738,y,1.17),.025,'lead',7)

def shelf(kit,x,y,span=3.,cold=False):
    m,d=kit['Structure'],kit['Detail']
    for j in (-1,1):m.box((x,y+j*(span/2-.06),1.27),(.68,.117,2.54),'iron')
    for k in range(5):
        z=.16+.518*k
        m.box((x,y,z),(.65,span-.17,.061),'steel' if cold else 'oak')
        for j in range(4):
            u=y+(j-1.5)*(span-.35)/4
            if cold:
                d.tube((x,u,z+.03),(x,u,z+.321),.116,'ward' if j%2 else 'brass',8)
                d.tube((x,u,z+.32),(x,u,z+.374),.078,'red',8)
            else:
                d.box((x,u,z+.19),(.464,(span-.48)/4,.32),'buff' if k%2 else 'ashlar')
                d.box((x-.237,u,z+.21),(.014,.19,.067),'linen')
