"""Install measured Astra store displays into a new copy of the verified private world."""
import json,math,sys,hashlib
from pathlib import Path
import unreal as u
HERE=Path(__file__).resolve().parent
sys.path.insert(0,str(HERE))
from geometry import catalogue
from displays import pieces
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AstraStorefrontCandidate-20261222'
S=R/'Saved'; base=json.loads((S/'UnifiedAtlasReleaseReceipt.json').read_text(encoding='utf-8-sig'))
survey=json.loads((S/'AstraStorefrontSurvey.json').read_text(encoding='utf-8-sig'))
src=base['map']; assert survey['map']==src
assert hashlib.sha256(Path(chr(92)*2+'?'+chr(92)+str(R/'Content'/(src[6:]+'.umap'))).read_bytes()).hexdigest().upper()==base['sha256']
dst=src.rsplit('/',1)[0]+'/AlpineSkiTradeRivercrestResortArcadeAllRidesShopArtB'
E=u.get_editor_subsystem(u.EditorAssetSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem)
L=u.get_editor_subsystem(u.LevelEditorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)

assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
assert E.does_asset_exist(src) and not E.does_asset_exist(dst)
m=E.duplicate_asset(src,dst);assert m and E.save_loaded_asset(m,False) and L.load_level(dst)
world=W.get_editor_world();assert world.get_path_name().split('.')[0]==dst
actors=A.get_all_level_actors(); byname={a.get_actor_label():a for a in actors}
V=u.Vector
def trace(x,y,z,ignore=()):
    h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z+45),V(x,y,z-65),u.Name('Pawn'),False,list(ignore),u.DrawDebugTrace.NONE,True)
    if not h:return None
    t=h.to_tuple()
    if t[0] and not t[1] and t[7].z>.85 and t[9]:return t[5].z,t[9].get_actor_label()
def assert_floor(x,y,z,what):
    hit=trace(x,y,z);assert hit and abs(hit[0]-z)<4 and what in hit[1],(x,y,z,hit,what)
    return hit[0]
