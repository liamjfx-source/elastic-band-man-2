"""Plan one reproducible, cumulative private child from a sealed base."""
from __future__ import annotations
from collections import Counter, defaultdict
from copy import deepcopy
import math

from basis import MIB, POLICY, asset, code, digest, require, verify_file
from author import arrival_envelope


def rectangle(rows):
    return [min(r["centre"][i]-r["extent"][i] for r in rows) for i in range(2)] + [
             max(r["centre"][i]+r["extent"][i] for r in rows) for i in range(2)]


def union(bounds):
    return [(min if i<2 else max)(r[i] for r in bounds) for i in range(4)]


def prepare_group(ctx, group, survey):
    key = group["key"]
    verify_file(asset(ctx.content,key), group["sha"])
    rec = group["medium"]
    layers = []
    for owner in group["actors"]:
        origin,angle,scale = owner["pose"]
        uid = "WR_" + code([key,owner["name"],origin])[:20]
        palette = code(owner["materials"])[:14]
        near_key = group["group"] + "_" + palette
        high = ctx.root + "/Near/SM_" + near_key if rec else key
        layers.append(dict(uid=uid, actor=owner["name"], region=group["region"], source=key,
                           at=origin, rotation=angle, scale=scale, high=high,
                           high_faces=rec["faces"] if rec else group["raw"],
                           near=rec, far=group["far"], palette=group["colours"][palette],
                           materials=owner["materials"], shadow=owner["shadow"],
                           actor_collision=owner["actor_collision"], tags=owner["tags"],
                           selector=owner.get("selector","")))
    # Count rendered faces per actor and a mesh payload per distinct asset.
    # Always add package overhead and charge referenced game assets even
    # when more than one active level could legitimately share the texture.
    unknown = [k for k,v in group["dependencies"].items() if k.startswith("/Game/") and v is None]
    require(not unknown or rec, "Unmeasured runtime dependency. Inspect the native file " + str(unknown[:4]))
    triangles = sum(i["high_faces"] for i in layers)
    unique_meshes = {i["high"] for i in layers}
    mesh_cost = ctx.budget["near_geometry_per_face"] * layers[0]["high_faces"] * len(unique_meshes)
    charges = {} if rec else {k:n for k,n in group["dependencies"].items()
                              if k!=key and n and k.startswith("/Game/")}
    memory = 65536*len(layers) + max(mesh_cost, 0 if rec else group["dependencies"][key])
    return dict(key=key, high=unique_meshes, region=group["region"], layers=layers, memory=memory,
                bounds=rectangle(group["actors"]), triangles=triangles, charges=charges,
                far_faces=group["far"]["faces"]*len(layers))


def selection_cost(groups):
    dependencies = {k:n for g in groups for k,n in g["charges"].items()}
    return sum(g["memory"] for g in groups) + sum(dependencies.values())


def partition(ctx,row,survey):
    """All users of one mesh must leave together, but can load independently.

    Use small spatial batches, billing at least one complete mesh to each
    bucket that can request it. Never put remote stands in the same cell.
    """
    if row["region"]=="alpine":
        return [prepare_group(ctx,row,survey)]
    spatial=defaultdict(list)
    for owner in row["actors"]:
        spatial[tuple(math.floor(v/12000.) for v in owner["centre"][:2])].append(owner)
    groups=[]
    for tile in sorted(spatial):
        chunk=[]
        for item in sorted(spatial[tile],key=lambda r:r["name"]):
            bounds=rectangle(chunk+[item])
            if chunk and (len(chunk)>=32 or
                          max(bounds[i+2]-bounds[i] for i in range(2))>ctx.budget["slot_range_cm"]):
                groups.append(prepare_group(ctx,dict(row,actors=chunk),survey))
                chunk=[]
            chunk.append(item)
        groups.append(prepare_group(ctx,dict(row,actors=chunk),survey))
    return groups


