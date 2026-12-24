"""Blender proof of the delivered glTFs. This is a lighting set, not the UE map."""
import argparse
import math
from pathlib import Path
import sys
import bpy
from mathutils import Vector

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "Tools" / "Storefronts"))
from displays import pieces

LIB = {}


def assets(groups):
    bpy.ops.wm.read_factory_settings(use_empty=True)
    for group in groups:
        file = ROOT / "Art" / "Storefronts" / "Ready" / (group + ".gltf")
        bpy.ops.import_scene.gltf(filepath=str(file))
        for obj in list(bpy.context.scene.objects):
            LIB[obj.name] = obj.data
            bpy.context.collection.objects.unlink(obj)


def place(group, x, y, z=0, turn=0.):
    t = math.radians(turn)
    for part in pieces(group):
        obj = bpy.data.objects.new(group + " / " + part.asset, LIB[part.asset])
        bpy.context.collection.objects.link(obj)
        obj.location = ((x + math.cos(t)*part.right - math.sin(t)*part.back)*.01,
                        (y + math.sin(t)*part.right + math.cos(t)*part.back)*.01, (z+part.up)*.01)
        obj.rotation_euler.z = math.radians(part.angle + turn)


def paint(label, rgb, rough=.39, metal=.0):
    m = bpy.data.materials.new(label)
    m.use_nodes = True
    bs = m.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Base Color"].default_value = (*rgb, 1.)
    bs.inputs["Roughness"].default_value = rough
    bs.inputs["Metallic"].default_value = metal
    return m


def stage_box(at, size, mat, bevel=.25):
    bpy.ops.mesh.primitive_cube_add(size=1, location=Vector(at)*.01)
    ob = bpy.context.object
    ob.name = "Studio / " + mat.name
    ob.dimensions = Vector(size)*.01
    bpy.ops.object.transform_apply(location=False, rotation=False, scale=True)
    ob.data.materials.append(mat)
    if bevel:
        mod = ob.modifiers.new("Edge", "BEVEL")
        mod.width = bevel*.01
        mod.segments = 2
        mod.harden_normals = True
    return ob


def aim(ob, target):
    ob.rotation_euler = (Vector(target)*.01-ob.location).to_track_quat("-Z", "Y").to_euler()


def softbox(position, center, power, width, color, *, height=0):
    bpy.ops.object.light_add(type="AREA", location=Vector(position)*.01)
    ob = bpy.context.object
    ob.data.energy, ob.data.size, ob.data.color = power, width*.01, color
    if height:
        ob.data.shape = "RECTANGLE"
        ob.data.size_y = height*.01
    aim(ob, center)


def backdrop():
    # Build a repeatable, neutral studio wall, skirting and tiled floor to
    # expose contact shadow, roughness, scale and readability at customer height.
    green = paint("Painted rail", (.012, .085, .076))
    cream = paint("Limewash", (.7, .595, .433), .8)
    brass = paint("Trim", (.72, .44, .15), .27, .76)
    white = paint("Enamel", (.87, .82, .67))
    grout = paint("Grout", (.36, .32, .28), .8)
    slate = paint("Slate", (.065, .088, .083), .58)
    stone = paint("Limestone", (.44, .396, .33), .59)
    stage_box((0, 35, 175), (1200, 5, 350), cream)
    stage_box((0, 32, 52), (1100, 3, 104), green)
    stage_box((0, 30, 104), (1100, 4, 3), brass)
    stage_box((0, 30, 6), (1100, 4, 12), green)
    stage_box((0, 32, 238), (1100, 4, 44), green)
    for z in (216, 219, 258):
        stage_box((0, 29, z), (1100, 2, 1.1), brass)
    stage_box((0, -210, -2.4), (1200, 530, 2), grout)
    for i in range(-9, 10):
        for j in range(-6, 2):
            stage_box((36*i, 36*j, -.7), (35.8, 35.8, 1.4), stone if (i+j)%2 else slate, .075)
    for x, name in ((-117, "FRUIT & VEG"), (0, "GROCERIES"), (117, "THE BAKERY")):
        bpy.ops.object.text_add(location=(x*.01, .289, 2.382), rotation=(math.pi*.5, 0., 0.))
        obj = bpy.context.object
        obj.name = "Studio / section"
        obj.data.body = name
        obj.data.space_character = 1.14
        obj.data.size = .116
        obj.data.extrude = .003
        obj.data.align_x, obj.data.align_y = "CENTER", "CENTER"
        obj.data.materials.append(white)
        for side in (-1, 1):
            stage_box((x+side*54, 28, 238), (1.1, 2, 20), brass)
    return green, brass


