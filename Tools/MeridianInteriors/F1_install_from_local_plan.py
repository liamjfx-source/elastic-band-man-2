import pathlib,json,hashlib,math,collections,os,unreal as u
P=pathlib.Path(u.Paths.project_dir()).resolve()
rpath=pathlib.Path(os.environ['EBM_FIXTURE_PLAN']).resolve(); STAGE=rpath.parent
assert hashlib.sha256(rpath.read_bytes()).hexdigest()==os.environ['EBM_FIXTURE_PLAN_SHA256'].lower()
r=json.loads(rpath.read_text());assert len(r['placements'])==1736
assert pathlib.Path(u.Paths.project_dir()).resolve()==P
E=u.get_editor_subsystem(u.EditorAssetSubsystem);L=u.get_editor_subsystem(u.LevelEditorSubsystem);A=u.get_editor_subsystem(u.EditorActorSubsystem);W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
V=u.Vector
def filehash(mapname):
    path=str((P/'Content'/(mapname[6:]+'.umap')).resolve())
    return hashlib.sha256(pathlib.Path('\\\\?\\'+path).read_bytes()).hexdigest()
def package():return W.get_editor_world().get_path_name().split('.')[0]
def transform(loc,yaw,scale):
    try:return u.Transform(location=V(*loc),rotation=u.Rotator(yaw=yaw),scale=V(*scale))
    except Exception:
        t=u.Transform();t.set_editor_property('translation',V(*loc));t.set_editor_property('rotation',u.Rotator(yaw=yaw).quaternion());t.set_editor_property('scale3d',V(*scale));return t
src,dst=r['source'],r['target']; revision=dst.rsplit('_',1)[-1]; assert revision in ('F1','F2')
assert not W.get_game_world() and len(dst)<260 and src!=dst and filehash(src)==r['source_sha256']
assert not E.does_asset_exist(dst)
assert L.load_level(src) and package()==src and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
actors=A.get_all_level_actors();assert len(actors)==10860,len(actors)
tags=lambda a:{str(s) for s in a.get_editor_property('tags')}
assert sum('EBM_INTERIOR_STREET' in tags(a) for a in actors)==138
assert sum('EBM_INTERIOR_MAKER' in tags(a) for a in actors)==6
assert sum('EBM_MERIDIAN_FUTURE' in tags(a) for a in actors)==964
assert not any('EBM_INTERIOR_FURNITURE' in tags(a) for a in actors)
meshes={};batches=collections.defaultdict(list);proxies=[]
for q in r['placements']:
    alias=q['alias'];info=r['assets'][alias]
    if alias not in meshes:
        mesh=E.load_asset(info['path']);assert isinstance(mesh,u.StaticMesh),alias
        box=mesh.get_bounding_box();actual=[box.min.x,box.min.y,box.min.z,box.max.x,box.max.y,box.max.z]
        assert all(abs(a-b)<.01 for a,b in zip(actual,info['min_cm']+info['max_cm'])),alias
        meshes[alias]=mesh
    batches[alias].append(transform(q['location'],q['yaw'],[1,1,1]))
    proxies.append(q)
assert len(batches)==14
cube=E.load_asset('/Engine/BasicShapes/Cube.Cube');assert isinstance(cube,u.StaticMesh)
box=cube.get_bounding_box();dims=[box.max.x-box.min.x,box.max.y-box.min.y,box.max.z-box.min.z]
assert all(abs(v-100.)<.01 for v in dims)
assert all(abs(v)<.01 for v in [(box.max.x+box.min.x)/2,(box.max.y+box.min.y)/2,(box.max.z+box.min.z)/2])
proxy_transforms=[transform(q['blocker_center'],q['yaw'],[v/100. for v in q['blocker_size_cm']]) for q in proxies]
assert len(proxy_transforms)==1736
assert not E.does_asset_exist(dst)
clone=E.duplicate_asset(src,dst);assert clone and E.save_loaded_asset(clone,False) and L.load_level(dst) and package()==dst
assert len(A.get_all_level_actors())==10860
cls=u.load_class(None,'/Script/ElasticBandManV2.EBMMeridianFurniture');assert cls
a=A.spawn_actor_from_class(cls,V(0,0,0),u.Rotator())
assert a
a.set_actor_label('Meridian | physical furnished interiors '+revision+'')
a.set_folder_path('Meridian 2526/Interiors/'+revision+'')
a.set_editor_property('tags',[u.Name('EBM_INTERIOR_FURNITURE')])
for k,transforms in sorted(batches.items()):
    n=a.add_visual_batch(meshes[k],transforms);assert n==len(transforms),(k,n,len(transforms))
    u.log('EBM_F1_BATCH '+k+' '+str(n))
assert a.count_visual_instances()==1736 and a.add_blocker_batch(cube,proxy_transforms)==1736
assert a.count_blocker_instances()==1736 and len(A.get_all_level_actors())==10861
assert L.save_current_level() and package()==dst and filehash(src)==r['source_sha256']
receipt={'source':src,'source_sha256':r['source_sha256'],'new_map':dst,'new_map_sha256':filehash(dst),'plan_sha256':hashlib.sha256(rpath.read_bytes()).hexdigest(),'count':1736,'room_count':len(set(q['address'] for q in r['placements'])),'batch_count':len(batches),'native_fit_only':True,'collision_validation_pending':True}
with (STAGE/(revision+'_installed.json')).open('x',encoding='utf8') as f:json.dump(receipt,f,indent=2)
u.log('EBM_F1_INSTALLED '+str(receipt))
