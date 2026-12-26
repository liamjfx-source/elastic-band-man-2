"""Disposable copy only. Duplicate, substitute and audit in separate processes."""
from __future__ import annotations
import shutil
import unreal as u

from basis import asset, code, digest, item_tag, object_path, require, verify_file
from pack import annotation, check, fresh, loaded, matching, place, plain
from survey import (A, E, L, Registry, current, host, materials, mesh_of, open_level,
                    ownership, package, protected, tags)


def inventory(ctx, plan):
    """No UObject creation or loading. Re-read every source and sealed result."""
    assets = {ctx.material:ctx.audit["assets"][ctx.material]}
    for key, sha in plan["source_assets"].items():
        verify_file(asset(ctx.content,key),sha)
    for r in ctx.items.values():
        assets[r["high"]] = ctx.audit["assets"][r["high"]]
    levels = {}
    faces = 0
    for cell in plan["cells"]:
        rec = check(ctx,cell)
        levels[cell["package"]] = rec["sha"]
        for key in set(rec["assets"]).intersection(assets):
            require(key in plan["shared"] and assets[key]==rec["assets"][key],
                    "Unapproved shared package or divergent bytes")
        assets.update(rec["assets"])
        faces += rec["faces"]
    require(faces==plan["stats"]["total_far"] and len(levels)==len(plan["cells"]) and
            set(assets)=={ctx.material}|{r[k] for r in plan["items"] for k in ("high","low")},
            "Incomplete package set")
    for key,sha in assets.items():
        verify_file(asset(ctx.content,key),sha)
    return levels,assets


def clone(ctx):
    fresh(ctx.map)
    plan = ctx.plan()
    inventory(ctx,plan)
    ctx.donor()
    require(ctx.map!=ctx.base["map"] and ctx.map.endswith("_P02_"+ctx.rev), "Child identity")
    # Never traverse the duplicate in the warm process. The original #213
    # recovery identified transient differences immediately after duplication.
    obj = E.duplicate_asset(ctx.base["map"],ctx.map)
    require(obj and obj.get_path_name()==object_path(ctx.map) and E.save_loaded_asset(obj,False),
            "Unable to duplicate the sealed host")
    file = asset(ctx.content,ctx.map,True)
    sha = digest(file)
    backup = ctx.out / "pristine_child.umap"
    with file.open("rb") as src, backup.open("xb") as dst:
        shutil.copyfileobj(src,dst)
    verify_file(backup,sha)
    ctx.donor()
    ctx.done("clone",sha256=sha)


def fixed(actors, survey, changed=frozenset()):
    require(ownership(actors.values())==survey["census"],"Changed tag owners")
    require(sum(a.get_class().get_path_name()=="/Script/ElasticBandManV2.EBMDayNightCycle"
                for a in actors.values())<=1,"Multiple authored day/night owners")
    expected = survey["protected"]
    require(set(actors)-changed==set(expected)-changed,"Unexpected persistent actors")
    for name in set(expected)-changed:
        require(protected(actors[name])==expected[name],"Protected owner changed " + name)


def original_tags(a):
    return [t for t in tags(a) if not t.startswith(("EBM_DS_","EBM_WR_"))]


def expected_tags(ctx, row, original):
    return sorted(original + ["EBM_DS_PROXY",item_tag(row["uid"]),annotation(ctx)] +
                  ([row["selector"]] if row.get("selector") else []) +
                  ([] if row["lead"] else ["EBM_WR_MEMBER"]) +
                  (["EBM_WR_WINDOW"] if row["region"]=="alpine" else []))


def check_owners(ctx, plan, actors, names, previous):
    survey = ctx.take("survey")
    require(len(actors)==survey["actor_count"]+37 and len(names)==len(set(names.values()))==
            len(plan["items"]), "Actor count or identity mismatch")
    changed = set(names.values())
    fixed(actors,survey,changed)
    require(changed=={name for name,a in actors.items() if "EBM_DS_PROXY" in tags(a)} and
            sum("EBM_WR_WINDOW" in tags(a) for a in actors.values())==37,
            "Proxy owner set changed")
    require(not any(set(tags(a)) & {"EBM_ZERMATT_STATIC_TOWN","EBM_ZERMATT_STATIC_TERRAIN"}
                    for a in actors.values()),"Static installer already represented by another owner")
    for row in plan["items"]:
        uid = row["uid"]
        a = actors[names[uid]]
        c = a.get_component_by_class(u.StaticMeshComponent)
        window = row["region"]=="alpine"
        require((not row["actor"] if window else row["actor"]==a.get_name()) and c and
                len(a.get_components_by_class(u.StaticMeshComponent))==1 and
                tags(a)==expected_tags(ctx,row,previous[uid]) and matching(a,row) and
                a.get_class().get_path_name()=="/Script/Engine.StaticMeshActor" and
                not a.get_actor_enable_collision() and bool(a.get_editor_property("hidden"))==window,
                "Lost actor or service identity " + uid)
        schedule = ["ebm_night=public.meridianfuture"] if row["region"]=="meridian" and row["lead"] else []
        require(mesh_of(c) and mesh_of(c).get_path_name()==object_path(row["low"]) and
                materials(c)==[object_path(ctx.material)] and not c.get_editor_property("override_materials") and
                not c.get_editor_property("cast_shadow") and not c.get_editor_property("generate_overlap_events")
                and str(c.get_collision_profile_name())=="NoCollision" and
                c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION and
                bool(c.get_editor_property("visible"))==row["lead"] and
                bool(c.get_editor_property("hidden_in_game"))!=row["lead"] and
                [str(t) for t in c.get_editor_property("component_tags")]==schedule,
                "Unexpected geometry, collision, schedule or visibility " + uid)