def shelves(service=False):
    backdrop()
    place("Grocer", -117, 0)
    place("Pantry", 0, 4)
    place("Bakery", 117, 0)
    place("OrchardHerbs", -33, 4, 154.19714)
    place("BaguetteBasket", 21, 4, 154.19714)
    if service:
        place("Harvest", -185, -188, turn=7)
        place("PayDesk", -47, -183)
        place("BreadWindow", 116, -183)
        place("BakeBoard", 243, -220, turn=-15)
    else:
        place("MarketBoard", -181, -55, turn=15)
        place("BakeBoard", 181, -55, turn=-17)


def cafe():
    backdrop()
    place("CoffeeBar", 0, -180)
    place("BreadWindow", -166, -180)
    place("PayDesk", 156, -180)
    place("Grocer", -117, 0)
    place("Pantry", 0, 0)
    place("Bakery", 117, 0)
    place("BaguetteBasket", -4, 0, 154.19714)
    place("OrchardHerbs", 33, 0, 154.19714)
    place("CoffeeBags", -37, 0, 154.19714)


def shoot(outfile, view, width, samples):
    sc = bpy.context.scene
    sc.render.engine = "CYCLES"
    sc.cycles.samples = samples
    sc.cycles.max_bounces = 5
    sc.cycles.use_denoising = False
    sc.cycles.use_adaptive_sampling = True
    sc.cycles.adaptive_threshold = .035
    sc.world = bpy.data.worlds.new("Sky")
    sc.world.color = (.31, .326, .38)
    sc.view_settings.view_transform = "AgX"
    sc.view_settings.look = "AgX - Medium High Contrast"
    sc.view_settings.exposure = -1.25
    sc.render.resolution_x = width
    sc.render.resolution_y = round(width * .59)
    sc.render.resolution_percentage = 100
    softbox((-252, -245, 307), (0, 0, 99), 530, 215, (1, .89, .74), height=275)
    softbox((208, -165, 243), (50, 0, 120), 255, 140, (1, .78, .55))
    softbox((65, -350, 118), (0, 0, 105), 160, 325, (.78, .88, 1))
    softbox((0, -7, 282), (0, 0, 35), 132, 317, (1, .86, .63), height=37)
    camera, target, focal = {
        "shelves": ((-6, -523, 158), (0, -8, 118), 35),
        "pantry": ((-64, -185, 152), (0, -8, 118), 54),
        "bread": ((170, -151, 151), (117, -8, 113), 44),
        "market": ((-88, -692, 159), (3, -146, 112), 31),
        "coffee": ((-78, -393, 147), (-3, -172, 107), 46),
        "till": ((-5, -355, 149), (-56, -179, 109), 51),
    }[view]
    bpy.ops.object.camera_add(location=Vector(camera)*.01)
    sc.camera = bpy.context.object
    aim(sc.camera, target)
    sc.camera.data.lens = focal
    sc.camera.data.clip_start = .025
    sc.render.image_settings.file_format = "PNG"
    sc.render.filepath = str(outfile.resolve())
    bpy.ops.render.render(write_still=True)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    parser.add_argument("--view", choices=("shelves", "pantry", "bread", "market", "coffee", "till"),
                        default="shelves")
    parser.add_argument("--width", type=int, default=1760)
    parser.add_argument("--samples", type=int, default=32)
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    assets(("Fittings", "Stock", "Service"))
    if args.view == "coffee":
        cafe()
    else:
        shelves(args.view in ("market", "till"))
    shoot(args.output, args.view, args.width, args.samples)
