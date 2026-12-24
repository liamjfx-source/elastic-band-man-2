"""Read-only world inventory for the EB2 signage register, UE5.9 Editor.
Raw private report contains names, tags, text and coordinates; never publish it.
No loading, saving, spawning, material changes, import or gameplay actions.
"""
import json
import os
import hashlib
import re
from pathlib import Path
import unreal as u

def require(value, message):
    if not value:
        raise RuntimeError(message)

def vec(v):
    return [float(v.x), float(v.y), float(v.z)]

def rot(v):
    return [float(v.pitch), float(v.yaw), float(v.roll)]

def path(obj):
    return obj.get_path_name() if obj else None

def record(a):
    p,e=a.get_actor_bounds(False)
    tags=[str(t) for t in a.get_editor_property("tags")]
    text=[]
    meshes=[]
    lights=[]
    for c in a.get_components_by_class(u.TextRenderComponent):
        text.append({"component":path(c),"text":str(c.get_editor_property("text")),
                     "location_cm":vec(c.get_world_location()),"rotation_deg":rot(c.get_world_rotation())})
    for c in a.get_components_by_class(u.StaticMeshComponent):
        mesh=c.get_editor_property("static_mesh")
        meshes.append({"component":path(c),"mesh":path(mesh),"location_cm":vec(c.get_world_location()),
                       "rotation_deg":rot(c.get_world_rotation()),"materials":[path(c.get_material(i)) for i in range(c.get_num_materials())]})
    for c in a.get_components_by_class(u.LocalLightComponent):
        lights.append({"component":path(c),"type":c.get_class().get_name(),
                       "location_cm":vec(c.get_world_location()),"intensity":float(c.get_editor_property("intensity")),
                       "radius_cm":float(c.get_editor_property("attenuation_radius")),
                       "tags":[str(t) for t in c.get_editor_property("component_tags")]})
    label=a.get_actor_label()
    words=" ".join([label,*tags]).lower()
    # Only a hint. Every loaded actor remains in the private inventory.
    hint=bool(text or re.search(r"sign|fascia|door|entrance|gate|station|building|shop|ride|slide|landmark|lift|hospital|bridge|hotel|house|road|platform|warehouse|arcade",words))
    return {"path":path(a),"label":label,"class":a.get_class().get_name(),"folder":str(a.get_folder_path()),
            "location_cm":vec(a.get_actor_location()),"rotation_deg":rot(a.get_actor_rotation()),
            "scale":vec(a.get_actor_scale3d()),"bounds_cm":vec(p-e)+vec(p+e),"tags":tags,
            "text":text,"static_meshes":meshes,"local_lights":lights,"candidate_hint":hint}

def run():
    require(u.SystemLibrary.get_engine_version().startswith("5.9."),"UE 5.9 required")
    root=Path(u.Paths.convert_relative_path_to_full(u.Paths.project_dir())).resolve()
    expected=os.environ.get("EBM_WORLD_SIGN_PROJECT")
    require(expected and root==Path(expected).resolve(),"Authorised isolated project required")
    w=u.get_editor_subsystem(u.UnrealEditorSubsystem)
    require(not w.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages() and not u.EditorLoadingAndSavingUtils.get_dirty_content_packages(),"Outside PIE, clean saved project only")
    world=w.get_editor_world()
    level=world.get_path_name().split(".")[0]
    require(level==os.environ.get("EBM_WORLD_SIGN_MAP"),"Unexpected loaded map")
    require(re.fullmatch(r"/Game/(?:[A-Za-z0-9_]+/)*[A-Za-z0-9_]+",level),"Invalid map package")
    mapfile=root/"Content"/(level[6:]+".umap")
    def digest():
        h=hashlib.sha256()
        with mapfile.open("rb") as f:
            for chunk in iter(lambda:f.read(1024*1024),b""): h.update(chunk)
        return h.hexdigest()
    before=digest()
    out=Path(os.environ["EBM_WORLD_SIGN_REPORT"])
    require(out.is_absolute() and not out.exists(),"Fresh absolute private report required")
    actors=u.get_editor_subsystem(u.EditorActorSubsystem).get_all_level_actors()
    rows=[record(a) for a in actors]
    require(len(rows)==len({r["path"] for r in rows}),"Duplicate actor paths")
    require(digest()==before,"Map changed during survey")
    require(not u.EditorLoadingAndSavingUtils.get_dirty_map_packages() and not u.EditorLoadingAndSavingUtils.get_dirty_content_packages(),"Survey unexpectedly dirtied project")
    data={"schema":1,"map":level,"sha256":before,"actor_count":len(rows),
          "hint_count":sum(r["candidate_hint"] for r in rows),
          "coverage":"Loaded actors only; survey streamed districts and walk each frontage. Hints are not a building count.",
          "actors":rows}
    out.parent.mkdir(parents=True,exist_ok=True)
    with out.open("x",encoding="utf-8") as f: json.dump(data,f,indent=2,allow_nan=False)
    u.log("EBM_WORLD_SIGN_SURVEY_PASS actors="+str(len(rows)))

if __name__=="__main__": run()