def assemble(ctx):
    plan = ctx.plan()
    survey = ctx.take("survey")
    sha = ctx.receipt("clone")["sha256"]
    file = asset(ctx.content,ctx.map,True)
    verify_file(file,sha)
    verify_file(ctx.out / "pristine_child.umap",sha)
    inventory(ctx,plan)
    open_level(ctx.map)
    actors = host()
    fixed(actors,survey)
    names, previous, processed = {}, {}, set()
    for row in plan["items"]:
        require(current()==ctx.map, "Wrong authoring map")
        uid = row["uid"]
        window = row["region"]=="alpine"
        if window:
            a = place(row)
            a.set_actor_label("Alpine visual | " + uid)
            a.set_actor_hidden_in_game(True)
            previous[uid] = []
        else:
            a = actors[row["actor"]]
            previous[uid] = original_tags(a)
            c = a.get_component_by_class(u.StaticMeshComponent)
            expected = ctx.items[uid]["low"] if uid in ctx.items else row["source"]
            require(c and package(mesh_of(c))==expected and matching(a,row) and
                    c.get_collision_enabled()==u.CollisionEnabled.NO_COLLISION and
                    str(c.get_collision_profile_name())=="NoCollision","Refuse to replace " + uid)
        name = a.get_name()
        require(name not in processed,"Duplicate scene actor")
        processed.add(name)
        names[uid] = name
        c = plain(a)
        c.set_editor_property("override_materials",[])
        c.set_static_mesh(loaded(row["low"]))
        if not window and uid not in ctx.items:
            # An aggregate is wider than its lead. Never inherit a per-prop
            # fade distance that can remove an adjacent silhouette.
            c.set_editor_property("ld_max_draw_distance",0.0)
            c.set_editor_property("never_distance_cull",True)
        if not row["lead"] or window:
            c.set_editor_property("component_tags",[])
        # Non-leads retain their original service-facing tags and transform,
        # but point at their group's *one* physical mesh. No dormant old art.
        c.set_visibility(row["lead"])
        c.set_hidden_in_game(not row["lead"])
        preserved = [t for t in a.get_editor_property("tags")
                     if not str(t).startswith(("EBM_DS_","EBM_WR_"))]
        a.set_editor_property("tags",preserved+[u.Name(t) for t in expected_tags(ctx,row,[])])
    check_owners(ctx,plan,host(),names,previous)
    require(current()==ctx.map and L.save_current_level(),"Child save")
    ctx.donor()
    ctx.done("assemble",sha256=digest(file),names=names,previous=previous,
             protected=code(survey["protected"]), census=code(survey["census"]))

