"""Municipal routes, witnesses, shop services and left-side traffic.

The street records reference physical road centre curves. Pedestrian journeys
are deliberately short, bounded pavement sections away from junctions.
"""
from math import cos,sin,pi,tau,atan2,degrees,radians
from shapely import LineString,Point,Polygon,unary_union
from forms import Mesh,Parts,ring,rounded,circle,crest
from plan import frame,offset
from fixtures import bench,place,fixture
from depths import at

# Stations are placed on the outward pavement of the perimeter service.
# Each ticket moves one stop, forwards, via the game's skip-journey option.
STOPS=[
    ('Ferry Gate',144,-105),('Penny Fold',396,-687),('St Anne’s',949,-939),
    ('Thorn College',1549,-932),('Observatory',2123,-871),('Ash Quay',2512,-534),
    ('Kiln End',2432,420),('Brass Docks',1958,858),('Southbank',1153,929),
    ('Chapel Cross',400,607),
]
def service(data):
    ways=[LineString(r['path']) for r in data['roads']]
    hubs=[Polygon(h['reserved']) for h in data['hubs']]
    avoid=unary_union(hubs)
    outer=ways[1]
    other=unary_union([s for i,s in enumerate(ways) if i!=1])
    stops=[]
    for name,x,y in STOPS:
        seed=outer.project(Point(x,y))
        for d in range(0,145,4):
            chosen=False
            for t in ((seed+d)%outer.length,(seed-d)%outer.length):
                p,a=frame(outer,t,-1)
                q=offset(p,a,8.18)
                if other.distance(Point(q))<21. or avoid.distance(Point(q))<12.:continue
                stops.append(dict(name=name,at=[*q,.085],yaw=a,distance=round(t,3)))
                chosen=True
                break
            if chosen:break
        else:raise ValueError('Need a free bus stop at '+name)
    stops.sort(key=lambda s:s['distance'])
    tracks=[]
    for i,count in [(1,29),(2,9),(10,12)]:
        r=data['roads'][i]
        tracks.append(dict(name=r['name'],path=r['path'],width=r['half'],
                           count=count,stops=[s['distance'] for s in stops] if i==1 else []))
    walks=[]
    street_furniture=unary_union([Point(*s['at'][:2]) for s in stops]+
                                  [Point(*s['entrance']) for s in data['hubs']])
    # Five anchors along each arc keep the walkers on the same pavement.
    for i,line in enumerate(ways):
        others=unary_union([q for j,q in enumerate(ways) if j!=i])
        for j in range(44,int(line.length)-34,103 if i<3 else 172):
            side=1 if (i+j)%3==0 else -1
            path=[]
            for k in range(-2,3):
                p,a=frame(line,j+9*k,side)
                path.append(offset(p,a,data['roads'][i]['half']+4.63))
            segment=LineString(path)
            if segment.distance(others)<15 or segment.distance(street_furniture)<17:continue
            if segment.distance(avoid)<3.:continue
            walks.append(path)
    return dict(stops=stops,traffic=tracks,walks=walks)

# The first remarks are useful to a visitor in the same institution.
STAFF={
 'market':('Mags, grocer',4,'The crates go down twice. Look for a hatch behind the market.',
           'This morning they let us keep the whole delivery.'),
 'baths':('Eddie, attendant',0,'Pools closed. You can shut off the pumps below the baths.',
          'The pool is still shut. They have stopped asking for names.'),
 'trams':('Val, clerk',1,'The night service never leaves Platform Zero. Take the lower lift.',
          'Someone has put the missing stops back on our map.'),
 'press':('June, editor',5,'Two files per complex and the skybridge call. I will print it.',
          'You did it. Look at the green strips on our boards outside.'),
 'ward':('Idris, porter',2,'Theatre Nine is two floors down. Buy healing bundles here.',
         'Three patients went home today. Real names, for once.'),
 'court':('Bea, archivist',3,'Cells below the vaults. Green arrows lead back to the lift.',
          'The magistrate wants a retraction. I kept the originals.'),
 'clock':('Len, horologist',3,'The roof hands light up before they hit. Step between them.',
          'They used the bell for curfew. I have cut the wire.'),
 'glass':('Rosa, botanist',5,'Follow the roots under the college. One recorder on each floor.',
          'We planted our first seeds outside the fence today.'),
 'tower':('Cal, night clerk',0,'Stop at the terminal halfway across the bridge at 158 metres.',
          'Zero is upstairs. The patrols have lost their tracking feed.'),
 'water':('Isa, electrician',1,'The Marshal sends out rings. Watch for the gap in the middle.',
          'Our meters traced the broadcast to the press. I said nothing.'),
 'docks':('Fred, foreman',4,'Steam heats the grating. Find the shutoff before crossing.',
          'The queue runs to the bridge. Everyone wants a paper.'),
 'caldera':('Kay, volcanologist',2,'The last lab is under the vent. Outside, avoid the amber circles.',
             'The story got out. The volcano is just as dangerous.'),
}

