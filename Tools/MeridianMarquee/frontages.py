"""Surveyed exterior only. Building coordinates, X positive into the shop."""
from math import ceil, cos, sin, hypot, atan2, degrees, radians
from prism import Art, Panel, arc
from festival import STUDIOS, BOUTIQUE, campaign, blade
from finish import WARDS
from plan import offset


INK={s.name:s for s in STUDIOS}
INK.update(BOUTIQUE)
LIGHT={'honey':'gold','aqua':'neon','jade':'mint','lilac':'violet',
       'skybeam':'laser','ember':'salmon','blossom':'pink'}


def tone(ward):
    return LIGHT[WARDS[ward][2]]


def compass(p,x,z,angle,accent):
    # Arrow is a bearing on a heads-up plan. Its up axis points into
    # the shop as seen from the pavement, not towards geographic north.
    p.disc(x,z,.879,'back',.04,24,depth=.14)
    p.disc(x,z,.792,'black',.062,24)
    p.line(arc(x,z,.762,.762,-51,217,17),.06,accent,.093,3)
    p.line(arc(x,z,.762,.762,229,293,6),.06,'white',.094)
    def pt(right,forward):
        return (x+right*cos(angle)+forward*sin(angle),
                z-right*sin(angle)+forward*cos(angle))
    p.face([pt(-.42,-.36),pt(0,.593),pt(0,-.196)],'white',.114)
    p.face([pt(0,-.196),pt(0,.593),pt(.42,-.36)],accent,.114)
    p.disc(*pt(0,-.439),.087,accent,.123,9)


def address(road,ward_name,b,width,goal,tone_colour):
    """A prism street medallion or a split destination blade and range."""
    m=Art()
    k=min(.97,width/7.75)
    p=Panel(m,(0,0,0),k)
    a=tone_colour
    if goal:
        a=goal['colour']
        p.solid([(-3.24,-.76),(3.02,-.76),(3.77,-.14),(3.46,.69),
                 (2.92,.877),(-2.34,.877),(-3.24,.34)],'mid',.0,.17,'foil',1)
        compass(p,-2.83,.03,radians(goal['bearing']),a)
        p.box(.642,-.495,4.99,.717,'black',.056,.09,.097)
        p.text(.602,.451,4.62,.574,goal['name'],'white',.08,2,.05,.04,9.97,.68)
        p.text(-.12,-.493,3.24,.363,goal['legend'],a,.094,1,condense=.74)
        p.text(2.27,-.493,1.29,.343,str(goal['metres'])+' M','white',.114,
               1,condense=.72)
        p.line([(3.18,.539),(3.428,-.066),(3.242,-.235)],.067,a,.115,3)
        # Short street tab stays on the parent front and uses the native
        # address inscription beneath. The bearing never replaces a name.
        p.line([(-1.91,.035),(2.546,.035),(2.88,.16)],.056,a,.078,3)
    else:
        style=int(b['id'][1:])%3
        if style==0:
            p.box(0,.09,7.45,1.436,'marine',.0,.7,.169,'foil',1)
        elif style==1:
            p.solid([(-3.74,-.58),(3.13,-.58),(3.766,.692),(-3.1,.692)],
                    'mid',.0,.17,'side',1)
        else:
            p.solid([(-3.67,-.14),(-3.14,-.64),(3.615,-.64),(3.615,.73),
                     (-3.06,.73),(-3.67,.167)],'black',.0,.17,'foil',1)
        p.box(.52,-.579,4.85,.591,'ink',.042,.186,.087,'side')
        p.text(.23,.205,5.275,.632,road,'white',.097,2,depth=.048,condense=.7)
        p.text(.54,-.582,4.24,.385,ward_name,a,.114,1,condense=.791)
        p.line([(-1.98,-.623),(-2.76,-.623),(-3.34,.04)],.087,a,.067,3)
        p.disc(-2.807,.065,.427,'case',.079,8,depth=.078)
        p.star(-2.807,.065,.393,a,.112)
        p.line([(-2.32,.681),(1.23,.681)],.063,a,.058,3)
    return m


