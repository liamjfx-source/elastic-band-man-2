"""Build the shop's one-material stock meshes and padded PBR atlas in Blender."""
import argparse
from hashlib import sha256
import importlib
from pathlib import Path
import sys

import bpy
import numpy as np
from PIL import Image

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE))
from catalog import Catalogue, combine
from fixtures import paste
import kit

FAMILIES = {"Stock": {"bakery": "bread", "orchard": "produce", "pantry": "grocery"},
            "Service": {"checkout": "till", "coffee": "cafe", "joinery": "counter"},
            "Interior": {"menus": "signage", "bistro": "seating", "florist": "flowers"},
            "Millwork": {"dressers": "dresser", "terrace": "surround"},
            "Posters": {"prints": "print"},
            "Neighbourhood": {"newsstand": "press", "planters": "plant", "risers": "plinth"},
            "Trim": {"linings": "wall", "sash": "surround", "till_ends": "surround"},
            "Chilled": {"chiller": "drinks"}}
PADDING = 8
SIZE = 2048


def paint_patch(name, attrs):
    rgb, roughness, metal, grain, art = attrs
    rng = np.random.default_rng(int(sha256(name.encode()).hexdigest()[:8], 16))
    w, h = art.size if art else {"wood": (160, 72), "skin": (80, 80), "flat": (16, 16),
                                 "paper": (72, 72), "fine": (44, 44)}[grain]
    y, x = np.mgrid[:h, :w].astype(float)
    speckle = rng.normal(0., 1., (h, w))
    strength = 0.008
    if art is not None:
        colour = np.asarray(art).astype(float)
        # Preserve typography. Printed stock has a soft, satin ink finish.
        patina = speckle * 1.1
        if name.endswith("Skin") or name.startswith("Bake") and "Seal" not in name:
            fine = colour.mean(axis=2)
            patina += (fine - fine.mean()) * .13
            strength = .013
    else:
        colour = np.broadcast_to(rgb, (h, w, 3)).astype(float)
        patina = speckle * {"flat": 0., "paper": 3., "fine": 1.3, "skin": 5., "wood": 4.}[grain]
        if grain == "wood":
            warp = y + 1.7*np.sin(x*.08 + y*.14) + 1.3*np.cos(x*.05)
            patina += 7*np.cos(warp*.91) + 3.5*np.sin(warp*2.52)
            patina += 4.5*np.cos(y*.32 + x*.04) + rng.normal(0, 3, (h, 1))
        if grain == "skin":
            patina += np.cos(y*.24 + x*.17) * 4. + np.cos(y*.38 - x*.27)*3.
    gy, gx = np.gradient(patina * strength)
    normal = np.stack([-gx, gy, np.ones_like(gy)], axis=2)
    normal /= np.linalg.norm(normal, axis=2, keepdims=True)
    arm = np.empty_like(colour)
    arm[:, :, 0] = 255
    arm[:, :, 1] = roughness * 255 + patina * .55
    arm[:, :, 2] = metal * 255

    def pix(array):
        return Image.fromarray(np.clip(np.rint(array), 0, 255).astype(np.uint8))
    return pix(colour + patina[:, :, None]), pix(arm), pix(127.5 + normal*127.5)


def package(paints, atlas_height=SIZE, atlas_width=SIZE):
    canvases = [Image.new("RGB", (atlas_width, atlas_height), c)
                for c in ("#745751", "#ffab00", "#8080ff")]
    parts = [(name, paint_patch(name, attrs)) for name, attrs in paints.items()]
    skyline = np.zeros(atlas_width, dtype=int)
    boxes = {}
    for name, patches in sorted(parts, key=lambda p: (-p[1][0].height, -p[1][0].width, p[0])):
        width, height = [v+PADDING*2 for v in patches[0].size]
        positions = np.lib.stride_tricks.sliding_window_view(skyline, width).max(axis=1)
        x = int(positions.argmin())
        y = int(positions[x])
        if y + height > atlas_height:
            raise ValueError("Reviewed atlas size exceeded at " + name)
        boxes[name] = (x, y, width, height)
        paste(canvases, patches, boxes[name], margin=PADDING)
        skyline[x:x+width] = y + height
    print(len(boxes), "paint tiles, atlas height", max(skyline), "/", atlas_height)
    return canvases, boxes


