"""Street institutions and the hidden city. All transforms are in metres.

Hub-local +X is the direction into the building. Locations on the service
record are actual feet positions, never raw UE pawn or camera positions.
Both the 3D generator and the encounter actor consume the same record.
"""
import json

from plan import ART, TARGET, offset, SEED

SOURCE=ART/'Below.json'
# Roof, fixed difficulty, unique attack shape, arena centre in hub space.
ROOFS={
    'press':('The Broadcaster',8,'sweep',(0,0)),
    'clock':('The Timekeeper',13,'hands',(0,0)),
    'water':('Coil Marshal',16,'ring',(0,0)),
    'caldera':('The Ash Surveyor',20,'salvo',(0,0)),
    'tower':('Director Zero',25,'cross',(0,-23)),
}
# Next to each institution, the player can either confront an exposed foe
# or disappear down a maintenance route without clearing the district.
# Room IDs follow a telephone keypad. The order defines the dressing and
# branch objectives. The passages are real open links, not proximity warps.
PATTERNS=[
 ('412563','41 12 25 56 63 32 45'),
 ('478563','47 78 85 56 63 45'),
 ('123654','12 23 36 65 54 41 25'),
 ('412589','41 12 25 58 89 45'),
 ('785236','78 85 52 23 36 65'),
 ('145698','14 45 56 69 98 85'),
 ('125478','12 25 54 47 78 85 14'),
 ('452369','45 52 23 36 69 56'),
]
# id: title, first floor, second floor, guardian, difficulty, special, palette, clues.
COMPLEXES={
 'market':('Ration Cellars','Cold stores','The counting house','Quartermaster',5,'sweep','store',
    'Every food crate is weighed twice. The second figure counts missing bands.',
    'A backdated delivery note lists the laboratory as a hungry household.'),
 'baths':('The Drowned Baths','Filtration works','Overflow cistern','Drain Keeper',7,'ring','water',
    'Someone diverted the swimming pool outflow to wash down a hidden floor.',
    'Pressure recorders show the baths draining at exactly midnight.'),
 'trams':('The Last Platform','Parcel tunnels','Sealed platform','Night Conductor',9,'salvo','rail',
    'One service still runs after closing. There are no return tickets.',
    'A timetable marks the secure lift as Platform Zero.'),
 'ward':('White Ward','Isolation suites','Theatre Nine','Chief Registrar',12,'cross','ward',
    'Every empty bed has the same patient number stitched into its pillow.',
    'The notes call the patient a person. Someone crossed that out.'),
 'court':('The Under Court','Evidence vaults','Detention block','The Adjudicator',14,'hands','cells',
    'An unsigned recall order describes an escape through a letter box.',
    'A witness drew a blue, red and yellow figure on the inside of the cell.'),
 'glass':('Rootworks','Botanical labs','Growth engine','The Conservator',16,'sweep','glass',
    'The plants are turning towards a cable under the floor.',
    'In the margin of a growth chart a researcher wrote, He remembers us.'),
 'docks':('Salt & Copper','Bonded stores','The etching line','Brass Collector',18,'salvo','works',
    'Crates of rubber went in. Only metal restraints came out.',
    'The customs ledger records a furnace below Crown Fell.'),
 'caldera':('Below Crown Fell','Thermal station','Core laboratory','The Kiln Heart',23,'ring','lava',
    'Thermal scans show a room inside the old volcanic vent.',
    'The last recording ends with a question. What if he chooses to stay free?'),
}
# Roof exposure terrain relative to the player. Keep safety rails and the
# approach outside every melee leash. The rear stair is always an exit.
def at(h,x=0,y=0,z=0):
    return [*offset(h['centre'],h['yaw'],x,y),round(z,3)]

def chamber_plan(n,h,floor,palette,chapter,pattern):
    # Alternate short and long halls, and turn or reflect alternate complexes.
    ids,edges=PATTERNS[pattern]
    nodes={}
    for i,ch in enumerate(ids):
        x=(int(ch)-1)%3-1
        y=(int(ch)-1)//3-1
        if n%2:x,y=y,-x
        if floor:y=-y
        u,v=x*(37+2*(n%3)),y*(35+3*(n%2))
        role=('access','valve','gallery','vault','archive','custodian')[i]
        size=26 if i==5 else 22 if i in (1,3) else 20
        nodes[ch]=dict(id=ch,xy=[u,v],size=size,role=role,open=[])
    links=[]
    for a,b in (pair for pair in edges.split()):
        A,B=nodes[a],nodes[b]
        dx,dy=[q-p for p,q in zip(A['xy'],B['xy'])]
        if (dx==0)==(dy==0):raise ValueError('Non-orthogonal passage')
        sx,sy=(1 if dx>0 else -1 if dx<0 else 0),(1 if dy>0 else -1 if dy<0 else 0)
        A['open'].append([sx,sy]);B['open'].append([-sx,-sy])
        links.append(dict(src=a,dst=b,along=[sx,sy]))
    # Stagger the mechanical floors enough to clear the existing B1 and the
    # new service halls. The second thermal vault sits directly under the vent.
    z=-34-4*(n%3)-floor*(30+5*(n%3))
    if h['id']=='caldera':z=(-72,-124)[floor]
    p=h['centre'] if h['id']!='caldera' or not floor else [2150,-160]
    return dict(id=h['id']+str(floor+1),name=chapter,style=palette,
                centre=p,yaw=h['yaw'],z=z,rooms=list(nodes.values()),links=links)

