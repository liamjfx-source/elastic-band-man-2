"""Turn exact native mesh inventory into twelve labelled, paged showroom departments."""
from pathlib import Path
import json,sys,collections
ROOMS=('Home & furniture','Shops & food','Hospital & science','Vehicles & roads',
       'Garden centre - trees & shrubs','Garden centre - plants & foliage','Rocks & quarry','Industrial & utilities',
       'Characters & rigs','Theme park & leisure','Buildings & world pieces','Terrain & alpine')
def department(a):
    root=a['root'];path=a['path'];name=a['name'].lower();folder=path.split('/')[3] if len(path.split('/'))>3 else ''
    if root=='FreeFurniturePack':return 0
    if root=='NeighborhoodMarketRealistic':
        if any(k in name for k in ('_tree','_bush','_shrubs','_plant')):return 4
        if any(k in name for k in ('chair','sofa','bed','table','wardrobe','dresser','cabinet','lamp','couch')):return 0
        return 1
    if root in ('FirstAidKit','HospitalWaitingBench_AC','Laboratory_2_Demo'):return 2
    if root in ('Crossroad_Pickup','TrafficConePack'):return 3
    if root=='Megaplant_Library':
        return 4 if folder.startswith(('Tree_','Shrub_')) else 5
    if root in ('Scene_QuarrySlate','SimpleRocks','Stylized_Rocks','Stylized_Rocks_Free'):return 6
    if root in ('Scene_Junkyard','SocketAndPivot'):return 7
    if root in ('Characters','HighDetailHero'):return 8
    if root in ('Iceland_Environment','MWLandscapeAutoMaterial'):return 11
    if root=='Generated':
        if folder.startswith('AstraStorefronts'):return 1
        if folder=='F111Hospital':return 2
        if folder in ('SouthLink','StreetSigns'):return 3
        if folder in ('BlackwaterRockWorks','WoodlandResources'):return 6
        if folder=='HostileReach':return 7
        if folder.startswith(('RivercrestResort','ValleyPark','Splashworks','BlackwaterSports','PrivateRivercrestMonument')):return 9
        if folder.startswith(('NorthernReach','HighRidge')):return 11
        return 10
    return 10
# Prefer complete pieces to individual hinges, drawers, foliage parts etc., while retaining all.
def priority(a):
    name=a['name'].lower()
    partial=any(x in name for x in ('_part','_door_','_drawer_','_wheel_','branch_','_leaf_','_lod','_collision','_trim','_support','spline','segment'))
    whole_garden = department(a)==4 and (name.startswith(('tree_','shrub_')) or '_tree_' in name or '_bush_' in name)
    return (0 if whole_garden and a["root"]=="NeighborhoodMarketRealistic" else 1 if whole_garden else 2),partial,a['root'].lower(),name,a['path']
def build(inv, previous=None):
    rooms=[dict(name=n,items=[]) for n in ROOMS]
    assets=inv['assets'];seen=set()
    for a in assets:
        assert a['path'].startswith('/Game/') and a['path'] not in seen and a['kind'] in ('static','skeletal')
        seen.add(a['path']);rooms[department(a)]['items'].append(dict(a))
    known={a['path']:a['id'] for r in (previous or {}).get('rooms',[]) for a in r['items']}
    assert len(set(known.values()))==len(known) and set(known)<=seen
    i=max([int(v[1:]) for v in known.values()] or [0])
    for room in rooms:
        room['items'].sort(key=priority)
        for a in room['items']:
            if a['path'] in known:a['id']=known[a['path']]
            else:
                i+=1;a['id']=f'A{i:04d}'
    ids={a['id'] for r in rooms for a in r['items']}
    assert len(ids)==inv['stats']['total']==len(seen)
    return dict(total=len(ids),rooms=rooms,page_size=12)
if __name__=='__main__':
    source,dest=map(Path,sys.argv[1:3])
    previous=json.loads(dest.read_text(encoding='utf-8-sig')) if dest.exists() else None
    c=build(json.loads(source.read_text(encoding='utf-8-sig')),previous)
    dest.write_text(json.dumps(c,indent=2),encoding='utf-8')
    print('TOTAL',c['total'])
    for i,r in enumerate(c['rooms']):print(i,r['name'],len(r['items']), 'pages',(len(r['items'])+11)//12)
