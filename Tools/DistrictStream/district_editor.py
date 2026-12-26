"""UE 5.9 editor-only authoring on the private copy. See Design/DistrictStream."""
from __future__ import annotations

import collections
import gzip
import hashlib
import json
import math
import os
from pathlib import Path
import sys

import unreal as u

sys.path.insert(0, str(Path(__file__).resolve().parent))
from streamkit import (HERE, contract, digest, encode, from_env, item_tag, object_path,
                       package_path, require, verify_file, verify_record, write)

STAGE = from_env()
PLAN = contract(STAGE)
DEST = PLAN["map"]
BASE = PLAN["source"]
ROOT = PLAN["root"]
ROWS = {i["uid"]: i for i in PLAN["items"]}
CONTENT = Path(u.Paths.convert_relative_path_to_full(u.Paths.project_content_dir())).resolve()
A = u.get_editor_subsystem(u.EditorActorSubsystem)
L = u.get_editor_subsystem(u.LevelEditorSubsystem)
W = u.get_editor_subsystem(u.UnrealEditorSubsystem)
E = u.get_editor_subsystem(u.EditorAssetSubsystem)
V = u.Vector
MATERIAL = ROOT + "/Common/M_StreetColour"
PLAN_TAG = "EBM_DS_PLAN_" + digest(STAGE / "plan.json")


def current():
    return W.get_editor_world().get_path_name().split(".")[0]


def verify_parent():
    verify_file(package_path(CONTENT, BASE), PLAN["source_sha256"])


def stamp(name, **data):
    write(STAGE / (name + ".json"), dict(plan=digest(STAGE / "plan.json"), map=DEST, **data))


def fresh(package):
    require(not E.does_asset_exist(package), "Refuse an existing package " + package)


def names(actor):
    return {str(t) for t in actor.get_editor_property("tags")}


def xyz(p):
    return [round(float(v), 3) for v in (p.x, p.y, p.z)]


def mesh_key(part):
    mesh = part.get_editor_property("static_mesh") if part else None
    return mesh.get_path_name().split(".")[0] if mesh else ""


def matching_transform(actor, at):
    q = actor.get_actor_rotation()
    return (math.dist(xyz(actor.get_actor_location()), at) < .55 and
            abs(q.pitch) + abs(q.roll) < .005 and abs((q.yaw + 270.) % 360. - 180.) < .005 and
            math.dist(xyz(actor.get_actor_scale3d()), [1., 1., 1.]) < .0002)


def check_pure(actor, part, row):
    require(actor.get_class().get_path_name() == "/Script/Engine.StaticMeshActor" and
            actor.get_outer().get_outer() == W.get_editor_world() and
            not actor.get_attach_parent_actor() and not actor.get_attached_actors() and
            len(actor.get_components_by_class(u.StaticMeshComponent)) == 1 and
            not actor.get_actor_enable_collision() and
            str(part.get_collision_profile_name()) == "NoCollision" and
            matching_transform(actor, row["at"]), "Ineligible art " + actor.get_actor_label())