def append_life(data,manifest,system):
    ops=manifest['service']
    ops.update(traffic=system['traffic'],walks=system['walks'],staff=[])
    for h in data['hubs']:
        key=h['id']
        name,style,first,after=STAFF[key]
        ops['staff'].append(dict(key=key,style=style,at=at(h,-14.42,5.62,.12),yaw=h['yaw']+180,after=after))
        ops['tools'].append(dict(action='speak',key=key,at=at(h,-16.38,5.62,.12),
                                caption='Talk to '+name,detail=first))
        manifest['labels'].append([name.split(',')[0].upper(),at(h,-15.808,5.62,.834),h['yaw']+180,.138])
    stops=system['stops']
    for i,stop in enumerate(stops):
        dst=stops[(i+1)%len(stops)]
        ops['tools'].append(dict(action='bus',key=str(i),at=stop['at'],to=dst['at'],
             caption='£2   /   Skip ride to '+dst['name'],detail='Civic Line   /   '+dst['name']))
        # The private shared atlas emits these only after native service review.
        manifest['transport'].append([stop['name']+' bus stop',stop['at'],'Transport'])
        # Face the street, leaving the landing and walking strip clear.
        a=stop['yaw'];p=stop['at']
        manifest['labels'].append([stop['name'].upper(),[*offset(p,a,.48,-2.88),2.595],a+180,.195])
    for h in data['hubs']:
        if h['id'] not in ('market','ward','trams'):continue
        pad=at(h,-12,-4.65,.12)
        ops['tools'].append(dict(action='vend',key=h['id'],at=pad,
            caption='£2   /   Buy a healing bundle',detail='Healing bundle added'))
        manifest['labels'].append(['BANDS   /   £2',at(h,-11.08,-4.65,2.159),h['yaw']+180,.127])

def street_props(data,system):
    for h in data['hubs']:
        kit=Parts()
        local=Parts()
        s,d=local['Structure'],local['Detail']
        # Information counter to one side of the open entrance line.
        s.box((0,0,.44),(.612,2.56,.88),'green')
        s.box((0,0,.957),(.826,2.734,.154),'oak')
        d.box((-.321,0,.714),(.036,1.018,.289),'navy')
        d.box((-.375,0,.222),(.168,2.63,.089),'brass')
        d.tube((-.18,.93,1.034),(-.18,.93,1.082),.127,'brass',12)
        d.tube((-.18,.93,1.081),(-.18,.93,1.458),.022,'bronze',10)
        d.tube((-.18,.93,1.393),(-.18,.93,1.52),.189,'lamp',12,.126)
        for i in range(4):
            d.box((.042,-.779,1.047+i*.023),(.281,.353,.023),'linen' if i%2 else 'barn',i*7)
        loc=at(h,-15.443,5.62,.12)
        place(kit,local,loc,h['yaw'])
        yield 'Enquiries_'+h['id'],loc,kit
    for i,stop in enumerate(system['stops']):
        local,kit=Parts(),Parts()
        s,d=local['Structure'],local['Detail']
        # Slim cantilever and stop blade occupy the back of the footway.
        for j in (-1,1):
            s.box((1.09,-2.86+1.531*j,1.33),(.107,.113,2.66),'green')
            d.box((.88,-2.86+1.535*j,2.367),(.396,.141,.152),'green')
        s.box((.778,-2.86,2.68),(1.21,3.62,.156),'green')
        fixture(d,.69,-2.86,2.56,2.37,'lamp',90)
        d.box((.59,-2.86,2.417),(.127,3.34,.399),'dried')
        bench(s,.863,-2.86,0.,2.52)
        s.tube((1.02,.408,0),(1.02,.408,2.696),.052,'iron',7)
        d.box((1.02,.408,2.423),(.115,.657,.673),'cream')
        d.box((.951,.408,2.47),(.055,.578,.186),'red')
        d.box((.981,.408,1.237),(.108,.461,.711),'green')
        d.box((.91,.408,1.302),(.054,.297,.358),'plasma')
        place(kit,local,stop['at'],stop['yaw'])
        yield 'BusStop_%02d'%i,stop['at'],kit
    for h in data['hubs']:
        if h['id'] not in ('market','ward','trams'):continue
        local,kit=Parts(),Parts()
        s,d=local['Structure'],local['Detail']
        s.box((1.49,0,1.128),(1.054,1.532,2.256),'green')
        d.box((.932,0,1.353),(.071,1.117,1.071),'tint')
        for j in range(3):
            for k in range(3):
                d.hoop((.861,-.361+j*.359,1.+k*.328),.123,.077,.115,('blue','red','amber')[j],9)
        d.box((.921,0,.557),(.093,.954,.228),'soot')
        d.box((.863,0,.61),(.024,.807,.042),'lamp')
        loc=at(h,-12,-4.65,.12)
        place(kit,local,loc,h['yaw'])
        yield 'Vend_'+h['id'],loc,kit

