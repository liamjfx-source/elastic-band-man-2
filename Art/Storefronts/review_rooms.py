"""Render the checked high street layouts against a small studio set in Blender."""
from argparse import ArgumentParser
import math
from pathlib import Path
import random
import sys

import bpy
import bmesh
from mathutils import Vector

HERE = Path(__file__).resolve().parent
sys.path[:0] = [str(HERE), str(HERE.parents[1] / "Tools" / "Storefronts")]
from review import aim, assets, paint, place, softbox
from geometry import read_groups
from fit import project
from high_street import NATIVE, focus, foot, furniture, recognise
from rehearsal import handover, rehearsal_surfaces
from wall_display import accents
from native_assets import ORIGINAL, FRESH


_BLOCKS = {}


def stage_box(at, size, mat, bevel=.25):
    key = (tuple(size), mat.name, bevel)
    if key not in _BLOCKS:
        block = bmesh.new()
        bmesh.ops.create_cube(block, size=1.)
        bmesh.ops.scale(block, vec=Vector(size)*.01, verts=list(block.verts))
        if bevel:
            bmesh.ops.bevel(block, geom=list(block.edges), offset=bevel*.01, segments=2,
                            profile=.5, affect="EDGES", clamp_overlap=True)
        mesh = bpy.data.meshes.new("Review / "+mat.name)
        block.to_mesh(mesh)
        block.free()
        mesh.materials.append(mat)
        _BLOCKS[key] = mesh
    ob = bpy.data.objects.new("Review / "+mat.name, _BLOCKS[key])
    ob.location = Vector(at)*.01
    bpy.context.collection.objects.link(ob)


def plaster(mat, amount):
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    tex = nodes.new("ShaderNodeTexNoise")
    point = nodes.new("ShaderNodeTexCoord")
    tex.inputs["Scale"].default_value = 63.
    tex.inputs["Detail"].default_value = 4.
    bump = nodes.new("ShaderNodeBump")
    bump.inputs["Strength"].default_value = amount
    bump.inputs["Distance"].default_value = .002
    links.new(point.outputs["Object"], tex.inputs["Vector"])
    links.new(tex.outputs["Fac"], bump.inputs["Height"])
    bs = nodes.get("Principled BSDF")
    links.new(bump.outputs["Normal"], bs.inputs["Normal"])


def room_set(bakery):
    """Backdrop & lighting for review only. No private architecture is reconstructed."""
    tint = (.155, .033, .032) if bakery else (.017, .085, .081)
    green = paint("Lacquer", tint)
    inset = paint("Shadow", tuple(.65*c for c in tint))
    brass = paint("Champagne", (.73, .4, .121), .29, .78)
    plasterwork = paint("Lime", (.69, .565, .385) if bakery else (.62, .583, .491), .78)
    plaster(plasterwork, .31)
    tile = [paint("Limestone", tuple(k*c for c in (.56, .49, .39)), .54)
            for k in (.85, 1., .92, 1.05)]
    slate = [paint("Basalt", tuple(k*c for c in (.076, .096, .088)), .5)
             for k in (.88, .92, .99, 1.10)]
    for mat in tile+slate:
        plaster(mat, .18)
    rand = random.Random(7338)
    stage_box((20, -220, -2), (1400, 930, 2), paint("Grout", (.15, .14, .12), .85))
    for i in range(-15, 19):
        for j in range(-17, 6):
            stage_box((i*38, j*38, -.51), (37.75, 37.75, 1.02),
                      rand.choice(tile if (i+j) % 2 else slate), .075)
    stage_box((0, 188.5, 160), (1430, 5, 320), plasterwork, 0.)
    stage_box((0, 0, 322.5), (1430, 1450, 5), plasterwork, 0.)
    stage_box((0, 184.25, 55), (1400, 3.5, 110), inset)
    for i in range(-13, 14):
        stage_box((i*50, 181, 55), (46, 3, 87), green)
        for d in (-1, 1):
            stage_box((i*50+d*21, 179, 55), (1, 1.25, 82), inset, .1)
            stage_box((i*50, 179, 55+d*41), (43, 1.25, 1), inset, .1)
    for z, width, h, mat in [(6, 8, 12, green), (106, 6, 8, green), (111, 8, 2, brass),
                             (314, 15, 12, green), (305, 11, 6, green), (301, 7, 2, brass)]:
        stage_box((0, 184-width*.5, z), (1420, width, h), mat)
    for x in (-374, -237, -110, 110, 232, 392, 550):
        stage_box((x, 175, 159), (12, 11, 318), green, .48)
        for z in (15, 112, 282, 298):
            stage_box((x, 174, z), (14, 14, 5), brass if z == 112 else green)
    # Glazed light opening to camera left.
    for y in range(-440, 200, 104):
        stage_box((-380, y, 160), (16, 10, 319), green)
    for z in (48, 215, 296):
        stage_box((-380, -135, z), (14, 630, 7), green)
    for x in (-128, 128):
        stage_box((x, -125, 312), (21, 615, 16), green)
    return green


