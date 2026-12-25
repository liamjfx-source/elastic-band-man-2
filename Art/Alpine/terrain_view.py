"""Blender proof of the quantised game heightfield. All world coordinates in LV95.

No geometry from the live project. Appearance is procedural winter art direction.
Attribution for source elevations is in Design/Alpine/SOURCES.md.
"""
import argparse
import math
from pathlib import Path
import sys

import bpy
from mathutils import Vector
import numpy as np

LEFT, TOP, STEP = 2614000., 1104500., 5.
CENTRE = (2624000., 1096600., 0.)


def world(x, y, z):
    return ((x-CENTRE[0])*.001, (y-CENTRE[1])*.001, z*.001)


def heightmap(path):
    # Read image data as linear, not sRGB. Blender stores rows from below.
    image = bpy.data.images.load(str(path.resolve()))
    if tuple(image.size) != (4033, 4033):
        raise ValueError("Expected a 4033 square Landscape input")
    image.colorspace_settings.name = "Non-Color"
    raw = np.empty(4033*4033*4, np.float32)
    image.pixels.foreach_get(raw)
    pixels = raw.reshape(4033, 4033, 4)[::-1, :, 0]
    return 2800.+(np.rint(pixels*65535.)-32768.)*(920./12800.)


def clamp(a):
    return np.clip(a, 0., 1.)