def car(paint,van=False):
    m=Mesh()
    length=4.768 if van else 4.21
    low=rounded(length,1.851,.275,3)
    m.loft([ring(low,.184,0,0,.946),ring(low,.38),ring(low,.815),ring(low,.971,0,0,.96)],paint)
    weather=rounded(3.606 if van else 2.915,1.694,.198,3)
    m.loft([ring(weather,.96,-.43),ring(weather,1.953 if van else 1.465,-.514,0,.978 if van else .727)],
           'tint')
    if van:
        m.slab((-1.,0,1.462),(2.645,1.784,1.156),.162,paint,3)
        m.box((-.423,0,1.991),(3.651,1.762,.123),paint)
        m.box((.49,0,2.102),(.285,1.232,.113),'iron')
        for sign in (-1,1):m.box((.49,sign*.43,2.197),(.251,.311,.093),'amber')
    else:
        m.slab((-.49,0,1.498),(2.211,1.32,.094),.136,paint,3)
    for side in (-1,1):
        m.box((-length/2,side*.611,.686),(.08,.337,.156),'alarm')
        m.box((length/2,side*.617,.688),(.08,.379,.178),'lamp')
        m.box((-.22,side*.801,1.161),(.108,.085,.521),'iron')
        m.box((.785,side*.935,1.075),(.243,.23,.142),paint)
        for x in (-length*.327,length*.327):
            m.tube((x,side*.755,.333),(x,side*.974,.333),.333,'black',14)
            m.tube((x,side*.973,.333),(x,side*.985,.333),.206,'alloy',10)
    m.box((length/2,0,.51),(.102,.743,.282),'iron')
    m.box((-length/2-.055,0,.423),(.049,.509,.142),'gold')
    return m

def bus():
    m=Mesh()
    m.slab((0,0,.878),(10.868,2.438,1.256),.315,'dried')
    m.slab((0,0,2.703),(10.781,2.425,3.101),.285,'red')
    for z in (1.688,3.545):
        m.slab((0,0,z),(10.852,2.469,1.159),.335,'tint',4)
        for s in (-1,1):
            for j in range(8):
                x=-4.763+1.354*j
                m.box((x,s*1.234,z),(.105,.07,1.19),'iron')
                if j<7:m.box((x+.661,s*1.245,z+.407),(1.142,.041,.063),'lamp')
            m.box((s*5.432,0,z),(.061,.077,1.19),'iron')
    m.slab((0,0,4.267),(10.846,2.448,.159),.29,'cream')
    m.box((5.426,0,2.619),(.117,2.038,.46),'soot')
    m.box((5.495,0,2.67),(.037,1.656,.098),'amber')
    for s in (-1,1):
        m.box((5.431,s*.834,.725),(.056,.328,.193),'office')
        m.box((-5.431,s*.834,.738),(.056,.265,.342),'alarm')
        for x in (-3.45,2.381):
            m.tube((x,s*.881,.475),(x,s*1.254,.475),.475,'black',16)
            m.tube((x,s*1.253,.475),(x,s*1.27,.475),.246,'zinc',12)
    for x in (3.81,4.49):
        m.box((x,-1.245,1.384),(.644,.08,2.218),'iron')
        m.box((x,-1.294,1.751),(.493,.05,1.146),'sky')
    return m

