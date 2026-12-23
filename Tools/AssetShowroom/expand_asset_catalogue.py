"""Install the remaining Astra shop assets and author 20x showroom ceiling-panel art."""
from pathlib import Path
import json,math,collections
import unreal as u
R=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
assert R.name=='AssetShowroomCandidate-20261223'
S=R/'Saved';old=json.loads((S/'AssetShowroomInventory.json').read_text(encoding='utf-8-sig'))
source=R.parent/'AstraStorefrontSource-20261222'/'Art'/'Storefronts'/'Ready'
cache=R.parent/'AstraStorefrontGLB-20261222'
E=u.get_editor_subsystem(u.EditorAssetSubsystem);T=u.AssetToolsHelpers.get_asset_tools();M=u.MaterialEditingLibrary
root='/Game/Generated/AssetShowroom'
name='M_ShowroomCeilingPanel'
assert not E.does_asset_exist(root+'/'+name)
mat=T.create_asset(name,root,u.Material,u.MaterialFactoryNew());assert mat
mat.set_editor_property('shading_model',u.MaterialShadingModel.MSM_UNLIT)
c=M.create_material_expression(mat,u.MaterialExpressionConstant3Vector,-300,0);c.set_editor_property('constant',u.LinearColor(20.,19.5,18.5,1.))
assert M.connect_material_property(c,'',u.MaterialProperty.MP_EMISSIVE_COLOR)
assert E.save_loaded_asset(mat,False)
shared={
'Fittings':'/Game/Generated/AstraStorefrontsB/Fittings/CarrotCake/CarrotCake/Materials/Fittings.Fittings',
'Stock':'/Game/Generated/AstraStorefrontsB/Stock/SourdoughBoard/SourdoughBoard/Materials/Stock.Stock',
'Service':'/Game/Generated/AstraStorefrontsB/Service/BakeCounter/BakeCounter/Materials/Service.Service'}
used={x['name'] for x in old['assets'] if x['path'].startswith('/Game/Generated/AstraStorefrontsB/')}
new=[]
for group in ['Fittings','Stock','Service']:
    cat=json.loads((source/(group+'.json')).read_text(encoding='utf-8-sig'))
    m=E.load_asset(shared[group]);assert m,group
    for n,entry in cat['assets'].items():
        if n in used:continue
        path='/Game/Generated/AstraStorefrontsShowroom/'+group+'/'+n
        task=u.AssetImportTask()
        for attr,val in dict(filename=str(cache/(n+'.glb')),destination_path=path,automated=True,save=True,replace_existing=False).items():task.set_editor_property(attr,val)
        T.import_asset_tasks([task])
        items=[E.load_asset(a) for a in E.list_assets(path,recursive=True,include_folder=False)]
        found=[a for a in items if isinstance(a,u.StaticMesh)]
        assert len(found)==1,(n,[x.get_name() for x in found])
        mesh=found[0];assert mesh.get_num_triangles(0)>0
        mesh.set_material(0,m);assert E.save_loaded_asset(mesh,False)
        p=mesh.get_path_name();new.append(dict(path=p,name=mesh.get_name(),kind='static',root='Generated'))
assert len(new)==13,(len(used),len(new))
reg=u.AssetRegistryHelpers.get_asset_registry();reg.search_all_assets(True)
assets=[]
for cls,kind in [('StaticMesh','static'),('SkeletalMesh','skeletal')]:
    rows=reg.get_assets_by_class(u.TopLevelAssetPath('/Script/Engine',cls),False)
    for a in rows:
        p=str(a.package_name)
        if p.startswith('/Game/'):assets.append(dict(path=p+'.'+str(a.asset_name),name=str(a.asset_name),kind=kind,root=p.split('/')[2]))
prev={a['path'] for a in old['assets']};actual={a['path'] for a in assets}
assert len(assets)==len(actual)==2473 and actual-prev=={a['path'] for a in new} and prev<=actual
stats=dict(total=len(assets),static=sum(a['kind']=='static' for a in assets),skeletal=sum(a['kind']=='skeletal' for a in assets),roots=dict(collections.Counter(a['root'] for a in assets)))
(S/'AssetShowroomInventory.json').write_text(json.dumps(dict(stats=stats,assets=assets),indent=2),encoding='utf-8')
(S/'AssetShowroomCeilingMaterial.json').write_text(json.dumps(dict(material=mat.get_path_name(),added=new,stats=stats),indent=2),encoding='utf-8')
u.log('EBM_SHOWROOM_EXPANDED_INVENTORY_PASS '+str(len(new))+' new Astra meshes; '+str(stats))
