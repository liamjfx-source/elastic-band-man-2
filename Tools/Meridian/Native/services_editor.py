"""Bind the reviewed city to its native gameplay actor on a fresh duplicate.

The default install calls bind() directly. Run this file separately only if
the earlier geometry pass deliberately skipped C++ while the build was busy.
"""
from pathlib import Path
import hashlib,json,os,re
import unreal as u

def native_class():
    cls=u.load_class(None,'/Script/ElasticBandManV2.EBMMeridianCity')
    if not cls:raise RuntimeError('Build the UE 5.9 Meridian vehicle and city classes first')
    return cls

def bind(actor,models,manifest):
    for field,name in [('swift_mesh','Swift'),('skylark_mesh','Skylark'),('rotor_mesh','Rotor'),
                       ('shuttle_mesh','Shuttle'),('lift_mesh','TerraceLift')]:
        if not isinstance(models.get(name),u.StaticMesh):raise ValueError('Missing asset '+name)
        actor.set_editor_property(field,models[name])
    actor.set_editor_property('service_plan',json.dumps(manifest['service'],separators=(',',':')))
    actor.set_editor_property('air_traffic_scale',.32 if manifest['compact'] else 1.)
    actor.set_editor_property('site_released',False)

def resume():
    pack=Path(os.environ['EBM_MERIDIAN_PACK']).resolve()
    def read(path):return json.loads(path.read_text(encoding='utf-8-sig'))
    def sha(path):
        h=hashlib.sha256()
        prefix=chr(92)*2+'?'+chr(92)
        with open(prefix+str(path) if os.name=='nt' and len(str(path))>=240 and not str(path).startswith(prefix) else path,'rb') as f:
            for block in iter(lambda:f.read(1048576),b''):h.update(block)
        return h.hexdigest()
    manifest=read(pack/'manifest.json')
    if manifest.get('provisional_geometry_only'):raise RuntimeError('Provisional native turn seam: do not bind or release services')
    rev=manifest['revision']
    if not re.fullmatch('[A-Za-z0-9_]{2,22}',rev):raise ValueError('Invalid revision')
    record=read(pack.parent/('import_'+rev+'.json'))
    if not record.get('geometry_only') or sha(pack/'manifest.json')!=record['manifest_sha256']:
        raise RuntimeError('Expected the original geometry-only receipt')
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir()))
    e=u.get_editor_subsystem(u.EditorAssetSubsystem)
    a=u.get_editor_subsystem(u.EditorActorSubsystem)
    l=u.get_editor_subsystem(u.LevelEditorSubsystem)
    w=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    current=lambda:w.get_editor_world().get_path_name().split('.')[0]
    src=manifest['source']+'_Meridian_'+rev
    dst=src+'_Services'
    if w.get_game_world() or u.EditorLoadingAndSavingUtils.get_dirty_map_packages():
        raise RuntimeError('Close PIE and load the saved geometry candidate')
    if current()!=src or record['new_map']!=src or sha(root/(src[6:]+'.umap'))!=record['new_map_sha256']:
        raise ValueError('Use the unchanged geometry-only level from the receipt')
    if e.does_asset_exist(dst):raise FileExistsError(dst)
    cls=native_class()
    models={name:e.load_asset(path) for name,path in record['source_meshes'].items()}
    duplicate=e.duplicate_asset(src,dst)
    if not duplicate or not e.save_loaded_asset(duplicate,False) or not l.load_level(dst) or current()!=dst:
        raise RuntimeError('Unable to open the new service candidate')
    actor=a.spawn_actor_from_class(cls,u.Vector(*manifest['origin_cm']),u.Rotator(yaw=manifest['yaw']))
    if not actor:raise RuntimeError('Could not place the service actor')
    actor.set_actor_label('Meridian | Transit and street services')
    actor.set_folder_path('Meridian 2526/Operations')
    actor.set_editor_property('tags',[u.Name('EBM_MERIDIAN_2526')])
    bind(actor,models,manifest)
    if current()!=dst or not l.save_current_level():raise RuntimeError('Map save failed')
    receipt=dict(new_map=dst,new_map_sha256=sha(root/(dst[6:]+'.umap')),geometry=src,service_released=False)
    (pack.parent/('services_'+rev+'.json')).write_text(json.dumps(receipt,indent=2),encoding='utf8')
    u.log('Meridian services placed but disabled on '+dst)

if __name__=='__main__':resume()
