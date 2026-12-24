"""Store prop modelling helpers. Centimetres, Z up, front faces -Y.

Run inside Blender. The shared atlas is assembled from named paints and original
printed designs. Neither a downloaded model nor the private level is required.
"""
import math
import os
from pathlib import Path

import bmesh
import bpy
from mathutils import Euler, Matrix, Vector
import numpy as np
from PIL import ImageFont

PAINTS = {}


def font(size, kind="bold"):
    stem = {"bold": "Sans-Bold", "sans": "Sans", "serif": "Serif",
            "serif_bold": "Serif-Bold", "condensed": "SansCondensed-Bold"}[kind]
    root = Path(os.environ.get("EBM_FONTS", "/usr/share/fonts/truetype/dejavu"))
    return ImageFont.truetype(str(root / ("DejaVu" + stem + ".ttf")), int(size))


def linear(c):
    v = c / 255
    return v / 12.92 if v <= .04045 else ((v + .055) / 1.055) ** 2.4


def mat(name, colour, roughness=.6, metallic=0., *, grain="fine", image=None):
    rgb = tuple(bytes.fromhex(colour.lstrip("#")))
    if len(rgb) != 3 or grain not in {"fine", "wood", "paper", "flat", "skin"}:
        raise ValueError(name)
    if not (0 <= roughness <= 1 and 0 <= metallic <= 1):
        raise ValueError("PBR factors must be in [0, 1]")
    if image is not None:
        image = image.convert("RGB")
    spec = (rgb, roughness, metallic, grain, image)
    if name in PAINTS:
        if PAINTS[name] != spec:
            raise ValueError("Conflicting paint " + name)
        return bpy.data.materials[name]
    if name in bpy.data.materials:
        raise ValueError("Reserved Blender material " + name)
    paint = bpy.data.materials.new(name)
    PAINTS[name] = spec
    paint.diffuse_color = [linear(c) for c in rgb] + [1]
    paint.roughness = roughness
    paint.metallic = metallic
    paint.use_nodes = True
    bs = paint.node_tree.nodes.get("Principled BSDF")
    bs.inputs["Base Color"].default_value = paint.diffuse_color
    bs.inputs["Roughness"].default_value = roughness
    bs.inputs["Metallic"].default_value = metallic
    if image is not None:
        tex = paint.node_tree.nodes.new("ShaderNodeTexImage")
        tex.image = bpy.data.images.new(name + "_print", *image.size, alpha=False)
        pixels = np.asarray(image.convert("RGBA"), dtype=np.float32)[::-1] / 255.
        tex.image.pixels.foreach_set(pixels.ravel())
        tex.image.update()
        paint.node_tree.links.new(tex.outputs["Color"], bs.inputs["Base Color"])
    return paint


def mesh(name, verts, faces, material, *, smooth=False, uvs=None):
    me = bpy.data.meshes.new(name)
    me.from_pydata(list(verts), [], list(faces))
    me.materials.append(material)
    if smooth:
        me.polygons.foreach_set("use_smooth", [True] * len(me.polygons))
    if uvs is not None:
        uv = me.uv_layers.new(name="Print")
        for face, coords in zip(me.polygons, uvs, strict=True):
            for index, pair in zip(face.loop_indices, coords, strict=True):
                uv.data[index].uv = pair
    me.update()
    obj = bpy.data.objects.new(name, me)
    bpy.context.collection.objects.link(obj)
    return obj


def _finish(obj, center, bevel, segments, profile=None):
    obj.location = center
    if bevel > 0:
        bm = bmesh.new()
        bm.from_mesh(obj.data)
        # Keep the existing #35 meshes reproducible when no roll is specified.
        kwargs = {} if profile is None else {"profile": profile}
        bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=segments,
                        affect="EDGES", clamp_overlap=True, **kwargs)
        bm.to_mesh(obj.data)
        bm.free()
        obj.data.update()
    return obj


def box(name, center, size, material, bevel=0, segments=1, *, profile=None):
    if min(size) <= 0:
        raise ValueError(name + " has empty dimensions")
    a, b, c = [d * .5 for d in size]
    vertices = [(x, y, z) for z in (-c, c) for x, y in
                ((-a, -b), (a, -b), (a, b), (-a, b))]
    faces = [(3, 2, 1, 0), (4, 5, 6, 7)]
    faces.extend((i, (i+1) % 4, (i+1) % 4 + 4, i+4) for i in range(4))
    return _finish(mesh(name, vertices, faces, material), center, bevel, segments, profile)


def cylinder(name, center, radius, depth, material, sides=12, bevel=0):
    if min(radius, depth) <= 0 or sides < 3:
        raise ValueError("Invalid cylinder " + name)
    verts = [(radius*math.cos(i*math.tau/sides), radius*math.sin(i*math.tau/sides), z)
             for z in (-depth*.5, depth*.5) for i in range(sides)]
    faces = [tuple(reversed(range(sides))), tuple(range(sides, sides*2))]
    faces.extend((i, (i+1) % sides, (i+1) % sides+sides, i+sides) for i in range(sides))
    obj = _finish(mesh(name, verts, faces, material), center, bevel, 1)
    for face in obj.data.polygons:
        face.use_smooth = abs(face.normal.z) < .01
    return obj


def tube(name, points, radius, material, sides=6, cyclic=False):
    path = [Vector(p) for p in points]
    n = len(path)
    if n < (3 if cyclic else 2) or sides < 3 or radius <= 0:
        raise ValueError("Invalid extrusion " + name)
    verts, faces = [], []
    right = None
    for i in range(n):
        before = path[i-1] if (i or cyclic) else path[0]
        after = path[(i+1) % n] if (i+1 < n or cyclic) else path[-1]
        axis = (after - before).normalized()
        if not axis.length:
            raise ValueError("Degenerate spine " + name)
        if right is None or abs(axis.dot(right)) > .999:
            ref = (1, 0, 0) if abs(axis.z) > .9 else (0, 0, 1)
            right = axis.cross(Vector(ref)).normalized()
        up = axis.cross(right).normalized()
        right = up.cross(axis).normalized()
        for j in range(sides):
            angle = math.tau * j / sides
            verts.append(path[i] + radius * (right*math.cos(angle) + up*math.sin(angle)))
        if cyclic or i+1 < n:
            a, b = i*sides, ((i+1) % n)*sides
            for j in range(sides):
                k = (j+1) % sides
                faces.append((a+j, a+k, b+k, b+j))
    if not cyclic:
        faces.extend([tuple(reversed(range(sides))), tuple(range((n-1)*sides, n*sides))])
    obj = mesh(name, verts, faces, material, smooth=True)
    if not cyclic:
        for face in obj.data.polygons[-2:]:
            face.use_smooth = False
    return obj


def card(name, center, width, height, material):
    x, z = width*.5, height*.5
    obj = mesh(name, [(-x, 0, -z), (x, 0, -z), (x, 0, z), (-x, 0, z)],
               [(0, 1, 2, 3)], material, uvs=[[(0, 0), (1, 0), (1, 1), (0, 1)]])
    obj.location = center
    return obj


def transform(objects, offset=(0, 0, 0), rotation=(0, 0, 0)):
    m = Matrix.Translation(offset) @ Euler(rotation, "XYZ").to_matrix().to_4x4()
    for obj in objects:
        old = Matrix.LocRotScale(obj.location, obj.rotation_euler, obj.scale)
        obj.matrix_world = m @ old
    return objects