def inventory(child=False):
    actual, old = {}, {}
    expected = {row["low" if child else "source"]: row for row in ROWS.values()}
    retired = {r["mesh"]: r for r in PLAN["retired"]}
    totals = collections.Counter()
    fixed, identities = [], []
    actors = A.get_all_level_actors()
    for actor in actors:
        tags = names(actor)
        totals.update(tags)
        kind = actor.get_class().get_path_name()
        part = actor.get_component_by_class(u.StaticMeshComponent)
        key = mesh_key(part)
        if "EBM_FUTURE_BEAMS" in tags:
            require(len(actor.get_editor_property("mounts_cm")) == 8082 and
                    len(actor.get_editor_property("channels")) == 8082 and
                    matching_transform(actor, [135600., -27800., 0.]), "Wrong lamp datum")
        if "EBM_INTERIOR_FURNITURE" in tags:
            require(actor.count_blocker_instances() == 1736, "Physical furnishing drift")
        if kind == "/Script/ElasticBandManV2.EBMDayNightCycle":
            totals["__cycles"] += 1
        if key in expected:
            row = expected[key]
            check_pure(actor, part, row)
            uid = row["uid"]
            require(uid not in actual and row["owner_tag"] in tags and
                    (row["pack"] != "P02" or "EBM_MERIDIAN_FUTURE" in tags) and
                    not tags.intersection({"EBM_INTERIOR_MAKER", "EBM_FUTURE_STRUCTURE",
                                           "EBM_FUTURE_BEAMS", "EBM_INTERIOR_FURNITURE",
                                           "EBM_HORIZON_H01", "EBM_HELIX_ROAD"}) and
                    (item_tag(uid) in tags) == child and (PLAN_TAG in tags) == child and
                    bool(part.get_editor_property("visible")) and
                    not part.get_editor_property("hidden_in_game") and
                    not actor.get_editor_property("hidden"), "Changed batch " + uid)
            sm = part.get_editor_property("static_mesh")
            require([str(t) for t in part.get_editor_property("component_tags")] ==
                    ["ebm_night=public.meridianfuture"], "Changed night owner " + key)
            require(part.get_num_materials() == 1 and part.get_material(0) == sm.get_material(0),
                    "Custom material requires review " + key)
            actual[uid] = (actor, part)
            identities.append([uid, actor.get_name(), sorted(t for t in tags if not t.startswith("EBM_DS_"))])
            continue
        if key in retired:
            check_pure(actor, part, retired[key])
            require(not child and key not in old and "EBM_MERIDIAN_2526" in tags and
                    actor.get_actor_label() == "Meridian | " + key.split("/SM_")[-1] and
                    not part.get_editor_property("visible") and
                    part.get_editor_property("hidden_in_game") and actor.get_editor_property("hidden"),
                    "Old preview is active or modified " + key)
            old[key] = actor
            continue
        # Compare the full remaining actor layout before and after, including
        # rail, service owners, landscape, water and all collision providers.
        r = actor.get_actor_rotation()
        fixed.append([actor.get_name(), kind, sorted(tags), xyz(actor.get_actor_location()),
                      [round(float(v), 3) for v in (r.roll, r.pitch, r.yaw)], xyz(actor.get_actor_scale3d()),
                      actor.get_actor_enable_collision(), key,
                      str(part.get_collision_profile_name()) if part else ""])
    for tag, n in {"EBM_MERIDIAN_FUTURE":964, "EBM_FUTURE_BEAMS":1, "EBM_INTERIOR_STREET":138,
                   "EBM_INTERIOR_MAKER":6, "EBM_INTERIOR_FURNITURE":1, "EBM_MARQUEE_E1":23,
                   "EBM_HORIZON_H01":3, "EBM_MERIDIAN_ROAD":24, "EBM_MERIDIAN_CYCLE":1,
                   }.items():
        require(totals[tag] == n, "World ownership drift " + tag + " " + str(totals[tag]))
    # The #208 runtime may spawn the clock if the editor world has none.
    require(totals["__cycles"] <= 1, "Multiple authored clock owners")
    require(set(actual) == set(ROWS) and (not old if child else set(old) == set(retired)),
            "Incomplete batch set or retired geometry")
    require(len(actors) == 10887 - (112 if child else 0), "H01 inventory count changed")
    proof = hashlib.sha256(encode([sorted(fixed), sorted(identities)])).hexdigest()
    return proof, actual, old


def survey():
    fresh(DEST)
    require(not E.does_directory_exist(ROOT), "Existing output root")
    require(L.load_level(BASE) and current() == BASE, "Open reviewed H01")
    proof, _, _ = inventory()
    verify_parent()
    stamp("survey", protected=proof, project=CONTENT.parent.as_posix(), count=len(ROWS),
          baseline=BASE, donor_sha256=PLAN["source_sha256"], removal_count=len(PLAN["retired"]),
          detail=PLAN["stats"], landing=PLAN["arrival"], pinned=PLAN["pinned"])
    u.log("EBM_DS_SURVEY " + digest(STAGE / "survey.json"))


