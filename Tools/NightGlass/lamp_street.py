"""Open-line lettering and folded light galleries. Coordinates in local metres.

Imported only by an opt-in #108 bake. Nothing here labels a shop as open,
reserves a street, changes a building envelope or creates a service.
"""
from math import hypot
from shapely import LineString, Point
from finish import WARDS

# Each pair xy is a pen centre in a 6 x 8 grid. A space lifts the pen.
# Do not use OS fonts in this pass. The child has the same signs on all hosts.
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
BOUTIQUES = {
    'M0053': ('Spool Works',212.064,28.440),
    'M0628': ('Fold and Fly',679.477,471.204),
    'M0446': ('Small Print',959.687,-462.389),
    'M0823': ('Second Hand',1820.348,28.479),
    'M1011': ('Sail Loft',1736.951,673.690),
    'M1204': ('Sky Glass',2458.557,-229.121),
}


def labels(city):
    lines=[(r['name'], LineString(r['path'])) for r in city['roads']]
    out={}
    for b in city['buildings']:
        code=b['id']
        if code in out or len(code)!=5 or code[0]!='M' or not code[1:].isdigit():
            raise ValueError('Missing or repeated Meridian door identity')
        # M02 frame() samples the line itself and stores kerb to 0.01 m.
        # No nearest-road guess at a junction. An ambiguous panel shows
        # only the district initials, while the door retains its real ID.
        p=Point(b['kerb'])
        roads=[name for name,axis in lines if axis.distance(p)<.012]
        shop=''
        if code in BOUTIQUES:
            shop,x,y=BOUTIQUES[code]
            if hypot(b['at'][0]-x,b['at'][1]-y)>.01:
                raise ValueError('Reconcile the real shop before lettering '+code)
        out[code]=dict(street=roads[0] if len(roads)==1 else '',boutique=shop)
    if not BOUTIQUES.keys() <= out.keys():
        raise ValueError('Missing Kite Post building')
    return out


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


def panel(screen,quad,program,tint,seed):
    # A complete panel is a quad. Separate UV islands select the light
    # programme and its start phase without additional material instances.
    p=2.*program
    q=2.*(seed%7)
    screen.face(quad,tint,[(p,q),(p,q+1.),(p+1.,q+1.),(p+1.,q)])


def entrance(b,parts,row,reduced):
    from wards import SIGNS
    d,w=b['depth']*.5,b['width']*.5
    m=parts['Detail']
    number=int(b['id'][1:])
    _,_,accent,second,_=WARDS[b['ward']]
    # Leading edge of the real canopy. The plate begins above its upper
    # surface, inside the 1.5 m plot reserve and clear of the 3.2 m opening.
    x=-d-1.416
    m.box((x,0.,3.63),(.044,3.13,.476),'ink')
    ink(m,x-.031,0.,3.628,b['id'],2.34,.319,'daylamp')
    for side in (-1,1):
        m.box((x-.031,side*1.363,3.63),(.014,.096,.337),accent)
    street=row['street'] or SIGNS[b['ward']][0]
    span=w-4.21
    if span<3.:raise ValueError('Review glazing on '+b['id'])
    # Both side panels stay on the existing upper transoms. The two-letter
    # ward emblems, address, real window bays and doors stay uncovered.
    for side in (-1,1):
        y=side*(2.19+span*.5)
        name=street if side<0 else row['boutique']
        if name and (not reduced or row['boutique'] or number%3==0):
            width=min(span,len(name)*.42+.63)
            m.box((-d-.304,y,3.782),(.048,width,.458),'ink')
            ink(m,-d-.339,y,3.781,name,width-.34,.296,accent if side>0 else 'snow')
            m.box((-d-.34,y,3.602),(.012,width-.28,.014),second)
        elif side>0 and not name and number%(7 if reduced else 3)==0:
            width=min(5.95,span-.21)
            x0=-d-.354
            y0,y1=y-width*.5,y+width*.5
            m.box((-d-.312,y,3.78),(.052,width+.08,.46),'midnight')
            panel(parts['LightArt'],[(x0,y0,3.59),(x0,y0,3.97),(x0,y1,3.97),(x0,y1,3.59)],
                  3,accent,number//3)


def tower(b,parts,low,high,tier,tiers,reduced):
    """One fitted light gallery on selected upper frontages, below the crown."""
    if reduced or b['height']<30 or tier!=min(1,tiers-1):return
    code=int(b['id'][1:])
    if code%5>1 and b['id'] not in BOUTIQUES:return
    # The straight chord at local -X is on the front of these actual
    # rounded profiles. Taper, setbacks and sail lean vary by storey.
    def chord(points):
        x=min(p[0] for p in points)
        edge=[p for p in points if abs(p[0]-x)<1.e-5]
        return (x,min(p[1] for p in edge),max(p[1] for p in edge),edge[0][2])
    a,c=map(chord,(low,high))
    width=min(a[2]-a[1],c[2]-c[1])-.98
    rise=c[3]-a[3]
    if width<3.7 or rise<6.2:return
    h=min(rise*.44,4.56,width*.59)
    w=min(width,2.82*h)
    base=a[3]+(rise-h)*.5
    def rectangle(xoff,lip):
        def corner(side,z):
            f=(z-a[3])/rise
            x=a[0]*(1.-f)+c[0]*f
            mid=((a[1]+a[2])*(1.-f)+(c[1]+c[2])*f)*.5
            return (x-xoff,mid+side*(w*.5+lip),z)
        return [corner(-1,base-lip),corner(-1,base+h+lip),
                corner(1,base+h+lip),corner(1,base-lip)]
    colour=WARDS[b['ward']][2]
    # No extra wall, balcony or collision. The fluted ceramic rim and
    # LEDs sit within 11 cm of the original structural window surface.
    frame=rectangle(.048,.134)
    glass=rectangle(.09,0.)
    m=parts['Detail']
    m.face(frame,'ink')
    for i,(p,q) in enumerate(zip(frame,frame[1:]+frame[:1])):
        m.tube(p,q,.042,colour if i%2 else 'porcelain',6)
    panel(parts['LightArt'],glass,(code//5)%3,colour,code%7)
