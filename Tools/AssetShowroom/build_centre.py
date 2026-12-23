"""Native successor-map authoring for a temporary, twelve-department exhibition centre."""
import json, math, hashlib, collections
from pathlib import Path
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AssetShowroomCandidate-20261223'
S=R/'Saved'; rec=json.loads((S/'AstraStorefrontReceipt.json').read_text(encoding='utf-8-sig'))
cat=json.loads((S/'AssetShowroomCatalog.json').read_text(encoding='utf-8-sig'))
src=rec['map'];dst=src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomA'
assert hashlib.sha256(Path(chr(92)*2+'?'+chr(92)+str(R/'Content'/(src[6:]+'.umap'))).read_bytes()).hexdigest().upper()==rec['sha256']
E=u.get_editor_subsystem(u.EditorAssetSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem)
A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert E.does_asset_exist(src) and not E.does_asset_exist(dst)
m=E.duplicate_asset(src,dst);assert m and E.save_loaded_asset(m,False) and L.load_level(dst)
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==dst
V=u.Vector
def trace(x,y,z0,z1,ignore=()):
    for complex_query in (False,True):
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z0),V(x,y,z1),u.Name('Pawn'),complex_query,list(ignore),u.DrawDebugTrace.NONE,True)
        if not h:continue
        t=h.to_tuple()
        if t[0] and not t[1] and t[9]:
            return dict(z=float(t[5].z),normal=float(t[7].z),actor=t[9].get_actor_label())
    return None
control=trace(4838,59047,2500,1600)
assert control and control['normal']>.5,('collision scene unavailable',control)
# Pick a genuinely empty portion of the South Link grassland, adjacent to the road-connected town.
actors=A.get_all_level_actors(); blocks=[]
for a in actors:
    c,e=a.get_actor_bounds(False)
    if e.x<8500 and e.y<8500 and e.z>12:
        blocks.append((a,c,e))
options=[]
for x in (33000,42000,51000,60000,68000):
    for y in (-8400,-5100,-1800,1800):
        hits=[trace(x+dx,y+dy,1800,-900) for dx in (-4900,-2450,0,2450,4900) for dy in (-3700,-1850,0,1850,3700)]
        if not all(h and h['normal']>.7 for h in hits):continue
        z=[h['z'] for h in hits]
        if max(z)-min(z)>400:continue
        obstacles=[]
        for a,c,e in blocks:
            if abs(c.x-x)<4950+e.x and abs(c.y-y)<3750+e.y and c.z+e.z>max(z)+35 and c.z-e.z<max(z)+800:
                label=a.get_actor_label()
                if any(k in label.lower() for k in ('grassland','ground tile','terrain','landscape','ground slab')):continue
                obstacles.append(label)
        approaches=[trace(x,y-3850,1800,-900),trace(x,y-4700,1800,-900),trace(x,y-5600,1800,-900)]
        if not all(h and h['normal']>.7 for h in approaches):continue
        score=(max(z)-min(z))+len(obstacles)*10000
        options.append(dict(x=x,y=y,min_z=min(z),max_z=max(z),obstacles=obstacles,approaches=approaches,score=score))
options.sort(key=lambda r:r['score'])
# Alternative annex extends out from the grassland edge, retaining existing terrain and structures.
safe=next((r for r in options if not r['obstacles']),None)
annex=False
if safe:
    X,Y=safe['x'],safe['y']; Z=safe['max_z']+30
else:
    X,Y=51000,-16900; annex=True
    edge=[trace(x,-12600,1600,-1000) for x in (X-500,X,X+500)]
    assert all(h and h['normal']>.7 for h in edge),('annex edge missing',edge,options[:3])
    Z=max(h['z'] for h in edge)+28
    safe=dict(x=X,y=Y,min_z=-500,max_z=Z-30,obstacles=[],approaches=edge,score=0)
    # Check original footprint is void or open; avoid any existing substantial actor.
    for a,c,e in blocks:
        if abs(c.x-X)<4950+e.x and abs(c.y-Y)<3750+e.y and c.z+e.z>Z-30 and c.z-e.z<Z+800:
            assert any(k in a.get_actor_label().lower() for k in ('grassland','ground tile','terrain','landscape')),('annex obstruction',a.get_actor_label())
