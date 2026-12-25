"""Original sky signals in metres, facing along the taxi route's +X tangent.

Only the stroke alphabet and ink quads are shared with our NightGlass
lettering (#163). No font, texture, map, Shapely or district dependencies.
"""
from math import hypot,cos,sin,tau,pi

PEN = {
    'A':'081220405268 1555',       'B':'08005061635404 5465675808',
    'C':'6150100107185867',       'D':'08004062664808',
    'E':'60000868 0454',          'F':'080060 0454',
    'G':'61501001071858676434',    'H':'0008 0464 6068',
    'I':'0060 3038 0868',        'J':'106067581807',
    'K':'0008 6005 2368',        'L':'000868',
    'M':'0800346068',            'N':'08006860',
    'O':'105061675818070110',    'P':'08005061635404',
    'Q':'105061675818070110 4568','R':'08005061635404 3468',
    'S':'615010010314546567581807','T':'0060 3038',
    'U':'000718586760',          'V':'00284860',
    'W':'0018345860',            'X':'0068 6008',
    'Y':'003460 3438',           'Z':'00600868',
    '0':'105061675818070110 1652','1':'123038 1858',
    '2':'011050616344150868',    '3':'005061635424 5464675808',
    '4':'6068 500565',           '5':'6000035364675808',
    '6':'61100107185867645404',   '7':'006028',
    '8':'14546361501001031405071858676554',
    '9':'0718586761501001031464'
}

def ink(mesh,x,y,z,text,width,height,pigment):
    """Flat lit strokes on enamel. Local -X is out, screen right +Y."""
    word=text.upper()
    scale=min(height/8.,width/(10*len(word)-4))
    start=y-scale*(10*len(word)-4)*.5
    for col,ch in enumerate(word):
        if ch==' ':continue
        for stroke in PEN[ch].split():
            coords=[(start+(int(stroke[i])+10*col)*scale,z+(4-int(stroke[i+1]))*scale)
                    for i in range(0,len(stroke),2)]
            for (a,b),(c,d) in zip(coords,coords[1:]):
                dy,dz=c-a,d-b
                length=hypot(dy,dz)
                if length<1.e-6:continue
                k=.478*scale/length
                t=.64*k
                # The long edge is followed by its right normal. Geometry
                # Script's winding swap is already in the #108 mesh writer.
                mesh.face([(x,a-t*dy-k*dz,b-t*dz+k*dy),(x,c+t*dy-k*dz,d+t*dz+k*dy),
                           (x,c+t*dy+k*dz,d+t*dz-k*dy),(x,a-t*dy+k*dz,b-t*dz-k*dy)],pigment)


HUES=('frost','roseway','spring','citron')
HUBS=('RELAY WORKS','RAIN MARKET','LUMEN CLINIC','PEARL EXCHANGE','KITE HARBOUR','HELIOS OBSERVATORY')


def stroke(m,x1,y1,x2,y2,width,key,z=0.,h=.066):
    dx,dy=x2-x1,y2-y1
    d=hypot(dx,dy)
    u,v=-dy/d*width*.5,dx/d*width*.5
    strip=[(x1-u,y1-v),(x2-u,y2-v),(x2+u,y2+v),(x1+u,y1+v)]
    m.loft([[(x,y,t) for x,y in strip] for t in (z-h*.5,z+h*.5)],key)


def arc(m,r,a,b,width,z,dye,n=12):
    def at(radius,t):return (radius*cos(t),radius*sin(t))
    for i in range(n):
        p=a+(b-a)*i/n
        q=a+(b-a)*(i+1)/n
        pts=[at(r,p),at(r,q),at(r-width,q),at(r-width,p)]
        m.loft([[(x,y,h) for x,y in pts] for h in (z-.025,z+.025)],dye)


