import pathlib, json, unreal
root=pathlib.Path(unreal.Paths.project_dir()).resolve()
assert root.name=='ZermattWorldTrial', 'Use the isolated candidate only'
assets=unreal.EditorAssetLibrary; tools=unreal.AssetToolsHelpers.get_asset_tools(); edit=unreal.MaterialEditingLibrary
base='/Game/Generated/ZermattNative'; town=base+'/Town'
def make(name):
    path=base+'/'+name
    m=assets.load_asset(path) if assets.does_asset_exist(path) else tools.create_asset(name,base,unreal.Material,unreal.MaterialFactoryNew())
    assert m is not None
    edit.delete_all_material_expressions(m)
    return m
def node(m,c,x=0,y=0,**params):
    n=edit.create_material_expression(m,c,x,y)
    for k,v in params.items():n.set_editor_property(k,v)
    return n
def link(a,b,k):assert edit.connect_material_expressions(a,'',b,k),(a.get_name(),b.get_name(),k)
def output(a,m,k):assert edit.connect_material_property(a,'',k)
def ct(m,v,x,y):return node(m,unreal.MaterialExpressionConstant,x,y,r=v)
def mask(m,src,x,y,r=False,g=False,b=False):
    a=node(m,unreal.MaterialExpressionComponentMask,x,y,r=r,g=g,b=b,a=False);link(src,a,'Input');return a
def mul(m,a,b,x,y):
    n=node(m,unreal.MaterialExpressionMultiply,x,y);link(a,n,'A');link(b,n,'B');return n
def lerp(m,a,b,alpha,x,y):
    n=node(m,unreal.MaterialExpressionLinearInterpolate,x,y);link(a,n,'A');link(b,n,'B');link(alpha,n,'Alpha');return n
wall=make('M_ZermattShellTextured'); world=node(wall,unreal.MaterialExpressionWorldPosition,-1500,0)
x=mask(wall,world,-1300,-250,r=True);y=mask(wall,world,-1300,-150,g=True);z=mask(wall,world,-1300,-50,b=True)
add=node(wall,unreal.MaterialExpressionAdd,-1100,-250);link(x,add,'A');link(y,add,'B')
uv=node(wall,unreal.MaterialExpressionAppendVector,-900,-200);link(add,uv,'A');link(z,uv,'B')
xy=mask(wall,world,-1100,200,r=True,g=True)
walluv=mul(wall,uv,ct(wall,.006,-900,-25),-700,-150)
roofuv=mul(wall,xy,ct(wall,.004,-900,300),-700,200)
wood=assets.load_asset('/Game/NeighborhoodMarketRealistic/Textures/T_Supermarket_Wood_D');gravel=assets.load_asset('/Game/NeighborhoodMarketRealistic/Textures/T_Supermarket_RoofGravel_D');assert wood and gravel
w=node(wall,unreal.MaterialExpressionTextureSample,-500,-250,texture=wood);link(walluv,w,'Coordinates')
r=node(wall,unreal.MaterialExpressionTextureSample,-500,200,texture=gravel);link(roofuv,r,'Coordinates')
norm=node(wall,unreal.MaterialExpressionPixelNormalWS,-1000,500); nz=mask(wall,norm,-800,500,b=True);absn=node(wall,unreal.MaterialExpressionAbs,-600,500);link(nz,absn,'Input')
blend=lerp(wall,w,r,absn,-250,0)
soft=lerp(wall,ct(wall,.75,-500,-500),blend,ct(wall,.65,-500,-400),-50,0)
color=node(wall,unreal.MaterialExpressionVertexColor,-250,-250);rgb=mask(wall,color,-25,-250,r=True,g=True,b=True);final=mul(wall,rgb,soft,150,0);output(final,wall,unreal.MaterialProperty.MP_BASE_COLOR);output(ct(wall,.74,150,150),wall,unreal.MaterialProperty.MP_ROUGHNESS)
window=make('M_ZermattWindows');window.set_editor_property('two_sided',True)
dark=node(window,unreal.MaterialExpressionConstant3Vector,-400,0,constant=unreal.LinearColor(.013,.027,.038,1.0));output(dark,window,unreal.MaterialProperty.MP_BASE_COLOR);output(ct(window,.29,-400,100),window,unreal.MaterialProperty.MP_ROUGHNESS);output(ct(window,.12,-400,200),window,unreal.MaterialProperty.MP_METALLIC)
for m in (wall,window):
    assert assets.save_loaded_asset(m,False)
count={'shells':0,'windows':0}
for path in assets.list_assets(town,recursive=False,include_folder=False):
    mesh=assets.load_asset(path)
    if not isinstance(mesh,unreal.StaticMesh) or not mesh.get_name().startswith('ZTown_'):continue
    w=mesh.get_name().endswith('_Windows');mesh.set_material(0,window if w else wall);assert assets.save_loaded_asset(mesh,False);count['windows' if w else 'shells']+=1
assert sum(count.values())==104,count
(root/'ZermattTownFinishesReceipt.json').write_text(json.dumps(count,indent=2));unreal.log('EBM_ZERMATT_TOWN_FINISHES '+str(count))
