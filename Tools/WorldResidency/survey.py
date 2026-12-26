"""Read-only Unreal Editor inventory. Invoked by editor.py, never in a game."""
from __future__ import annotations

from collections import Counter, defaultdict
import math
import re
from pathlib import Path
import unreal as u

from basis import MIB, POLICY, asset, code, digest, item_tag, object_path, require, verify_file

A = u.get_editor_subsystem(u.EditorActorSubsystem)
L = u.get_editor_subsystem(u.LevelEditorSubsystem)
W = u.get_editor_subsystem(u.UnrealEditorSubsystem)
E = u.get_editor_subsystem(u.EditorAssetSubsystem)


def current():
    return W.get_editor_world().get_path_name().split(".")[0]


def open_level(key):
    require(L.load_level(key) and current() == key, "Wrong or missing level " + key)


def coords(v):
    return [round(float(k), 3) for k in (v.x, v.y, v.z)]


def rotation(r):
    return [round(float(k), 5) for k in (r.pitch, r.yaw, r.roll)]


def pose(actor):
    return [coords(actor.get_actor_location()), rotation(actor.get_actor_rotation()),
            [round(float(x), 7) for x in coords_raw(actor.get_actor_scale3d())]]


def coords_raw(v):
    return v.x, v.y, v.z


def package(obj):
    return obj.get_path_name().split(".")[0] if obj else ""


def tags(actor):
    return sorted(str(t) for t in actor.get_editor_property("tags"))


def mesh_of(c):
    return c.get_editor_property("static_mesh")


def materials(c):
    return [m.get_path_name() if m else "" for m in
            (c.get_material(i) for i in range(c.get_num_materials()))]


def disk(content, key):
    # Separate exported game packages from memory consumption. Plugin and
    # engine dependency bytes are not inferred from /Game paths.
    if not re.fullmatch(r"/Game/[A-Za-z0-9_/]+", key) or len(key) >= 260:
        return None
    path = asset(content, key)
    if not path.is_file():
        return None
    return sum(f.stat().st_size for f in (path, path.with_suffix(".uexp"), path.with_suffix(".ubulk"),
               path.with_suffix(".uptnl"), path.with_suffix(".m.ubulk")) if f.is_file())


class Registry:
    def __init__(self, content):
        self.api = u.AssetRegistryHelpers.get_asset_registry()
        self.api.search_all_assets(True)
        self.opts = u.AssetRegistryDependencyOptions()
        for flag in ("hard_package_references", "soft_package_references", "hard_management_references",
                     "soft_management_references", "searchable_names"):
            self.opts.set_editor_property("include_" + flag, flag=="hard_package_references")
        if hasattr(self.opts, "include_game_package_references"):
            self.opts.set_editor_property("include_game_package_references", True)
            self.opts.set_editor_property("include_editor_only_package_references", False)
        self.refs, self.sizes = {}, {}
        self.content = content

    def follow(self, root):
        if root not in self.refs:
            self.refs[root] = {str(k) for k in (self.api.get_dependencies(u.Name(root), self.opts) or ())
                               if not str(k).startswith(("/Script/", "/Temp/"))}
        return self.refs[root]

    def closure(self, roots):
        seen, queue = set(roots), list(roots)
        while queue:
            key = queue.pop()
            for name in self.follow(key) - seen:
                seen.add(name)
                queue.append(name)
        return seen

    def size(self, key):
        if key not in self.sizes:
            self.sizes[key] = disk(self.content, key)
        return self.sizes[key]

    def report(self, roots):
        reach = self.closure(roots)
        return {name:self.size(name) for name in sorted(reach)}


def component_signature(c):
    result = [c.get_name(), c.get_class().get_path_name(), package(mesh_of(c)),
              str(c.get_collision_profile_name()), str(c.get_collision_enabled()),
              c.get_editor_property("visible"), c.get_editor_property("hidden_in_game"),
              c.get_editor_property("cast_shadow"), str(c.get_editor_property("mobility")),
              sorted(str(t) for t in c.get_editor_property("component_tags")), materials(c)]
    if isinstance(c, u.InstancedStaticMeshComponent):
        entries = []
        for i in range(c.get_instance_count()):
            t = c.get_instance_transform(i, world_space=False)
            require(t, "Unreadable instance transform")
            entries.append([coords(t.translation), [round(x,6) for x in
                            (t.rotation.x,t.rotation.y,t.rotation.z,t.rotation.w)], coords(t.scale3d)])
        result.append([len(entries),code(entries)])
    return result