def shared_material():
    if E.does_asset_exist(MATERIAL):
        receipt = verify_record(STAGE, PLAN, "material")
        verify_file(package_path(CONTENT, MATERIAL, ".uasset"), receipt["sha256"])
        return E.load_asset(MATERIAL)
    lib = u.MaterialEditingLibrary
    m = u.AssetToolsHelpers.get_asset_tools().create_asset("M_StreetColour", ROOT + "/Common",
                                                          u.Material, u.MaterialFactoryNew())
    require(m, "Material creation")
    def node(cls, x, y):
        n = lib.create_material_expression(m, cls, x, y)
        require(n, "Material node")
        return n
    def link(a, slot, b, pin):
        require(lib.connect_material_expressions(a, slot, b, pin), "Material port " + pin)
    colour = node(u.MaterialExpressionVertexColor, -1100, -300)
    time = node(u.MaterialExpressionScalarParameter, -1100, 220)
    time.set_editor_property("parameter_name", u.Name("EBM_Night"))
    time.set_editor_property("default_value", 0.)
    level = node(u.MaterialExpressionMultiply, -830, 180)
    level.set_editor_property("const_b", 2.25)
    link(time, "", level, "A")
    floor = node(u.MaterialExpressionAdd, -610, 180)
    floor.set_editor_property("const_b", .18)
    link(level, "", floor, "A")
    mask = node(u.MaterialExpressionMultiply, -640, -150)
    link(colour, "", mask, "A")
    link(colour, "A", mask, "B")
    glow = node(u.MaterialExpressionMultiply, -340, 0)
    link(mask, "", glow, "A")
    link(floor, "", glow, "B")
    require(lib.connect_material_property(colour, "", u.MaterialProperty.MP_BASE_COLOR) and
            lib.connect_material_property(glow, "", u.MaterialProperty.MP_EMISSIVE_COLOR), "Material outputs")
    lib.recompile_material(m)
    require(E.save_loaded_asset(m, False), "Save street material")
    stamp("material", sha256=digest(package_path(CONTENT, MATERIAL, ".uasset")))
    return m

def make_mesh(record, package, material):
    fresh(package)
    path = STAGE / "geometry" / record["file"]
    verify_file(path, record["sha256"])
    with gzip.open(path, "rt", encoding="utf-8") as src:
        raw = json.load(src)
    colours = [u.LinearColor(*c) for c in raw["colours"]]
    points = raw["vertices"]
    buffers = u.GeometryScriptSimpleMeshBuffers()
    buffers.set_editor_property("vertices", [V(p[0]*100., p[1]*100., p[2]*100.) for p in points])
    buffers.set_editor_property("uv0", [u.Vector2D(p[4], p[5]) for p in points])
    buffers.set_editor_property("vertex_colors", [colours[p[3]] for p in points])
    buffers.set_editor_property("triangles", [u.IntVector(i, k, j) for i,j,k in raw["triangles"]])
    dynamic = u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dynamic, buffers)
    require(dynamic.get_triangle_count() == record["faces"], "Lost faces " + package)
    opt = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    opt.set_editor_property("enable_recompute_normals", True)
    opt.set_editor_property("enable_recompute_tangents", True)
    opt.set_editor_property("enable_collision", False)
    if hasattr(opt, "enable_nanite"):
        opt.set_editor_property("enable_nanite", False)
    mesh, _ = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dynamic, package, opt)
    require(mesh and mesh.get_path_name() == object_path(package), "Wrong mesh output")
    mesh.set_material(0, material)
    require(E.save_loaded_asset(mesh, False), "Cannot save " + package)
    return mesh


def no_collision(actor, component):
    component.set_editor_property("use_default_collision", False)
    component.set_collision_profile_name(u.Name("NoCollision"))
    component.set_editor_property("cast_shadow", False)
    component.set_editor_property("generate_overlap_events", False)
    actor.set_actor_enable_collision(False)