def route(b,key,targets,hubs):
    at=offset(b['door'],b['yaw'],-3.75)
    x,y=targets[key]
    theta=radians(b['yaw'])
    dx,dy=x-at[0],y-at[1]
    heading=degrees(atan2(dy*cos(theta)-dx*sin(theta),dx*cos(theta)+dy*sin(theta)))
    if key in BOUTIQUE:
        shop=BOUTIQUE[key]
        name,colour,legend=shop.name,shop.light,'MAKER  '+key
    elif key in hubs:
        name,colour,legend=hubs[key]['name'],'neon','TRANSIT'
    else:
        name,colour,legend={'plaza':('Pearl Plaza','gold','EXCHANGE'),
                            'tower':('Clock Garden','mint','TOWER WALK'),
                            'forum':('Aurora Forum','violet','PLAZA')}[key]
    return dict(id=key,name=name,metres=round(hypot(dx,dy)),bearing=round(heading,3),
                colour=colour,legend=legend,observer=list(at),towards=[x,y])


def ceiling(b):
    """Underside of the first P02 upper break, with shadow clearance."""
    h=b['height']
    if b['style'] in ('gable','sawtooth'):return h-.45
    planted=b['style'] in ('terrace','conservatory') or b['ward'] in ('water','canopy','bay')
    shoulder=h-(min(15.,h*.119) if b['style']=='spire' else 0.)
    tiers=max(1,min(7,ceil((shoulder-4.18)/(12 if planted else 21))))
    return 4.18+(shoulder-4.18)/tiers-.52


def build(b,row,targets,hubs,wards):
    """Anchor each panel outside its own half-plot. The roof stays open."""
    m=Art()
    d,w=b['depth']*.5,b['width']*.5
    face=-d
    x=face-.83
    wing=row['wing']
    h=b['height']
    high=ceiling(b)
    line=tone(b['ward'])
    result=dict(row,at=b['at'],yaw=b['yaw'],door=b['door'],fittings=[])
    def fit(art,kind,y,z,turn=0):
        i=len(m.points)
        m.paste(art,(x,y,z),turn)
        bounds=[[round(min(c),4),round(max(c),4)] for c in zip(*m.points[i:])]
        result['fittings'].append(dict(kind=kind,centre=[x,y,z],yaw=turn,bounds=bounds))
    def rails(mid,span,zc,accent,roof=False):
        # Forked wishbones terminate on the outer face of the solid 22 cm
        # transom or a non-planted upper fascia. No bracket crosses a window.
        modern=roof and b['style'] not in ('gable','sawtooth')
        z0=h-.292 if modern else 4.115
        x0=(-d+.5)*(.917+.76/(2*d)) if modern else face-.14
        fork=face-.548
        if modern:
            chord=(w-.50-.32*min(d,w))*(.917+.76/(2*w))
            if chord<3.61:raise ValueError('Unsurveyed crown '+b['id'])
        for sign in (-1,1):
            tip=mid+sign*span*.282
            foot=wing*(3.06+sign*.419) if modern else tip
            m.box(((x0+fork)/2,foot,z0),(x0-fork,.216,.081 if modern else .082),'side')
            m.tube((fork,foot,z0),(fork,tip,zc),.071,'case',6)
            m.tube((fork,tip,zc),(x+.151,tip,zc),.085,'side',6)
            # Two continuous lens bars with physical end caps.
            if not modern and zc>4.5:
                m.tube((fork-.066,foot,4.207),(fork-.066,tip,zc-.038),.024,accent,5)
        m.box((fork,mid,zc),(.113,span*.706,.123),'case')
        if modern:return
        # Curved reveal under the panel. Stop short of the old signs.
        trim=Panel(m,(face-.503,mid,4.095))
        trim.box(0,0,span,.124,'case',.016,.054,.082)
        trim.line([(-span*.462,.022),(-span*.314,-.019),(span*.201,-.019),
                   (span*.367,.022),(span*.454,.022)],.039,accent,.05,3)
    brand=INK[row['studio']] if row.get('studio') else None
    if brand:
        roof=row['mount']=='roof'
        span=min(w-3.23,16.2)
        if not roof:
            span=min(span,(high-4.33)/.44)
        if span<4.2:raise ValueError('Small crown '+b['id'])
        mid=wing*(w+1.98)*.5
        z=(h+.261 if roof else 4.33)+.22*span
        rails(mid,span,z,brand.light,roof)
        fit(campaign(brand,span),row['mount'],mid,z)
    goal=route(b,row['target'],targets,hubs) if row.get('target') else None
    if goal:result['direction']=goal
    limit=w-(1.62 if row.get('blade') else .54)
    width=min(7.75,limit-2.62,(high-4.31)*7.75/1.93)
    center=-wing*(2.62+width*.5)
    z=4.31+.124*width
    rails(center,width,z,line)
    fit(address(row['road'],wards[b['ward']],b,width,goal,line),'direction' if goal else 'district',
        center,z)
    if row.get('blade'):
        y=-wing*(w-.89)
        rise=min(3.26,high-4.34)
        m.box((face-.493,y,4.115),(.706,.239,.082),'foil')
        m.box((x,y,4.235),(.524,.11,.28),'case')
        fit(blade(brand,rise),'blade',y,4.34+rise*.5,90)
    # These bounds apply to the mounting hardware too, including return
    # surfaces, toe caps, lens tips and the narrow central doorway reserve.
    if any(px<face-1.415 or abs(py)<2.412 or abs(py)>w-.35 or pz<4.02
           for px,py,pz in m.points):
        raise ValueError('Review frontage envelope '+b['id'])
    result['cornice_z']=cornices(m,b,line,row.get('mount')=='roof')
    return m,result