def protected(a):
    # No labels or editor folder names are used as stable IDs. An editor can
    # regenerate these while cold-loading a duplicate.
    comps = a.get_components_by_class(u.StaticMeshComponent)
    parent = a.get_attach_parent_actor()
    row = [a.get_name(), a.get_class().get_path_name(), tags(a), pose(a),
           a.get_actor_enable_collision(), bool(a.get_editor_property("hidden")),
           parent.get_name() if parent else "", sorted(component_signature(c) for c in comps)]
    if "EBM_INTERIOR_FURNITURE" in row[2]:
        require(a.count_blocker_instances() == 1736, "Changed furniture collision owner")
    if "EBM_FUTURE_BEAMS" in row[2]:
        require(len(a.get_editor_property("mounts_cm")) == len(a.get_editor_property("channels")) ==
                8082, "Changed light datum")
    return code(row)


def ownership(actors):
    census = Counter(t for a in actors for t in tags(a))
    for t,count in {"EBM_MERIDIAN_FUTURE":964, "EBM_FUTURE_BEAMS":1, "EBM_HORIZON_H01":3,
                    "EBM_INTERIOR_STREET":138, "EBM_INTERIOR_MAKER":6, "EBM_INTERIOR_FURNITURE":1,
                    "EBM_MARQUEE_E1":23, "EBM_MERIDIAN_ROAD":24, "EBM_MERIDIAN_CYCLE":1}.items():
        require(census[t] == count, "Unexpected host owner count " + t)
    return dict(sorted((k,n) for k,n in census.items() if not k.startswith(("EBM_DS_", "EBM_WR_"))))


def host():
    result = A.get_all_level_actors()
    actors = {a.get_name():a for a in result}
    require(len(actors)==len(result) and
            all(a.get_outer().get_outer()==W.get_editor_world() for a in result),
            "Unexpected external level or duplicate owner name")
    return actors


def exclusions(a, comps):
    if a.get_class().get_path_name() != "/Script/Engine.StaticMeshActor":
        return "native/blueprint/instance owner"
    if len(comps)!=1 or comps[0].get_class().get_path_name()!="/Script/Engine.StaticMeshComponent":
        return "compound or instanced visual"
    c = comps[0]
    if a.get_attach_parent_actor() or a.get_attached_actors() or a.get_editor_property("static_mesh_component")!=c:
        return "attached"
    if len(a.get_components_by_class(u.ActorComponent)) != 1:
        return "additional actor components"
    if c.get_editor_property("mobility") != u.ComponentMobility.STATIC or c.is_simulating_physics():
        return "dynamic"
    if str(c.get_collision_profile_name())!="NoCollision" or c.get_collision_enabled()!=u.CollisionEnabled.NO_COLLISION:
        return "collision/query/trace"
    if (not c.get_editor_property("visible") or c.get_editor_property("hidden_in_game") or
            a.get_editor_property("hidden") or a.get_editor_property("is_editor_only_actor")):
        return "hidden or editor-only"
    if c.get_editor_property("component_tags"):
        return "component tag owner"
    if c.get_editor_property("render_custom_depth") or c.get_editor_property("overlay_material"):
        return "custom or overlay material"
    if not mesh_of(c) or not package(mesh_of(c)).startswith("/Game/"):
        return "empty, engine or plugin primitive"
    if not c.get_num_materials() or not all(materials(c)):
        return "missing slot"
    if any(not p.startswith(("/Game/","/Engine/")) or ":" in p for p in materials(c)):
        return "transient or plugin override"
    t = pose(a)
    if not all(math.isfinite(x) for group in t for x in group) or min(t[2]) < .001 or max(t[2])>1000.:
        return "mirrored, singular or extreme transform"
    return ""


