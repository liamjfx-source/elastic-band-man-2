"""Made-to-measure architectural inserts for the six P02 shop addresses.

P02 supplies the actual walls, lights, bench, terminal, counter, collision and
door. The display rails here sit on the room side of the three solid walls.
All dimensions are metres. +X is into the building, +Y right facing inward.
"""
from math import cos, sin, pi, tau, ceil
from forms import Mesh, rounded, ring
from lamp_street import ink
from finish import ribbon
from starling import MAKERS, model, pose, plaque, foliage, silk, crystal
from exhibits import frieze, canopy

TOP=1.0855


def quad(m, x0,y0,x1,y1,z,tone):
    m.face([(x0,y0,z),(x1,y0,z),(x1,y1,z),(x0,y1,z)],tone)


def floor_inlay(m,p,d,w):
    # The street room has a physical marble base at 50 mm. Start beyond
    # P02's 870 mm door inlays and keep the finish within a 9 mm build-up.
    lo,hi=-d+.947,d-.279
    a,b=-w+.257,w-.257
    plank=p.number in (1,4,5)
    rows=ceil((b-a)/(.414 if plank else 1.533))
    pitch=(b-a)/rows
    step=(hi-lo)/ceil((hi-lo)/(3.53 if plank else 1.533))
    quad(m,lo,a,hi,b,.052,'inkLine' if plank else 'slate')
    for j in range(rows):
        y=a+j*pitch
        offset=step*((j*5+p.number)%3)/3 if plank else 0
        x=lo-offset
        i=0
        while x<hi-.02:
            left=max(x,lo)+.006
            right=min(x+step,hi)-.006
            if right>left+.03:
                t=p.floor[(j*11+i*7+(i*j)%7)%3]
                if p.number==2:
                    m.face([(left,y+.006,.054),(right,y+.006,.054),
                            (left,y+pitch-.006,.054)],t)
                    m.face([(right,y+.006,.054),(right,y+pitch-.006,.054),
                            (left,y+pitch-.006,.054)],p.floor[(j+2*i)%3])
                else:
                    quad(m,left,y+.006,right,y+pitch-.006,.054,t)
                if plank and i%3==j%3 and right-left>.62:
                    # Intermittent dark grain with tapered, broken ends.
                    u=y+.132+.053*cos(j+i)
                    m.face([(left+.088,u,.055),(right-.27,u-.009,.055),
                            (right-.065,u+.007,.055)],p.floor[(i+j)%3])
            i+=1
            x+=step
    for sign in (-1,1):
        for k,width in enumerate((.094,.026)):
            y=sign*(1.527+k*.134)
            quad(m,lo,y-width/2,hi,y+width/2,.056,p.rim if k==0 else p.field)
        for j in range(8):
            x=lo+.24+(hi-lo-.91)*j/7
            y=sign*1.528
            quad(m,x,y-.036,x+.31,y+.036,.057,p.neon if j in (0,4) else 'bone')
    # The medallion aligns with the first view along the entry, not the camera.
    x=-d*.42
    for r,k,t in ((1.326,.054,p.rim),(1.203,.017,p.rim),(.962,.022,p.second)):
        m.hoop((x,0,.0575),r,r-k,.001,t,48)
    for i in range(12):
        a=tau*i/12
        c,s=cos(a),sin(a)
        v=(1.222 if i%3 else 1.097)
        m.face([(x+v*c,v*s,.058),(x+1.285*c-.031*s,1.285*s+.031*c,.058),
                (x+v*c-.052*s,v*s+.052*c,.058)],p.rim)
    emblem=Mesh()
    ink(emblem,0,0,0,'0'+str(p.number),1.277,.578,p.rim)
    # Negative local X points up, text ascenders point into the room.
    pose(m,emblem,(x,0,.0585),pitch=90)
    # Fitted textile under the existing bench extends into the room.
    x,y=-.36*d-1.04,.61*w
    for j,(dx,dy,paint) in enumerate(((3.64,4.68,p.rim),(3.46,4.5,p.field),(3.37,4.412,'textile'))):
        m.face(ring(rounded(dx,dy,.42,4),.056+j*.001,x,y),paint)
    for j in range(15):
        u=x-1.52+j*.181
        quad(m,u,y-2.,u+.051,y+2.,.059,p.field if j%4 else p.rim)