def clear(x,y,z):
    p=V(x,y,z+98)
    h=u.SystemLibrary.capsule_trace_single_by_profile(world,p,V(x,y,z+98.5),38.,90.,u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
    return not h
# These coordinates were measured in the source world; entrance and center remain open.
jobs=[dict(store='Larch Bakery',layout='BreadWindow',origin=(837,56676,2265),yaw=90,floor='Larch Bakery timber floor',replace='Larch Bakery counter (-188, 151)'),
      dict(store='Larch Bakery',layout='Bakery',origin=(844,56375,2265),yaw=90,floor='Larch Bakery timber floor',replace='Larch Bakery bread (-181, -150)'),
      dict(store='Larch Bakery',layout='BakeBoard',origin=(1245,56280,2265),yaw=90,floor='Larch Bakery timber floor'),
      dict(store='Riverside Coffee',layout='CoffeeBar',origin=(24470,7740,65.49),yaw=180,floor='Riverside Coffee building footprint',replace='Riverside Coffee furnished counter')]
checks=[(1300,56525,2265),(1200,56525,2265),(1100,56525,2265),(1030,56525,2265),
        (1050,56676,2265),(1050,56375,2265),(24700,8480,65.49),(24700,8260,65.49),(24700,8000,65.49),(24470,7880,65.49)]
# Preserve the original interaction spaces; do not accept an already blocked baseline as proof.
pre=[dict(position=p,clear=clear(*p)) for p in checks]
assert all(r['clear'] for r in pre),('existing aisle baseline blocked',pre)
catalog={}
for group in ('Fittings','Stock','Service'):
    result,_=catalogue(group);catalog.update(result)
cache=R.parent/'AstraStorefrontGLB-20261222'
asset_root='/Game/Generated/AstraStorefrontsB'
assert not E.does_directory_exist(asset_root)
meshes={}; materials={}; imported=[]
def get_mesh(name):
    if name in meshes:return meshes[name]
    data=catalog[name]
    path=asset_root+'/'+data.family+'/'+name
    task=u.AssetImportTask()
    for attr,val in dict(filename=str(cache/(name+'.glb')),destination_path=path,automated=True,save=True,replace_existing=False).items():task.set_editor_property(attr,val)
    u.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    found=[E.load_asset(a) for a in E.list_assets(path,recursive=True,include_folder=False)]
    found=[a for a in found if isinstance(a,u.StaticMesh)]
    assert len(found)==1,(name,[a.get_name() for a in found])
    mesh=found[0]
    assert mesh.get_num_triangles(0)>0,name
    meshes[name]=mesh;imported.append(name)
    return mesh
def place(job,item,index,z):
    name=item.asset; data=catalog[name];mesh=get_mesh(name)
    yaw=job['yaw']; theta=math.radians(yaw); c,s=math.cos(theta),math.sin(theta)
    dx,dy=-item.right,item.back
    x=job['origin'][0]+dx*c-dy*s;y=job['origin'][1]+dx*s+dy*c
    p=V(x,y,z+item.up)
    a=A.spawn_actor_from_class(u.StaticMeshActor,p,u.Rotator(yaw=0))
    assert a,name
    a.set_actor_label(job['store']+' | Astra '+job['layout']+' '+str(index)+' '+name)
    a.set_folder_path('Astra Storefronts/'+job['store'])
    a.set_editor_property('tags',[u.Name('EBM_ASTRA_STOREFRONT')])
    comp=a.get_component_by_class(u.StaticMeshComponent);comp.set_static_mesh(mesh)
    mat=comp.get_material(0);assert mat,('missing material',name)
    if data.family in materials:comp.set_material(0,materials[data.family])
    else:materials[data.family]=mat
    b,e=a.get_actor_bounds(False); actual=(2*e.x,2*e.y,2*e.z)
    assert max(abs(q-r) for q,r in zip(actual,data.size))<1.2,(name,'wrong asset dimensions',actual,data.size)
    assert abs(b.z-e.z-p.z)<1.2,(name,'not ground pivot',b.z-e.z,p.z)
    a.set_actor_rotation(u.Rotator(yaw=yaw+item.angle),False)
    comp.set_editor_property('use_default_collision',False)
    comp.set_collision_profile_name(u.Name('NoCollision'));a.set_actor_enable_collision(False)
    if index==0:
        # Collision uses the engine cube's verified simple shape; visual art stays undistorted.
        cube=E.load_asset('/Engine/BasicShapes/Cube.Cube');assert cube
        collider=A.spawn_actor_from_class(u.StaticMeshActor,V(p.x,p.y,p.z+actual[2]*.5),u.Rotator(yaw=yaw+item.angle))
        collider.set_actor_label(a.get_actor_label()+' collision')
        collider.set_folder_path('Astra Storefronts/'+job['store'])
        collider.set_editor_property('tags',[u.Name('EBM_ASTRA_STOREFRONT_COLLISION')])
        cc=collider.get_component_by_class(u.StaticMeshComponent);cc.set_static_mesh(cube)
        collider.set_actor_scale3d(V(*(v/100 for v in actual)))
        cc.set_editor_property('use_default_collision',False)
        cc.set_collision_profile_name(u.Name('BlockAll'));collider.set_actor_enable_collision(True)
        cc.set_visibility(False);collider.set_actor_hidden_in_game(True)
        # Check collision exists at the exact authored height, independently from visual bounds.
        top=trace(p.x,p.y,p.z+actual[2])
        assert top and abs(top[0]-(p.z+actual[2]))<2 and top[1]==collider.get_actor_label(),(name,top)
    return dict(label=a.get_actor_label(),asset=name,position=[p.x,p.y,p.z],yaw=yaw+item.angle,dimensions_cm=list(actual),collision=index==0)
placed=[]; replaced=[]
for j in jobs:
    x,y,z=j['origin'];z=assert_floor(x,y,z,j['floor'])
    if 'replace' in j:
        old=byname[j['replace']]
        assert old.get_actor_label()==j['replace']
        comp=old.get_component_by_class(u.StaticMeshComponent)
        assert str(comp.get_collision_profile_name())=='NoCollision'
        assert not any('INTERACT' in str(t).upper() for t in old.get_editor_property('tags'))
        assert A.destroy_actor(old);replaced.append(j['replace'])
    for i,item in enumerate(pieces(j['layout'])):
        placed.append(place(j,item,i,z))
post=[dict(position=p,clear=clear(*p)) for p in checks]
assert all(r['clear'] for r in post),('new display blocked aisle',post)
assert len(replaced)==3 and len(placed)==25,(len(replaced),len(placed))
assert L.save_current_level()
receipt=dict(source=src,map=dst,original_sha256=base['sha256'],placements=placed,imported=imported,replaced=replaced,pre=pre,post=post)
(S/'AstraStorefrontReceipt.json').write_text(json.dumps(receipt,indent=2),encoding='utf-8')
u.log('EBM_STORE_NATIVE_PASS '+str(len(placed))+' placements '+str(len(imported))+' unique meshes '+str(len(post))+' clear aisle checks')
