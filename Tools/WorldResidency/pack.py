"""Editor creation of actual packed meshes and unattached, streamable worlds."""
from __future__ import annotations

import gzip
import json
import math
import unreal as u

from basis import asset, digest, item_tag, object_path, require, verify_file
from survey import A, E, L, W, current, materials, mesh_of, package, pose


def fresh(key):
    require(not E.does_asset_exist(key), "Never replace " + key)


def annotation(ctx):
    return "EBM_DS_PLAN_" + digest(ctx.path("plan"))


def frame(row):
    # UE row basis. World = location + sum(axis[i] * scale[i] * local[i]).
    p,y,r = (math.radians(v) for v in row["rotation"])
    sp,cp,sy,cy,sr,cr = math.sin(p),math.cos(p),math.sin(y),math.cos(y),math.sin(r),math.cos(r)
    axes = ((cp*cy,cp*sy,sp), (sr*sp*cy-cr*sy,sr*sp*sy+cr*cy,-sr*cp),
            (-(cr*sp*cy+sr*sy),sr*cy-cr*sp*sy,cr*cp))
    require(min(row["scale"])>.0001, "Degenerate transform")
    return row["at"], row["scale"], axes


def relative(point, origin, anchor):
    offset, size, axis = origin
    base, dest_size, dest_axis = anchor
    diff = [offset[j]-base[j]+sum(axis[i][j]*size[i]*point[i] for i in range(3)) for j in range(3)]
    return tuple(sum(dest_axis[i][j]*diff[j] for j in range(3))/dest_size[i] for i in range(3))


def load_shape(folder, record):
    file = folder / record["file"]
    verify_file(file, record.get("sha256",record.get("sha")))
    with gzip.open(file, "rt", encoding="utf-8") as source:
        return json.load(source)


class Geometry:
    def __init__(self):
        self.points, self.tris, self.colours, self.uv = [], [], [], []

    def add_pilot(self, ctx, row, base):
        meta = ctx.items[row["uid"]]["proxy"]
        shape = load_shape(ctx.parent / "geometry", meta)
        require(len(shape["triangles"]) == meta["faces"], "Bad parent shape")
        original = frame(row)
        n = len(self.points)
        for x,y,z,k,s,t in shape["vertices"]:
            self.points.append(u.Vector(*relative((100*x,100*y,100*z),original,base)))
            self.colours.append(u.LinearColor(*shape["colours"][k]))
            self.uv.append(u.Vector2D(s,t))
        # The raw Meridian authoring data has the opposite winding to UE.
        self.tris.extend(u.IntVector(n+i,n+k,n+j) for i,j,k in shape["triangles"])

    def add_surveyed(self, ctx, row, base, near=False):
        shape = load_shape(ctx.out / "shapes", row["near" if near else "far"])
        original = frame(row)
        require(len(shape)==row["near" if near else "far"]["faces"], "Bad extracted shape")
        for slot,a,b,c in shape:
            n = len(self.points)
            colour = u.LinearColor(*row["palette"][slot])
            for p in (a,b,c):
                v = p if near else relative(p, original, base)
                self.points.append(u.Vector(*v))
                self.uv.append(u.Vector2D(v[0]*.01, v[1]*.01))
                self.colours.append(colour)
            # Already read from a UE DynamicMesh. Do not reverse again.
            self.tris.append(u.IntVector(n,n+1,n+2))

    def save(self, key, mat):
        fresh(key)
        buf = u.GeometryScriptSimpleMeshBuffers()
        for field,data in (("vertices",self.points), ("vertex_colors",self.colours),
                           ("uv0",self.uv), ("triangles",self.tris)):
            buf.set_editor_property(field,data)
        dm = u.DynamicMesh()
        u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm,buf)
        require(self.tris and dm.get_triangle_count()==len(self.tris), "Lost or empty geometry " + key)
        opts = u.GeometryScriptCreateNewStaticMeshAssetOptions()
        opts.set_editor_property("enable_recompute_normals",True)
        opts.set_editor_property("enable_recompute_tangents",True)
        opts.set_editor_property("enable_collision",False)
        if hasattr(opts,"enable_nanite"):
            opts.set_editor_property("enable_nanite",False)
        mesh,_ = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm,key,opts)
        require(mesh and mesh.get_path_name()==object_path(key), "Bad output mesh")
        mesh.set_material(0,mat)
        require(E.save_loaded_asset(mesh,False), "Could not save " + key)
        return mesh


def place(row):
    p,y,r = row["rotation"]
    a = A.spawn_actor_from_class(u.StaticMeshActor,u.Vector(*row["at"]),u.Rotator(pitch=p,yaw=y,roll=r))
    require(a and a.get_outer().get_outer()==W.get_editor_world(), "Unexpected level owner")
    a.set_actor_scale3d(u.Vector(*row["scale"]))
    return a


def plain(a):
    c = a.get_component_by_class(u.StaticMeshComponent)
    c.set_editor_property("use_default_collision",False)
    c.set_collision_profile_name(u.Name("NoCollision"))
    c.set_editor_property("generate_overlap_events", False)
    c.set_editor_property("cast_shadow", False)
    a.set_actor_enable_collision(False)
    return c


def matching(a, row):
    loc, rot, scale = pose(a)
    return (math.dist(loc,row["at"])<.55 and math.dist(scale,row["scale"])<.0003 and
            all(abs((m-n+180.)%360.-180.)<.008 for m,n in zip(rot,row["rotation"])))


def loaded(key):
    mesh = E.load_asset(key)
    require(mesh and mesh.get_path_name()==object_path(key), "Missing or redirected mesh " + key)
    return mesh


