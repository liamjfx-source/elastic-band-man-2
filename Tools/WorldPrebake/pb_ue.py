"""Shared Unreal Python checks for content-only preparation and late binding."""
from __future__ import annotations

import unreal as u

from basis import MIB, object_path, require
from pack import loaded, matching
from survey import A, W, Registry, current, materials, mesh_of, tags
from pb_contract import LIMITS, relative_files

DEFAULTS = frozenset(("/Script/Engine.WorldSettings", "/Script/Engine.Brush",
                      "/Script/Engine.LevelScriptActor", "/Script/Engine.DefaultPhysicsVolume"))


def engine():
    value = str(u.SystemLibrary.get_engine_version())
    require(value.startswith("5.9."), "Requires the approved 5.9 editor")
    return value


def disk_class(reg, name):
    # Inspect on-disk metadata only. Never ask an AssetData to load its asset.
    entries = reg.api.get_assets_by_package_name(u.Name(name), include_only_on_disk_assets=True) or []
    require(len(entries) == 1 and str(entries[0].package_name) == name and
            str(entries[0].asset_name) == name.rsplit("/",1)[1], "Unknown or ambiguous package " + name)
    return str(entries[0].asset_class_path.asset_name)


def graph(content, include_editor=False):
    reg = Registry(content)
    if include_editor and hasattr(reg.opts, "include_editor_only_package_references"):
        reg.opts.set_editor_property("include_editor_only_package_references", True)
    return reg


def hard_game(reg, root):
    edges = reg.closure([root])
    require(all(k.startswith(("/Game/","/Engine/")) for k in edges),
            "Unreviewed plugin or mount dependency for " + root)
    return {k for k in edges if k.startswith("/Game/")}


def byte_count(records):
    return sum(n for _, n, _ in relative_files(records))


def input_closure(reg, key, material, roots):
    members = hard_game(reg, key)
    require(len(members) <= LIMITS["game_hard_files"] and
            members.intersection(roots) == {key}, "Cross-linked or unbounded source set")
    for member in sorted(members):
        cls = disk_class(reg, member)
        if member == key and key != material:
            require(cls == "StaticMesh", "Wrong native window class")
        elif member == material:
            require(cls == "Material", "Missing sealed Meridian material")
        else:
            require(cls in {"Texture2D", "TextureCube", "Material", "MaterialInstanceConstant",
                            "MaterialFunction", "MaterialFunctionInstance", "MaterialParameterCollection",
                            "PhysicalMaterial", "SubsurfaceProfile"},
                    "Unexpected dependency class " + cls + " in " + member)
    return sorted(members)


def verify_edges(reg, source, roots, expected, inputs):
    for key in source:
        members = input_closure(reg, key, source[0], roots)
        require(members == expected[key] and all(k in inputs for k in members),
                "Changed editor dependency graph")
    names = {k for key in source for k in expected[key]}
    require(byte_count({k: inputs[k] for k in names}) <= LIMITS["game_hard_mib"]*MIB,
            "Oversize dependency group")
    return names


def check_mesh(key, material, faces):
    mesh = loaded(key)
    require(isinstance(mesh, u.StaticMesh) and int(mesh.get_num_triangles(0)) == faces and
            len(mesh.get_editor_property("static_materials")) == 1 and mesh.get_material(0) and
            mesh.get_material(0).get_path_name() == object_path(material),
            "Unexpected grouped proxy, slot or triangle count " + key)


def verify_source(row):
    mesh = loaded(row["high"])
    require(isinstance(mesh, u.StaticMesh) and int(mesh.get_num_triangles(0)) == row["high_faces"] and
            mesh.get_path_name() == object_path(row["source"]) and
            len(mesh.get_editor_property("static_materials")) == len(row["materials"]) and
            all(mesh.get_material(i) and mesh.get_material(i).get_path_name() == p
                for i,p in enumerate(row["materials"])), "Native Alpine mesh or materials changed")
    return mesh


def detail(cell, row, wanted):
    require(current() == cell["package"] and not W.get_game_world(), "Unexpected editor world")
    actors = A.get_all_level_actors()
    other = [a for a in actors if a.get_class().get_path_name() not in DEFAULTS]
    require(len(other) == 1 and other[0].get_class().get_path_name() == "/Script/Engine.StaticMeshActor",
            "Extra, missing or scripted actor in Alpine detail")
    a = other[0]
    require(a.get_outer().get_outer() == W.get_editor_world() and not a.get_attach_parent_actor() and
            not a.get_attached_actors() and not a.get_editor_property("is_editor_only_actor") and
            not a.get_actor_enable_collision() and not a.get_editor_property("hidden") and
            matching(a, row) and tags(a) == sorted(wanted), "Unexpected actor, pose or plan tag")
    components = a.get_components_by_class(u.StaticMeshComponent)
    require(len(components) == 1 and len(a.get_components_by_class(u.ActorComponent)) == 1,
            "Unexpected visual or gameplay component")
    c = components[0]
    require(c.get_class().get_path_name() == "/Script/Engine.StaticMeshComponent" and
            c == a.get_editor_property("static_mesh_component") and not c.is_simulating_physics() and
            c.get_editor_property("mobility") == u.ComponentMobility.STATIC and
            not c.get_editor_property("render_custom_depth") and not c.get_editor_property("overlay_material") and
            not c.get_editor_property("hidden_in_game") and
            mesh_of(c) == verify_source(row) and materials(c) == row["materials"] and
            not c.get_editor_property("override_materials") and
            not c.get_editor_property("component_tags") and not c.get_editor_property("visible") and
            not c.get_editor_property("cast_shadow") and not c.get_editor_property("generate_overlap_events") and
            str(c.get_collision_profile_name()) == "NoCollision" and
            c.get_collision_enabled() == u.CollisionEnabled.NO_COLLISION,
            "Wrong map content, collision, tags, materials or visibility")
    return a