def ribbon_shelf(m,y,z,width,p):
    # A folded sheet with an integral return, a thin luminous edge and
    # tapered cantilever shoes. The original wall takes the load.
    path=[(-.047,z-.104),(-.079,z-.104),(-.103,z-.042),(-.261,z-.042),
          (-.298,z-.026),(-.298,z),(-.048,z)]
    ends=[[(x,y+s*width/2,h) for x,h in path] for s in (-1,1)]
    for i in range(len(path)):
        j=(i+1)%len(path)
        m.face([ends[0][i],ends[0][j],ends[1][j],ends[1][i]],p.rim if i!=4 else p.neon)
    for side in (-1,1):
        u=y+side*(width*.5-.096)
        m.tube((-.065,u,z-.217),(-.235,u,z-.037),.019,p.rim,6)
        m.tube((-.059,u,z-.178),(-.059,u,z+.045),.024,p.rim,6)


def collection(m,p,y,width,seed):
    # A repeating cast upright holds three continuous ranks of original
    # product. The relaxed pitch and three merchandise scales vary by bay.
    for j,z in enumerate((.884,1.613,2.373)):
        ribbon_shelf(m,y,z,width-.14,p)
        n=max(3,min(8,int((width-.223)/.416)))
        for i in range(n):
            v=y+(width-.33)*((i+.5)/n-.5)
            t=p.stock[(i+seed+j*2)%6]
            depth=min(.21,(width-.34)/n*.48)
            h=.256+.061*((2*i+j+seed)%4)
            # The article rests on the return. Micro kickstands carry
            # folded wings, engraved plaques and open bells.
            k=p.number
            if k in (2,3,4):
                m.tube((-.168,v,z),(-.168,v,z+.186),.018,p.rim,5)
                m.tube((-.168,v,z),(-.168,v,z+.028),.077,p.rim,7,.06)
            if k==1:
                pose(m,model(k,t),(-.171,v,z+h*.50),(.186,.226,h))
            elif k==2:
                pose(m,model(k,t),(-.171,v,z+.204),(.165,.252,.341),roll=8*sin(i))
            elif k==3:
                pose(m,model(k,t),(-.225,v,z+.214),(.28,.306,.39))
            elif k==4:
                pose(m,model(k,t),(-.169,v,z+.214),(.183,.233,.286))
            elif k==5:
                pose(m,model(k,t),(-.169,v,z+h*.47),(depth,.242,h))
            else:
                pose(m,model(k,t),(-.17,v,z+.475*h),(.23,.274,h))


