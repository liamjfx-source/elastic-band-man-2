"""UE5.9 editor-only inventory and isolated fixture placement.
Run survey first, then author measured room records, then stage on a copy.
No changes to existing lighting, global exposure, clocks, actors or live map.
"""
import hashlib
import json
import os
import re
import sys
from pathlib import Path
import unreal as u
sys.path.insert(0, str(Path(__file__).resolve().parent))
from ebm_light_coverage import plan


def require(ok, message):
    if not ok: raise RuntimeError(message)


def sha(path):
    h=hashlib.sha256()
    with path.open('rb') as f:
        for chunk in iter(lambda:f.read(1024*1024),b''): h.update(chunk)
    return h.hexdigest()


def save_report(path, data):
    path.parent.mkdir(parents=True,exist_ok=True)
    with path.open('x',encoding='utf-8') as f: json.dump(data,f,indent=2,allow_nan=False)


def package_path(root, name, suffix='.umap'):
    require(re.fullmatch(r'/Game/(?:[A-Za-z0-9_]+/)*[A-Za-z0-9_]+',name),'Invalid package path')
    return root/'Content'/(name[6:]+suffix)


def vec(v): return [float(v.x),float(v.y),float(v.z)]


def snapshot(actors):
    rows=[]; lights=[]
    for a in actors:
        p,e=a.get_actor_bounds(False)
        row={'label':a.get_actor_label(),'path':a.get_path_name(),'class':a.get_class().get_name(),
             'bounds_cm':vec(p-e)+vec(p+e),'tags':[str(x) for x in a.get_editor_property('tags')]}
        for c in a.get_components_by_class(u.LocalLightComponent):
            lights.append({'actor':row['label'],'path':c.get_path_name(),
                'location_cm':vec(c.get_world_location()),'radius_cm':float(c.get_editor_property('attenuation_radius')),
                'intensity':float(c.get_editor_property('intensity')),
                'tags':row['tags']+[str(x) for x in c.get_editor_property('component_tags')]})
        rows.append(row)
    return rows,lights