def cornices(m,b,accent,roof_mount):
    """Trace only the solid upper lip of the actual P02 balcony profiles.

    Short daylight porcelain dividers separate the two feeds. The small
    running reflection is below the walkable top and above the old lens.
    """
    if b['style'] in ('sawtooth','gable') or b['height']<22:return []
    from math import pi
    from forms import rounded
    d,w,h=b['depth'],b['width'],b['height']
    kind,v=b['style'],b['variant']
    planted=kind in ('terrace','conservatory') or b['ward'] in ('water','canopy','bay')
    smooth=kind in ('lantern','spire','sail') or planted
    profile=rounded(d-1.,w-1.,min(d,w)*(.4 if smooth else .16),2)
    shoulder=h-(min(15.,h*.119) if kind=='spire' else 0.)
    tiers=max(1,min(7,ceil((shoulder-4.18)/(12 if planted else 21))))
    traces=[]
    for i in sorted({0,tiers//2,tiers-1}):
        if roof_mount and i==tiers-1:continue
        t=(i+1)/tiers
        z=4.18+(shoulder-4.18)*t
        lean=.58*sin(t*pi*1.78+v) if kind=='sail' else 0.
        a=1.-t*(.38 if kind=='spire' else .185 if kind=='sail' else .083)
        if planted:a-=.088 if i%2 else .01
        if kind=='lantern':a-=.062*(1.-cos(3*pi*t))
        edge=.77 if planted else .38
        lip=[(x*(a+2*edge/d)+lean,y*(a+2*edge/w)) for x,y in profile]
        # The front runs around both shoulders of the twelve-point outline.
        # Clear the vertical fins at chord ends. No underside or roof quads.
        traces.append(round(z,4))
        for k in range(3,8):
            x,y=lip[k]
            dx,dy=lip[k+1][0]-x,lip[k+1][1]-y
            length=hypot(dx,dy)
            if length<1.13:continue
            dx/=length
            dy/=length
            def point(s,u):
                return (x+dx*s+dy*.026,y+dy*s-dx*.026,z+u)
            margin=.22
            def panel(lo,hi,pigment,shift):
                points=[point(lo,-.121),point(hi,-.121),point(hi,-.039),point(lo,-.039)]
                uv=[(.01,6.01),(.99,6.01),(.99,6.99),(.01,6.99)] if shift else None
                m.face(points,pigment,uv)
            end=length-margin
            split=margin+(end-margin)*(.66 if (v+i+k)%2 else .34)
            panel(margin,split-.059,accent,True)
            panel(split-.038,split+.038,'pearl',False)
            panel(split+.059,end,'cool' if k%2 else 'warm',False)
    return traces