u.log('EBM_SHOWROOM_SITE_CHOSEN '+json.dumps(dict(site=safe,annex=annex,floor=Z)))
root='/Game/Generated/ValleyPark/Arcade/'
palette={k:E.load_asset(root+'M_RivercrestArcade_'+k) for k in ('Blue','Cream','Slate','Tile','Timber','Glass')}
palette.update({k:E.load_asset('/Game/Generated/RivercrestResortB/M_Dry'+k) for k in ('White','Gold','Mint','Steel')})
assert all(palette.values()),[k for k,v in palette.items() if not v]
cube=E.load_asset('/Engine/BasicShapes/Cube.Cube');assert cube
made=[]
def obj(cls,label,xyz,rot=u.Rotator()):
    a=A.spawn_actor_from_class(cls,V(*xyz),rot);assert a
    a.set_actor_label(label);a.set_folder_path('Temporary Asset Centre')
    a.set_editor_property('tags',[u.Name('EBM_ASSET_SHOWROOM'),u.Name('EBM_TREE_TRUNK_EXCLUDE')])
    made.append(a);return a
def box(label,dx,dy,dz,sx,sy,sz,mat,solid=True,tags=(),rot=u.Rotator()):
    a=obj(u.StaticMeshActor,label,(X+dx,Y+dy,Z+dz),rot)
    a.set_actor_scale3d(V(sx/100,sy/100,sz/100))
    c=a.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(cube);c.set_material(0,palette[mat])
    c.set_editor_property('use_default_collision',False);c.set_collision_profile_name(u.Name('BlockAll' if solid else 'NoCollision'));a.set_actor_enable_collision(solid)
    a.set_editor_property('tags',a.get_editor_property('tags')+[u.Name(t) for t in tags])
    return a
def sign(label,text,dx,dy,dz,size=58,color=u.Color(255,245,210,255),yaw=-90):
    a=obj(u.TextRenderActor,label,(X+dx,Y+dy,Z+dz),u.Rotator(yaw=yaw))
    c=a.get_component_by_class(u.TextRenderComponent);c.set_text(text);c.set_world_size(size);c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER);c.set_text_render_color(color)
    a.set_actor_enable_collision(False);return a
# Solid foundation to below the lowest surveyed support; not a floating floor.
bottom=min(-450.,safe['min_z']-80)
thick=Z-bottom
box('Asset Centre | structural foundation',0,0,-thick/2,9800,7400,thick,'Slate',True,('EBM_MAP_BUILDING',))
box('Asset Centre | polished exhibition floor',0,0,-5,9700,7300,10,'Tile',True)
# Exterior gallery: clear central entrances at both north and south.
for side in (-1,1):
    box('Asset Centre | side wall '+str(side),side*4850,0,330,40,7300,660,'Cream')
    for wing in (-1,1):
        box('Asset Centre | glazed end wall '+str((side,wing)),wing*2650,side*3650,335,4300,40,670,'Cream')
    box('Asset Centre | entrance canopy header '+str(side),0,side*3650,560,1000,90,220,'Blue')
    for dx in (-475,475):box('Asset Centre | entrance column',dx,side*3650,230,70,110,460,'Steel')
    sign('Asset Centre | exterior name','FRANKIE\'S ASSET CENTRE',0,side*3705,610,85,u.Color(255,242,170,255),yaw=90 if side==1 else -90)