def mesh_from_dem(dem, stride=4, bounds=None, name="High Ridge / Landscape"):
    """Use actual landscape vertices. More detail near the summit in the close view."""
    xmin, ymax, xmax, ymin = bounds or (0, 0, 4032, 4032)
    v, u = np.mgrid[ymax:ymin+1:stride, xmin:xmax+1:stride]
    z = dem[ymax:ymin+1:stride, xmin:xmax+1:stride]
    y, x = z.shape
    xyz = np.stack(((LEFT-CENTRE[0]+u*STEP)*.001, (TOP-CENTRE[1]-v*STEP)*.001,
                    z*.001), axis=2).astype("f")
    a = np.arange(x*y, dtype=np.int32).reshape(y, x)[:-1, :-1].ravel()
    quads = np.stack((a, a+x, a+x+1, a+1), axis=1)
    mesh = bpy.data.meshes.new(name)
    mesh.vertices.add(x*y)
    mesh.vertices.foreach_set("co", xyz.ravel())
    mesh.loops.add(quads.size)
    mesh.loops.foreach_set("vertex_index", quads.ravel())
    mesh.polygons.add(len(a))
    mesh.polygons.foreach_set("loop_start", np.arange(len(a), dtype=np.int32)*4)
    mesh.polygons.foreach_set("use_smooth", np.ones(len(a), dtype=np.bool_))
    mesh.update(calc_edges=True)
    ob = bpy.data.objects.new(name, mesh)
    bpy.context.collection.objects.link(ob)
    # Accumulate snow on benches and ledges. Rock exposures are driven by the
    # actual slope and a small directional term for the prevailing snow line.
    dy, dx = np.gradient(z, stride*STEP)
    slope = np.hypot(dx, dy)
    fleck = (.095*np.sin(z*.080+v*.021-u*.057)+.07*np.cos(u*.21+v*.097+z*.018)
             +.105*np.sin(z*.245+u*.55+v*.25))
    snow = clamp((1.17-slope+.075*dy+fleck+.16*clamp((z-3000.)*.002))*2.8)
    forest = clamp((2390.-z+140.*fleck)/230.)*clamp((slope-.12)*5.)*clamp((1.29-slope)*2.)
    quartz = clamp(.5+.4*np.sin(z*.07+u*.08+v*.04)+fleck)
    shade = ((.50+.26*quartz+.23*clamp((z-2500.)/1200.))*(1.-.47*forest))
    rock = np.array([.14, .132, .129], dtype=np.float32)
    ice = np.array([.87, .916, 1.], dtype=np.float32)
    rgb = shade[:, :, None]*(rock+snow[:, :, None]*(ice-rock))
    rgb = rgb*(1-forest[:, :, None]) + forest[:, :, None]*np.array([.032, .060, .067])
    colours = np.ones((y, x, 4), dtype=np.float32)
    colours[:, :, :3] = rgb
    mesh.color_attributes.new(name="Winter", type="FLOAT_COLOR", domain="POINT").data.foreach_set(
        "color", colours.ravel())
    mat = bpy.data.materials.new("Wind scoured gneiss and snow")
    mat.use_nodes = True
    nodes, links = mat.node_tree.nodes, mat.node_tree.links
    bs = nodes.get("Principled BSDF")
    bs.inputs["Roughness"].default_value = .83
    vertex = nodes.new("ShaderNodeVertexColor")
    vertex.layer_name = "Winter"
    coords = nodes.new("ShaderNodeNewGeometry")
    # A second mask follows real projection of the normal. Expose the
    # steepest faces in the lit and shadowed halves of the pyramid.
    slope = nodes.new("ShaderNodeSeparateXYZ")
    links.new(coords.outputs["Normal"], slope.inputs[0])
    def op(kind, a, b):
        node = nodes.new("ShaderNodeMath")
        node.operation = kind
        for i, arg in enumerate((a, b)):
            if isinstance(arg, float):
                node.inputs[i].default_value = arg
            else:
                links.new(arg, node.inputs[i])
        return node.outputs[0]
    flake = nodes.new("ShaderNodeTexNoise")
    flake.inputs["Scale"].default_value = 195.
    flake.inputs["Detail"].default_value = 7.
    flake.inputs["Roughness"].default_value = .65
    links.new(coords.outputs["Position"], flake.inputs["Vector"])
    grain = op("MULTIPLY", op("SUBTRACT", flake.outputs[0], .5), .82)
    edge = op("ADD", grain, slope.outputs["Z"])
    mask = nodes.new("ShaderNodeValToRGB")
    ramp = mask.color_ramp
    ramp.elements[0].position = .41
    ramp.elements[0].color = (.155, .168, .18, 1.)
    ramp.elements[1].position = .692
    ramp.elements[1].color = (1.12, 1.16, 1.19, 1.)
    ramp.elements.new(.63).color = (.34, .35, .36, 1.)
    links.new(edge, mask.inputs[0])
    tint = nodes.new("ShaderNodeMixRGB")
    tint.blend_type = "MULTIPLY"
    tint.inputs[0].default_value = .86
    links.new(vertex.outputs["Color"], tint.inputs[1])
    links.new(mask.outputs[0], tint.inputs[2])
    links.new(tint.outputs[0], bs.inputs["Base Color"])
    tex = nodes.new("ShaderNodeTexNoise")
    tex.inputs["Scale"].default_value = 73.
    tex.inputs["Detail"].default_value = 6.
    tex.inputs["Roughness"].default_value = .63
    links.new(coords.outputs["Position"], tex.inputs["Vector"])
    fine = nodes.new("ShaderNodeBump")
    fine.inputs["Strength"].default_value = .72
    fine.inputs["Distance"].default_value = .015
    links.new(tex.outputs["Fac"], fine.inputs["Height"])
    links.new(fine.outputs[0], bs.inputs["Normal"])
    mesh.materials.append(mat)
    return ob