def part(obj, boxes, atlas_height=SIZE, atlas_width=SIZE):
    """Split at hard normals and UV seams only, preserving intentional smooth shading."""
    mesh = obj.data
    mesh.calc_loop_triangles()
    mw = obj.matrix_world
    if mw.to_3x3().determinant() <= 0 or obj.modifiers:
        raise ValueError("Apply transforms and modifiers before export " + obj.name)
    normal_m = mw.to_3x3().inverted().transposed()
    local = np.array([tuple(v.co) for v in mesh.vertices])
    scales = np.maximum(np.ptp(local, axis=0), .00001)
    projection = (local - local.min(axis=0)) / scales
    normals = mesh.corner_normals
    loop_uv = mesh.uv_layers.active.data if mesh.uv_layers.active else None
    vertices, tri = {}, []
    for face in mesh.loop_triangles:
        slot = mesh.materials[face.material_index].name
        art = kit.PAINTS[slot][-1] is not None
        x, y, width, height = boxes[slot]
        axis = max(range(3), key=lambda i: abs(face.normal[i]))
        a, b = ((1, 2), (0, 2), (0, 1))[axis]
        if scales[a] < scales[b] and kit.PAINTS[slot][3] == "wood":
            a, b = b, a
        idx = []
        for li in face.loops:
            vi = mesh.loops[li].vertex_index
            if art:
                if loop_uv is None:
                    raise ValueError("Missing UV for " + slot)
                s, t = loop_uv[li].uv
                if not (-.001 <= s <= 1.001 and -.001 <= t <= 1.001):
                    raise ValueError("Print exceeds tile " + slot)
            else:
                s, t = projection[vi, a], projection[vi, b]
            inset = PADDING + .5
            uv = ((x + inset + s*(width - inset*2)) / atlas_width,
                  (y + inset + (1.-t)*(height - inset*2)) / atlas_height)
            point = mw @ mesh.vertices[vi].co
            normal = (normal_m @ normals[li].vector).normalized()
            vertex = tuple(point) + tuple(normal) + uv
            idx.append(vertices.setdefault(vertex, len(vertices)))
        tri.append(idx)
    data = np.array(list(vertices))
    return data[:, :3], data[:, 3:6], data[:, 6:], np.array(tri)


def export(group, output):
    assets = {}
    for module, role in FAMILIES[group].items():
        for name, pieces in importlib.import_module(module).build().items():
            if name in assets or not pieces or len(set(pieces)) != len(pieces):
                raise ValueError("Duplicate or empty model " + name)
            assets[name] = (module, role, pieces)
    bpy.context.view_layer.update()
    atlas_height = SIZE if group in ("Stock", "Service") else 1024
    atlas_width = 1024 if group in {"Millwork", "Neighbourhood", "Chilled"} else SIZE
    pages, boxes = package(kit.PAINTS, atlas_height, atlas_width)
    catalogue = Catalogue(group, output)
    for name, (module, role, pieces) in assets.items():
        arrays = combine(part(ob, boxes, atlas_height, atlas_width) for ob in pieces)
        if len(arrays[3]) > 15000:
            raise ValueError("Split large stock displays for culling " + name)
        catalogue.add(name, arrays, role, module + ".py")
    catalogue.save(pages)


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("group", choices=FAMILIES)
    parser.add_argument("--out", type=Path, default=HERE / "Ready")
    args = parser.parse_args(sys.argv[sys.argv.index("--")+1:])
    export(args.group, args.out)