def hard_edges(ctx,plan,survey):
    registry = Registry(ctx.content)
    before = registry.report([ctx.base["map"]])
    require(before==survey["resident"], "Parent registry changed since survey")
    resident = registry.report([ctx.map])
    hosts = {ctx.base["map"],ctx.base["source"],ctx.map}
    rows = {r["uid"]:r for r in plan["items"]}
    maps = {c["package"] for c in plan["cells"]}
    lows = {r["low"] for r in rows.values()}
    highs = {r["high"] for r in rows.values()}
    originals = {r["source"] for r in ctx.items.values()} | set(plan["source_assets"])
    obsolete = {r["mesh"] for r in ctx.base["retired"]}
    removed = set(plan["expected_removed"])
    old_lows = {r["low"] for r in ctx.items.values()}
    refuse = highs | originals | obsolete | maps | removed | (hosts-{ctx.map})
    physical = registry.report([t["mesh"] for t in ctx.req["table"] if not t["window"]])
    require(physical==survey["runtime"],"Runtime terrain dependencies changed")
    hot = resident.keys() | physical.keys()
    pins = refuse & hot
    require(not pins, "Persistent hard pins " + str(sorted(pins)[:10]))
    require(lows|{ctx.material} <= resident.keys() and removed <= before.keys() and
            len(lows)==len(maps),"Missing persistent proof")
    # The only new package roots in the host are the combined meshes and
    # the child itself. They all share the already resident pilot material.
    unexpected = resident.keys() - before.keys() - lows - {ctx.map}
    require(not unexpected, "Unexpected new host dependencies " + str(sorted(unexpected)[:8]))
    cell_reach = {}
    shared = {p:[] for p in plan["shared"]}
    dependencies = {}
    for cell in plan["cells"]:
        key = cell["package"]
        reach = registry.closure([key])
        needed = {rows[uid]["high"] for uid in cell["items"]}
        require(highs & reach == needed and maps & reach == {key} and
                not reach.intersection(lows | hosts | obsolete | old_lows | (originals-needed)),
                "Cross-cell hard pin or parent dependency " + key)
        require(ctx.tier!="Phone" or not reach.intersection(originals),"Phone references full desktop art")
        for shared_key in needed & shared.keys():
            shared[shared_key].append(len(cell_reach))
        deferred=sorted(reach-hot)
        for p in deferred:
            if p.startswith("/Game/") and p not in maps and p not in highs:
                dependencies.setdefault(p,[]).append(len(cell_reach))
        cell_reach[key] = dict(count=len(reach), hard=code(sorted(reach)),exclusive=deferred)
    require(shared==plan["shared"], "Cell users of shared native meshes differ from the catalog")
    released = before.keys()-resident.keys()-hosts
    added = resident.keys()-before.keys()-hosts
    require(all(before[p] for p in removed) and all(resident[p] for p in lows),
            "Unavailable package sizes. Check loose content and mounts")
    delta = sum(before[p] for p in removed)-sum(resident[p] for p in lows)
    direct = len(removed)-len(lows)
    # Two different denominators. The map includes more than static meshes.
    # Neither the on-disk delta nor actor count stands in for peak working set.
    gates = dict(complete_graph=len(before)-len(resident)>=ctx.budget["extra_static_floor"],
                 fewer_meshes=direct==plan["stats"]["expected_static_mesh_delta"] and
                               direct>=ctx.budget["extra_static_floor"],
                 smaller_mesh_files=delta>0)
    watch = {}
    for p,indices in sorted(dependencies.items()):
        assets=registry.api.get_assets_by_package_name(u.Name(p),include_only_on_disk_assets=True)
        require(assets,"Cannot establish asset identity for "+p)
        for entry in assets:
            object_id=str(entry.package_name)+"."+str(entry.asset_name)
            require(str(entry.package_name)==p,"Unexpected deferred asset")
            watch[object_id]=indices
    return dict(before_packages=len(before),after_packages=len(resident),detached=sorted(released),
                monitored_objects=watch,permanent_runtime=physical,
                new=sorted(added),persistent=resident,cells=cell_reach,hard_pins=len(pins),
                static_mesh_reduction=direct,loose_mesh_bytes_reduction=delta,
                before_static_direct=survey["static_mesh_packages"],gates=gates)


def audit(ctx):
    plan = ctx.plan()
    survey = ctx.take("survey")
    saved = ctx.receipt("assemble")
    verify_file(asset(ctx.content,ctx.map,True),saved["sha256"])
    levels,assets = inventory(ctx,plan)
    open_level(ctx.map)
    actors = host()
    check_owners(ctx,plan,actors,saved["names"],saved["previous"])
    closure = hard_edges(ctx,plan,survey)
    observed = {package(mesh_of(c)) for a in actors.values()
                for c in a.get_components_by_class(u.StaticMeshComponent) if mesh_of(c)}
    expected = (set(survey["assets"])-set(plan["expected_removed"]))|{r["low"] for r in plan["items"]}
    require(observed==expected and len(observed)+closure["static_mesh_reduction"]==
            survey["static_mesh_packages"],"Actual component inventory drift")
    closure["after_static_direct"] = len(observed)
    ctx.done("graph",**closure)
    u.log("WR_HARD_GRAPH " + str((closure["before_packages"],closure["after_packages"],
          closure["static_mesh_reduction"],closure["loose_mesh_bytes_reduction"],closure["gates"])))
    require(all(closure["gates"].values()),"HOLD. Preserve graph.json and review the footprint before any launch")
    ctx.donor()
    verify_file(asset(ctx.content,ctx.map,True),saved["sha256"])
    ctx.done("audit",sha256=saved["sha256"],protected=saved["protected"],census=saved["census"],
             registry="fresh-process-hard-package-closure",hard_pins=0,reachable=closure["after_packages"],
             parked=len(ctx.base["retired"]),packages=levels,assets=assets,graph=digest(ctx.path("graph")),
             assembly=digest(ctx.path("assemble")),clone=digest(ctx.path("clone")))
