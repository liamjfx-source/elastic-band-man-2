"""Street and interior sight lines through the checked 013D Old Terrace shop."""
from argparse import ArgumentParser
from pathlib import Path
import sys

import bpy

sys.path.insert(0, str(Path(__file__).resolve().parent))
from review_rooms import (ORIGINAL, FRESH, _BLOCKS, assets, capture, paint, place,
                          plaster, read_groups, settings, softbox, stage_box)
from fit import project
from finishes import BRICK, FLOOR, PERIOD, coordinates, validate
from rehearsal import mock_survey
from scene_plan import compile_scene


VIEWS = {
    "bread": ((-374, -412, 165), (-382, 36, 190), 33),
    "fruit": ((435, -427, 165), (521, 26, 185), 33),
    "rack": ((307, 704, 153), (564, 1140, 119), 40),
    "till": ((-72, 521, 151), (-480, 824, 126), 34),
    "news": ((-416, 319, 144), (-716, 470, 82), 38),
    "aisle": ((126, 94, 153), (10, 1050, 124), 22),
    "drinks": ((-26, 934, 143), (-152, 1314, 113), 33),
    "shop": ((338, 301, 159), (-182, 908, 129), 24),
    "market": ((-153, 231, 159), (397, 796, 121), 30),
}


def masonry(side):
    """Centimetre-scale review shader. No private wall textures are read."""
    mat = paint("Review brick", (.27, .105, .058), .85)
    nodes, edges = mat.node_tree.nodes, mat.node_tree.links
    pos = nodes.new("ShaderNodeNewGeometry")
    split, combine = nodes.new("ShaderNodeSeparateXYZ"), nodes.new("ShaderNodeCombineXYZ")
    edges.new(pos.outputs["Position"], split.inputs[0])
    edges.new(split.outputs["Y" if side else "X"], combine.inputs["X"])
    edges.new(split.outputs["Z"], combine.inputs["Y"])
    tiled = nodes.new("ShaderNodeTexBrick")
    edges.new(combine.outputs[0], tiled.inputs["Vector"])
    for name, value in {"Scale": 1., "Brick Width": .225, "Row Height": .075,
                        "Mortar Size": .004, "Mortar Smooth": .03,
                        "Color1": (.22, .072, .042, 1.), "Color2": (.34, .137, .078, 1.),
                        "Mortar": (.335, .265, .209, 1.)}.items():
        tiled.inputs[name].default_value = value
    tiled.offset = .5
    tiled.offset_frequency = 2
    bs = nodes.get("Principled BSDF")
    edges.new(tiled.outputs["Color"], bs.inputs["Base Color"])
    bump = nodes.new("ShaderNodeBump")
    bump.invert = True
    bump.inputs["Strength"].default_value = .6
    bump.inputs["Distance"].default_value = .005
    edges.new(tiled.outputs["Fac"], bump.inputs["Height"])
    edges.new(bump.outputs["Normal"], bs.inputs["Normal"])
    return mat


def glazing():
    mat = paint("Review window", (.19, .28, .31), .12)
    tree = mat.node_tree
    glass = tree.nodes.new("ShaderNodeBsdfTransparent")
    mix = tree.nodes.new("ShaderNodeMixShader")
    bs = tree.nodes.get("Principled BSDF")
    bs.inputs["Metallic"].default_value = 1.
    bs.inputs["Base Color"].default_value = (.43, .56, .60, 1.)
    mix.inputs[0].default_value = .044
    tree.links.new(glass.outputs[0], mix.inputs[1])
    tree.links.new(tree.nodes.get("Principled BSDF").outputs[0], mix.inputs[2])
    tree.links.new(mix.outputs[0], tree.nodes.get("Material Output").inputs["Surface"])
    return mat


def scan_materials():
    """Use the exact Poly Haven bytes that are staged in the private material."""
    result = {}
    for name, files in validate().items():
        mat = paint("Scanned "+name, (.5, .5, .5))
        tree = mat.node_tree
        bs = tree.nodes.get("Principled BSDF")
        tex = {}
        for role, path in files.items():
            image = bpy.data.images.load(str(path))
            image.colorspace_settings.name = "sRGB" if role == "Diffuse" else "Non-Color"
            sample = tree.nodes.new("ShaderNodeTexImage")
            sample.image = image
            sample.extension = "REPEAT"
            tex[role] = sample.outputs["Color"]
        separate = tree.nodes.new("ShaderNodeSeparateColor")
        normal = tree.nodes.new("ShaderNodeNormalMap")
        tree.links.new(tex["Diffuse"], bs.inputs["Base Color"])
        tree.links.new(tex["arm"], separate.inputs[0])
        tree.links.new(separate.outputs[1], bs.inputs["Roughness"])
        tree.links.new(separate.outputs[2], bs.inputs["Metallic"])
        tree.links.new(tex["nor_gl"], normal.inputs["Color"])
        tree.links.new(normal.outputs[0], bs.inputs["Normal"])
        result[name] = mat
    return result