def make_cell(cell, material):
    package = cell["package"]
    fresh(package)
    require(L.new_level(package, is_partitioned_world=False) and current() == package, "New isolated cell")
    defaults = A.get_all_level_actors()
    require(all(a.get_class().get_path_name() in {
        "/Script/Engine.WorldSettings", "/Script/Engine.Brush",
        "/Script/Engine.LevelScriptActor", "/Script/Engine.DefaultPhysicsVolume"
    } for a in defaults), "Unexpected default content. Use an empty native map")
    assets = {}
    for uid in cell["items"]:
        row = ROWS[uid]
        make_mesh(row["proxy"], row["low"], material)
        mesh = (make_mesh(row["near"], row["high"], material) if row["near"]
                else E.load_asset(row["source"]))
        require(mesh and mesh.get_path_name() == object_path(row["high"]), "Unresolved " + uid)
        actor = A.spawn_actor_from_class(u.StaticMeshActor, V(*row["at"]), u.Rotator(yaw=-90.))
        require(actor and actor.get_outer().get_outer() == W.get_editor_world(), "Unexpected external owner")
        actor.set_actor_label("District detail | " + uid)
        actor.set_editor_property("tags", [u.Name("EBM_DS_DETAIL"), u.Name(item_tag(uid)), u.Name(PLAN_TAG)])
        part = actor.get_component_by_class(u.StaticMeshComponent)
        part.set_static_mesh(mesh)
        # Runtime binds the surface to the one live clock. Do not add it to
        # the global day/night actor scan or to any service's actor inventory.
        part.set_editor_property("component_tags", [])
        no_collision(actor, part)
        part.set_visibility(False)
        check_pure(actor, part, row)
        require(mesh_key(part) == row["high"], "Mesh assignment " + uid)
        for name in (row["low"], row["high"]):
            assets[name] = digest(package_path(CONTENT, name, ".uasset"))
    require(len(A.get_all_level_actors()) == len(defaults) + len(cell["items"]) and L.save_current_level(), "Save clean cell")
    stamp("levels/" + cell["key"], package=package, items=cell["items"], assets=assets,
          sha256=digest(package_path(CONTENT, package)))


def check_cell(cell):
    rec = verify_record(STAGE, PLAN, "levels/" + cell["key"])
    require(rec["package"] == cell["package"] and rec["items"] == cell["items"], "Wrong cell")
    require(set(rec["assets"]) == {ROWS[k][v] for k in cell["items"] for v in ("low", "high")},
            "Incomplete asset list")
    verify_file(package_path(CONTENT, cell["package"]), rec["sha256"])
    for key, sha in rec["assets"].items():
        verify_file(package_path(CONTENT, key, ".uasset"), sha)
    return rec


def levels():
    fresh(DEST)
    first = int(os.environ.get("EBM_DS_FIRST", "0"))
    count = int(os.environ.get("EBM_DS_COUNT", "12"))
    require(0 <= first < len(PLAN["cells"]) and 1 <= count <= 32, "Use bounded batches")
    mat = shared_material()
    for cell in PLAN["cells"][first:first + count]:
        if (STAGE / ("levels/" + cell["key"] + ".json")).exists():
            check_cell(cell)
        else:
            make_cell(cell, mat)
    batch = "batches/at_%04d_%02d" % (first, count)
    if (STAGE / (batch + ".json")).exists():
        verify_record(STAGE, PLAN, batch)
    else:
        stamp(batch, first=first, count=count)


def assemble():
    fresh(DEST)
    expected = verify_record(STAGE, PLAN, "survey")["protected"]
    for cell in PLAN["cells"]:
        check_cell(cell)
    require(L.load_level(BASE) and current() == BASE and inventory()[0] == expected, "Changed donor")
    candidate = E.duplicate_asset(BASE, DEST)
    require(candidate and E.save_loaded_asset(candidate, False) and L.load_level(DEST)
            and current() == DEST, "Duplicate a fresh child")
    proof, pairs, old = inventory()
    require(proof == expected, "Copied host changed before assembly")
    for uid, (actor, part) in pairs.items():
        require(current() == DEST, "Lost child")
        row = ROWS[uid]
        proxy = E.load_asset(row["low"])
        require(proxy and proxy.get_path_name() == object_path(row["low"]), "Missing proxy " + uid)
        part.set_editor_property("override_materials", [])
        part.set_static_mesh(proxy)
        no_collision(actor, part)
        actor.set_editor_property("tags", list(actor.get_editor_property("tags")) +
                                  [u.Name("EBM_DS_PROXY"), u.Name(item_tag(uid)), u.Name(PLAN_TAG)])
    # Only the original, inactive P02 retirement ledger, only in this copy.
    for actor in old.values():
        require(current() == DEST and A.destroy_actor(actor), "Cannot detach dormant preview")
    require(inventory(True)[0] == expected, "Protected layout changed")
    require(current() == DEST and L.save_current_level(), "Child save")
    verify_parent()
    stamp("assembled", protected=expected, sha256=digest(package_path(CONTENT, DEST)))


