"""Add missing actual spotlights under existing glowing Rivercrest path lamps.
UE 5.9, private isolated project only. No existing actors/assets modified.
"""
import os, sys
from pathlib import Path
import unreal as u
sys.path.insert(0,str(Path(__file__).resolve().parent))
from native_pass import require, sha, save_report, package_path, snapshot, vec
from arcade_approach_rules import FOLDER, plan


def execute():
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    expected=os.environ.get('EBM_LIGHT_PROJECT','')
    require(expected and root==Path(expected).resolve() and root.name.startswith('WorldLightingCandidate-'),'Authorised isolated copy required')
    require(u.SystemLibrary.get_engine_version().startswith('5.9.'),'UE5.9 required')
    A=u.get_editor_subsystem(u.EditorActorSubsystem); W=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    E=u.get_editor_subsystem(u.EditorAssetSubsystem); L=u.get_editor_subsystem(u.LevelEditorSubsystem)
    require(not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages() and not u.EditorLoadingAndSavingUtils.get_dirty_content_packages(),'Stop PIE and finish unsaved work')
    world=W.get_editor_world();source=world.get_path_name().split('.')[0]
    source_file=package_path(root,source);original=sha(source_file)
    require(original==os.environ.get('EBM_LIGHT_SOURCE_SHA','').lower(),'Explicit current donor map hash required')
    report=Path(os.environ['EBM_LIGHT_REPORT']);require(report.is_absolute() and not report.exists(),'Fresh private receipt required')
    actors=A.get_all_level_actors(); rows=[]
    for a in actors:
        if str(a.get_folder_path())!=FOLDER:continue
        c=a.get_component_by_class(u.StaticMeshComponent)
        if not c:continue
        mesh=c.get_editor_property('static_mesh');mat=c.get_material(0)
        if not mesh or not mat:continue
        _,extent=a.get_actor_bounds(False)
        rows.append(dict(label=a.get_actor_label(),path=a.get_path_name(),folder=FOLDER,
            tags=[str(x) for x in a.get_editor_property('tags')],position=vec(a.get_actor_location()),size=vec(extent*2),
            mesh=mesh.get_path_name(),material=mat.get_path_name()))
    _,lights=snapshot(actors); results=plan(rows,lights)
    V=u.Vector
    # Floor at each lamp base and a clear downward beam corridor. Do not alter
    # terrain or move poles to force acceptance. Missing native support is a skip.
    for r in results:
        if r['status']!='candidate':continue
        x,y,z=r['base_cm']; px,py,pz=r['position_cm']
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(x,y,z+35),V(x,y,z-45),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
        q=h.to_tuple() if h else ()
        if not (len(q)>=11 and q[0] and not q[1] and abs(q[5].z-z)<=25 and q[7].z>=.8):
            r['status']='ground_support_review';continue
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(px,py,pz),V(px,py,pz-200),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
        if h and h.to_tuple()[0]:r['status']='beam_obstruction_review'
    selected=[r for r in results if r['status']=='candidate']
    if not selected:
        save_report(report,dict(source=source,source_sha256=original,fixtures=results,status='no_eligible_repairs'));return
    dest=source+'_ApproachLighting_'+original[:8]; dest_file=package_path(root,dest)
    require(not E.does_asset_exist(dest) and not dest_file.exists(),'Existing successor: refuse overwrite')
    m=E.duplicate_asset(source,dest);require(m and E.save_loaded_asset(m,False) and L.load_level(dest),'Clone failed')
    require(W.get_editor_world().get_path_name().split('.')[0]==dest,'Wrong map loaded')
    def transforms():return {a.get_path_name():[vec(a.get_actor_location()),vec(a.get_actor_scale3d()),str(a.get_actor_rotation())] for a in A.get_all_level_actors()}
    before=transforms();_,old_lights=snapshot(A.get_all_level_actors());created=[]
    for i,r in enumerate(selected,1):
        a=A.spawn_actor_from_class(u.SpotLight,V(*r['position_cm']),u.Rotator(pitch=-90));require(a,'Spotlight spawn failed')
        a.set_actor_label('EBM Arcade Approach Safety Light %03d'%i);a.set_folder_path('EBM Missing Lighting/Rivercrest')
        a.set_editor_property('tags',[u.Name('EBM_LIGHTING_026C'),u.Name('EBM_MANUAL')]);a.set_actor_enable_collision(False)
        c=a.get_component_by_class(u.SpotLightComponent);require(c,'Spotlight component missing')
        for k,v in dict(mobility=u.ComponentMobility.MOVABLE,intensity_units=u.LightUnits.LUMENS,intensity=1800.,attenuation_radius=650.,use_temperature=True,temperature=3000.,cast_shadows=False,inner_cone_angle=35.,outer_cone_angle=60.).items():c.set_editor_property(k,v)
        require(abs(c.get_editor_property('intensity')-1800.)<.1,'Intensity readback failed')
        r['new_light']=a.get_path_name();created.append(a.get_path_name())
    after=transforms();require(all(after.get(k)==v for k,v in before.items()),'Existing actor moved')
    _,new_lights=snapshot(A.get_all_level_actors());by_path={r['path']:r for r in new_lights}
    require(all(by_path.get(r['path'])==r for r in old_lights),'Existing light changed')
    require(sha(source_file)==original and L.save_current_level() and sha(source_file)==original,'Save/source preservation failed')
    save_report(report,dict(source=source,source_sha256=original,map=dest,sha256=sha(dest_file),fixtures=results,created=created,status='placement_pending_native_visual_review'))

if __name__=='__main__':execute()
