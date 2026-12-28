"""Invoked by the isolated UE5.9 Editor-Cmd only. Writes to FS01 packages once."""

import gzip
import math
import os
from pathlib import Path
import struct
import sys
import unreal as u

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from contract import (
    Stage,
    MAP,
    BASE,
    PREFIX,
    PROJECT,
    MATERIALS,
    check,
    normal,
    obj,
    mat_key,
    file_key,
    write,
)
from look import build as make_material

A = u.get_editor_subsystem(u.EditorActorSubsystem)
L = u.get_editor_subsystem(u.LevelEditorSubsystem)
W = u.get_editor_subsystem(u.UnrealEditorSubsystem)
E = u.get_editor_subsystem(u.EditorAssetSubsystem)
V = u.Vector
DEFAULTS = {
    "/Script/Engine.WorldSettings",
    "/Script/Engine.LevelScriptActor",
    "/Script/Engine.Brush",
    "/Script/Engine.DefaultPhysicsVolume",
}
VERT = struct.Struct("<5f4B")
TRI = struct.Struct("<III")


def ue_path(value):
    return normal(Path(u.Paths.convert_relative_path_to_full(value)))


def current():
    world = W.get_editor_world()
    return world.get_path_name().split(".")[0] if world else ""


def absent(stage, key):
    check(
        not E.does_asset_exist(key) and not (stage.root / file_key(key)).exists(), "never replace " + key
    )


def load(key):
    a = E.load_asset(key)
    check(a and a.get_path_name() == obj(key), "missing or redirected " + key)
    return a


def linear(v):
    s = v / 255.0
    return s / 12.92 if s <= 0.04045 else ((s + 0.055) / 1.055) ** 2.4


def buffers(stage, model):
    path = stage.payload(model)
    with gzip.open(path, "rb") as source:
        b = source.read(model["raw"] + 1)
    check(len(b) == model["raw"], "wrong source size")
    signature, n, f = struct.unpack_from("<4sII", b)
    check(signature == b"FS01" and n == model["vertices"] and f == model["faces"], "bad source header")
    vectors = []
    tex = []
    colours = []
    indices = []
    cache = {}
    end = 12 + n * VERT.size
    for x, y, z, s, t, r, g, blue, k in VERT.iter_unpack(memoryview(b)[12:end]):
        check(all(math.isfinite(a) for a in (x, y, z, s, t)) and k % 16 == 0, "bad vertex")
        code = (r, g, blue, k)
        if code not in cache:
            cache[code] = u.LinearColor(linear(r), linear(g), linear(blue), k / 255.0)
        vectors.append(V(x, y, z))
        tex.append(u.Vector2D(s, t))
        colours.append(cache[code])
    for a, b0, c in TRI.iter_unpack(memoryview(b)[end:]):
        check(max(a, b0, c) < n and len({a, b0, c}) == 3, "bad corner")
        # The source writer has already reflected the coordinate frame.
        indices.append(u.IntVector(a, b0, c))
    result = u.GeometryScriptSimpleMeshBuffers()
    for attr, value in (
        ("vertices", vectors),
        ("uv0", tex),
        ("vertex_colors", colours),
        ("triangles", indices),
    ):
        result.set_editor_property(attr, value)
    return result


def make_mesh(stage, model, material):
    key = model["asset"]
    absent(stage, key)
    dm = u.DynamicMesh()
    u.GeometryScript_MeshEdits.append_buffers_to_mesh(dm, buffers(stage, model))
    check(dm.get_triangle_count() == model["faces"], "dynamic mesh lost faces " + key)
    op = u.GeometryScriptCreateNewStaticMeshAssetOptions()
    op.set_editor_property("enable_recompute_normals", True)
    op.set_editor_property("enable_recompute_tangents", True)
    op.set_editor_property("enable_collision", model["solid"])
    if model["solid"]:
        op.set_editor_property("collision_mode", u.CollisionTraceFlag.CTF_USE_COMPLEX_AS_SIMPLE)
    if hasattr(op, "enable_nanite"):
        op.set_editor_property("enable_nanite", False)
    sm, _ = u.GeometryScript_NewAssetUtils.create_new_static_mesh_asset_from_mesh(dm, key, op)
    check(sm and sm.get_path_name() == obj(key), "creation failed " + key)
    sm.set_material(0, material)
    check(E.save_loaded_asset(sm, False), "could not save " + key)