def encounters(data):
    halls=[]
    portals=[]
    enemies=[]
    tools=[]
    regions=[]
    hazards=[]
    hotspots=[]
    def pair(a,b,down,up,kind):
        portals.append(dict(a=a,b=b,toB=down,toA=up,kind=kind))
    def npc(name,level,p,attack='guard',yaw=0,radius=7.35):
        enemies.append(dict(name=name,level=level,at=p,attack=attack,yaw=yaw,radius=radius))
    def use(action,p,caption,detail,key=''):
        tools.append(dict(action=action,at=p,caption=caption,detail=detail,key=key))
    bykey={h['id']:h for h in data['hubs']}
    for key,(boss,level,attack,axis) in ROOFS.items():
        h=bykey[key]
        x,y=axis
        z=h['roof']
        # Left tower of the Directorate has an intermediate security gallery.
        roof=at(h,x-13.4,y+6,z)
        base=at(h,11,-12,.12)
        if key=='tower':
            pair(base,at(h,0,25,158),'Skybridge • 158 m','Directorate lobby','lift')
            pair(at(h,0,-25,158),roof,'Director roof • 264 m','Skybridge • 158 m','lift')
            use('evidence',at(h,3,0,158),'Intercept the skybridge call',
                'The director wants the original specimen returned alive.','bridge')
        else:pair(base,roof,h['name']+' • '+str(z)+' m','Return to street','lift')
        npc(boss,level,at(h,x,y,z),attack,h['yaw'],11.5)
        regions.append(dict(name=h['name'],at=at(h,x,y,z),radius=22,kind='roof'))
    for n,(key,story) in enumerate(COMPLEXES.items()):
        h=bykey[key]
        title,first,second,boss,lv,move,style,log1,log2=story
        project=[]
        for i,label in enumerate((first,second)):
            hall=chamber_plan(n,h,i,style,label,(n+3*i)%len(PATTERNS))
            halls.append(hall)
            project.append(hall)
            def pos(j,x=0,y=0):
                u,v=hall['rooms'][j]['xy']
                return at(hall,u+x,v+y,hall['z'])
            hall['arrival']=pos(0,-4,-4)
            hall['hatch']=pos(3,5,5)
            # The drain switch and salvage file are optional. The open way
            # around each pool remains available before the switch is used.
            use('isolate',pos(1,-6,5),'Isolate '+label,'Vent circuit isolated. The grating is safe.',hall['id'])
            use('evidence',pos(4,5,-5),'Read the recorder',log2 if i else log1,hall['id'])
            hazards.append(dict(at=pos(2),yaw=h['yaw'],size=[9,6],key=hall['id'],
                kind='hot' if style in ('lava','works','rail') else 'chemical',damage=8+i*3))
            npc(('Vault guard' if i else 'Security drone')+' / '+title,max(2,lv-4+i),pos(3,-2,-2),'guard',h['yaw'],6.8)
            npc(boss if i else 'Sentinel / '+first,lv if i else max(3,lv-2),pos(5),
                move if i else 'guard',h['yaw'],10.7)
            regions.append(dict(name=title+' / '+label,at=at(hall,0,0,hall['z']),radius=90,kind='underground'))
        street=at(h,11,12,.12)
        pair(street,project[0]['arrival'],title+' • '+first,h['name'],'lift')
        pair(project[0]['hatch'],project[1]['arrival'],second,first,'hatch')
        # A secondary, reversible hidden entrance from a service door behind
        # the institution straight to the bottom. No level or boss gate.
        pair(at(h,22,-6,.0),project[1]['hatch'],'Maintenance shaft • '+second,
             h['name']+' • rear court','grate')
    for i,h in enumerate(data['hubs']):
        k=h['id']
        use('record',at(h,-10,9,.12),'Check the city directory',
            (COMPLEXES[k][0]+'   /   Rear service door' if k in COMPLEXES else
             ROOFS[k][0]+'   /   Take the roof lift'),k)
        if i>0:
            npc(h['name']+' patrol',min(9,2+i//2),at(h,-27,15,.0),'guard',h['yaw'],5.5)
    # Actual blast targets on the exposed volcanic perimeter. A side street
    # is always open, while the marked patches change from road to hazard.
    path=next(r['path'] for r in data['roads'] if r['name']=='Ash Circuit')
    for t in (.04,.153,.245,.36,.474,.567,.67,.81,.92):
        p=path[int((len(path)-1)*t)]
        hotspots.append([*p,.04])
    return dict(schema=1,seed=SEED,ports=portals,tools=tools,units=enemies,areas=regions,
                danger=hazards,targets=hotspots,levels=halls,volcano=data['cone'])

if __name__=='__main__':
    report=encounters(json.loads(TARGET.read_text(encoding='utf8')))
    SOURCE.write_text(json.dumps(report,indent=2,ensure_ascii=False)+'\n',encoding='utf8')
    print('Authored',*(key+' '+str(len(report[key])) for key in
        ('ports','tools','units','danger','targets','levels')))
