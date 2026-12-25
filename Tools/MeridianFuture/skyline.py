"""Full street floors, new skins, structure, lighting and terrace gardens.

Use the existing address, height limit and yaw of every Meridian plot. The
sealed preview never shares collision with this version on the new map.
"""
from math import pi, sin, cos, tau, ceil, hypot
from forms import Parts, rounded, ring, circle
from architecture import open_room
from finish import WARDS, crown, ribbon, lightbox, step_frame


def balcony(parts, profile, at, outward, tone, planting, top, reduced):
    shell, detail = parts['Structure'], parts['Detail']
    # A usable sill is a structural shelf and has a solid parapet. The
    # thin light blades and foliage never create phantom footholds.
    base = [(x, y, z-.34) for x,y,z in profile]
    shell.loft([base, profile], 'porcelain')
    lip = [(x, y, z-.16) for x,y,z in profile]
    lower = [(x, y, z-.25) for x,y,z in profile]
    detail.band([(x*1.001,y*1.001,z) for x,y,z in lower],
                [(x*1.001,y*1.001,z) for x,y,z in lip], tone)
    if not outward or top:
        return
    rail = [(x*.994,y*.994,z+.87) for x,y,z in profile]
    shell.band(profile, rail, 'satin')
    detail.band(rail, [(x,y,z+.09) for x,y,z in rail], 'snow')
    # Punctuate recessed sky decks with strips of real planted geometry.
    for j,(p,q) in enumerate(zip(profile,profile[1:]+profile[:1])):
        if hypot(p[0]-q[0],p[1]-q[1]) < 6.2:
            continue
        if (j+at)%2:
            continue
        centre = ((p[0]+q[0])*.48,(p[1]+q[1])*.48,p[2]+.62)
        wide = abs(p[0]-q[0]) > abs(p[1]-q[1])
        detail.slab(centre,(4.6 if wide else 1., 1. if wide else 4.6, 1.03), .38, 'juniper', 1)
        if not reduced:
            crown(detail, (centre[0],centre[1],p[2]+.88), .84, planting, at)


def curtain(m, low, high, pigment, shift=0):
    # Carry the UV metre along the perimeter instead of resetting at every
    # corner. Vertical mullions and room lights wrap across the arcs.
    u = 0.
    for i,a in enumerate(low):
        j = (i+1)%len(low)
        b, c, d = low[j], high[j], high[i]
        v = u+hypot(a[0]-b[0],a[1]-b[1])
        m.face([a,b,c,d],pigment,[(u+shift,a[2]),(v+shift,b[2]),(v+shift,c[2]),(u+shift,d[2])])
        u = v


def street_floor(b, parts, lights, reduced):
    v = b['variant']
    d,w = b['depth']/2,b['width']/2
    _,_,line,contrast,planting = WARDS[b['ward']]
    base = open_room(parts,2*d,2*w,b['style'],v,b['id'])
    detail = parts['Detail']
    # Segmented glass clerestories and porcelain portal. Keep a full
    # 3.2 m central gap. A clear 3 m remains below the projecting light blade.
    for side in (-1,1):
        detail.box((-d-.078,side*1.74,1.55),(.17,.22,3.01),'titanium')
        detail.box((-d-.168,side*1.74,1.68),(.026,.075,2.67),line)
        span=w-2.4
        mid=side*(2.1+span/2)
        detail.box((-d-.16,mid,3.75),(.135,span,.53),'ink')
        detail.box((-d-.244,mid,3.547),(.06,span-.08,.059),contrast)
        count=max(5,int(span*1.15))
        for i in range(count):
            y=side*(2.1+span*(i+.5)/count)
            detail.box((-d-.24,y,3.85),(.061,.072,.32 if i%3 else .44),
                       line if (v+i)%4==0 else 'satin')
        # Recessed guidance inlays between the shop window and door.
        detail.box((-d+.44,side*1.27,.057),(.86,.045,.012),line)
    detail.box((-d-1.17,0,3.195),(.17,3.15,.042),'daylamp')
    if not reduced or v%2==0:
        lightbox(detail,(-d-.285,(1 if v%2 else -1)*(w-1.48),2.04),
                 b['ward'],.73,line)
    local=step_frame(b['at'],b['yaw'])
    for side in (-1,1):
        for x in (-d*.52,d*.52):
            lights.add(local(x,side*w*.58,3.78), 'room', b['id'], 'daylamp')
    lights.add(local(-d-1.17,0,3.15),'door',b['id'],line)
    return base


def solar_roof(b, parts, start, accent):
    """The old textile and glass districts keep a folded industrial outline."""
    d,w,h=b['depth'],b['width'],b['height']
    count=2+b['variant']%3
    sill=max(start+.63,h-1.9)
    profile=rounded(d-.14,w-.14,.67,2)
    curtain(parts['Facade'],ring(profile,start),ring(profile,sill),'petrol')
    parts['Structure'].face(ring(profile,sill),'porcelain')
    m=parts['Structure']
    for i in range(count):
        a=-w*.5+i*w/count
        end=a+w/count
        fold=a+(end-a)*.72
        def side(x):
            return [(x,a,sill),(x,end,sill),(x,fold,h)]
        m.loft([side(-d*.5),side(d*.5)],('bluefog','satin','cold'))
        # Photoelectric strips follow the steep rake of each north-light.
        for j in (.14,.51,.9):
            y=a+(fold-a)*j
            z=sill+(h-sill)*j+.026
            parts['Detail'].box((0,y,z),(d-.5,.1,.082),'porcelain' if j<.8 else accent)
        parts['Detail'].tube((-d*.5-.046,a,sill),(-d*.5-.046,fold,h),.075,accent,5)