def environment(scene, width, samples):
    scene.render.engine = "CYCLES"
    scene.render.threads_mode = "FIXED"
    scene.render.threads = 2
    scene.cycles.samples = samples
    scene.cycles.max_bounces = 2
    scene.cycles.use_denoising = bpy.app.version >= (5, 2)
    scene.view_settings.view_transform = "AgX"
    scene.view_settings.look = "AgX - Medium High Contrast"
    scene.view_settings.exposure = -.50
    scene.render.resolution_x = width
    scene.render.resolution_y = round(width*.58)
    scene.render.resolution_percentage = 100
    scene.world = bpy.data.worlds.new("Cold clear sky")
    scene.world.use_nodes = True
    nt = scene.world.node_tree
    background = nt.nodes.get("Background")
    vec = nt.nodes.new("ShaderNodeTexCoord")
    axis = nt.nodes.new("ShaderNodeSeparateXYZ")
    nt.links.new(vec.outputs["Normal"], axis.inputs["Vector"])
    remap = nt.nodes.new("ShaderNodeMapRange")
    for k, n in [("From Min", 0.), ("From Max", -.39)]:
        remap.inputs[k].default_value = n
    nt.links.new(axis.outputs["Z"], remap.inputs["Value"])
    sky = nt.nodes.new("ShaderNodeValToRGB")
    sky.color_ramp.elements[0].color = (1.1, 1.39, 1.8, 1.)
    sky.color_ramp.elements[1].color = (.112, .25, .59, 1.)
    sky.color_ramp.elements.new(.46).color = (.29, .56, 1.13, 1.)
    nt.links.new(remap.outputs[0], sky.inputs[0])
    nt.links.new(sky.outputs[0], background.inputs[0])
    background.inputs[1].default_value = .79
    bpy.ops.object.light_add(type="SUN")
    sun = bpy.context.object
    sun.data.energy = 4.2
    sun.data.angle = .013
    sun.data.color = (1., .818, .62)
    sun.rotation_euler = Vector((-.93, .14, -.42)).to_track_quat("-Z", "Y").to_euler()


VIEWS = {
    "summit": ((2623910, 1096680, 2290), (2617140, 1091640, 3240), 55),
    "valley": ((2625580, 1099340, 3540), (2619900, 1092940, 2560), 36),
    "ridge": ((2627580, 1093190, 3530), (2618050, 1091440, 3010), 38),
    "overview": ((2628570, 1103200, 8420), (2622860, 1093720, 2400), 32),
}


def render(scene, path, view):
    position, target, lens = VIEWS[view]
    bpy.ops.object.camera_add(location=world(*position))
    camera = scene.camera = bpy.context.object
    camera.rotation_euler = (Vector(world(*target))-camera.location).to_track_quat("-Z", "Y").to_euler()
    camera.data.lens = lens
    camera.data.clip_start, camera.data.clip_end = .0005, 140.
    scene.render.image_settings.file_format = "PNG"
    scene.render.filepath = str(path.resolve())
    bpy.ops.render.render(write_still=True)


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("height", type=Path)
    cli.add_argument("output", type=Path)
    cli.add_argument("--view", choices=VIEWS, default="summit")
    cli.add_argument("--width", type=int, default=1440)
    cli.add_argument("--samples", type=int, default=8)
    cli.add_argument("--stride", type=int, default=3)
    args = cli.parse_args(sys.argv[sys.argv.index("--")+1:])
    bpy.ops.wm.read_factory_settings(use_empty=True)
    dem = heightmap(args.height)
    print("Elevation range", dem.min(), dem.max(), "Matterhorn", dem[2565, 610], flush=True)
    if abs(dem[2565, 610]-4477.06) > .1:
        raise ValueError("Heightmap orientation or encoding changed")
    scene = bpy.context.scene
    environment(scene, args.width, args.samples)
    if args.view == "summit" and args.stride == 1:
        # Use 5 m sampling over the summit and a 15 m ring around it.
        for bounds, step in (((120, 2010, 1230, 3150), 1), ((0, 2010, 120, 3150), 3),
                             ((1230, 2010, 2070, 3150), 3), ((0, 3150, 2070, 4032), 3),
                             ((0, 1500, 2070, 2010), 3)):
            mesh_from_dem(dem, step, bounds)
    else:
        mesh_from_dem(dem, args.stride)
    render(scene, args.output, args.view)


if __name__ == "__main__":
    main()