def segment(f,k):
    m=f.Mesh()
    col=HUES[k]
    # Paired broken ribbons. The empty centre shows the aircraft against
    # the sky from below and the buildings below them from the cabin.
    for s in [-1,1]:
        for a,b in [(-10.8,-7.21),(-6.34,4.63),(5.31,10.8)]:
            stroke(m,a,3.76*s,b,3.76*s,.19,col)
        stroke(m,-8.94,3.41*s,-.23,3.41*s,.066,'silk')
        stroke(m,6.28,3.32*s,8.48,2.72*s,.23,col)
        for j in range(k+1):
            x=-5.61+j*1.26
            stroke(m,x,2.18*s,x+.45,3.*s,.32,col)
        for j in [0.,2.47]:
            stroke(m,1.22+j,s*1.94,3.44+j,.04*s,.27,col if j else 'silk')
    # The longitudinal UV carries the slowly travelling highlight. It is
    # shared by all instances and remains stable in a translated world.
    m.uv=[((x+11.)/22.+z*.006,1.+y*.024+z*.002) for x,y,z in m.points]
    return m


def sign(f,i):
    m=f.Mesh()
    shade=HUES[i%4]
    # A double-sided suspended address blade, separate from T01's call sign.
    m.slab((0.,0.,0.),(.158,5.82,1.46),.074,'enamel')
    m.slab((0.,0.,.779),(.23,5.84,.052),.107,shade)
    m.slab((0.,0.,-.765),(.205,5.85,.039),.093,'silk')
    face=f.Mesh()
    ink(face,-.091,-1.39,.31,'TAXI 0'+str(i+1),2.4,.278,shade)
    ink(face,-.092,0.,-.237,HUBS[i],5.44,.381,'silk')
    for j in range(i+1):face.box((-.098,2.54-.282*j,.319),(.029,.131,.21),shade)
    for yaw in [0.,180.]:m.paste(face,(0,0,0),yaw)
    # Four points below the sign lead down to the same mounting mast.
    for j in range(4):
        m.tube((0,0,-.963-.186*j),(0,0,-1.051-.186*j),.066,shade,7)
    return m


def crown(f,mode):
    m=f.Mesh()
    # Centred on the feet of the taxi. Distinguish hold, choice, descent
    # and return by breaks and symbols even in a monochrome view.
    blocked=mode=='Wait'
    returning=mode=='Back'
    pad=mode=='Bay'
    colour='hazel' if blocked else 'roseway' if returning else 'citron' if pad else 'frost'
    count=4 if blocked or pad else 3 if returning else 6
    r=3.19 if pad else 3.68
    for i in range(count):
        a=tau*i/count
        arc(m,r,a+.068,a+tau/count-.068,.102,0.,colour,10)
        piece=f.Mesh()
        if blocked:
            for s in [-1,1]:piece.box((r-.39,s*.147,0.),(.515,.112,.069),colour)
        elif pad:
            arc(piece,r-.23,.12,.57,.038,.013,'silk',7)
        else:
            for s in [-1,1]:
                stroke(piece,r-.66 if returning else r-.33,s*.372,
                       r-.23 if returning else r-.76,s*.011,.108,colour)
        m.paste(piece,(0,0,0),360.*i/count)
    return m


def make(f):
    f.PAINT.update(frost='4cdeff',roseway='ff7cc2',spring='64ffc4',citron='ffd45f',
                   silk='dcfaff',enamel='103556',hazel='ff9c45')
    f.GLOW.update(frost=.89,roseway=.82,spring=.8,citron=.86,silk=.68,hazel=.82)
    pieces={'Line'+str(i+1):segment(f,i) for i in range(4)}
    pieces.update({'Address'+str(i+1):sign(f,i) for i in range(6)})
    pieces.update({key:crown(f,key) for key in ('Bay','Down','Back','Wait')})
    for n,m in pieces.items():
        if not n.startswith('Line'):m.uv=[(u*.1,v*.1-2.) for u,v in m.uv]
    return pieces