def build_cell(ctx,cell,rows,mat,plan):
    new = rows[0]["region"]!="meridian"
    if new:
        fresh(cell["package"])
        require(L.new_level(cell["package"],is_partitioned_world=False) and current()==cell["package"],
                "Cannot start a clean cell")
        defaults = A.get_all_level_actors()
        require(all(a.get_class().get_path_name() in {"/Script/Engine.WorldSettings", "/Script/Engine.Brush",
                     "/Script/Engine.LevelScriptActor", "/Script/Engine.DefaultPhysicsVolume"}
                    for a in defaults), "Unexpected cell content")
    require(rows[0]["lead"] and sum(r["lead"] for r in rows)==1 and
            len({r["low"] for r in rows})==1, "Bad aggregate owner")
    far = Geometry()
    lead = frame(rows[0])
    for r in rows:
        if new:
            far.add_surveyed(ctx,r,lead)
        else:
            far.add_pilot(ctx,r,lead)
    dest = rows[0]["low"]
    far.save(dest,mat)
    assets = {dest:digest(asset(ctx.content,dest))}
    if new:
        meshes = {}
        for row in rows:
            high = row["high"]
            if high not in meshes:
                if row["near"]:
                    owners=plan["shared"].get(high)
                    parent=plan["cells"][owners[0]] if owners else cell
                    if parent["key"]!=cell["key"]:
                        require(high in check(ctx,parent)["assets"], "Missing first shared mesh")
                        meshes[high] = loaded(high)
                    else:
                        near = Geometry()
                        near.add_surveyed(ctx,row,None,True)
                        meshes[high] = near.save(high,mat)
                else:
                    meshes[high] = loaded(high)
                assets[high] = digest(asset(ctx.content,high))
            a = place(row)
            a.set_actor_label("World detail | " + row["uid"])
            a.set_editor_property("tags",[u.Name(t) for t in (
                "EBM_DS_DETAIL",item_tag(row["uid"]),annotation(ctx))])
            c = plain(a)
            c.set_static_mesh(meshes[high])
            if not row["near"]:
                for i,path in enumerate(row["materials"]):
                    if not c.get_material(i) or c.get_material(i).get_path_name()!=path:
                        m = E.load_asset(path)
                        require(m and m.get_path_name()==path,"Unresolved original material")
                        c.set_material(i,m)
                require(materials(c)==row["materials"], "Different original slots")
            c.set_editor_property("component_tags",[])
            c.set_visibility(False)
            require(matching(a,row) and mesh_of(c)==meshes[high] and
                    c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION, "Unfaithful placement")
        require(len(A.get_all_level_actors())==len(defaults)+len(rows) and
                current()==cell["package"] and L.save_current_level(), "Incomplete level")
    sha = digest(asset(ctx.content,cell["package"],True))
    if not new:
        require(sha==ctx.audit["packages"][cell["package"]], "Inherited map changed")
    ctx.done("cells/"+cell["key"], key=cell["key"], package=cell["package"], sha=sha,
             items=cell["items"], assets=assets, faces=len(far.tris), new=new)


def check(ctx,cell):
    r = ctx.receipt("cells/"+cell["key"])
    require(r["package"]==cell["package"] and r["items"]==cell["items"], "Incorrect cell")
    verify_file(asset(ctx.content,cell["package"],True),r["sha"])
    for key, sha in r["assets"].items():
        verify_file(asset(ctx.content,key),sha)
    return r


def bake(ctx, first, count):
    plan = ctx.plan()
    fresh(ctx.map)
    lookup = {i["uid"]:i for i in plan["items"]}
    mat = E.load_asset(ctx.material)
    require(mat and mat.get_path_name()==object_path(ctx.material), "Original #213 material required")
    keys = []
    for cell in plan["cells"][first:first+count]:
        if ctx.path("cells/"+cell["key"]).exists():
            check(ctx,cell)
        else:
            build_cell(ctx,cell,[lookup[k] for k in cell["items"]],mat,plan)
        keys.append(cell["key"])
    require(keys, "Missing packing batch")
    ctx.done("pack/%05d" % first, keys=keys)

def cook_label(ctx,first,count):
    """Optional exact packaging roots for code-loaded solids. Never label all
    of a directory, edit packaging defaults or pin the labels to the host."""
    fresh(ctx.map)
    require(ctx.req["labels"],"No approval for cook labels")
    paths=[t["mesh"] for t in ctx.req["table"] if not t["window"]][first:first+count]
    require(paths and len(paths)<=8,"Unexpected tile label size")
    group=ctx.root+"/Cook"
    label_name="PAL_"+ctx.rev+"_Native_%03d"%first
    key=group+"/"+label_name
    fresh(key)
    factory=u.DataAssetFactory()
    factory.set_editor_property("data_asset_class",u.PrimaryAssetLabel.static_class())
    label=u.AssetToolsHelpers.get_asset_tools().create_asset(label_name,group,u.PrimaryAssetLabel,factory)
    require(label and label.get_path_name()==object_path(key),"Unable to create editor-only label")
    label.set_editor_property("is_runtime_label",False)
    label.set_editor_property("label_assets_in_my_directory",False)
    rules=u.PrimaryAssetRules()
    rules.set_editor_property("cook_rule",u.PrimaryAssetCookRule.ALWAYS_COOK)
    label.set_editor_property("rules",rules)
    for path in paths:
        verify_file(asset(ctx.content,path),ctx.req["tiles"][path])
    label.set_editor_property("explicit_assets",[loaded(path) for path in paths])
    require([package(obj) for obj in label.get_editor_property("explicit_assets")]==paths and
            not label.get_editor_property("is_runtime_label") and
            not label.get_editor_property("label_assets_in_my_directory") and
            E.save_loaded_asset(label,False),"Bad explicit label")
    ctx.done("labels/%05d"%first,package=key,paths=paths,sha=digest(asset(ctx.content,key)))