def person(colour,hair,skin,worker=False,cut=0):
    """A coat hem, neck, ears, nose, hair and collar above a hip pivot.

    Upper arms, forearms, thighs, shins, hands and shoes are independent
    components animated by the two-bone walker. No billboards or card cutouts.
    """
    m=Mesh()
    shape=rounded(.284,.381,.093,3)
    m.loft([ring(shape,-.152,0,0,1.03),ring(shape,.111,0,0,.888),
            ring(shape,.373,.027,0,1.062),ring(shape,.503,.023,0,.936)],colour)
    m.tube((.019,0,.45),(.03,0,.59),.075,skin,9)
    m.hoop((.028,0,.511),.106,.068,.052,'cream' if worker else 'walnut',12)
    # +X is the walking direction. Use a profiled jaw and swept crown.
    head=circle(.103,.092,12)
    m.loft([ring(head,.554,.076,0,.503),ring(head,.628,.042,0,.929),
            ring(head,.724,.03,0),ring(head,.782,.014,0,.737)],skin)
    m.loft([ring(head,.713,.017,0,1.076),ring(head,.792,.01,0,.953),
            ring(head,.825,.008,0,.446)],hair)
    for side in (-1,1):
        m.tube((.022,.088*side,.655),(.018,.106*side,.666),.024,skin,6)
        m.box((.128,side*.039,.684),(.013,.018,.008),'soot')
        m.box((.119,side*.072,.281),(.011,.064,.122),'cream' if worker else colour)
        if worker:m.box((.132,side*.077,.331),(.016,.042,.024),'red')
    m.tube((.134,0,.676),(.156,0,.649),.018,skin,6,.012)
    m.box((.134,0,.611),(.009,.046,.009),'walnut')
    m.box((.139,0,.228),(.022,.028,.422),'lead' if worker else 'soot')
    if cut==1:
        m.slab((-.062,0,.59),(.141,.208,.324),.061,hair)
    if cut==2:
        m.tube((.014,0,.79),(.008,0,.858),.123,colour,12,.107)
        m.box((.126,0,.788),(.125,.184,.012),colour)
    return m

def wardrobe():
    models={}
    for i,(colour,hair,skin,cut) in enumerate([
            ('navy','walnut','buff',2),('dried','soot','bronze',1),('ward','coal','rust',0),
            ('ashlar','zinc','buff',0),('green','oak','bronze',2),('cream','walnut','buff',1)]):
        models['Citizen'+str(i)]=person(colour,hair,skin,i in (2,5),cut)
        arm=models['Coat'+str(i)]=Mesh()
        arm.tube((-.5,0,0),(.5,0,0),.068,colour,8,.048)
        hand=models['Hand'+str(i)]=Mesh()
        hand.tube((-.049,0.,0.),(.049,0.,0.),.043,skin,7,.035)
    leg=models['Trouser']=Mesh()
    leg.tube((-.5,0.,0.),(.5,0.,0.),.094,'iron',8,.069)
    foot=models['Boot']=Mesh()
    foot.slab((.043,0,.051),(.254,.118,.102),.045,'walnut',2)
    foot.slab((.047,0,.014),(.266,.122,.028),.046,'soot',2)
    return models

def rolling():
    return {'Maroon':car('dried'),'Cab':car('black'),'PoolCar':car('alloy'),
            'WardenVan':car('bone',True),'CivicLine':bus()}

def models():
    hand=Mesh()
    hand.box((0,0,0),(1,1,1),'black')
    return {**wardrobe(),**rolling(),'ClockHand':hand}
