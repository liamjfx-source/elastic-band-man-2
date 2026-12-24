"""Reproduce the owner's saved F111 waiting room on a *new* successor map.

Requires installed original content, no third-party binaries are distributed.
Run with UnrealEditor-Cmd -run=pythonscript -script=<this file>.
"""
import hashlib,json,traceback
from pathlib import Path
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
S=R/'Saved'; manifest=Path(__file__).with_name('waiting_room_layout.json')
m=json.loads(manifest.read_text(encoding='utf-8-sig'))
src=m['source']; dst=m['destination']
E=u.get_editor_subsystem(u.EditorAssetSubsystem); L=u.get_editor_subsystem(u.LevelEditorSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
V=u.Vector
def digest(path): return hashlib.sha256(Path('\\\\?\\'+str(R/'Content'/(path[6:]+'.umap'))).read_bytes()).hexdigest().upper()
def tx(a):
 p=a.get_actor_location(); q=a.get_actor_rotation(); s=a.get_actor_scale3d()
 return [p.x,p.y,p.z,q.pitch,q.yaw,q.roll,s.x,s.y,s.z]
def close(t,g,tol=.015): return all(abs(x-y)<tol for x,y in zip(t,g))
def current(): return {a.get_name():a for a in A.get_all_level_actors()}
def tags(a): return [str(x) for x in a.tags]
def transform(a,t):
 a.set_actor_location(V(*t[:3]),False,False);a.set_actor_rotation(u.Rotator(pitch=t[3],yaw=t[4],roll=t[5]),False);a.set_actor_scale3d(V(*t[6:]))
 assert close(tx(a),t),(a.get_actor_label(),tx(a),t)
def run():
 assert digest(src)==m['source_sha256'],'F source map changed'
 practice=m['practice']; practice_exists=E.does_asset_exist(practice); ph=digest(practice) if practice_exists else m['practice_sha256']
 assert ph==m['practice_sha256'],'Practice map changed'
 assert not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages()
 assert not E.does_asset_exist(dst),'Successor already exists'
 new=E.duplicate_asset(src,dst);assert new and E.save_loaded_asset(new,False) and L.load_level(dst)
 orig=current();assert len(orig)==m['source_count'],len(orig)
 for k,x in m['remove'].items():
  a=orig[k];assert a.get_actor_label()==x['label'] and close(tx(a),x['transform']),k
 for k,pair in m['move'].items():
  a=orig[k];assert a.get_actor_label()==pair[0]['label'] and close(tx(a),pair[0]['transform']),k
 for k in m['remove']: assert A.destroy_actor(orig[k]),k
 for k,pair in m['move'].items(): transform(orig[k],pair[1]['transform'])
 created={}
 for k,x in m['add'].items():
  t=x['transform'];a=A.spawn_actor_from_class(u.StaticMeshActor,V(*t[:3]),u.Rotator(pitch=t[3],yaw=t[4],roll=t[5]));assert a
  a.set_actor_label(x['label']);a.set_folder_path(x['folder'])
  a.set_editor_property('tags',[u.Name(t) for t in x['tags']])
  c=a.get_component_by_class(u.StaticMeshComponent); mesh=E.load_asset(x['mesh']);assert isinstance(mesh,u.StaticMesh),x['mesh'];c.set_static_mesh(mesh)
  for i,mat in enumerate(x['materials']):
   if mat: c.set_material(i,E.load_asset(mat))
  c.set_editor_property('use_default_collision',x['default_collision']);c.set_collision_profile_name(u.Name(x['profile']))
  a.set_actor_enable_collision(x['actor_collision'])
  transform(a,t)
  b,e=a.get_actor_bounds(False);assert close([b.x,b.y,b.z,e.x,e.y,e.z],x['bounds'],.15),(x['label'],str(b),str(e))
  created[k]=a.get_name()
 allactors=current()
 assert len(allactors)==len(orig)-len(m['remove'])+len(m['add'])
 assert all(k in allactors for k in orig if k not in m['remove'])
 screen=[a for a in allactors.values() if 'EBM_F111_AMENITY_SCREEN_01' in tags(a)]
 assert len(screen)==2,[(a.get_actor_label(),tags(a)) for a in screen]
 benches=[a for a in allactors.values() if a.get_actor_label().startswith('AshenCut waiting bench')]
 wheelchairs=[a for a in allactors.values() if a.get_actor_label().startswith('F111 wheelchair Reception mobility bay')]
 tv=[a for a in allactors.values() if a.get_actor_label().startswith('Reception wall television') and a.get_component_by_class(u.StaticMeshComponent) and a.get_component_by_class(u.StaticMeshComponent).static_mesh and a.get_component_by_class(u.StaticMeshComponent).static_mesh.get_name()=='SM_TV']
 assert (len(benches),len(wheelchairs),len(tv))==(25,7,4)
 world=W.get_editor_world(); checks=[]
 for x,y in [(19020,-800),(19020,-1050),(19020,-1300),(19020,-1550),(19020,-1800),(19020,-1970),(19120,-1000),(19120,-1450),(19120,-1900),(19220,-1100),(19220,-1700),(19320,-1080)]:
  h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,50),V(x,y,-60),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
  if h:
   z=h.to_tuple()[5].z
   hit=u.SystemLibrary.capsule_trace_single_by_profile(world,V(x,y,z+100),V(x,y,z+101),38,90,u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
   clear=not hit
   checks.append(dict(x=x,y=y,z=z,clear=clear,blocker=hit.to_tuple()[9].get_actor_label() if hit and hit.to_tuple()[9] else None))
  else: checks.append(dict(x=x,y=y,clear=False,blocker='missing floor'))
 # Native clearance should pass the central aisle; report any obstruction elsewhere without silently changing Liam's placements.
 assert all(t['clear'] for t in checks[:6]),checks
 assert L.save_current_level()
 assert digest(src)==m['source_sha256'] and (not practice_exists or digest(practice)==ph)
 assert L.load_level(dst)
 allactors=current()
 assert len(allactors)==m['source_count']-len(m['remove'])+len(m['add'])
 for k,name in created.items(): assert close(tx(allactors[name]),m['add'][k]['transform']),k
 for k,pair in m['move'].items(): assert close(tx(allactors[k]),pair[1]['transform']),k
 receipt=dict(source=src,practice=practice,map=dst,sha256=digest(dst),source_sha256=digest(src),practice_sha256=ph,added=len(m['add']),removed=len(m['remove']),moved=len(m['move']),actors=len(allactors),benches=25,reception_tvs=4,wheelchairs=7,clearance=checks)
 (S/'HospitalWaitingRoomReceipt.json').write_text(json.dumps(receipt,indent=2))
 u.log('HOSPITAL_WAITING_ROOM_VERIFIED '+json.dumps(receipt))
try: run()
except:
 (S/'HospitalWaitingRoom.error.txt').write_text(traceback.format_exc())
 raise