def main():
    mode=os.environ.get('EBM_LIGHT_MODE','survey')
    require(mode in ('survey','stage'),'Unknown mode')
    require(u.SystemLibrary.get_engine_version().startswith('5.9.'),'UE5.9 required')
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    expected=os.environ.get('EBM_LIGHT_PROJECT','')
    require(expected and root==Path(expected).resolve(),'Explicit authorised project path required')
    W=u.get_editor_subsystem(u.UnrealEditorSubsystem); A=u.get_editor_subsystem(u.EditorActorSubsystem)
    E=u.get_editor_subsystem(u.EditorAssetSubsystem); L=u.get_editor_subsystem(u.LevelEditorSubsystem)
    require(not W.get_game_world(),'Stop PIE in authorised copy first')
    require(not u.EditorLoadingAndSavingUtils.get_dirty_map_packages() and not u.EditorLoadingAndSavingUtils.get_dirty_content_packages(),'Unsaved work: refuse')
    source=W.get_editor_world().get_path_name().split('.')[0]
    source_file=package_path(root,source); original=sha(source_file)
    rows,lights=snapshot(A.get_all_level_actors())
    report=Path(os.environ['EBM_LIGHT_REPORT'])
    require(report.is_absolute() and not report.exists(),'Fresh absolute private report path required')
    if mode=='survey':
        save_report(report,dict(schema=1,map=source,sha256=original,actors=rows,lights=lights))
        return
    require(root.name.startswith('WorldLightingCandidate-'),'Stage only in a dedicated duplicate project')
    cfg=json.loads(Path(os.environ['EBM_LIGHT_ROOMS']).read_text(encoding='utf-8-sig'))
    require(cfg.get('map')==source and cfg.get('sha256','').lower()==original,'Source map identity changed')
    dest=cfg['destination']; require(dest.startswith('/Game/Maps/Lighting/L_'+original[:12]+'_'),'Use a fresh hash-bound lighting successor')
    dest_file=package_path(root,dest)
    require(not E.does_asset_exist(dest) and not dest_file.exists(),'Destination exists')
    results=plan(cfg['rooms'],lights,cfg.get('tier','desktop'))
    by_id={r['id']:r for r in cfg['rooms']}
    selected=[r for r in results if r['status']=='candidate']
    require(selected,'No safely eligible room; retain survey and review exceptions')
    V=u.Vector; world=W.get_editor_world()
    # The native HostileCity floor checker uses HitResult.to_tuple(): blocking, initial, time, distance,
    # location, impact_point, normal, impact_normal, physmat, actor, component...
    def surface(a,b,label,z,up):
        h=u.SystemLibrary.line_trace_single_by_profile(world,V(*a),V(*b),u.Name('Pawn'),False,[],u.DrawDebugTrace.NONE,True)
        if not h: return False
        q=h.to_tuple()
        if len(q)<11: raise RuntimeError('Unexpected BreakHitResult signature')
        blocking,initial,_,_,_,impact,_,normal,_,actor,_=q[:11]
        return bool(blocking and not initial and actor and actor.get_actor_label()==label and abs(impact.z-z)<=5 and normal.z*up>=.9)
    labels=[r['label'] for r in rows]
    checked=[]
    for result in selected:
        r=by_id[result['id']]; b=r['bounds_cm']
        require(labels.count(r['floor_actor'])==1 and labels.count(r['ceiling_actor'])==1,'Support labels must be unique')
        for f in result['fixtures']:
            x,y,z=f['position_cm']; w,d,_=f['dimensions_cm']
            for ox,oy in [(0,0),(-w/2,-d/2),(-w/2,d/2),(w/2,-d/2),(w/2,d/2)]:
                px,py=x+ox,y+oy
                require(surface([px,py,b[5]-45],[px,py,b[5]+12],r['ceiling_actor'],b[5],-1),'Ceiling support failed '+f['id'])
            require(surface([x,y,b[2]+120],[x,y,b[2]-15],r['floor_actor'],b[2],1),'Floor support failed '+f['id'])
            checked.append(f['id'])
    # Only after all preflight checks: clone level, use original generated materials,
    # no edits to source map or prior assets. Visible housing/lens are non-colliding.
    folder=dest+'_Assets'; material_name='M_AlwaysOnLens'
    require(not E.does_asset_exist(folder+'/'+material_name) and not package_path(root,folder+'/'+material_name,'.uasset').exists(),'Material already exists')
    cube=E.load_asset('/Engine/BasicShapes/Cube.Cube'); require(cube,'Cube missing')
    m=E.duplicate_asset(source,dest); require(m and E.save_loaded_asset(m,False) and L.load_level(dest),'Clone failed')
    require(W.get_editor_world().get_path_name().split('.')[0]==dest,'Wrong destination')
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset(material_name,folder,u.Material,u.MaterialFactoryNew(),overwrite_existing=False)
    require(mat,'Material creation failed'); lib=u.MaterialEditingLibrary
    lens=lib.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-220,0)
    lens.set_editor_property('constant',u.LinearColor(3,2.7,2.3,1))
    require(lib.connect_material_property(lens,'',u.MaterialProperty.MP_EMISSIVE_COLOR),'Lens graph failed')
    lib.recompile_material(mat); require(E.save_loaded_asset(mat,False),'Lens save failed')
    before={a.get_path_name():[vec(a.get_actor_location()),vec(a.get_actor_scale3d()),str(a.get_actor_rotation())] for a in A.get_all_level_actors()}
    _, old_lights=snapshot(A.get_all_level_actors())
    created=[]
    def spawn(cls, label, p, rotation=None):
        a=A.spawn_actor_from_class(cls,V(*p),rotation or u.Rotator()); require(a,'Spawn failed')
        a.set_actor_label(label); a.set_folder_path('EBM Missing Lighting')
        a.set_editor_property('tags',[u.Name('EBM_LIGHTING_026B'),u.Name('EBM_MANUAL')]); a.set_actor_enable_collision(False)
        created.append(a.get_path_name()); return a
    def block(label,p,size,material=None):
        a=spawn(u.StaticMeshActor,label,p); c=a.get_component_by_class(u.StaticMeshComponent)
        c.set_static_mesh(cube); c.set_editor_property('use_default_collision',False); c.set_collision_profile_name(u.Name('NoCollision'))
        a.set_actor_scale3d(V(*(v/100 for v in size)))
        if material: c.set_material(0,material)
        return a
    for result in selected:
        for f in result['fixtures']:
            x,y,z=f['position_cm']; w,d,_=f['dimensions_cm']; label='EBM Lighting '+f['id']
            block(label+' | housing',[x,y,z+9],[w,d,10])
            block(label+' | lens',[x,y,z+2],[w*.88,d*.85,4],mat)
            a=spawn(u.RectLight,label+' | light',[x,y,z-2],u.Rotator(pitch=-90))
            c=a.get_component_by_class(u.RectLightComponent); require(c,'Rect light missing')
            c.set_editor_property('mobility',u.ComponentMobility.MOVABLE)
            c.set_editor_property('intensity_units',u.LightUnits.LUMENS); c.set_editor_property('intensity',float(f['lumens']))
            c.set_editor_property('use_temperature',True); c.set_editor_property('temperature',float(f['kelvin']))
            c.set_editor_property('attenuation_radius',float(f['radius_cm'])); c.set_editor_property('cast_shadows',f['shadowed'])
            c.set_editor_property('source_width',float(w*.88)); c.set_editor_property('source_height',float(d*.85))
            require(abs(float(c.get_editor_property('intensity'))-f['lumens'])<.1 and bool(c.get_editor_property('cast_shadows'))==f['shadowed'],'Light readback failed')
    after={a.get_path_name():[vec(a.get_actor_location()),vec(a.get_actor_scale3d()),str(a.get_actor_rotation())] for a in A.get_all_level_actors()}
    require(all(after.get(k)==v for k,v in before.items()),'Inherited actor transform changed')
    _, new_lights=snapshot(A.get_all_level_actors())
    new_by_path={r['path']:r for r in new_lights}
    require(all(new_by_path.get(r['path'])==r for r in old_lights),'Existing light changed')
    require(sha(source_file)==original,'Source map changed')
    require(L.save_current_level(),'Successor save failed')
    require(sha(source_file)==original,'Source map changed after save')
    save_report(report,dict(schema=1,source=source,source_sha256=original,map=dest,sha256=sha(dest_file),
      rooms=results,support_checks=checked,created=created,status='native_placement_only_visual_switch_performance_pending'))


if __name__=='__main__': main()