def audit():
    # Use a NEW editor process so the Asset Registry observes saved packages.
    receipt = verify_record(STAGE, PLAN, "assembled")
    verify_file(package_path(CONTENT, DEST), receipt["sha256"])
    material = verify_record(STAGE, PLAN, "material")["sha256"]
    verify_file(package_path(CONTENT, MATERIAL, ".uasset"), material)
    assets = {MATERIAL: material}
    levels_out = {}
    for cell in PLAN["cells"]:
        rec = check_cell(cell)
        assets.update(rec["assets"])
        levels_out[cell["package"]] = rec["sha256"]
    require(L.load_level(DEST) and current() == DEST and
            inventory(True)[0] == receipt["protected"] == verify_record(STAGE, PLAN, "survey")["protected"],
            "Host ownership mismatch after cold load")
    registry = u.AssetRegistryHelpers.get_asset_registry()
    registry.search_all_assets(True)
    opts = u.AssetRegistryDependencyOptions()
    for flag in ("hard_package_references", "soft_package_references", "hard_management_references",
                 "soft_management_references", "searchable_names"):
        opts.set_editor_property("include_" + flag, flag == "hard_package_references")
    # Newer engines split game dependencies from editor-only dependencies.
    # A preview thumbnail or the editor's source reference is not a game pin.
    if hasattr(opts, "include_game_package_references"):
        opts.set_editor_property("include_game_package_references", True)
        opts.set_editor_property("include_editor_only_package_references", False)
    cache = {}
    def closure(name):
        found = {name}
        queue = [name]
        while queue:
            package = queue.pop()
            if package not in cache:
                cache[package] = {str(v) for v in (registry.get_dependencies(u.Name(package), opts) or ())
                                  if not str(v).startswith(("/Script/", "/Temp/"))}
            for child in cache[package] - found:
                found.add(child)
                queue.append(child)
        return found
    resident = closure(DEST)
    highs = {r["high"] for r in ROWS.values()}
    original = {r["source"] for r in ROWS.values()}
    obsolete = {r["mesh"] for r in PLAN["retired"]}
    proxies = {r["low"] for r in ROWS.values()}
    pinned = (highs | original | obsolete | set(levels_out) | {BASE}) & resident
    require(not pinned, "Hard reference from persistent world " + repr(sorted(pinned)[:8]))
    require(proxies <= resident and MATERIAL in resident, "Missing proxy dependency or incomplete registry")
    for cell in PLAN["cells"]:
        package = cell["package"]
        reach = closure(package)
        wanted = {ROWS[k]["high"] for k in cell["items"]}
        require(highs.intersection(reach) == wanted and set(levels_out).intersection(reach) == {package}
                and not (reach & (obsolete | proxies | {BASE, DEST})), "Cross-cell hard reference " + package)
        require(PLAN["tier"] != "Phone" or not (reach & original), "Phone links full desktop mesh")
    verify_parent()
    stamp("audit", protected=receipt["protected"], sha256=receipt["sha256"],
          packages=levels_out, assets=assets, reachable=len(resident), original_count=len(original),
          hard_pins=0, parked=len(obsolete), registry="fresh-process-hard-package-closure")


def main():
    require(Path(os.environ["EBM_DS_PROJECT"]).resolve() == CONTENT.parent and
            (CONTENT.parent / "ElasticBandManV2.uproject").is_file() and
            not W.get_game_world() and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
            "Open the isolated candidate with no dirty maps or play session")
    require(DEST != BASE and DEST.endswith("_P02_" + PLAN["policy"]["revision"]), "Child identity")
    verify_parent()
    action = os.environ["EBM_DS_ACTION"]
    if action != "survey":
        info = verify_record(STAGE, PLAN, "survey")
        require(Path(info["project"]).resolve() == CONTENT.parent, "Different project")
        require(os.environ.get("EBM_DS_APPROVE") == digest(STAGE / "survey.json"), "Review survey stamp")
    {"survey": survey, "levels": levels, "assemble": assemble, "audit": audit}[action]()
    verify_parent()
    u.log("EBM_DS_COMPLETE " + action + " " + DEST)


if __name__ == "__main__":
    main()
