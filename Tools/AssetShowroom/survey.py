"""Inventory installed 3D model packages and survey possible showroom sites in current map."""
from pathlib import Path
import json,math,collections
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AssetShowroomCandidate-20261223'
S=R/'Saved'
reg=u.AssetRegistryHelpers.get_asset_registry()
reg.search_all_assets(True)
assets=[]
for cls,kind in [('StaticMesh','static'),('SkeletalMesh','skeletal')]:
    path=u.TopLevelAssetPath('/Script/Engine',cls)
    rows=reg.get_assets_by_class(path,False)
    for a in rows:
        package=str(a.package_name)
        if not package.startswith('/Game/'):continue
        name=str(a.asset_name)
        assets.append(dict(path=package+'.'+name,name=name,kind=kind,root=package.split('/')[2]))
assets.sort(key=lambda a:(a['root'],a['name'].lower(),a['path']))
assert len(assets)==len({a['path'] for a in assets}) and len(assets)>100
stats=dict(total=len(assets),static=sum(a['kind']=='static' for a in assets),skeletal=sum(a['kind']=='skeletal' for a in assets),roots=dict(collections.Counter(a['root'] for a in assets)))
(S/'AssetShowroomInventory.json').write_text(json.dumps(dict(stats=stats,assets=assets),indent=2),encoding='utf-8')
u.log('EBM_SHOWROOM_INVENTORY_PASS '+json.dumps(stats))
# Separate world survey. Does not save or edit the old map.
rec=json.loads((S/'AstraStorefrontReceipt.json').read_text(encoding='utf-8-sig'));src=rec['map']
L=u.get_editor_subsystem(u.LevelEditorSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert L.load_level(src) and not W.get_game_world()
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==src
V=u.Vector
def trace(x,y):
    h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,50000),V(x,y,-15000),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
    if not h:return None
    t=h.to_tuple()
    if t[0] and not t[1] and t[9]:
        return dict(z=round(t[5].z,2),normal=round(t[7].z,3),actor=t[9].get_actor_label())
    return None
# Actual footprint center and 25 floor locations; prefer near South Link and flat.
centers=[(x,y) for x in (34000,44000,54000,64000,74000,84000,94000,104000,114000) for y in (5000,29000,38000,-5000)]
scenes=[]
for x,y in centers:
    hits=[trace(x+dx,y+dy) for dx in (-5000,-2500,0,2500,5000) for dy in (-3800,-1900,0,1900,3800)]
    if any(not h for h in hits):continue
    z=[h['z'] for h in hits]
    names=collections.Counter(h['actor'] for h in hits)
    scenes.append(dict(x=x,y=y,min_z=min(z),max_z=max(z),delta=max(z)-min(z),min_normal=min(h['normal'] for h in hits),floor_labels=dict(names),center=hits[12],approach=[trace(x,y-4200),trace(x,y-5000),trace(x,y-6000)]))
scenes.sort(key=lambda r:r['delta']+max(0,.9-r['min_normal'])*10000)
# Close assets for the best survey candidates, excluding very large terrain surfaces.
for r in scenes[:12]:
    nearby=[]
    for a in A.get_all_level_actors():
        box,e=a.get_actor_bounds(False)
        if abs(box.x-r['x'])<5300+e.x and abs(box.y-r['y'])<4100+e.y and e.x<10000 and e.y<10000 and box.z+e.z>r['max_z']+20 and e.z>6:
            nearby.append(dict(label=a.get_actor_label(),center=[round(v,1) for v in (box.x,box.y,box.z)],extent=[round(v,1) for v in (e.x,e.y,e.z)]))
    r['nearby']=nearby
(S/'AssetShowroomSiteSurvey.json').write_text(json.dumps(dict(map=src,candidates=scenes),indent=2),encoding='utf-8')
u.log('EBM_SHOWROOM_SITE_PASS '+str(len(scenes)))
