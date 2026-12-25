"""Local metres. A luminous supply column keeps the original structural base."""
from math import sin, cos, tau
from forms import Parts
from finish import WARDS, ribbon


def loop(m, x, y, z, rx, rz, radius, colour, tilt=0, n=18):
    pts=[]
    for j in range(n):
        a=tau*j/n
        dy,dz=rx*cos(a),rz*sin(a)
        pts.append((x,y+dy*cos(tilt)-dz*sin(tilt),z+dy*sin(tilt)+dz*cos(tilt)))
    ribbon(m,pts+[pts[0]],radius,colour,6)


def cabinet(kit, ward, reduced):
    # The 700 mm pedestal and its cap in avenues.furniture have already
    # been made. No new collision goes on the walking strip.
    m=kit['Detail']
    primary,contrast=WARDS[ward][2:4]
    m.slab((-.357,0,.569),(.021,1.395,.793),.008,'ink',2)
    m.slab((-.371,0,.579),(.018,1.341,.733),.007,'petrol',2)
    for side in (-1,1):
        y=side*.641
        m.box((-.386,y,.581),(.018,.018,.659),primary)
        for j in range(4):
            z=.361+j*.137
            m.box((-.388,side*.572,z),(.019,.06,.086),primary if j!=2 else contrast)
        m.tube((-.315,side*.753,.135),(.315,side*.753,.135),.026,primary,6)
    m.slab((-.382,0,.559),(.025,.574,.184),.011,'ink',2)
    m.slab((-.405,0,.466),(.074,.601,.047),.025,'titanium',3)
    m.box((-.431,0,.469),(.019,.535,.021),'daylamp')
    # The joined elastic loops are legible without colour.
    for j in (-1,1):
        loop(m,-.389+.012*j,.098*j,.816,.159,.072,.021,
             'snow' if j==1 else primary,.31*j,12 if reduced else 22)
    if not reduced:
        for j in range(19):
            y=(j-9)*.047
            length=.032+.066*(.5+.5*sin(j*.81))
            m.box((-.386,y,.335),(.021,.026,length),primary if abs(j-9)>4 else contrast)
        for j in (-1,1):
            y=j*.739
            pts=[(-.245,y,.348),(-.095,y,.348),(.095,y,.656),(.245,y,.656)]
            ribbon(m,pts,.012,contrast)
            for x,z in ((-.245,.348),(.245,.656)):
                m.tube((x,y,z),(x,y+j*.033,z),.047,primary,8)
    # Three projected tracks with planets at different azimuths. Above
    # these the one live compass points at the current address.
    for j in range(3):
        z=1.173+j*.157
        radius=.331-.045*j
        a=(j+.1)*tau/3
        m.hoop((0,0,z),radius+.018,radius-.018,.019,
               contrast if j==1 else primary,18 if reduced else 32)
        x,y=(radius*cos(a),radius*sin(a))
        m.tube((x,y,z-.025),(x,y,z+.027),.047,'snow',7,.035)
    m.tube((0,0,1.088),(0,0,1.395),.087,'reef',8,.019)


def instruments():
    # Two prototypes in an otherwise ordinary Detail material. No prototype
    # is instantiated at map origin. Runtime owns one pair for the whole city.
    needle,packet=Parts(),Parts()
    m=needle['Detail']
    m.hoop((0,0,-.053),.31,.293,.014,'aqua',32)
    m.tube((-.264,0,0),(.279,0,0),.041,'snow',8)
    m.tube((-.279,0,0),(-.128,0,0),.06,'skybeam',7,.03)
    for s in (-1,1):
        m.tube((.03,.167*s,0),(.307,0,0),.061,'honey',8,.038)
        m.tube((-.11,.125*s,0),(.113,0,0),.022,'jade',6)
    m=packet['Detail']
    m.slab((0,0,0),(.168,.244,.125),.031,'porcelain',3)
    for y in (-.054,.054):
        m.slab((0,y,0),(.176,.029,.133),.012,'lagoon',2)
    m.hoop((0,0,.079),.057,.031,.028,'jade',18)
    return [('PulseBearing',needle),('PulseBundle',packet)]