def spawn(cls, title, at, rot=(0, 0, 0), folder="Architecture", tags=()):
    check(current() == MAP and not W.get_game_world(), "FS01 map required")
    p, y, r = rot
    a = A.spawn_actor_from_class(cls, V(*at), u.Rotator(pitch=p, yaw=y, roll=r))
    check(a and a.get_outer().get_outer() == W.get_editor_world(), "wrong actor outer " + title)
    a.set_actor_label("FS01 | " + title)
    a.set_folder_path("Four Shores/" + folder)
    a.set_editor_property("tags", [u.Name(k) for k in ("FS01", *tags)])
    return a


def mesh_actor(model, mesh):
    role = model["material"]
    extra = ["FS01_Shape", model["name"]]
    if model["motion"]:
        extra.append("FS01_Move_" + model["motion"])
    if model["solid"]:
        extra.append("FS01_Block")
    if role == "Sky":
        extra.append("FS01_Sky")
    label = model["label"].replace(" / ", "/").replace(" - ", "/")
    a = spawn(
        u.StaticMeshActor,
        model["label"] + " " + model["name"],
        model["at"],
        folder="Map/" + label,
        tags=extra,
    )
    c = a.get_component_by_class(u.StaticMeshComponent)
    if model["motion"]:
        c.set_mobility(u.ComponentMobility.MOVABLE)
    c.set_static_mesh(mesh)
    c.set_editor_property("use_default_collision", False)
    c.set_collision_profile_name(u.Name("BlockAll" if model["solid"] else "NoCollision"))
    c.set_editor_property("generate_overlap_events", False)
    c.set_editor_property("cast_shadow", role == "City" and model["solid"])
    a.set_actor_enable_collision(model["solid"])
    if role == "Sky":
        c.set_editor_property("visible_in_reflection_captures", True)
        if hasattr(c, "affect_distance_field_lighting"):
            c.set_editor_property("affect_distance_field_lighting", False)
    check(c.get_editor_property("static_mesh") == mesh, "mesh assignment " + model["name"])


def sign(i, row):
    a = spawn(
        u.TextRenderActor,
        "Sign %03d " % i + row["text"],
        row["at"],
        (0, row["yaw"], 0),
        folder="Signs/" + row["label"],
        tags=("FS01_Sign",),
    )
    c = a.get_component_by_class(u.TextRenderComponent)
    c.set_text(row["text"])
    c.set_world_size(row["size"])
    c.set_horizontal_alignment(u.HorizTextAligment.EHTA_CENTER)
    c.set_vertical_alignment(u.VerticalTextAligment.EVRTA_TEXT_CENTER)
    c.set_text_render_color(u.Color(*row["rgb"], 255))
    c.set_editor_property("ld_max_draw_distance", float(row["distance"]))
    c.set_editor_property("cast_shadow", False)
    a.set_actor_enable_collision(False)


def lanterns(rows):
    sunlight = spawn(
        u.DirectionalLight,
        "Late morning sun",
        (3200, 12000, 56000),
        (-47.5, 50.5, 0),
        "Daylight",
        ("FS01_Sun",),
    )
    sun = sunlight.get_component_by_class(u.DirectionalLightComponent)
    sun.set_mobility(u.ComponentMobility.MOVABLE)
    sun.set_light_color(u.LinearColor(1.0, 0.942, 0.842, 1.0))
    sun.set_intensity(3.65)
    sun.set_editor_property("cast_shadows", True)
    sky_actor = spawn(u.SkyLight, "Open-sky fill", (0, 0, 24800), folder="Daylight", tags=("FS01_Fill",))
    sky = sky_actor.get_component_by_class(u.SkyLightComponent)
    sky.set_mobility(u.ComponentMobility.MOVABLE)
    sky.set_intensity(0.81)
    # Capture the constant-radius dome. Never request a real-time recapture.
    if hasattr(sky, "real_time_capture"):
        sky.set_editor_property("real_time_capture", False)
    for i, row in enumerate(rows):
        a = spawn(
            u.PointLight, "Local light %03d" % i, row["at"], folder="Fixtures", tags=("FS01_Fixture",)
        )
        c = a.get_component_by_class(u.PointLightComponent)
        c.set_mobility(u.ComponentMobility.MOVABLE)
        for attr, val in [
            ("intensity_units", u.LightUnits.LUMENS),
            ("intensity", float(row["lumens"])),
            ("attenuation_radius", float(row["radius"])),
            ("use_temperature", True),
            ("temperature", float(row["kelvin"])),
            ("cast_shadows", False),
            ("max_draw_distance", float(row["draw"])),
            ("max_distance_fade_range", 900.0),
        ]:
            c.set_editor_property(attr, val)


