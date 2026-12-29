"""Twelve public institutions with useable foyers, perimeter routes and roofs."""
from math import cos,sin,pi,tau,degrees,radians
from forms import Parts,Mesh,circle,rounded,ring,crest
from fixtures import place,travel,bench,fixture,terminal,pod,shelf
from depths import COMPLEXES,ROOFS,at
from dungeons import bed,industrial

# Masonry, shop trim, public sign and tower wall finish.
PALETTES={
 'market':('brick','green','lamp','green'),
 'trams':('brick','iron','lamp','lead'),
 'baths':('cream','verdigris','lamp','petrol'),
 'ward':('bone','tile','office','frost'),
 'glass':('buff','green','office','tile'),
 'docks':('rust','iron','lamp','slate'),
 'clock':('stone','brass','lamp','buff'),
 'court':('cream','bronze','lamp','stone'),
 'press':('brick','dried','lamp','sky'),
 'water':('ashlar','petrol','office','marine'),
 'caldera':('iron','rust','amber','zinc'),
 'tower':('soot','red','alarm','black'),
}

def hall_width(h):return 82.4 if h['id']=='tower' else 42.8

def concourse(h):
    key=h['id']
    face,trim,bulb,skin=PALETTES[key]
    q=Parts()
    s,d,g=q['Structure'],q['Detail'],q['Glass']
    w=hall_width(h)/2
    # Ground floor at +0.12. Footpaths and recessed threshold are continuous.
    s.box((0,0,-.042),(38.,2*w,.324),'ashlar' if key=='tower' else 'stone')
    s.box((0,0,7.49),(38.41,2*w+.32,.52),trim)
    for side in (-1,1):
        s.box((0,side*(w-.176),3.68),(38,.352,7.12),face)
        # Keep a door to the rear yard and hidden descent. This is not a
        # teleporter in a sealed room. Both sides are reachable on foot.
        s.box((18.8,side*(w+2.5)/2,3.675),(.4,w-2.5,7.11),face)
        s.box((-18.81,side*(w+3.1)/2,.477),(.385,w-3.1,.714),face)
        g.box((-18.807,side*(w+3.1)/2,2.862),(.088,w-3.1,4.07),'glass')
        s.box((-18.802,side*(w+3.1)/2,6.05),(.396,w-3.1,2.32),face)
        count=9 if key=='tower' else 5
        for i in range(count+1):
            y=side*(3.17+(w-3.37)*i/count)
            s.box((-19.055,y,3.672),(.74,.534,7.109),face)
            d.box((-19.446,y,2.55),(.086,.281,4.848),trim)
            d.box((-19.283,y,.428),(1.02,.87,.62),face)
            d.box((-19.33,y,6.62),(1.246,.809,.214),face)
        d.box((-19.12,side*(w+3.1)/2,4.107),(.33,w-3.1,.13),trim)
    s.box((18.8,0,5.66),(.4,5.,3.138),face)
    s.box((-18.86,0,6.076),(.396,6.21,2.28),face)
    d.box((-19.64,0,5.851),(.32,18.3,1.38),trim)
    s.box((-20.36,0,4.96),(3.38,18.82,.223),'rail')
    for side in (-1,1):
        for x in (-20.84,-19.65):
            fixture(d,x,side*4.928,4.84,6.46,'lamp',90)
        d.box((-18.961,side*2.822,2.417),(.119,.12,4.59),bulb)
    d.box((18.489,0,3.96),(.18,3.526,.078),'exit')
    for x in (-13.,0.,13.):
        for y in (-9.,0.,9.):fixture(d,x,y,7.219,4.62,'office' if key not in ('market','court') else 'lamp')
    # A flat, open route through the centre, civic directory on the right.
    furn=Parts()
    terminal(furn,-8.75,9,'security')
    if key in ROOFS:travel(furn,11,-12)
    if key in COMPLEXES:travel(furn,11,12)
    if key=='tower':
        for sign in (-1,1):
            for x in [-13,-4,4,13]:
                s.box((x,sign*24.,3.68),(1.12,.918,7.12),'iron')
                d.box((x-.573,sign*24.,3.512),(.056,.34,5.89),'alarm')
                fixture(d,x,sign*31.,7.219,5.23,'office')
            for y in (29.,36.):
                for x in (-10.,0.,10.):
                    terminal(furn,x,sign*y,'security',4.148)
        crest(d,18.531,-8,4.712,1.76)
    use=furn['Structure']
    detail=furn['Detail']
    if key=='market':
        for side in (-1,1):
            for x in (-11.,-3.,5.):
                y=side*16.44
                use.box((x,y,.49),(2.796,3.44,.98),'oak')
                for j in range(7):
                    detail.box((x,y-1.5+j*.5,2.65),(3.34,.5,.1),'dried' if j%2 else 'cream')
                for sign in (-1,1):
                    detail.tube((x+.95,y+sign*1.56,.97),(x+.95,y+sign*1.56,2.65),.046,'iron',7)
                for j in range(6):
                    detail.slab((x-.51+.974*(j%2),y-.966+.965*(j//2),1.156),(.864,.788,.352),.08,
                                ('leaf','red','sage','gold','fern','rust')[j],2)
    elif key=='trams':
        for x in (-14.,-9.,-4.,1.,6.):
            bench(use,x,-12.,0,4.06,'dried')
            detail.box((x,-18.,2.64),(.252,3.97,1.775),'navy')
            use.tube((x,-18.,0),(x,-18.,1.84),.128,'iron',8)
            for k in range(5):detail.box((x-.14,-18.,2.12+.265*k),(.04,3.45,.058),'amber')
        for y in (-6.,-3.9,3.9,6.):use.slab((4,y,.555),(2.32,.48,1.11),.174,'lead')
    elif key in ('ward','glass'):
        for x in (-12.,-5.,2.,9.):
            if key=='ward':
                bed(furn,x,-16.)
                terminal(furn,x,-7.,'ward',3.49)
            else:
                pod(furn,x,-15.5,5.96,False)
                for j in range(5):
                    theta=j*tau/5
                    detail.tube((x,-15.5,.7),(x+.62*cos(theta),-15.5+.62*sin(theta),2.08+j*.56),
                                .088,'sage',8,.044)
        for y in (7.,14.):terminal(furn,0,y,'ward')
    elif key in ('court','press'):
        for x in (-12.,-6.,0.,6.,12.):
            shelf(furn,x,-16.,5.12)
            if x!=12.:terminal(furn,x,-7.,'office',3.24)
        for x in (-6.,0.,6.):bench(use,x,14.,0,4.9,'walnut')
    elif key in ('docks','caldera','water','baths'):
        for x in (-12.,-4.,4.):industrial(furn,x,-16.,'works' if key=='docks' else 'water')
        for y in (6.,14.):terminal(furn,0,y,'ward')
        if key=='baths':
            use.box((-.16,-7.,.285),(15.36,5.88,.57),'tile')
            detail.box((-.16,-7.,.579),(14.88,5.4,.034),'water')
            for y in (-9.,-7.,-5.):detail.box((-.16,y,.606),(14.76,.099,.037),'office')
    else:
        for j in (-1,1):
            for x in (-12.,-6.,0.,6.):bench(use,x,j*16.,0,5.4,'green')
            terminal(furn,2.,j*8.,'security',4.45)
    place(q,furn,(0,0,.12))
    if key in COMPLEXES:
        travel(q,22,-6,'grate',90)
        # Back passage between the boilers and the wall stays 3.6 m clear.
        for y in (-15.,-10.,2.,8.,14.):
            s.box((23.,y,1.188),(1.722,2.716,2.49),'joint')
            for j in range(8):d.box((22.128,y,.51+j*.188),(.034,2.61,.088),'iron')
    return q

def dial(parts):
    d=parts['Detail']
    # Clock hands are separate moving meshes, positioned from the same local
    # bearing and time service in the runtime.
    z=96.
    for x,r,t,col in [(-17.045,8.3,.46,'ashlar'),(-17.48,7.47,.276,'brass'),
                     (-17.75,6.922,.166,'lamp')]:
        d.tube((x,0,z),(x-t,0,z),r,col,60)
    for i in range(60):
        a=tau*i/60
        def p(r):return (-17.96,r*cos(a),z+r*sin(a))
        d.tube(p(6.63),p(5.67 if i%5==0 else 6.28),.134 if i%5==0 else .062,'iron',6)
    d.tube((-17.99,0,z),(-18.35,0,z),.42,'brass',14)

def arena(parts,key,axis,z):
    s,d=parts['Landing'],parts['Detail']
    x,y=axis
    s.box((x,y,z-.422),(35.21,35.21,.844),'iron')
    # Narrow low parapet with an open sightline to neighbouring roof targets.
    for a in (0,90,180,270):
        p=Mesh()
        p.box((17.36,0,.251),(.362,34.88,.5),'lead')
        for k in range(-5,6):
            p.box((17.36,k*3.265,.755),(.127,.131,.66),'steel')
            p.box((17.16,k*3.265,.374),(.047,1.404,.099),'amber')
        p.box((17.36,0,1.086),(.187,34.856,.119),'zinc')
        s.paste(p,(x,y,z),a)
    for sign in (-1,1):
        d.box((x,y+sign*12.33,z+.011),(25.054,.139,.016),'gold')
        d.box((x+sign*12.338,y,z+.011),(.139,24.8,.016),'gold')
        for j in range(-14,15):
            if (sign<0 and j in (4,5,6,7,8)):continue
            d.box((x+sign*15.4,y+j,z+.015),(.72,.268,.022),'paint',29.)
    carrier=Parts()
    travel(carrier,-13.4,6,'lift',180)
    place(parts,carrier,(x,y,z))
    if key=='clock':dial(parts)
    if key in ('press','clock','caldera'):
        # Beacon and antennae outside the encounter's 11.5 m leash.
        for side in (-1,1):
            u,v=x+14.87,y+side*14.68
            s.tube((u,v,z),(u,v,z+1.047),.876,'slate',8)
            d.tube((u,v,z+1.),(u,v,z+9.53),.184,'steel',8,.069)
            for k in range(4):
                d.box((u,v,z+4.67+k*1.146),(.122,4.4-.74*k,.124),'alloy')
            d.tube((u,v,z+9.53),(u,v,z+9.97),.134,'alarm',9)
    if key=='water':
        for side in (-1,1):
            for j in range(3):
                v=y+13.98*side;u=x+3.5*j
                s.tube((u,v,z),(u,v,z+2.822),.782,'bronze',12)
                for k in range(8):d.hoop((u,v,z+.45+k*.29),.845,.736,.125,'plasma',20)

def tower(parts,key,y,z,twin=False):
    face,trim,bulb,skin=PALETTES[key]
    m,d=parts['Structure'],parts['Detail']
    # Split shell at the occupied bridge, so neither glazed ends nor an
    # invisible facade can bisect the walking corridor.
    raw=rounded(34.,34.,.75 if key!='water' else 4.5,4)
    for low,high in ([(7.75,157.52),(164.64,z-.81)] if twin else [(7.75,z-.81)]):
        parts['Facade'].band(ring(raw,low,0,y),ring(raw,high,0,y),skin,panels=True)
        for side in (-1,1):
            for i in range(-4,5):
                col='iron' if twin else face
                d.box((side*17.045,y+i*3.253,(low+high)/2),(.497,.529,high-low),col)
                d.box((i*3.253,y+side*17.045,(low+high)/2),(.529,.497,high-low),col)
        for k in range(1,int((high-low)/17.)):
            h=low+k*17.
            d.box((0,y,h),(34.41,34.41,.412),trim if not twin else 'lead')
    if twin:
        crest(d,-17.63,y,z-32.,9.78)
        for side in (-1,1):
            d.box((-17.366,y+side*13.043,z*.5),(.095,.178,z-16.7),'alarm')
        # Solid end rooms with openings into a shared suspended gallery.
        for i in (-1,1):
            m.box((i*16.84,y,161.19),(.312,34.,7.404),'iron')
        sign=1 if y>0 else -1
        m.box((0,y+sign*16.846,161.19),(33.45,.308,7.404),'iron')
        for s in (-1,1):
            m.box((s*10.98,y-sign*16.846,161.19),(11.59,.308,7.404),'iron')
        for i in (-1,1):
            for j in (-1,1):fixture(d,i*9.,y+j*8.,164.32,5.,'office')

def bridge(parts):
    m,g,d=parts['Structure'],parts['Glass'],parts['Detail']
    for level in (157.76,164.50):
        for y in (-23.,23.):m.box((0,y,level),(34.,34.,.48),'iron')
        m.box((0,0,level),(10.34,12.,.48),'iron')
    for side in (-1,1):
        g.box((side*5.,0,161.1),(.123,12.,6.2),'glass')
        d.box((side*5.09,0,158.43),(.236,12.,.172),'alarm')
        d.box((side*5.09,0,163.88),(.236,12.,.172),'alarm')
        for k in range(4):
            d.tube((side*5.018,-6.+k*3.,158.17 if k%2 else 164.12),
                   (side*5.018,-3.+k*3.,164.12 if k%2 else 158.17),.11,'joint',8)
        a=Parts()
        travel(a,0,25*side,'lift',90*side)
        place(parts,a,(0,0,158))
    panel=Parts()
    terminal(panel,4.12,0,'security')
    place(parts,panel,(0,0,158))
    for y in (-4.3,0,4.3):fixture(d,0,y,164.26,5.1,'alarm')

def civic_roof(parts,key):
    face,trim,bulb,skin=PALETTES[key]
    m,d=parts['Structure'],parts['Detail']
    if key in ('market','trams','glass','baths'):
        # Curved shed roof and exposed arches across the street entrance.
        p=[(20.*cos(pi*i/18),7.75+8.65*sin(pi*i/18)) for i in range(19)]
        for x in (-18.92,18.92):
            seq=[(x,y,z) for y,z in p]
            parts['Glass'].face(seq if x>0 else seq[::-1],'glass')
        for k in range(18):
            y,z=p[k];v,w=p[k+1]
            m.face([(-18.92,y,z),(-18.92,v,w),(18.92,v,w),(18.92,y,z)],'zinc' if k%4 else trim)
            for j in range(9):
                x=-19.+j*4.75
                d.tube((x,y,z),(x,v,w),.121,trim,6)
        if key=='trams':crest(d,-19.284,0,11.6,2.948)
    elif key=='court':
        for side in (-1,1):
            for i in range(4):
                y=side*(5.32+i*4.671)
                m.tube((-22.48,y,.02),(-22.48,y,8.29),.713,'cream',16,.543)
                d.tube((-22.48,y,7.72),(-22.48,y,8.21),.934,'stone',14)
        m.box((-20.97,0,8.568),(6.26,41.912,.717),'cream')
        p=[(-20.89,8.826),(20.89,8.826),(0,15.56)]
        m.loft([[(-x,y,z) for y,z in p] for x in (24.,18.)],'stone')
        crest(d,-24.085,0,11.07,1.65)
    else:
        q=rounded(35.8,37.,.541,2)
        z=26.4 if key=='ward' else 13.67
        parts['Facade'].band(ring(q,7.75),ring(q,z),skin,panels=True)
        m.box((0,0,z+.25),(36.4,37.45,.53),face)
        for j in (-1,1):
            m.tube((7.,j*12.,z+.412),(7.,j*12.,z+14.),
                   1.876,trim,16,1.433)
            for k in range(4):d.hoop((7.,j*12.,z+10.+1.1*k),1.679,1.39,.482,'red',16)
        crest(d,-18.142,0,z-3.26,2.48)

def landmark(h):
    q=concourse(h)
    key=h['id']
    if key in ROOFS:
        axis=ROOFS[key][3]
        z=h['roof']
        tower(q,key,axis[1],z,key=='tower')
        if key=='tower':
            tower(q,key,23,277,True)
            bridge(q)
            q['Structure'].box((0,23,276.55),(35.,35.,.9),'iron')
            for j in range(-3,4):
                ht=9.+(j%3)*5
                q['Detail'].tube((9.,23+j*4,277.),(9.,23+j*4,277.+ht),.275,'iron',7,.086)
                q['Detail'].tube((9.,23+j*4,277.+ht),(9.,23+j*4,277.+ht+.45),.204,'alarm',7)
        arena(q,key,axis,z)
    else:civic_roof(q,key)
    return q

def public_rooms(data,lights,labels):
    for h in data['hubs']:
        k=h['id']
        a=h['yaw']
        p=Parts()
        origin=at(h)
        place(p,landmark(h),origin,a)
        labels.append([h['name'].upper(),at(h,-19.816,0,5.82),a+180,.624])
        for dx in (-13.,0.,13.):
            for dy in (-9.,9.):
                lights.append([k,at(h,dx,dy,6.82),3950 if k in ('glass','ward') else 3200,3380,1190])
        if k in COMPLEXES:labels.append(['LOWER LEVEL',at(h,10.05,12,3.66),a+180,.212])
        if k in ROOFS:
            labels.append(['ROOF' if k!='tower' else 'SKYBRIDGE',at(h,10.05,-12,3.66),a+180,.24])
            lights.append([k+'_roof',at(h,-13.88,ROOFS[k][3][1]+6,h['roof']+2.679),3600,1154,570])
        if k=='tower':
            for y in (-23.,0.,23.):lights.append(['bridge',at(h,0,y,163.8),3000,3400,1120])
        yield 'Civic_'+k,origin,p