def map_face(ob, origin, pitch):
    # Map each quad in the same UE world space as its neighbours instead
    # of repeating once per slab. The small bevel inherits its closest face.
    ob.data = ob.data.copy()
    mesh = ob.data
    layer = mesh.uv_layers.new(name="Centimetres")
    for poly in mesh.polygons:
        strongest = max(range(3), key=lambda i: abs(poly.normal[i]))
        face = tuple(float(strongest == i) for i in range(3))
        for loop in poly.loop_indices:
            vertex = mesh.vertices[mesh.loops[loop].vertex_index]
            x, y, z = ((ob.location+vertex.co)*100.)
            ue = origin[0]-x, origin[1]+y, origin[2]+z
            u, v = coordinates(ue, face, pitch)
            layer.data[loop].uv = (u, -v)
    mesh.update()


def rehearsal(stock, finishes=False):
    model = mock_survey(stock)
    result = compile_scene(model, stock, allow_windows=True, finishes=finishes)
    if finishes and len(result.finishes) != 7:
        raise ValueError("Original 013D finishes no longer eligible")
    if len(result.panes) != 2:
        raise ValueError("No proven Old Terrace bays in rehearsal")
    old = {b.key: b for b in model.bodies if b.key.startswith("shop.")}
    origin = (old["shop.floor"].center[0], old["shop.lintel"].center[1], old["shop.floor"].top)

    def relative(pos):
        return (*project(pos, origin, 0), pos[2]-origin[2])

    oak = paint("Review timber", (.18, .087, .042), .55)
    floor = paint("Review stone", (.25, .226, .189), .66)
    plaster(floor, .4)
    green = paint("Review green", (.036, .086, .073), .51)
    cream = paint("Review stone trim", (.615, .535, .385), .64)
    ceiling = paint("Review roof", (.17, .19, .23), .78)
    wall, side = masonry(False), masonry(True)
    glass = glazing()
    if finishes:
        scanned = scan_materials()
        floor, wall, side = scanned[FLOOR], scanned[BRICK], scanned[BRICK]

    def draw(b, mat):
        ob = stage_box(relative(b.center), tuple(2*v for v in b.extent), mat, .12)
        if finishes and mat in (floor, wall):
            map_face(ob, origin, PERIOD[FLOOR if mat == floor else BRICK])

    materials = {"floor": floor, "roof": ceiling, "rear": wall, "left": side, "right": side,
                 "counter": green, "fascia": green, "lintel": wall, "shelf": oak,
                 "sill": cream, "mullion": cream, "pane": glass}
    for key, actor in old.items():
        material = materials.get(key.split(".")[1].split("_")[0])
        if material:
            draw(actor, material)
    for window in result.panes:
        for block in window.pieces:
            draw(block, wall)

    for row in result.placements:
        if row.room == "OldTerrace":
            place(row.preset, *relative(row.pos), turn=-row.yaw)
    for light in result.lights:
        if "OldTerrace" in light.key:
            softbox(relative(light.position), relative(light.target), 95., 36., (1., .731, .432))
    print("013D geometry and tested placements", [p.preset for p in result.placements
                                                  if p.room == "OldTerrace"])


def shoot(view, output, width, samples, finishes=False):
    groups = ORIGINAL+FRESH
    stock, _ = read_groups(groups)
    assets(groups)
    _BLOCKS.clear()
    rehearsal(stock, finishes)
    sc = settings(width, samples)
    sc.view_settings.exposure = -1.79
    sc.world.color = (.59, .69, .84)
    # Studio lights illuminate the measured surfaces and expose clipping.
    for x in (-432, 430):
        softbox((x-80, -355, 404), (x, 96, 129), 2050, 483, (1., .915, .824), height=264)
        softbox((x, 135, 287), (x, 83, 108), 335, 208, (1., .827, .603))
        softbox((x, 577, 325), (x, 594, 130), 980, 381, (1., .868, .745))
        softbox((x, 968, 316), (x, 1123, 119), 1210, 355, (1., .842, .683))
    softbox((70, 373, 287), (0, 988, 115), 815, 371, (.78, .875, 1.))
    capture(sc, output, *VIEWS[view])


if __name__ == "__main__":
    cli = ArgumentParser(description=__doc__)
    cli.add_argument("output", type=Path)
    cli.add_argument("--view", choices=VIEWS, default="bread")
    cli.add_argument("--width", type=int, default=1280)
    cli.add_argument("--samples", type=int, default=48)
    cli.add_argument("--finishes", action="store_true", help="Review the optional scanned brick and tile")
    args = cli.parse_args(sys.argv[sys.argv.index("--")+1:])
    shoot(args.view, args.output, args.width, args.samples, args.finishes)