def survey(ctx):
    from selection import region_for, blocked
    require(not E.does_asset_exist(ctx.map) and not E.does_directory_exist(ctx.root), "Existing child")
    open_level(ctx.base["map"])
    actors = host()
    require(len(actors)==10775, "D01/D02 shell census changed")
    all_tags = ownership(actors.values())
    reg = Registry(ctx.content)
    resident = reg.report([ctx.base["map"]])
    base_lows = {row["low"]:uid for uid,row in ctx.items.items()}
    highs = {row["high"] for row in ctx.items.values()}
    require(set(base_lows)<=set(resident) and not set(resident) & (highs | set(ctx.audit["packages"])),
            "Parent graph changed or incomplete")
    require(len(resident)==ctx.audit["reachable"], "Use the same registry, mounts and graph as the sealed audit")
    proofs, owners, candidates, assets = {}, {}, {}, {}
    uses, flags, reasons = defaultdict(list), Counter(), Counter()
    for name,a in sorted(actors.items()):
        proofs[name] = protected(a)
        actor_tags = tags(a)
        comps = a.get_components_by_class(u.StaticMeshComponent)
        for c in comps:
            mesh = mesh_of(c)
            if not mesh:
                continue
            k = package(mesh)
            uses[k].append(name)
            if k not in assets:
                assets[k] = dict(triangles=int(mesh.get_num_triangles(0)), bytes=reg.size(k))
        if "EBM_DS_PROXY" in actor_tags:
            require(len(comps)==1, "Multiple old low meshes")
            key = package(mesh_of(comps[0]))
            uid = base_lows.get(key)
            require(uid and uid not in owners and item_tag(uid) in actor_tags and
                    "EBM_DS_PLAN_" + ctx.req["parent_plan"] in actor_tags and
                    not a.get_actor_enable_collision() and
                    str(comps[0].get_collision_profile_name())=="NoCollision" and
                    math.dist(pose(a)[0],ctx.items[uid]["at"])<.55, "Unexpected D01 low owner")
            owners[uid] = name
            continue
        if not comps:
            reasons["non-mesh owner"]+=1
            continue
        # No tag never grants automatic eligibility. Record a deterministic
        # survey identity for a private, explicit Q03 nomination only.
        why = exclusions(a, comps) or (blocked(actor_tags) if actor_tags else "")
        if why:
            reasons[why]+=1
            for c in comps:
                flags[package(mesh_of(c))]+=1
            continue
        c = comps[0]
        mesh = package(mesh_of(c))
        centre,extent = a.get_actor_bounds(False)
        require(mesh in resident, "Mesh missing in registry " + name)
        region = region_for(actor_tags)
        selector = "EBM_WR_SURVEY_" + code([ctx.req["parent_sha"],proofs[name]])[:24]
        candidates[name] = dict(name=name, tags=actor_tags, region=region, mesh=mesh, selector=selector,
                review_label=a.get_actor_label(),review_folder=str(a.get_folder_path()),
                pose=pose(a), centre=coords(centre), extent=coords(extent),
                materials=materials(c), shadow=bool(c.get_editor_property("cast_shadow")),
                actor_collision=bool(a.get_actor_enable_collision()), fingerprint=proofs[name])
    require(set(owners)==set(ctx.items), "Missing Meridian owners")
    require(all(len(uses[k])==1 for k in base_lows), "Shared Meridian low outside the pilot")
    # Count direct references from every reachable package. Only the map may
    # point at a detachable candidate, including through class defaults.
    other = Counter(ref for parent in resident if parent!=ctx.base["map"] for ref in reg.follow(parent))
    for key,names in uses.items():
        assets[key].update(users=sorted(names), fixed_users=flags[key], other_referencers=other[key])
    windows = [t for t in ctx.req["table"] if t["window"]]
    require(not set(resident).intersection(t["mesh"] for t in windows),
            "Window tiles are already serialized. Do not mix static and runtime owners.")
    # The static installer is invisible to the host's serialized graph.
    # Trace its actual native roots separately. Preserve every dependency of
    # the 55 terrain and 67 solid town packages, even under an additional tag.
    physical = reg.report([t["mesh"] for t in ctx.req["table"] if not t["window"]])
    require(not set(physical).intersection({t["mesh"] for t in windows} | highs | set(base_lows)),
            "An always-loaded terrain package depends on deferred art")
    for key in assets:
        assets[key]["runtime_root"] = key in physical
    groups = defaultdict(list)
    for name,row in candidates.items():
        groups[row["mesh"]].append(name)
    biggest = sorted(((n or 0,k) for k,n in resident.items()), reverse=True)
    ctx.donor()
    ctx.put("survey", map=ctx.base["map"], protected=proofs, census=all_tags,
            owners=owners, resident=resident, runtime=physical, assets=assets, candidates=candidates,
            groups=groups, exclusions=reasons, top_packages=biggest[:100],
            static_mesh_packages=len(uses), actor_count=len(actors),
            parent_manifest=ctx.req["parent_freeze"])
    u.log("WR_SURVEY " + digest(ctx.path("survey")))
