"""Generate private simplification inputs without opening the large map.

Every piece comes from the actual native source asset or the sealed D01/D02
geometry. The tiny reductions are for far art only, never physical surfaces.
"""
from __future__ import annotations
import gzip
import json
import math
from pathlib import Path
import unreal as u

from basis import asset, code, digest, encode, object_path, require, verify_file
from survey import E, Registry, coords, package

# Linear RGB fallback tints for surfaces that have no constant colour parameter.
# No borrowed textures, additive lights, per-window ticks or exposure updates.
TINT = {
    "alpine": (.013,.027,.038,0.), "park": (.54,.27,.17,0.),
    "hospital": (.48,.61,.62,0.), "woodland": (.135,.235,.115,0.)
}


def shade(mat, region):
    lib = u.MaterialEditingLibrary
    fallback = TINT.get(region, (.30,.32,.305,0.))
    if not mat or not hasattr(lib, "get_vector_parameter_names"):
        return list(fallback)
    base = mat.get_base_material() if hasattr(mat, "get_base_material") else None
    if not base:
        return list(fallback)
    eligible = ("basecolor","colour","color","tint","albedo","diffuse","basecolortint")
    for name in lib.get_vector_parameter_names(base):
        if str(name).lower().replace("_","").replace(" ","") not in eligible:
            continue
        if isinstance(mat, u.MaterialInstanceConstant) and hasattr(lib, "get_material_instance_vector_parameter_value"):
            value = lib.get_material_instance_vector_parameter_value(mat, name)
        elif hasattr(lib, "get_material_default_vector_parameter_value"):
            value = lib.get_material_default_vector_parameter_value(base, name)
        else:
            continue
        if value:
            rgb = [round(max(.004,min(.85,float(k))),5) for k in (value.r, value.g, value.b)]
            return rgb + [fallback[3]]
    return list(fallback)


def read_mesh(mesh):
    dm = u.DynamicMesh()
    opts = u.GeometryScriptCopyMeshFromAssetOptions()
    opts.set_editor_property("apply_build_settings", True)
    lod = u.GeometryScriptMeshReadLOD()
    lod.set_editor_property("lod_type", u.GeometryScriptLODType.SOURCE_MODEL)
    lod.set_editor_property("lod_index", 0)
    dm, status = u.GeometryScript_AssetUtils.copy_mesh_from_static_mesh(mesh, dm, opts, lod)
    require(status == u.GeometryScriptOutcomePins.SUCCESS and dm and dm.get_triangle_count()>0,
            "Missing LOD0 source " + mesh.get_path_name())
    return dm


def whole_parts(faces,areas,target):
    """Prefer complete islands distributed through the source bounds.

    Geometry Script can stop above the requested count for disconnected
    windows, shrubs and trim. Never assume neighbouring IDs form a quad.
    """
    if len(faces)<=target:
        return faces
    parent=list(range(len(faces)))
    def root(i):
        while parent[i]!=i:
            parent[i]=parent[parent[i]]
            i=parent[i]
        return i
    edge={}
    for i,(_,a,b,c) in enumerate(faces):
        for left,right in ((a,b),(b,c),(c,a)):
            pair=tuple(sorted((tuple(left),tuple(right))))
            if pair in edge:
                parent[root(i)]=root(edge[pair])
            else:
                edge[pair]=i
    islands={}
    for i in range(len(faces)):
        islands.setdefault(root(i),[]).append(i)
    viable=[ids for ids in islands.values() if len(ids)<=target]
    if not viable:
        return []
    weights=[sum(areas[i] for i in ids) for ids in viable]
    if sum(weights)<.55*sum(areas):
        return [] # Never replace the main body with a few disconnected chips.
    centres=[]
    for ids in viable:
        centres.append([sum(sum(v[k] for v in faces[i][1:]) for i in ids)/(3*len(ids))
                        for k in range(3)])
    lo=[min(c) for c in zip(*centres)]
    hi=[max(c) for c in zip(*centres)]
    cells={}
    for i,c in enumerate(centres):
        slot=tuple(min(5,math.floor(6*(p-a)/max(.001,b-a))) for a,b,p in zip(lo,hi,c))
        cells.setdefault(slot,[]).append(i)
    selected=[]
    # Stratify by position and fill each pass in descending surface area.
    ranking=[]
    for key,candidates in cells.items():
        for n,i in enumerate(sorted(candidates,key=lambda j:(-weights[j],j))):
            ranking.append((n,-weights[i],key,i))
    for _,_,_,i in sorted(ranking):
        part=viable[i]
        if len(selected)+len(part)<=target:
            selected.extend(part)
        if len(selected)==target:
            break
    return [faces[i] for i in sorted(selected)]