box('Asset Centre | roof',0,0,705,9850,7450,70,'Slate')
# Feature lighting and bright ceiling panels by department; all decorative geometry uses existing art palette.
for i,r in enumerate(cat['rooms']):
    cx=(i%4-1.5)*2400;cy=(i//4-1)*2400
    for dx in (-1100,1100):
        box('Asset Centre | colour aisle stripe '+str(i),cx+dx,cy,2,24,2200,3,'Mint' if i%2 else 'Blue',False)
    box('Asset Centre | section header panel '+str(i),cx,cy+1050,460,2100,65,135,'Blue' if i%2 else 'Slate',False)
    sign('Asset Centre | department '+str(i),r['name']+'  /  '+str(len(r['items']))+' models',cx,cy+1008,478,55,u.Color(255,245,220,255))
    for n in range(12):
        dx=cx+(n%4-1.5)*500.;dy=cy+(n//4-1.)*480.+120
        box('Asset Centre | display plinth '+str((i,n)),dx,dy,25,330,330,50,'White')
        box('Asset Centre | pedestal accent '+str((i,n)),dx,dy,5,345,345,10,'Mint' if i%2 else 'Gold',False)
    for q,dx,text in [(-1,-680,'<  PREVIOUS'),(1,680,'NEXT  >')]:
        box('Asset Centre | page pad '+str((i,q)),cx+dx,cy-950,3,260,200,6,'Blue' if q<0 else 'Mint',False)
        sign('Asset Centre | pad sign '+str((i,q)),text,cx+dx,cy-1045,62,27,u.Color(255,250,230,255))
    for dx in (-550,550):
        box('Asset Centre | ceiling LED fixture '+str(i),cx+dx,cy,660,520,140,24,'White',False)
        a=obj(u.PointLight,'Asset Centre | display illumination '+str(i),(X+cx+dx,Y+cy,Z+625))
        c=a.get_component_by_class(u.PointLightComponent);c.set_editor_property('intensity',18000.0);c.set_editor_property('attenuation_radius',1800.0);c.set_editor_property('cast_shadows',False);c.set_editor_property('light_color',u.Color(245,250,255,255))
# Actual ramp follows the original measured terrain at its endpoint. Wide walkable approach on north for the annex; south otherwise.
if annex:
    # North edge from y -13200 to grassland y -12600.
    y0,y1=-13200,-12600;ground=safe['approaches'][1]['z']
else:
    y0,y1=Y-3650,Y-5600; ground=safe['approaches'][-1]['z']
dy=y1-y0;rise=ground+5-Z
length=math.hypot(dy,rise)
angle=math.degrees(math.atan2(rise,dy))
# Use standard cube with a pitch about Y after orienting long axis to Y.
ramp=obj(u.StaticMeshActor,'Asset Centre | entrance approach ramp',(X,(y0+y1)/2,(Z+ground+5)/2-12),u.Rotator(pitch=math.degrees(math.atan2(rise,abs(dy))),yaw=90 if dy>0 else -90))
c=ramp.get_component_by_class(u.StaticMeshComponent);c.set_static_mesh(cube);c.set_material(0,palette['Tile']);ramp.set_actor_scale3d(V(length/100,850/100,.24));c.set_collision_profile_name(u.Name('BlockAll'))
# Keep a marker at the actual entrance, outside the roof for developer travel.
marker=obj(u.TargetPoint,'Asset Centre origin',(X,Y,Z));marker.set_editor_property('tags',[u.Name('EBM_ASSET_SHOWROOM_ORIGIN')])
pin=obj(u.TargetPoint,'Frankie Asset Centre map pin',(X,y1,ground+5));pin.set_editor_property('tags',[u.Name('EBM_MAP_LANDMARK'),u.Name('EBM_MAP_LABEL=Asset Centre'),u.Name('EBM_MAP_CATEGORY=Shop')])
sign('Asset Centre | instructions',str(cat['total'])+' REAL 3D MODELS  |  WALK INTO A DEPARTMENT\nSTEP ON NEXT / PREVIOUS  |  P TO SAVE NEAREST MODEL',0,0,570,62,u.Color(255,248,215,255))
# Verify standing capsule on main floor, in each room at front, between displays, and inside the entrance.
def clear(x,y):
    hit=trace(x,y,Z+35,Z-70)
    if not hit or abs(hit['z']-Z)>4 or hit['normal']<.9:return False
    p=V(x,y,Z+98)
    h=u.SystemLibrary.capsule_trace_single_by_profile(world,p,V(x,y,Z+98.5),38,90,u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
    return not h
checks=[(X,Y),(X,Y-3500),(X,Y+3500)]
for i in range(12):
    cx=X+(i%4-1.5)*2400;cy=Y+(i//4-1)*2400
    checks += [(cx,cy-700),(cx,cy+120),(cx,cy+720)]
proof=[dict(x=x,y=y,clear=clear(x,y)) for x,y in checks]
assert all(r['clear'] for r in proof),('showroom aisle obstructed',[r for r in proof if not r['clear']])
assert L.save_current_level()
out=dict(source=src,map=dst,base_sha256=rec['sha256'],origin=[X,Y,Z],annex=annex,site=safe,assets=cat['total'],rooms=[dict(name=r['name'],count=len(r['items'])) for r in cat['rooms']],floor_checks=proof,actors=len(made),entrance=[X,y1,ground+105],spawn=[X-3600,Y-2400-700,Z+105])
(S/'AssetShowroomReceipt.json').write_text(json.dumps(out,indent=2),encoding='utf-8')
u.log('EBM_SHOWROOM_MAP_PASS '+str(len(made))+' actors '+str(len(proof))+' clear floor checks')