def assemble(stage):
    check(L.new_level(MAP, is_partitioned_world=False) and current() == MAP, "cannot create a fresh FS01")
    check(
        all(a.get_class().get_path_name() in DEFAULTS for a in A.get_all_level_actors()),
        "unexpected level template",
    )
    d = stage.data
    for row in stage.models:
        if not row["stream"]:
            mesh_actor(row, load(row["asset"]))
    for i, row in enumerate(d["signs"]):
        sign(i, row)
    for ref in d["markers"]:
        spawn(
            u.TargetPoint,
            ref["id"] + " " + ref["name"],
            ref["ue_xyz_cm"],
            folder="Survey/" + ref["region"],
            tags=("FS01_Anchor", ref["id"]),
        )
    start = d["spawn"]
    spawn(
        u.PlayerStart, "Mill Island trailhead", start["at"], start["rotation"], "Start", ("FS01_Start",)
    )
    for i, view in enumerate(d["vistas"]):
        a = spawn(
            u.CameraActor,
            view["name"],
            view["at"],
            view["rotation"],
            "Sightlines",
            ("FS01_Camera", "FS01_View_" + str(i)),
        )
        cam = a.get_component_by_class(u.CameraComponent)
        if "follow" in view:
            check(view["follow"] in d["animation"], "unknown camera target")
            cam.set_mobility(u.ComponentMobility.MOVABLE)
            a.get_root_component().set_mobility(u.ComponentMobility.MOVABLE)
        cam.set_editor_property("field_of_view", float(view.get("fov", 72.0)))
        if "ortho_cm" in view:
            cam.set_editor_property("projection_mode", u.CameraProjectionMode.ORTHOGRAPHIC)
            cam.set_editor_property("ortho_width", float(view["ortho_cm"]))
            if hasattr(cam, "auto_calculate_ortho_planes"):
                cam.set_editor_property("auto_calculate_ortho_planes", False)
            cam.set_editor_property("ortho_near_clip_plane", 5.0)
            cam.set_editor_property("ortho_far_clip_plane", 850000.0)
        cam.set_editor_property("aspect_ratio", 1.5)
        cam.set_editor_property("constrain_aspect_ratio", True)
    lanterns(d["lights"])
    check(current() == MAP and L.save_current_level(), "map save did not complete")
    return dict(
        map=MAP,
        world_actors=len(A.get_all_level_actors()),
        deferred=sum(r["stream"] for r in stage.models),
    )