def triangles(dm, target, slots):
    if dm.get_triangle_count() > target:
        options = u.GeometryScriptSimplifyMeshOptions()
        options.set_editor_property("allow_seam_collapse", True)
        u.GeometryScript_MeshSimplification.apply_simplify_to_triangle_count(dm, target, options)
    u.GeometryScript_MeshRepair.compact_mesh(dm)
    n = dm.get_triangle_count()
    if n<=0 or target<2 or n>100000:
        return []
    result,areas = [],[]
    for i in range(n):
        valid,a,b,c = u.GeometryScript_MeshQueries.get_triangle_positions(dm,i)
        slot,ok = u.GeometryScript_Materials.get_triangle_material_id(dm,i)
        if slots==1:
            slot=0
        require(valid and (ok or slots==1) and 0 <= slot < slots, "Invalid face or slot")
        x,y,z = b.x-a.x,b.y-a.y,b.z-a.z
        l,m,h = c.x-a.x,c.y-a.y,c.z-a.z
        weight=math.hypot(y*h-z*m,z*l-x*h,x*m-y*l)
        if weight < .001:
            continue
        faces = [[round(float(v),5) for v in (p.x,p.y,p.z)] for p in (a,b,c)]
        result.append([slot, *faces])
        areas.append(weight)
    return whole_parts(result,areas,target)


def reduced(mesh, goal, slots, window):
    # The authored window finish is two-sided. M_StreetColour is not.
    # Duplicate the back face with its own vertices to keep valid normals
    # and include it in the plan's face and memory cost.
    faces=triangles(read_mesh(mesh),goal//2 if window else goal,slots)
    return faces+[[slot,a,c,b] for slot,a,b,c in faces] if window else faces


def output(ctx, key, suffix, payload):
    path = ctx.out / "shapes" / (key + suffix + ".json.gz")
    path.parent.mkdir(exist_ok=True)
    with path.open("xb") as f, gzip.GzipFile(filename="", mode="wb", fileobj=f,
                                               compresslevel=3, mtime=0) as gz:
        gz.write(encode(payload))
    return dict(file=path.name, sha=digest(path), faces=len(payload))


def sample(ctx, row, reg):
    key = row["key"]
    file = asset(ctx.content, key)
    require(file.is_file(), "Missing native visual " + key)
    fingerprint = digest(file)
    mesh = E.load_asset(key)
    require(mesh and isinstance(mesh, u.StaticMesh) and mesh.get_path_name()==object_path(key),
            "Unexpected static mesh " + key)
    raw = int(mesh.get_num_triangles(0))
    require(raw>0, "No source triangles")
    group = code(key)[:16]
    entries = row["actors"]
    if row["region"] == "alpine":
        # No world actor owns the window until the original native installer runs.
        shape = mesh.get_bounding_box()
        lo,hi = coords(shape.min),coords(shape.max)
        at = row["origin"]
        mats = [mesh.get_material(i) for i in range(len(mesh.get_editor_property("static_materials")))]
        require(mats and all(mats), "Town slot missing")
        entries = [dict(name="", tags=[], pose=[at,[0.,0.,0.],[1.,1.,1.]],
                   centre=[a+(l+h)*.5 for a,l,h in zip(at,lo,hi)],
                   extent=[(h-l)*.5 for l,h in zip(lo,hi)], materials=[m.get_path_name() for m in mats],
                   shadow=True, actor_collision=False)]
    slots = len(entries[0]["materials"])
    require(slots>0 and all(len(r["materials"])==slots for r in entries), "Inconsistent slots")
    colours, mat_packages = {}, set()
    for r in entries:
        choice = code(r["materials"])[:14]
        if choice in colours:
            continue
        palette = []
        for mat_key in r["materials"]:
            mat = E.load_asset(mat_key)
            require(mat and mat.get_path_name()==mat_key, "Unresolved or redirected material " + mat_key)
            palette.append(shade(mat,row["region"]))
            mat_packages.add(package(mat))
        colours[choice] = palette

    goal = ctx.budget["far_mesh_goal"]
    if row["region"]=="alpine":
        goal *= 2
    if len(entries)>32:
        goal=min(goal,max(8,ctx.budget["extra_far_triangles"]//(4*len(entries))))
    far = output(ctx, group, "_far", reduced(mesh, goal, slots, row["region"]=="alpine"))
    medium = None
    if ctx.tier=="Phone":
        cap = min(12000, max(4*goal, int(raw*.32)))
        medium = output(ctx, group, "_near", reduced(mesh, cap, slots, row["region"]=="alpine"))
    if row["region"]=="alpine":
        require(far["faces"] and (not medium or medium["faces"]),
                "Incomplete native window shape. Keep the original installation.")
    dependencies = reg.report({key}|mat_packages)
    verify_file(file, fingerprint)
    return dict(key=key,sha=fingerprint, group=group, raw=raw, far=far, medium=medium,
                dependencies=dependencies, region=row["region"], actors=entries, colours=colours)


def measure(ctx, proposal, first, count):
    require(not E.does_asset_exist(ctx.map), "Source stage already assembled")
    reg = Registry(ctx.content)
    records = []
    for row in proposal["selected"][first:first+count]:
        info = sample(ctx, row, reg)
        records.append(info)
    require(records, "Empty input batch")
    ctx.put("measure/%05d" % first, first=first, count=count,
            proposal=digest(ctx.path("proposed")), results=records)