def replay(name, stock):
    source = handover(stock)
    rooms = recognise(source, stock)
    db = rehearsal_surfaces(rooms, stock)
    room = next(r for r in rooms if r.name == name)
    data = NATIVE[name]
    first = room.fixtures[data[3][0][0]]
    offset = foot(first)
    for layout, _ in data[3]:
        # Match the exact #35 individual angles (including the original sign).
        for a in source:
            if a.key in room.previous and ("Astra "+layout+" ") in a.label:
                ox, oy = project(a.center, offset, room.yaw)
                place(room.previous[a.key], ox, oy, a.bottom-offset[2], turn=room.yaw-a.yaw)
    rows, notes = furniture(room, source, stock, db, False)
    extra, issues = accents(room, source, stock, db, rows, False)
    rows.extend(extra)
    notes.extend(issues)
    if notes:
        raise ValueError(notes)
    ceiling = next(a for a in source if a.key == data[0]+" ceiling")
    light, pool = focus(name, first, room.floor, room.yaw, source, stock,
                        lambda pt: (ceiling.bottom, ceiling.key))
    if light is None:
        raise ValueError("Missing supported pendant")
    for row in rows+[light]:
        x, y = project(row.pos, offset, room.yaw)
        place(row.preset, x, y, row.pos[2]-offset[2], turn=room.yaw-row.yaw)
    # Warm reference bounce. Actual in-engine brightness must be checked in UE.
    x, y = project(pool.position, offset, room.yaw)
    softbox((x, y, pool.position[2]-offset[2]), (x, y, 92), 49., 31., (1., .746, .491))
    print(name, "checked rehearsal", [r.preset for r in rows])


def settings(width, samples):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.max_bounces = 6
    sc.cycles.use_denoising = bpy.app.version >= (5, 2, 0)
    if sc.cycles.use_denoising:
        sc.cycles.denoiser = "OPENIMAGEDENOISE"
        sc.cycles.denoising_input_passes = "RGB_ALBEDO_NORMAL"
    sc.render.threads_mode = "FIXED"
    sc.render.threads = 2
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = .019
    sc.world = bpy.data.worlds.new("Morning")
    sc.world.color = (.28, .34, .44)
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    sc.view_settings.exposure = -1.71
    sc.render.resolution_x = width
    sc.render.resolution_y = round(width*.625)
    sc.render.resolution_percentage = 100
    return sc


def capture(sc, output, camera, target, lens):
    bpy.ops.object.camera_add(location=Vector(camera)*.01)
    sc.camera = bpy.context.object
    aim(sc.camera, target)
    sc.camera.data.lens = lens
    sc.camera.data.clip_start = .025
    sc.render.image_settings.file_format = "PNG"
    sc.render.filepath = str(output.resolve())
    bpy.ops.render.render(write_still=True)


def shoot(view, output, width, samples):
    families = ORIGINAL+FRESH
    stock, _ = read_groups(families)
    assets(families)
    _BLOCKS.clear()
    bakery = view in {"larch", "flowers", "pastries"}
    room_set(bakery)
    replay("Larch" if bakery else "Riverside", stock)
    sc = settings(width, samples)
    softbox((-419, -162, 220), (0, 27, 115), 1050, 367, (1., .881, .749), height=240)
    softbox((230, -110, 256), (61, 20, 126), 404, 220, (1., .846, .67))
    softbox((-20, -400, 174), (-30, 0, 120), 413, 300, (.78, .87, 1.))
    softbox((-5, 86, 281), (5, 160, 144), 31, 128, (1., .833, .6), height=24)
    camera, target, lens = {
        "riverside": ((-228, -652, 146), (-96, -42, 98), 35.),
        "larch": ((-126, -550, 148), (36, 4, 127), 29.),
        "flowers": ((-269, -166, 116), (-158, 0, 71), 53.),
        "tea": ((-140, -441, 115), (-185, -240, 70), 39.),
        "pastries": ((-91, -246, 143), (-7, 10, 125), 42.),
        "coffee": ((-103, -255, 151), (2, 34, 142), 49.),
    }[view]
    capture(sc, output, camera, target, lens)


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("output", type=Path)
    cli.add_argument("--view", choices=("riverside", "larch", "flowers", "tea", "pastries", "coffee"),
                     default="riverside")
    cli.add_argument("--width", type=int, default=1600)
    cli.add_argument("--samples", type=int, default=72)
    args = cli.parse_args(sys.argv[sys.argv.index("--")+1:])
    shoot(args.view, args.output, args.width, args.samples)
