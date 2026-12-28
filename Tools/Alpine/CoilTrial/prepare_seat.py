"""Import one animation into an isolated private R48 trial. No skeleton replacement."""
import hashlib
import json
from pathlib import Path
import unreal as ue

ROOT=Path(ue.Paths.convert_relative_path_to_full(ue.Paths.project_dir())).resolve()
META=json.loads((ROOT/'R48-FILES.json').read_text(encoding='utf8'))
NAME='AN_Coil_R48Seat'
PATH='Pose/'+NAME+'.fbx'
SRC=ROOT/PATH
SKELETON='/Game/Characters/ClassicCoil/SK_Coil_Skeleton'
FOLDER='/Game/RailTrial/Passenger'
TARGET=FOLDER+'/'+NAME
FILE=ROOT/'Content/RailTrial/Passenger'/(NAME+'.uasset')
LIB=ue.EditorAssetLibrary
if (META.get('private') is not True or META.get('seat')!=NAME or META.get('engine')!='5.9' or
    META.get('build')!='R48-Train-Trial' or not (ROOT/'Content/RailTrial/POLARIS.r48v').is_file()):
    raise RuntimeError('Use the separate private R48 animation trial.')
records=[item for item in META['files'] if item['path']==PATH]
if len(records)!=1 or hashlib.sha256(SRC.read_bytes()).hexdigest()!=records[0]['sha256']:
    raise RuntimeError('The train animation source has changed.')
if FILE.exists() or LIB.does_asset_exist(TARGET):
    raise RuntimeError('Existing train animations are protected. Use a fresh test copy.')
skeleton=LIB.load_asset(SKELETON)
reference=LIB.load_asset('/Game/Characters/ClassicCoil/AN_Coil_Lift')
if not skeleton or not reference or reference.get_editor_property('skeleton')!=skeleton:
    raise RuntimeError('Approved seat skeleton not found.')
settings=ue.FbxImportUI()
settings.automated_import_should_detect_type=False
settings.import_as_skeletal=True
settings.import_mesh=False
settings.import_animations=True
settings.import_materials=False
settings.import_textures=False
settings.mesh_type_to_import=ue.FBXImportType.FBXIT_ANIMATION
settings.skeleton=skeleton
settings.anim_sequence_import_data.set_editor_property('use_default_sample_rate',True)
task=ue.AssetImportTask()
task.filename=str(SRC)
task.destination_path=FOLDER
task.destination_name=NAME
task.options=settings
task.automated=True
task.save=True
task.replace_existing=False
ue.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
clip=LIB.load_asset(TARGET)
if (not clip or not isinstance(clip,ue.AnimSequence) or clip.get_editor_property('skeleton')!=skeleton or
    abs(clip.get_play_length()-2.4)>.002 or not FILE.is_file()):
    raise RuntimeError('Unverified seat animation. Keep the previous candidate.')
ue.log('EBM_R48_POSE_IMPORTED skeleton=1 duration_ms=2400')