def sample_panel(m,p,y,width,i):
    # Cross section of the craft beside the product. Some bays are clear
    # backgrounds for wider pieces, some are tall wall-mounted samples.
    if (i+p.number)%3==0:
        for side in (-1,1):
            u=y+side*width*.198
            col=p.stock[(i+side)%6]
            g=model(p.number,col,True)
            ys=min(width*.31,.929)
            pose(m,g,(-.182,u,1.715+side*.194),(.169,ys,1.209),roll=side*13)
        for j in range(3):
            u=y+width*.217*(j-1)
            plaque(m,-.097,u,.722,.149,.051,.029,.017,p.second)
    elif p.number==1:
        # Strung colour library. Each strand winds around a different
        # take-up peg, with the pin heads left proud of the yarn.
        for j in range(6):
            v=y+width*((j-2.5)*.132)
            h=1.12+.132*(1+sin(i+j*1.47))
            for z in (h,2.608):
                m.tube((-.076,v,z),(-.205,v,z),.063,'brassShade',8)
                m.tube((-.206,v,z),(-.23,v,z),.085,'brass',9,.067)
            col=p.stock[(j+i)%6]
            for s in (-1,1):
                cord=[(-.161,v+s*.067,h),(-.167,v-s*.074,2.608)]
                m.tube(*cord,.018,col,6)
            plaque(m,-.14,v,1.86,.169,.248,.042,.022,col)
    elif p.number==2:
        # Folded diamond kites, one sewn spine and three little tail bows.
        for j in range(3):
            u=y+(j-1)*width*.264
            z=2.214-.188*abs(j-1)
            left=(-.141,u-.104*width,z)
            right=(-.141,u+.104*width,z)
            top=(-.139,u,z+.429)
            root=(-.116,u,z-.586)
            centre=(-.279,u,z-.093)
            corners=[top,right,root,left,top]
            for k in range(4):
                m.face([centre,corners[k],corners[k+1]],p.stock[(i+j+k)%6])
            m.tube(root,top,.013,'brass',5)
            a=root
            for k in range(3):
                b=(-.155,u+.064*sin(k*.91+j),z-.714-.119*k)
                m.tube(a,b,.009,'bone',4)
                dx=.072
                for s in (-1,1):
                    triangle=[b,(-.168,b[1]+s*dx,b[2]+.034),(-.163,b[1]+s*dx,b[2]-.04)]
                    m.face(triangle if s>0 else triangle[::-1],p.second)
                a=b
    elif p.number==3:
        for j in range(4):
            for k in range(3):
                u=y+(j-1.5)*width*.208
                z=1.223+.556*k
                glyph='ABCDEFGHIJKLMNOPQRSTUVWXYZ'[(i*7+j+4*k)%26]
                plaque(m,-.123,u,z,min(.711,width*.186),.468,.068,.048,p.stock[(j+k)%4])
                plaque(m,-.166,u,z,min(.647,width*.162),.419,.031,.037,'press')
                ink(m,-.194,u,z,glyph,.322,.284,'halo')
    elif p.number==4:
        # A fan of seven graduated brass pipes. Split ends and the
        # horizontal suspension cord distinguish them from wall cladding.
        m.tube((-.102,y-width*.417,2.68),(-.102,y+width*.417,2.68),.026,p.rim,6)
        for j in range(7):
            v=y+(j-3)*width*.119
            z=1.061+.143*((j+i)%7)
            m.tube((-.112,v,2.674),(-.183,v,2.461),.014,'bone',4)
            m.tube((-.184,v,z),(-.184,v,2.466),.076,p.stock[j%6],9)
            for dz in (.019,.088):
                m.hoop((-.184,v,z+dz),.084,.069,.02,'bone',10)
            m.tube((-.185,v,z-.004),(-.185,v,z-.011),.058,'cove',8)
    elif p.number==6:
        # A star chart, with faceted colour swatches at the joins.
        pts=[]
        for j in range(7):
            v=y+(j-3)*width*.121
            z=1.94+.577*sin(i+j*1.822)
            pts.append((-.18,v,z))
            crystal(m,pts[-1],.089+.027*(j%2),p.stock[j%6],8)
        ribbon(m,pts,.009,p.rim,4)
        for k in range(13):
            v=y+width*.409*sin(i+2.36*k)
            z=1.937+.746*cos(k*2.511)
            m.tube((-.091,v,z),(-.1,v,z),.021,'halo',5)
    else:
        # Braided colour samples, hanging on individual hidden top hooks.
        m.tube((-.125,y-width*.406,2.682),(-.125,y+width*.406,2.682),.029,p.rim,7)
        for j in range(7):
            u=y+width*((j-3)*.108)
            h0=1.198+.232*cos(j*.669+i)
            rows=[(-.126-.094*sin(t*pi/7),u+.046*sin(j*.48+pi*t/7),
                   2.687-(2.687-h0)*t/7) for t in range(8)]
            a=[(x,v-width*.038,z) for x,v,z in rows]
            b=[(x,v+width*.038,z) for x,v,z in rows]
            silk(m,a,b,[p.stock[(i+j)%6]])
            m.tube(a[-1],b[-1],.016,p.rim,5)