def building(b, lights, reduced, exhibit=None):
    parts = Parts()
    base = street_floor(b, parts, lights, reduced)
    kind, v, h = b['style'], b['variant'], b['height']
    glass, shade, line, contrast, plant = WARDS[b['ward']]
    if kind in ('sawtooth','gable'):
        solar_roof(b,parts,base,line)
        return parts

    d,w = b['depth'], b['width']
    planted = kind in ('terrace','conservatory') or b['ward'] in ('water','canopy','bay')
    smooth = kind in ('lantern','spire','sail') or planted
    r = min(d,w)*(.40 if smooth else .16)
    sides = 2 if reduced else (4 if smooth else 3)
    # A 1.5 m setback round the plot is reserved in plan.frontages. All
    # upper projections stay in it, including the top of the leaning sail.
    profile = rounded(d-1.,w-1.,r,sides)
    shoulder = h-(min(15.,h*.119) if kind=='spire' else 0.)
    tiers = max(1,min(11 if not reduced else 7,ceil((shoulder-base)/(12 if planted else 21))))
    deck=(shoulder-base)/tiers
    def contour(z,index,edge=0):
        t=(z-base)/(shoulder-base)
        lean=(.58*sin(t*pi*1.78+v) if kind=='sail' else 0.)
        pinch=(.38 if kind=='spire' else .185 if kind=='sail' else .083)
        a=1.-pinch*t
        if planted:
            a-=.088 if index%2 else .01
        if kind=='lantern':
            a-=.062*(1.-cos(3*pi*t))
        return [(x*(a+edge*2/d)+lean,y*(a+edge*2/w),z) for x,y in profile]
    shell=parts['Structure']
    detail=parts['Detail']
    upper=parts['Facade']
    for i in range(tiers):
        low,high=base+i*deck,base+(i+1)*deck
        bottom=contour(low,i)
        top=contour(high,i)
        curtain(upper,bottom,top,shade if (v+i)%4==1 else glass,v*11)
        if exhibit:
            exhibit.tower(b,parts,bottom,top,i,tiers,reduced)
        # Each storey break is sealed from above and below. No invisible
        # cylinder, and no overhanging balcony without collision.
        if i:
            shell.face(list(reversed(bottom)),'satin')
        limit=.77 if planted else .38
        balcony(parts,contour(high,i,limit),i+v,planted and deck>4.5,
                line if i%3 else contrast,plant,i==tiers-1,reduced)
        if (not reduced or h>65) and deck>5:
            for j in range(0,len(top),sides+1):
                # Replace flat window slabs with curved vertical brise-soleil.
                a,b=bottom[j],top[j]
                middle=((a[0]+b[0])*.528,(a[1]+b[1])*.528,(a[2]+b[2])*.5)
                ribbon(detail,[a,middle,b],.125,'porcelain',5)
        if kind in ('spire','fin') and h>35:
            for j in (0,len(top)//2):
                a,b=bottom[j],top[j]
                detail.tube((a[0]*1.012,a[1]*1.012,a[2]),
                            (b[0]*1.012,b[1]*1.012,b[2]),.1,line,5)
    if kind=='spire':
        # Shape the crown within the #101 surveyed flight envelope.
        p=circle(min(d,w)*.18,min(d,w)*.18,12)
        shell.loft([ring(p,shoulder),ring(p,h-1.3,0,0,.24)],'titanium')
        for i in range(0,len(p),3):
            x,y=p[i]
            detail.tube((x,y,shoulder),(x*.24,y*.24,h-1.3),.138,line,6)
        shell.tube((0,0,h-1.3),(0,0,h),.56,'snow',10,.13)
    return parts


def hub_trim(h,lights):
    """Dress the six retained landmark buildings. Do not touch their pads,
    delivery courts, original text, equipment, lifts or ceiling light actors."""
    kit=Parts()
    colour={
        'works':'honey','market':'blossom','clinic':'jade','exchange':'lilac',
        'harbour':'aqua','crown':'skybeam'
    }[h['id']]
    pos=step_frame(h['centre'],h['yaw'])
    for side in (-1,1):
        m=kit['Detail']
        m.box((-16.19,side*16.14,2.63),(.3,.26,5.14),'titanium')
        m.box((-16.38,side*16.14,2.7),(.115,.12,4.93),colour)
        for i in range(4):
            m.box((-16.87,side*(5.3+i*.96),4.44),(.073,.67,.067),colour)
        if h['roof']>10:
            # Rounded wind baffles run up the two front corners only.
            for z in range(8,int(h['roof'])-3,11):
                m.slab((-15.92,side*14.4,z),(.89,4.6,.37),.44,'porcelain',3)
                m.box((-16.38,side*14.4,z-.05),(.04,2.72,.124),colour)
        # Twin crown lamps on the existing overhead entrance blade.
        m.box((-16.91,side*1.54,4.42),(.3,1.64,.052),'daylamp')
        lights.add(pos(-16.91,side*1.54,4.37),'door',h['id'],colour)
    return kit

