import hashlib,json,pathlib,struct,itertools,unreal
root=pathlib.Path(unreal.Paths.project_dir()).resolve();assert root.name=='ZermattWorldTrial'
file=root/'ResortArtStage'/'StationHire.glb';raw=file.read_bytes();assert hashlib.sha256(raw).hexdigest()=='5be9736a401bb549a7e4e444b93b18af843e92cbe35a78a8bb16c364c02d46d7'
size,kind=struct.unpack_from('<II',raw,12);d=json.loads(raw[20:20+size]);assert len(d['meshes'])==12
assets=unreal.EditorAssetLibrary; dest='/Game/Generated/ZermattNative/StationHire'
if not assets.does_directory_exist(dest):assets.make_directory(dest)
if not assets.list_assets(dest,recursive=True,include_folder=False):
    task=unreal.AssetImportTask();task.set_editor_property('filename',str(file));task.set_editor_property('destination_path',dest);task.set_editor_property('automated',True);task.set_editor_property('replace_existing',False);task.set_editor_property('save',True);unreal.AssetToolsHelpers.get_asset_tools().import_asset_tasks([task])
meshes={};
for p in assets.list_assets(dest,recursive=True,include_folder=False):
    m=assets.load_asset(p)
    if isinstance(m,unreal.StaticMesh):meshes[m.get_name()]=(p,m)
assert len(meshes)==12, list(meshes)
receipt=[];common=[]
for mesh in d['meshes']:
    name=mesh['name']; matches=[(p,m) for n,(p,m) in meshes.items() if n==name or n.endswith(name)];assert len(matches)==1,(name,list(meshes));path,asset=matches[0]
    bb=asset.get_bounding_box();actual=[[bb.min.x,bb.min.y,bb.min.z],[bb.max.x,bb.max.y,bb.max.z]]
    access=[d['accessors'][prim['attributes']['POSITION']] for prim in mesh['primitives']];low=[min(x['min'][i] for x in access)*100 for i in range(3)];high=[max(x['max'][i] for x in access)*100 for i in range(3)]
    # Unreal import must retain scale, origin and one consistent signed axis permutation.
    options=[]
    for perm in itertools.permutations(range(3)):
        for signs in itertools.product((-1,1),repeat=3):
            expected=[[min(signs[i]*low[perm[i]],signs[i]*high[perm[i]]) for i in range(3)],[max(signs[i]*low[perm[i]],signs[i]*high[perm[i]]) for i in range(3)]]
            error=max(abs(actual[j][i]-expected[j][i]) for j in range(2) for i in range(3));options.append((error,perm,signs))
    acceptable={(p,s) for e,p,s in options if e<3};assert acceptable,(name,actual,low,high,sorted(options)[:2]);common.append(acceptable)
    solid=name not in ['Hire_Skis','Hire_Poles','Hire_Boots','Upper_Trim'];bs=asset.get_editor_property('body_setup');assert bs is not None
    bs.set_editor_property('collision_trace_flag',unreal.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE if solid else unreal.CollisionTraceFlag.CTF_USE_DEFAULT)
    assert assets.save_loaded_asset(asset,False)
    receipt.append({'name':name,'asset':path,'actual_bounds_cm':actual,'gltf_bounds_cm':[low,high],'collision':solid,'materials':len(asset.get_editor_property('static_materials'))})
axes=set.intersection(*common);assert len(axes)==1,axes
p,s=next(iter(axes));(root/'ResortArtStage'/'StationHireNativeReceipt.json').write_text(json.dumps({'axes_permutation':p,'axes_signs':s,'meshes':receipt},indent=2));unreal.log('EBM_ZERMATT_HIRE_IMPORT '+str((p,s,len(receipt))))