def build(ctx, records, proposal):
    target = ctx.base
    survey = ctx.take("survey")
    require([r["key"] for r in records]==[r["key"] for r in proposal["selected"]], "Incomplete samples")
    plan = dict(schema=1, tier=ctx.tier, map=ctx.map, root=ctx.root, source=target["map"],
                policy=deepcopy(target["policy"]), arrival=target["arrival"], cells=deepcopy(target["cells"]),
                items=[], survey=digest(ctx.path("survey")), proposal=digest(ctx.path("proposed")),
                inherited=len(target["cells"]), rejected=[], reduction={}, source_assets={})
    cfg = plan["policy"]
    # Reserve the additional shadowless fine canopy inside the original ceiling.
    cfg["detail_mib"] -= ctx.budget["forest_mib"]
    original_far = target["stats"]["proxy_faces"]
    require(original_far<=target["policy"]["proxy_faces"], "Parent is over its own proxy budget")
    far_limit = min(ctx.budget["extra_far_triangles"],ctx.budget["max_far_triangles"]-original_far)
    for cell in plan["cells"]:
        for i,uid in enumerate(cell["items"]):
            old = ctx.items[uid]
            plan["items"].append(dict(uid=uid, region="meridian", actor=survey["owners"][uid],
                    at=old["at"], rotation=[0.,-90.,0.], scale=[1.,1.,1.],
                    low=ctx.root + "/Far/SM_" + cell["key"], high=old["high"], lead=(i==0)))
    bins = defaultdict(list)
    running = 0
    keys = {r["key"] for r in records}
    used = set()
    # Stable priorities keep every earlier region ahead of later extensions.
    # Prefer cold-map assets over new runtime-only detail after the Alpine pass.
    ordered = sorted(records, key=lambda g:({"alpine":0,"park":1}.get(g["region"],2),
                     -int(g["dependencies"].get(g["key"]) or 0), g["key"]))
    for row in ordered:
        if not row["far"]["faces"] or (row["medium"] and not row["medium"]["faces"]):
            plan["rejected"].append([row["key"],"no intact representation within proxy budget"])
            continue
        pieces = partition(ctx,row,survey)
        reason = ""
        key = row["key"]
        total = sum(g["far_faces"] for g in pieces)
        if set(row["dependencies"]) & (keys - {key}):
            reason = "cross-linked source group"
        if any(selection_cost([g])>cfg["cell_mib"]*MIB or g["triangles"]>cfg["detail_faces"]
               for g in pieces):
            reason = "oversize single asset group"
        if running + total>far_limit:
            reason = "proxy ceiling"
        if row["region"]=="alpine":
            require(not reason, "Do not partially substitute Zermatt's window set: " + reason)
        if reason:
            plan["rejected"].append([key,reason])
            continue
        near = {p for piece in pieces for p in piece["high"]}
        require(not near.intersection(used), "Different originals aliased a near asset")
        used.update(near)
        plan["source_assets"][key] = row["sha"]
        running += total
        for group in pieces:
            x,y,X,Y = group["bounds"]
            # Each native Alpine window gets an exact, independent socket.
            bucket = (group["region"], math.floor((x+X)/24000.), math.floor((y+Y)/24000.),
                      key if group["region"]=="alpine" else "")
            bins[bucket].append(group)

    def add(groups):
        actors = [i for g in groups for i in g["layers"]]
        number = len(plan["cells"])-plan["inherited"]
        key = ctx.rev + "_V%04d" % number
        for n,a in enumerate(actors):
            a.update(low=ctx.root + "/Far/SM_" + key, lead=n==0)
        cell = dict(key=key, package=ctx.root + "/Cells/" + key, items=[a["uid"] for a in actors],
                    cost=selection_cost(groups), faces=sum(g["triangles"] for g in groups),
                    bounds=union([g["bounds"] for g in groups]))
        plan["cells"].append(cell)
        plan["items"].extend(actors)

    for bucket in sorted(bins):
        pending = []
        for group in bins[bucket]:
            branch = pending+[group]
            merged = union([g["bounds"] for g in branch])
            if pending and (selection_cost(branch)>cfg["cell_mib"]*MIB or
                    sum(g["triangles"] for g in branch)>cfg["detail_faces"] or
                    sum(len(g["layers"]) for g in branch)>48 or
                    max(merged[i+2]-merged[i] for i in range(2))>ctx.budget["slot_range_cm"]):
                add(pending)
                pending = []
            pending.append(group)
        if pending:
            add(pending)
    near_by_id={r["uid"]:r["high"] for r in plan["items"]}
    owners=defaultdict(list)
    for ix,cell in enumerate(plan["cells"]):
        for path in {near_by_id[uid] for uid in cell["items"]}:
            owners[path].append(ix)
    plan["shared"]={p:idx for p,idx in sorted(owners.items()) if len(idx)>1}
    require(all(idx[0]>=plan["inherited"] for idx in plan["shared"].values()),"Cross-pilot alias")
    stats = Counter(row["region"] for row in plan["items"])
    require(stats["alpine"]==37 and stats["meridian"]==len(ctx.items), "Unexpected tile ownership")
    require(ctx.req["phase"]=="alpine" or stats["park"], "No eligible park groups. Inspect real tags and pinned assets.")
    require(ctx.req["phase"]!="regions" or set(stats)-{"alpine","meridian","park"},
            "No eligible regional group. Review exact nominations from the survey.")
    require(len({i["uid"] for i in plan["items"]})==len(plan["items"]), "Duplicate stable ID")
    removed = {i["low"] for i in ctx.items.values()} | {
                   r["source"] for r in plan["items"] if r["region"] not in ("meridian","alpine")}
    predicted = len(removed)-len(plan["cells"])
    require(predicted>=ctx.budget["extra_static_floor"], "Too few persistent mesh references can be removed")
    # Shared packed buffers replace many independent assets. Bound the larger
    # face total by the original byte cap, including one shell actor per slot.
    far_bytes = 192*(original_far+running) + 16384*len(plan["cells"]) + 2048*len(plan["items"])
    require(far_bytes <= cfg["proxy_mib"]*MIB, "Packed geometry exceeds the persistent proxy allowance")
    cfg["revision"] = ctx.rev
    cfg["proxy_faces"] = ctx.budget["max_far_triangles"]
    plan["expected_removed"] = sorted(removed)
    plan["arrival"] = arrival_envelope(plan["cells"], target["arrival"]["radius_cm"], cfg)
    plan["stats"] = dict(by_region=stats, shared_near=len(plan["shared"]), old_far=original_far, added_far=running,
                         total_far=original_far+running, proxy_estimate=far_bytes, packed_meshes=len(plan["cells"]),
                         expected_static_mesh_delta=predicted, deferred_original_meshes=len(plan["source_assets"]),
                         estimated_removed_asset_bytes=sum(survey["resident"][p] for p in removed))
    ctx.put("plan", **plan)
    print("WR_PLAN", digest(ctx.path("plan")), plan["stats"])
