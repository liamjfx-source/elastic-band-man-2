"""Create a new F01 library only, in Dot's disposable UE project.

Run from File > Execute Python Script. A sibling Tools/Meridian directory is
required. This module never opens or saves a level or changes project settings.
"""
import hashlib
import importlib.util
from pathlib import Path
import unreal as u

DIR=Path(__file__).resolve().parent
ROOT='/Game/Generated/Footfall/F01'
E=u.EditorAssetLibrary

def require(path,blob=None):
    raw=path.read_bytes()
    if blob:
        data=raw.replace(b'\r\n',b'\n')
        identity=hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()
        if identity!=blob:raise RuntimeError('Different Meridian dependency '+str(path))
    # Use the validated bytes, with no lookups via sys.path or stale imports.
    module=importlib.util.module_from_spec(importlib.util.spec_from_file_location('f01_'+path.stem,path))
    exec(compile(raw,str(path),'exec'),module.__dict__)
    return module

def srgb(key,forms):
    def linear(n):
        x=n/255.
        return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    return u.LinearColor(*map(linear,bytes.fromhex(forms.PAINT[key])),forms.GLOW.get(key,0.))

def create(name,source,forms,material):
    tag='SM_'+name
    raw=source.pack()
    vertices=raw['vertices']
    palette=[srgb(v,forms) for v in raw['palette']]
    buffers=u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property('vertices',[u.Vector(x*100,y*100,z*100) for x,y,z,*_ in vertices])
    buffers.set_editor_property('uv0',[u.Vector2D(p[4],p[5]) for p in vertices])
    buffers.set_editor_property('vertex_colors',[palette[p[3]] for p in vertices])
    buffers.set_editor_property('triangles',[u.IntVector(a,c,b) for a,b,c in raw['triangles']])
    dynamic=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic,buffers)
    if not raw['triangles'] or dynamic.get_triangle_count()!=len(raw['triangles']):
        raise RuntimeError('Incomplete geometry '+tag)
    op=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    for field,value in (('enable_recompute_normals',True),('enable_recompute_tangents',True),
                        ('enable_collision',False)):
        op.set_editor_property(field,value)
    path=ROOT+'/'+tag
    if E.does_asset_exist(path):raise RuntimeError('Will not replace '+path)
    obj,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic,path,op)
    if not obj:raise RuntimeError('Mesh creation '+tag)
    obj.set_material(0,material)
    if not E.save_loaded_asset(obj,False):raise RuntimeError('Could not save '+path)

def install():
    if u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world():
        raise RuntimeError('End PIE in this disposable copy first')
    if E.does_directory_exist(ROOT):raise RuntimeError('Refusing existing library '+ROOT)
    base=DIR.parent/'Meridian'
    f=require(base/'forms.py','db9b41e0551ab549a147d9e6b7942a281bca6a7a')
    materials=require(base/'materials_editor.py','6c3e83d5c1a323d34856c33fd4ee2d9e4bed5f3b')
    strokes=require(DIR/'people.py')
    f.PAINT.update(strokes.PAINT)
    f.GLOW.update(strokes.GLOW)
    meshes=strokes.make(f)
    for item in meshes.values():
        for key in set(item.colours):srgb(key,f)
    if not E.make_directory(ROOT):raise RuntimeError('No writable new package root '+ROOT)
    canvas=materials.make_material('Opaque',ROOT)

    canvas.set_editor_property('used_with_instanced_static_meshes',True)
    u.MaterialEditingLibrary.recompile_material(canvas)
    if not E.save_loaded_asset(canvas,False):raise RuntimeError('Unable to save crowd material')
    for name,model in meshes.items():
        create(name,model,f,canvas)
    u.log('EBM_F01 generated '+str(len(meshes))+' pedestrian parts at '+ROOT+' without map changes')

install()
