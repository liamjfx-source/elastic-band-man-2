"""Tinworks portable pair. Original components in metres, facing +X."""
from math import cos, sin, radians, tau


def disk(m,x,y,z,r,paint,h=.004,sides=28):
    m.tube((x,y,z),(x+h,y,z),r,paint,sides)


def shell(f):
    m=f.Mesh()
    # Feet, rounded base and flanged shoulders around a covered drawer.
    for a in (-1,1):
        for b in (-1,1):
            m.tube((a*.116,b*.184,0),(a*.116,b*.184,.016),.018,'carbon',12,.021)
    m.slab((-.006,0,.026),(.321,.466,.021),.038,'navy')
    m.slab((-.087,0,.186),(.132,.436,.316),.028,'ocean')
    for s in (-1,1):
        m.slab((.041,.2*s,.076),(.194,.05,.094),.018,'alloy')
        m.slab((-.003,.111*s,.219),(.255,.217,.226),.027,'lagoon' if s>0 else 'bronze')
        # Side louvers and two straps over each sealed cartridge.
        for i in range(7):
            m.box((-.026,.22*s,.154+i*.019),(.137,.004,.007),'joint')
        for x in (-.099,.073):
            m.slab((x,.112*s,.336),(.026,.218,.015),.008,'graphite')
            m.box((x,.222*s,.222),(.026,.006,.22),'graphite')
            m.box((x,.226*s,.291),(.018,.008,.012),'rim')
        # Different tops allow identification by silhouette.
        if s>0:
            m.slab((-.02,.111,.344),(.116,.154,.026),.021,'lake')
            m.slab((-.02,.111,.357),(.094,.137,.012),.014,'ceramic')
            m.slab((-.02,.111,.365),(.024,.107,.005),.009,'tint')
            for i in range(3):
                m.box((.016,.087+.024*i,.364),(.012,.009,.004),'ice')
        else:
            m.tube((-.01,-.111,.329),(-.01,-.111,.355),.066,'graphite',28,.059)
            m.hoop((-.01,-.111,.356),.061,.044,.011,'gold')
            m.tube((-.01,-.111,.355),(-.01,-.111,.361),.041,'slate',24)
            for i in range(5):
                m.box((-.01,-.111+(i-2)*.012,.362),(.055,.006,.004),'carbon')
    m.slab((-.097,0,.351),(.044,.2,.027),.01,'ocean')
    for y in (-.045,.045):
        m.box((-.098,y,.364),(.021,.014,.043),'graphite')
    m.slab((-.098,0,.385),(.027,.106,.018),.012,'copper')
    # Gauge in a silver bezel, with eleven readable calibrations.
    for x,r,col in [(.121,.049,'graphite'),(.125,.046,'alloy'),(.128,.041,'ivory')]:
        disk(m,x,-.106,.2725,r,col)
    for i in range(11):
        a=radians(-65+13*i)
        m.tube((.1324,-.106+.031*sin(a),.2725+.031*cos(a)),
               (.1324,-.106+.038*sin(a),.2725+.038*cos(a)),.0014,
               'swift' if i>8 else 'navy',7)
    # Backlit panel behind a protective grille.
    m.box((.125,-.106,.165),(.009,.151,.086),'carbon')
    m.box((.13,-.106,.165),(.004,.136,.071),'charbrick')
    for i in range(7):
        m.box((.137,-.169+i*.021,.165),(.006,.006,.076),'graphite')
    for s in (-1,1):
        m.box((.137,-.106,.165+s*.039),(.007,.152,.009),'copper')
    for x,r,col in [(.122,.083,'navy'),(.126,.079,'alloy'),(.13,.07,'tint')]:
        disk(m,x,.1065,.195,r,col)
    for i in range(8):
        a=i*tau/8
        disk(m,.131,.1065+.074*cos(a),.195+.074*sin(a),.0034,'graphite',.003,6)
    # Replaceable filters with contrasting catches.
    for i in range(3):
        m.box((.126,.065+.042*i,.298),(.012,.034,.033),'canopy')
        m.box((.132,.065+.042*i,.298),(.005,.019,.008),'ice' if i==1 else 'rim')
    m.slab((.128,0,.218),(.026,.03,.227),.011,'joint')
    disk(m,.14,0,.287,.011,'carbon')
    disk(m,.14,0,.144,.008,'gold')
    return m


def drum(f):
    m=f.Mesh()
    disk(m,.003,0,0,.066,'lake',.004)
    for i in range(5):
        a=i*tau/5
        p=(.009,.015*cos(a),.015*sin(a))
        q=(.009,.055*cos(a+.38),.055*sin(a+.38))
        m.tube(p,q,.011,'ice' if i==1 else 'glass',9,.006)
        disk(m,.008,q[1],q[2],.006,'mint' if i==1 else 'ceramic',.004,10)
    disk(m,.009,0,0,.018,'navy',.009,12)
    disk(m,.017,0,0,.009,'gold',.004,6)
    return m


def tray(f):
    m=f.Mesh()
    m.slab((0,0,-.006),(.143,.35,.013),.014,'slate')
    m.slab((.064,0,.003),(.017,.351,.043),.006,'ceramic')
    m.box((.074,0,.005),(.008,.119,.012),'bronze')
    for s in (-1,1):
        m.box((-.003,.168*s,.006),(.115,.011,.028),'rim')
        m.slab((.012,.083*s,.004),(.08,.121,.009),.013,'graphite')
    return m


def make(f):
    needle=f.Mesh()
    needle.tube((.003,0,-.009),(.003,0,.032),.0036,'red',8,.0012)
    disk(needle,.001,0,0,.006,'navy',.007,12)
    hot=f.Mesh()
    hot.box((.133,-.106,.165),(.002,.136,.071),'swift')
    for i in range(3):
        hot.box((.134,-.106,.144+.021*i),(.002,.132,.009),'sun')
    ready=f.Mesh()
    disk(ready,.144,0,.287,.009,'mint',.003,16)
    return dict(Tinworks=shell(f),Drum=drum(f),Needle=needle,Tray=tray(f),Ember=hot,Ready=ready)

