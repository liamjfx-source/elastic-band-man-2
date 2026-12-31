"""Build only the missing #101 rotor in a fresh QA recipient with approved P01.

Standalone --check verifies the authored metric mesh without Unreal. In
Unreal, require the same disposable project marker as the pilot importer.
No levels, original meshes, package replacements or material edits.
"""
import hashlib
import importlib.util
import json
import math
import os
from pathlib import Path
import sys

MANIFEST=json.loads((Path(__file__).resolve().parents[1]/"MANIFEST.json").read_text("utf8"))
NEW=MANIFEST["new_candidate_only"]


def need(ok,message):
    if not ok:
        raise RuntimeError(message)


def dependency(source,name):
    filename="Tools/Meridian/"+name+".py"
    pin=next(x["git_blobs"][filename] for x in MANIFEST["source_dependencies"] if filename in x["git_blobs"])
    path=source/filename
    raw=path.read_bytes()
    need(hashlib.sha1(b"blob "+str(len(raw)).encode()+b"\0"+raw).hexdigest()==pin,
         "Use exact LF source bytes for "+filename)
    spec=importlib.util.spec_from_file_location("skylark01_"+name,path)
    module=importlib.util.module_from_spec(spec)
    exec(compile(raw,str(path),"exec"),module.__dict__)
    return module


def metric(source):
    forms=dependency(source,"forms")
    previous=sys.modules.get("forms")
    try:
        sys.modules["forms"]=forms
        fleet=dependency(source,"fleet")
        raw=fleet.rotor().pack()
    finally:
        if previous is None:
            sys.modules.pop("forms",None)
        else:
            sys.modules["forms"]=previous
    vertices=raw["vertices"]
    faces=raw["triangles"]
    need(len(vertices)==NEW["rotor_vertices"] and len(faces)==NEW["rotor_triangles"],"Different rotor")
    need(all(len(v)==6 and all(math.isfinite(n) for n in v) and
             0<=v[3]<len(raw["palette"]) for v in vertices),"Bad vertex data")
    need(all(len(tri)==3 and len(set(tri))==3 and all(0<=n<len(vertices) for n in tri)
             for tri in faces),"Bad face")
    for axis,half in enumerate(NEW["rotor_half_size_cm"]):
        coords=[v[axis]*100 for v in vertices]
        need(abs(max(coords)-half)<.01 and abs(min(coords)+half)<.01,"Metres or axle mismatch")
    return forms,raw


def install():
    import unreal as u
    project=Path(os.environ["EBM_PILOT_CANDIDATE"]).resolve(strict=True)
    current=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve(strict=True)
    need(project==current and (project/".dot-disposable-pilot-candidate").is_file(),"Separate project required")
    need(not u.get_editor_subsystem(u.UnrealEditorSubsystem).get_game_world(),"End play before authoring")
    src=Path(os.environ["EBM_PILOT_SOURCE"]).resolve(strict=True)
    forms,raw=metric(src)
    path=NEW["rotor_path"].split(".")[0]
    directory=path.rsplit("/",1)[0]
    tools=u.EditorAssetLibrary
    need(not tools.does_directory_exist(directory) and not tools.does_asset_exist(path),
         "Preserve existing rotor assets and verify separately")
    material=tools.load_asset(NEW["material_path"])
    need(material and material.get_path_name()==NEW["material_path"],"Approved P01 Metal is required")
    def linear(n):
        x=n/255.
        return x/12.92 if x<=.04045 else ((x+.055)/1.055)**2.4
    palette=[u.LinearColor(*map(linear,bytes.fromhex(forms.PAINT[v])),forms.GLOW.get(v,0.))
             for v in raw["palette"]]
    buffers=u.GeometryScriptSimpleMeshBuffers()
    vertices=raw["vertices"]
    buffers.set_editor_property("vertices",[u.Vector(x*100,y*100,z*100) for x,y,z,*_ in vertices])
    buffers.set_editor_property("uv0",[u.Vector2D(p[4],p[5]) for p in vertices])
    buffers.set_editor_property("vertex_colors",[palette[p[3]] for p in vertices])
    buffers.set_editor_property("triangles",[u.IntVector(a,c,b) for a,b,c in raw["triangles"]])
    mesh=u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(mesh,buffers)
    need(mesh.get_triangle_count()==NEW["rotor_triangles"],"Incomplete rotor")
    options=u.GeometryScriptCreateNewStaticMeshAssetOptions()
    for field,value in (("enable_recompute_normals",True),("enable_recompute_tangents",True),
                        ("enable_collision",False)):
        options.set_editor_property(field,value)
    need(tools.make_directory(directory) and not tools.does_asset_exist(path),"Target not fresh")
    obj,_=u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(mesh,path,options)
    need(obj and obj.get_path_name()==NEW["rotor_path"],"Rotor package failure")
    obj.set_material(0,material)
    need(obj.get_material(0)==material and tools.save_loaded_asset(obj,False),"Rotor save failure")
    u.log("SKYLARK01 rotor created. Verify package on cold load. No playable claim.")


if __name__=="__main__":
    if "--check" in sys.argv:
        _,model=metric(Path(sys.argv[sys.argv.index("--check")+1]).resolve(strict=True))
        print("Metric rotor checked:",len(model["vertices"]),"vertices,",len(model["triangles"]),"triangles")
    else:
        install()
