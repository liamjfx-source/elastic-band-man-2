"""Native editor import of private visual trim preview. Does not load/save map or replace old assets."""
import hashlib,json,os,pathlib,zipfile,unreal as u
ROOT=pathlib.Path(os.environ['EBM_ZERMATT_CANDIDATE']).resolve()
assert pathlib.Path(u.Paths.project_dir()).resolve()==ROOT
archive=pathlib.Path(os.environ['EBM_ZERMATT_TRIM_ARCHIVE']).resolve()
want=os.environ['EBM_ZERMATT_TRIM_SHA256']
assert hashlib.sha256(archive.read_bytes()).hexdigest()==want
dest='/Game/Generated/ZermattNative/TrimM01'
a=u.EditorAssetLibrary
if a.does_directory_exist(dest):raise RuntimeError('Fresh candidate only; trim assets already exist')
folder=ROOT/'TrimM01StaticStage'
if folder.exists():raise RuntimeError('Fresh private extraction directory required')
folder.mkdir()
with zipfile.ZipFile(archive) as z:
 doc=json.loads(z.read('manifest.json'))
 assert doc['terrain_tiles']==15 and doc['visual_closure_tiles']==2 and len(doc['tiles'])==17
 for t in doc['tiles']:
  name=t['name']+'.fbx';assert pathlib.Path(name).name==name
  b=z.read(name);assert hashlib.sha256(b).hexdigest()==t['fbx_sha256'];(folder/name).write_bytes(b)
mat=a.load_asset('/Game/RailTrial/Finishes/M_R48_Slope')
assert mat is not None
tools=u.AssetToolsHelpers.get_asset_tools();receipt=[]
for t in doc['tiles']:
 name=t['name'];task=u.AssetImportTask()
 for key,v in [('filename',str(folder/(name+'.fbx'))),('destination_path',dest),('destination_name',name),
  ('automated',True),('replace_existing',False),('save',False)]:task.set_editor_property(key,v)
 opt=u.FbxImportUI()
 opt.set_editor_property('import_mesh',True);opt.set_editor_property('import_as_skeletal',False)
 opt.set_editor_property('import_materials',False);opt.set_editor_property('import_textures',False)
 opt.set_editor_property('mesh_type_to_import',u.FBXImportType.FBXIT_STATIC_MESH)
 opt.set_editor_property('automated_import_should_detect_type',False)
 data=opt.static_mesh_import_data;data.set_editor_property('combine_meshes',True);data.set_editor_property('auto_generate_collision',False)
 data.set_editor_property('vertex_color_import_option',u.VertexColorImportOption.REPLACE)
 data.set_editor_property('convert_scene',True);data.set_editor_property('force_front_x_axis',False)
 task.set_editor_property('options',opt);tools.import_asset_tasks([task])
 path=dest+'/'+name;mesh=a.load_asset(path);assert isinstance(mesh,u.StaticMesh)
 b=mesh.get_bounding_box();xyz=lambda p:[float(p.x),float(p.y),float(p.z)]
 actual=[xyz(b.min),xyz(b.max)];expected=t['bounds_local_cm']
 if max(abs(q-r) for aa,bb in zip(actual,expected) for q,r in zip(aa,bb))>10.:raise RuntimeError('Axis/unit/bounds mismatch at '+name)
 mesh.set_material(0,mat);bs=mesh.get_editor_property('body_setup');assert bs is not None
 flag=u.CollisionTraceFlag.CTF_USE_DEFAULT if t['visual_only'] else u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE
 bs.set_editor_property('collision_trace_flag',flag);assert bs.get_editor_property('collision_trace_flag')==flag
 assert a.save_loaded_asset(mesh,False)
 receipt.append(dict(name=name,asset=path,actual_bounds_cm=actual,expected_bounds_cm=expected,origin_cm=t['origin_cm'],source_sha256=t['fbx_sha256'],collision='visual_only' if t['visual_only'] else 'complex_as_simple'))
out=ROOT/'TrimM01ImportReceipt.json'
with out.open('x',encoding='utf8') as f:json.dump(dict(schema=1,archive_sha256=want,assets=receipt,status='asset import only; no native map placement'),f,indent=2)
u.log('EBM_ZERMATT_TRIM_IMPORT_COMPLETE 17 original source assets, original terrain and map unchanged')

