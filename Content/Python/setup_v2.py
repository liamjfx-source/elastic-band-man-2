"""Run inside Unreal Editor after compiling the independent project. Creates a new level and optionally imports FBX clips from the original archive."""
import unreal, os, json
from pathlib import Path
root=Path(unreal.Paths.project_dir()).resolve()
assets=root/'SourceAssets'/'Character'
lib=unreal.EditorAssetLibrary
lib.make_directory('/Game/Maps')
level='/Game/Maps/Woodland'
sub=unreal.get_editor_subsystem(unreal.LevelEditorSubsystem)
if not lib.does_asset_exist(level):
    if not sub.new_level(level): raise RuntimeError('Could not create Woodland level')
    actor=unreal.get_editor_subsystem(unreal.EditorActorSubsystem)
    actor.spawn_actor_from_class(unreal.PlayerStart,unreal.Vector(-550,-180,110))
    sun=actor.spawn_actor_from_class(unreal.DirectionalLight,unreal.Vector(0,0,800),unreal.Rotator(-45,-35,0))
    sky=actor.spawn_actor_from_class(unreal.SkyLight,unreal.Vector(0,0,200))
    actor.spawn_actor_from_class(unreal.SkyAtmosphere,unreal.Vector(0,0,0))
    actor.spawn_actor_from_class(unreal.ExponentialHeightFog,unreal.Vector(0,0,0))
    sub.save_current_level()
else:
    sub.load_level(level)
# Set EBM_CHARACTER_DIR to extracted Meshy archive directory, or extract under SourceAssets/Character.
assets=Path(os.environ.get('EBM_CHARACTER_DIR',str(assets)))
files=list(assets.rglob('*.fbx')) if assets.exists() else []
def find(fragment):
    return next((x for x in files if fragment.lower() in x.name.lower()),None)
def import_fbx(src,name,animation=False,skeleton=None):
    dest='/Game/Characters/EBM'
    path=dest+'/'+name
    if lib.does_asset_exist(path): return lib.load_asset(path)
    task=unreal.AssetImportTask(); task.filename=str(src); task.destination_path=dest; task.destination_name=name; task.automated=True; task.save=True; task.replace_existing=False
    opts=unreal.FbxImportUI(); opts.automated_import_should_detect_type=False; opts.import_as_skeletal=True; opts.import_mesh=not animation; opts.import_animations=animation; opts.import_materials=not animation; opts.import_textures=not animation
    opts.mesh_type_to_import=unreal.FBXImportType.FBXIT_ANIMATION if animation else unreal.FBXImportType.FBXIT_SKELETAL_MESH
    if skeleton: opts.skeleton=skeleton
    task.options=opts
    unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
    result=lib.load_asset(path)
    if not result: unreal.log_warning('Check imported asset paths: '+str(task.imported_object_paths))
    return result
main=find('_character_ue5_mannequin.fbx')
if main:
    mesh=import_fbx(main,'EBM_Character')
    if mesh:
        skel=mesh.get_editor_property('skeleton')
        for fragment,name in [('_Walking.fbx','EBM_Walk'),('_Running.fbx','EBM_Run')]:
            src=find(fragment)
            if src: import_fbx(src,name,True,skel)
        if not lib.save_directory('/Game/Characters/EBM', only_if_is_dirty=False, recursive=True):
            raise RuntimeError('Could not persist character dependencies')
else:
    unreal.log_warning('Character FBX not present: placeholder will be shown. See README.')
unreal.log('EBM V2 setup complete. Save, then press Play to test. Check imported materials and animation assets.')

# Build automation must not silently package the fallback character.
if os.environ.get('EBM_STRICT_IMPORT') == '1':
    required = ['/Game/Maps/Woodland', '/Game/Characters/EBM/EBM_Character', '/Game/Characters/EBM/EBM_Walk', '/Game/Characters/EBM/EBM_Run']
    missing = [path for path in required if not lib.does_asset_exist(path)]
    if missing:
        raise RuntimeError('Missing required Unreal assets: ' + ', '.join(missing))
    character = lib.load_asset(required[1])
    walk = lib.load_asset(required[2])
    run = lib.load_asset(required[3])
    if not isinstance(character, unreal.SkeletalMesh):
        raise RuntimeError('EBM_Character must be a SkeletalMesh')
    skeleton = character.get_editor_property('skeleton')
    if not skeleton:
        raise RuntimeError('Imported character has no skeleton')
    for clip in (walk, run):
        if not isinstance(clip, unreal.AnimSequence):
            raise RuntimeError('Expected AnimSequence for walk/run')
        if clip.get_editor_property('skeleton') != skeleton:
            raise RuntimeError('Animation skeleton does not match character')
    if not sub.save_current_level():
        raise RuntimeError('Woodland map could not be saved')
    marker = root / 'Saved' / 'EBMImport.ok' 
    marker.parent.mkdir(parents=True, exist_ok=True)
    marker.write_text(json.dumps({'map': level, 'character': required[1], 'skeleton': skeleton.get_path_name(), 'animations': required[2:]}, indent=2), encoding='utf-8')