def audit(stage):
    # Read only. First inspect on-disk dependency edges before loading the map.
    reg = u.AssetRegistryHelpers.get_asset_registry()
    reg.search_all_assets(True)
    opt = u.AssetRegistryDependencyOptions()
    for key in (
        "hard_package_references",
        "soft_package_references",
        "hard_management_references",
        "soft_management_references",
        "searchable_names",
    ):
        opt.set_editor_property("include_" + key, key == "hard_package_references")
    if hasattr(opt, "include_game_package_references"):
        opt.set_editor_property("include_game_package_references", True)
    expected = (
        {MAP} | {m["asset"] for m in stage.models if not m["stream"]} | {mat_key(k) for k in MATERIALS}
    )
    todo = [MAP]
    visited = set()
    while todo:
        key = todo.pop()
        if key in visited:
            continue
        check(key in expected, "unexpected project dependency " + key)
        visited.add(key)
        for dep in reg.get_dependencies(u.Name(key), opt) or []:
            p = str(dep)
            if p.startswith("/Game/"):
                todo.append(p)
            else:
                check(
                    p.startswith(("/Script/", "/Engine/", "/Temp/")), "unexpected mounted dependency " + p
                )
    check(visited == expected, "unreferenced base package or a material is missing")
    for model in stage.models:
        if not model["stream"]:
            continue
        refs = {
            str(k)
            for k in reg.get_dependencies(u.Name(model["asset"]), opt) or []
            if str(k).startswith("/Game/")
        }
        check(refs == {mat_key("City")}, "invalid near-asset dependency " + model["name"])
    check(L.load_level(MAP) and current() == MAP, "cold reopen")
    models = {m["name"]: m for m in stage.models if not m["stream"]}
    found = set()
    counts = {}
    motion = set()
    anchors = set()

    def distance(a, b):
        return math.dist((a.x, a.y, a.z), b)

    allowed = {
        "/Script/Engine." + cls
        for cls in [
            "StaticMeshActor",
            "PlayerStart",
            "TextRenderActor",
            "PointLight",
            "DirectionalLight",
            "SkyLight",
            "CameraActor",
            "TargetPoint",
        ]
    }
    for a in A.get_all_level_actors():
        cls = a.get_class().get_path_name()
        if cls in DEFAULTS:
            continue
        tags = {str(k) for k in a.get_editor_property("tags")}
        check(
            cls in allowed and "FS01" in tags and a.get_outer().get_outer() == W.get_editor_world(),
            "foreign actor " + cls,
        )
        counts[cls] = counts.get(cls, 0) + 1
        if isinstance(a, u.PlayerStart):
            check(distance(a.get_actor_location(), stage.data["spawn"]["at"]) < 1.0, "spawn mismatch")
        if isinstance(a, u.TargetPoint):
            anchors.update(tags - {"FS01", "FS01_Anchor"})
        if not isinstance(a, u.StaticMeshActor):
            continue
        c = a.get_component_by_class(u.StaticMeshComponent)
        mesh = c.get_editor_property("static_mesh")
        check(mesh and mesh.get_name() in models, "unknown shape")
        m = models[mesh.get_name()]
        check(
            m["name"] not in found and m["name"] in tags and mesh.get_path_name() == obj(m["asset"]),
            "unexpected or duplicated actor " + m["name"],
        )
        found.add(m["name"])
        check(
            distance(a.get_actor_location(), m["at"]) < 0.6
            and distance(a.get_actor_scale3d(), [1, 1, 1]) < 0.0005,
            "wrong scale or anchor " + m["name"],
        )
        check(
            mesh.get_material(0).get_path_name() == obj(mat_key(m["material"]))
            and int(mesh.get_num_triangles(0)) == m["faces"],
            "mesh mismatch " + m["name"],
        )
        check(
            a.get_actor_enable_collision() == m["solid"]
            and (c.get_collision_enabled() != u.CollisionEnabled.NO_COLLISION) == m["solid"],
            "collision profile mismatch " + m["name"],
        )
        if m["motion"]:
            check(
                ("FS01_Move_" + m["motion"]) in tags
                and c.get_editor_property("mobility") == u.ComponentMobility.MOVABLE,
                "motion anchor mismatch",
            )
            motion.add(m["motion"])
    check(
        anchors == {a["id"] for a in stage.data["markers"]}
        and found == set(models)
        and motion == set(stage.data["animation"]),
        "incomplete actor set",
    )
    for cls, n in {
        "DirectionalLight": 1,
        "PlayerStart": 1,
        "SkyLight": 1,
        "TargetPoint": 52,
        "StaticMeshActor": len(models),
        "PointLight": len(stage.data["lights"]),
        "TextRenderActor": len(stage.data["signs"]),
        "CameraActor": len(stage.data["vistas"]),
    }.items():
        check(counts.get("/Script/Engine." + cls) == n, "actor count " + cls)
    return dict(
        hard_game_packages=len(visited),
        near_pins=0,
        actors=counts,
        limits="Editor source asset/identity audit. Physical routes and visual review still required.",
    )


def main():
    version = str(u.SystemLibrary.get_engine_version())
    check(version.startswith("5.9."), "use the UE 5.9 editor")
    root = HERE.parent.parent
    check(
        ue_path(u.Paths.project_dir()) == root
        and ue_path(u.Paths.project_content_dir()) == root / "Content"
        and str(u.SystemLibrary.get_game_name()) == "FourShores",
        "refuse to act in another project",
    )
    stage = Stage(root, os.environ["FS01_TICKET"])
    job = os.environ["FS01_JOB"]
    check(
        job in stage.jobs
        and not W.get_game_world()
        and not current().startswith("/Game/")
        and not u.EditorLoadingAndSavingUtils.get_dirty_map_packages(),
        "requires an idle clean commandlet world",
    )
    before = stage.previous(job)
    check(not (stage.logs / (job + ".json")).exists(), "receipt already exists")
    for key in stage.outputs(job):
        absent(stage, key)
    details = {}
    if job == "palette":
        for k in MATERIALS:
            make_material(mat_key(k))
    elif job.startswith("mesh_"):
        mats = {k: load(mat_key(k)) for k in MATERIALS}
        for r in stage.job_models(job):
            make_mesh(stage, r, mats[r["material"]])
    elif job == "map":
        details = assemble(stage)
    elif job == "cold":
        details = audit(stage)
    outputs = stage.packages(stage.outputs(job))
    stage.check_content(before | outputs)
    write(
        stage.logs / (job + ".json"),
        dict(job=job, ticket=stage.token, engine=version, outputs=outputs, details=details),
    )
    u.log("FS01_RECEIPT " + stage.token + " " + job)


main()