def wall(m,p,half,which):
    # A four-layer reveal, kick and cove continue across all bays. y=0
    # faces the entrance on the rear wall. The side rails stop before glass.
    span=half*2
    m.box((-.021,0,1.97),(.039,span,3.817),p.field)
    for z,h,x,depth,c in ((.158,.159,-.061,.057,'rubber'),(.259,.036,-.093,.052,p.rim),
                          (3.548,.138,-.081,.079,p.rim),(3.681,.062,-.102,.073,p.neon),
                          (3.834,.152,-.132,.171,p.field)):
        m.box((x,0,z),(depth,span,h),c)
    if which==0:
        hero=3.232
        plaque(m,-.062,0,1.457,6.053,2.061,.036,.347,'cove')
        plaque(m,-.086,0,1.457,5.865,1.951,.024,.272,p.field)
        frieze(m,p)
        ink(m,-.107,0,3.041,p.name,5.753,.549,'halo')
    elif which==1:
        hero=2.436
        ink(m,-.059,0,2.971,p.heading,4.369,.413,'halo')
        for j in range(6):
            y=(j-2.5)*.698
            z=1.557+.293*sin(j*1.256)
            plaque(m,-.089,y,z,.602,1.116,.063,.243,'cove')
            pose(m,model(p.number,p.stock[j],True),(-.21,y,z),(.148,.43,.744),roll=9*cos(j))
            ink(m,-.131,y,.509,'0'+str(j+1),.269,.143,p.second)
    else:
        hero=2.019
        ink(m,-.063,0,3.044,p.product,3.748,.322,p.second)
        collection(m,p,0,3.63,p.number)
    # Product bays stop shy of both the entrance and neighbouring corners.
    run=half-hero
    n=max(1,int(run/2.81))
    pitch=run/n
    for sign in (-1,1):
        for i in range(n):
            u=sign*(hero+pitch*(i+.5))
            width=pitch-.196
            tone=p.stock[(i*3+which+sign)%6]
            plaque(m,-.053,u,1.865,width,3.039,.022,.109,'cove')
            plaque(m,-.076,u,1.82,width-.125,2.764,.021,.071,p.field)
            kind=(i+which+p.number+(sign>0))%3
            # Avoid a wall of identical stock. Give each run alternating
            # negative space and product ranks with an illuminated header.
            if kind==0:
                collection(m,p,u,width-.09,i+which)
            else:
                sample_panel(m,p,u,width,i+which+int(sign>0)*3)
            for edge in (-1,1):
                v=u+edge*(pitch*.5-.027)
                m.tube((-.103,v,.276),(-.103,v,3.488),.028,p.rim,7)
            m.box((-.165,u,3.195),(.184,width-.061,.066),p.rim)
            m.box((-.202,u,3.147),(.127,width-.09,.037),'daylamp')
            if (i+which)%2==0:
                ink(m,-.125,u,3.328,('STARLING',p.owner,p.heading)[which],
                    width-.259,.146,p.second)
            else:
                plaque(m,-.118,u,3.337,width*.68,.032,.024,.01,tone)
            if kind==1:
                # Slim hanging gardens cast down over the edge of a planter.
                ribbon_shelf(m,u,.463,width*.807,p)
                for j in (-1,0,1):
                    v=u+j*width*.24
                    m.tube((-.158,v,.461),(-.158,v,.633),.078,'ceramic',10,.102)
                    foliage(m,(-.158,v,.623),.217,3*i+j,trails=True)


def counter(m,p,d,w):
    # The POS display at +530 mm on the marble top and its sight line are
    # left entirely clear. The original return on -X remains visible.
    x,y=.43*d,-.36*w
    plaque(m,x-.551,y,.555,3.651,.309,.024,.106,p.field)
    ink(m,x-.571,y,.559,p.name,3.152,.197,'halo')
    for j in range(5):
        v=y-1.894+j*.333
        col=p.stock[(j+1)%6]
        m.tube((x,v,TOP),(x,v,TOP+.033),.144,p.rim,12,.134)
        k=.246 if j!=2 else .317
        z=TOP+.033+k*(.50,.164,.233,.454,.47,.475)[p.number-1]
        pose(m,model(p.number,col,True),(x,v,z),k)
    # A small tent sign and plant at the end of the counter.
    plaque(m,x,y+1.229,TOP+.14,.507,.274,.061,.026,p.field)
    ink(m,x-.04,y+1.229,TOP+.14,p.owner,.428,.119,p.second)
    m.tube((x,y+1.821,TOP),(x,y+1.821,TOP+.233),.142,'ceramic',12,.191)
    foliage(m,(x,y+1.821,TOP+.216),.485,p.number)
    # Narrow stitched throws wrap the existing sofa cushion. No additional
    # chair, collision surface, wall, lamp actor or walk-blocking proxy.
    x,y=-.36*d,.61*w
    for sign in (-1,1):
        u=y+sign*1.07
        path=[(x-.412,.239),(x-.412,.494),(x-.389,.53),(x+.181,.53),
              (x+.239,.577),(x+.239,1.002),(x+.294,1.043),(x+.419,1.043),(x+.429,.708)]
        for j in (-1,0,1):
            a=u+(-.268,-.229,.229)[j+1]
            b=u+(-.229,.229,.268)[j+1]
            silk(m,[(q,a,z) for q,z in path],[(q,b,z) for q,z in path],
                 [p.stock[(p.number+1)%6] if j==0 else p.rim])


def room(b):
    p=MAKERS[b['id']]
    d,w=b['depth']*.5,b['width']*.5
    if b['variant']%4 or min(d,w)<9.6:
        raise ValueError('Expected the P02 terminal and bench '+b['id'])
    m=Mesh()
    floor_inlay(m,p,d,w)
    # Side bays face inward. Stop at least 1.6 m back from the shop front.
    for which,half,at,yaw in ((0,w-.616,(d-.262,0,0),0.),
                             (1,d-1.151,(.504,w-.239,0),90.),
                             (2,d-1.151,(.504,-w+.239,0),-90.)):
        local=Mesh()
        wall(local,p,half,which)
        m.paste(local,at,yaw)
    counter(m,p,d,w)
    canopy(m,p,d,w)
    return m

