"""Add the original Snowline static meshes to a new private UE5.9 folder.

No levels, skeletons, existing materials, animations or project settings are
opened, changed or saved. Uses the exact #104 text geometry helper only.
"""
import hashlib
from pathlib import Path
from types import ModuleType
import unreal as u

HERE=Path(__file__).resolve().parent
ROOT='/Game/Generated/Snowline/S01'
ASSETS=u.EditorAssetLibrary


def module(source,expected=None):
    raw=source.read_bytes()
    if expected:
        b=raw.replace(b'\r\n',b'\n')
        if hashlib.sha1(b'blob '+str(len(b)).encode()+b'\0'+b).hexdigest()!=expected:
            raise RuntimeError('Wrong #104 geometry revision')
    mod=ModuleType('snow_'+source.stem)
    mod.__file__=str(source)
    exec(compile(raw,str(source),'exec'),mod.__dict__)
    return mod


def finish():
    # A channel carries a per-face finish mask. The same draw can contain
    # padded liners, gloss plastic, anodised ski edges and brushed buckles.
    ed=u.MaterialEditingLibrary
    prop=u.MaterialProperty
    mat=u.AssetToolsHelpers.get_asset_tools().create_asset('M_Snowline',ROOT,u.Material,u.MaterialFactoryNew())
    if not mat:raise RuntimeError('No new S01 material')
    def node(cls,x,y):
        n=ed.create_material_expression(mat,cls,x,y)
        if not n:raise RuntimeError('Missing material node '+str(cls))
        return n
    def connect(src,where):
        if not ed.connect_material_property(src,'',where):
            raise RuntimeError('Missing material terminal '+str(where))
    vertex=node(u.MaterialExpressionVertexColor,-750,-240)
    connect(vertex,prop.MP_BASE_COLOR)
    for target,y,expression in [(prop.MP_ROUGHNESS,10,'return lerp(0.84,0.21,smoothstep(0.0,0.70,Finish));'),
                                 (prop.MP_METALLIC,240,'return 0.84*smoothstep(0.66,0.96,Finish);')]:
        field=node(u.MaterialExpressionCustom,-350,y)
        pin=u.CustomInput()
        pin.set_editor_property('input_name',u.Name('Finish'))
        field.set_editor_property('inputs',[pin])
        field.set_editor_property('output_type',u.CustomMaterialOutputType.CMOT_FLOAT1)
        field.set_editor_property('code',expression)
        if not ed.connect_material_expressions(vertex,'A',field,'Finish'):
            raise RuntimeError('No vertex finish')
        connect(field,target)
    ed.layout_material_expressions(mat)
    ed.recompile_material(mat)
    if not ASSETS.save_loaded_asset(mat,False):raise RuntimeError('Unable to save new finish')
    return mat


def colour(pair):
    def linear(n):
        v=n/255.
        return v/12.92 if v<=.04045 else ((v+.055)/1.055)**2.4
    return u.LinearColor(*map(linear,bytes.fromhex(pair[0])),pair[1])


def create(name,mesh,swatch,material):
    path=ROOT+'/SM_'+name
    if ASSETS.does_asset_exist(path):raise RuntimeError('Refusing existing asset '+path)
    buf=u.GeometryScriptSimpleMeshBuffers()
    buf.set_editor_property('vertices',[u.Vector(*p) for p in mesh.points])
    buf.set_editor_property('triangles',[u.IntVector(a,c,b) for a,b,c in mesh.faces])
    buf.set_editor_property('uv0',[u.Vector2D(*uv) for uv in mesh.uv])
    buf.set_editor_property('vertex_colors',[swatch[key] for key in mesh.colours])
    body=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(body,buf)
    if not mesh.faces or body.get_triangle_count()!=len(mesh.faces):
        raise RuntimeError('Missing S01 faces '+path)
    opt=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    opt.set_editor_property('enable_recompute_normals',True)
    opt.set_editor_property('enable_recompute_tangents',True)
    opt.set_editor_property('enable_collision',False)
    asset,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(body,path,opt)
    if not asset:raise RuntimeError('Creation failed '+path)
    asset.set_material(0,material)
    if not ASSETS.save_loaded_asset(asset,False):
        raise RuntimeError('Unable to save new mesh '+path)


def install():
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError('End PIE in the duplicate first')
    if ASSETS.does_directory_exist(ROOT):
        raise RuntimeError('Preserve S01. Use a fresh disposable copy.')
    forms=module(HERE.parent/'Meridian'/'forms.py','db9b41e0551ab549a147d9e6b7942a281bca6a7a')
    artist=module(HERE/'collection.py')
    table=artist.make(forms)
    names={s+'_'+k for s in ('L','R') for k in ('Ski','Binding','Shell','Cuff','Buckle','Pole')}
    swatch={k:colour(v) for k,v in artist.SWATCH.items()}
    if set(table)!=names or any(set(m.colours)-set(swatch) for m in table.values()):
        raise RuntimeError('S01 palette or part missing')
    if not ASSETS.make_directory(ROOT):raise RuntimeError('No writable S01 package')
    material=finish()
    for label,mesh in table.items():create(label,mesh,swatch,material)
    u.log('EBM_SNOWLINE S01 created 12 equipment meshes with 1 finish in '+ROOT)

install()
