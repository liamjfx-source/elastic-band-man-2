"""Make orthographic review sheets from this study's two original GLBs.

Read the flat, uncompressed meshes and translation keyframes written by
geometry.py only. Draw the visible faces in base colours. No engine, game,
Blender project, texture, photograph or external 3D library is needed.
"""
import argparse
import base64
import json
import math
from pathlib import Path
import struct
import zlib

import numpy as np

from sheets import ART, Sheet, INK, MID, Q, PALE, WHITE


def meshes(file, open_doors=False):
    """Recover metre coordinates in the same local frame as the sidecar."""
    data = file.read_bytes()
    size = struct.unpack_from("<I", data, 12)[0]
    doc = json.loads(data[20:20+size])
    start = 28 + size

    def values(index):
        acc = doc["accessors"][index]
        offset = doc["bufferViews"][acc["bufferView"]]["byteOffset"] + start
        fmt = {5126: "<f4", 5125: "<u4", 5123: "<u2"}[acc["componentType"]]
        n = acc["count"]
        if acc["type"] == "SCALAR":
            return np.frombuffer(data, fmt, n, offset)
        v = np.frombuffer(data, fmt, n*3, offset).reshape(n, 3)
        return v[:, [0, 2, 1]] * (1., -1., 1.)

    shifts = {}
    if open_doors:
        clip = next(c for c in doc["animations"] if c["name"] == "Doors_Open")
        for ch in clip["channels"]:
            keys = clip["samplers"][ch["sampler"]]["output"]
            shifts[ch["target"]["node"]] = values(keys)[-1]
    for i, node in enumerate(doc["nodes"]):
        if "mesh" not in node:
            continue
        for prim in doc["meshes"][node["mesh"]]["primitives"]:
            attr = prim["attributes"]
            xyz = values(attr["POSITION"]) + shifts.get(i, 0.)
            tri = values(prim["indices"]).reshape(-1, 3)
            normals = values(attr["NORMAL"])[tri[:, 0]]
            mat = doc["materials"][prim["material"]]["pbrMetallicRoughness"]
            colour = np.asarray(mat["baseColorFactor"][:3])
            rgb = np.where(colour < .0031308, 12.92*colour, 1.055*colour**(1/2.4)-.055)
            yield node["name"], xyz, tri, normals, rgb*255, mat["baseColorFactor"][3]


def png(pixels):
    """RGB8, no ancillary data. Embed vector lettering separately in the SVG."""
    def chunk(kind, data):
        body = kind + data
        return struct.pack(">I", len(data)) + body + struct.pack(">I", zlib.crc32(body))
    h, w = pixels.shape[:2]
    header = struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0)
    rows = b"".join(b"\0"+row.tobytes() for row in pixels)
    blob = (b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", header) +
            chunk(b"IDAT", zlib.compress(rows)) + chunk(b"IEND", b""))
    return base64.b64encode(blob).decode("ascii")


def fill(depth, colour, triangle, rgb):
    """Use depth per point so tall ribs and panels can cross in the drawing."""
    (a, b, c), (d, e, f), (g, h, i) = triangle
    det = (d-a)*(h-b)-(e-b)*(g-a)
    if abs(det) < .01:
        return
    x0, x1 = math.ceil(min(a, d, g)), math.floor(max(a, d, g))+1
    y0, y1 = math.ceil(min(b, e, h)), math.floor(max(b, e, h))+1
    if x0 >= x1 or y0 >= y1:
        return
    x = np.arange(x0, x1) - a
    y = np.arange(y0, y1)[:, None] - b
    v = (x*(h-b)-y*(g-a))/det
    w = (y*(d-a)-x*(e-b))/det
    z = c + v*(f-c) + w*(i-c)
    sub = depth[y0:y1, x0:x1]
    visible = (v >= -1e-7) & (w >= -1e-7) & (v+w <= 1.0000001) & (z > sub)
    sub[visible] = z[visible]
    colour[y0:y1, x0:x1][visible] = rgb


def plate(sheet, source, box, bearing, tilt, omit=()):
    """Parallel projection. The nearest pane is drawn over opaque surfaces."""
    x, y, width, height = box
    w, h = 2*width, 2*height
    a, t = map(math.radians, (bearing, tilt))
    side = np.array([math.cos(a), math.sin(a), 0])
    sight = np.array([math.cos(t)*math.sin(a), -math.cos(t)*math.cos(a), math.sin(t)])
    basis = np.stack((side, np.cross(side, sight), sight), axis=1)
    groups = [(v@basis, ix, n, rgb, opacity) for name, v, ix, n, rgb, opacity in source if name not in omit]
    points = np.concatenate([g[0] for g in groups])[:, :2]
    lo, hi = points.min(axis=0), points.max(axis=0)
    scale = min((w-8, h-8)/(hi-lo))
    offset = np.array([w-1, h-1])*.5-(lo+hi)*.5*scale
    back = [np.full((h, w), -np.inf, dtype=np.float32) for _ in range(2)]
    colours = [np.full((h, w, 3), 255, dtype=np.uint8) for _ in range(2)]
    for coords, indices, normals, base, opacity in groups:
        glass = int(opacity < 1)
        coords[:, :2] = coords[:, :2]*scale + offset
        # Emphasise adjacent planes without baking shading into the game asset.
        facing = normals @ sight
        tone = .84 + .22*(normals @ np.array([-.46, -.45, .76])) + .04*facing
        shades = np.clip(tone[:, None]*base[None, :], 0, 255).astype(np.uint8)
        for j in np.flatnonzero(facing > 1e-7):
            fill(back[glass], colours[glass], coords[indices[j]], shades[j])
    shown = back[1] > back[0]
    colours[0][shown] = .64*colours[0][shown] + .36*colours[1][shown]
    pixels = colours[0].reshape(height, 2, width, 2, 3).mean(axis=(1, 3)).astype(np.uint8)
    sheet.parts.append(f'<image x="{x}" y="{y}" width="{width}" height="{height}" '
                       f'xmlns:xlink="http://www.w3.org/1999/xlink" xlink:href="data:image/png;base64,{png(pixels)}"/>')


def cabin(destination):
    model = ART/"Models/RiffelbergQ.glb"
    closed = list(meshes(model))
    opened = list(meshes(model, open_doors=True))
    d = Sheet("Riffelberg Express cabin",
              "Proposed game model in three orthographic views, including the last frame of the opening doors.")
    d.heading("03", "Riffelberg Express", "Eight-seat cabin   /   proposed game model")
    d.box(49, 153, 804, 1052, WHITE, 26)
    d.box(880, 153, 669, 510, WHITE, 26)
    d.box(880, 689, 669, 516, WHITE, 26)
    d.words(84, 206, "01    /    ON THE LINE", 20, INK, 700, spacing=1)
    d.words(817, 206, "DOORS CLOSED", 17, MID, 600, "end", 1)
    plate(d, closed, (77, 244, 748, 806), 33, 14)
    d.line([(84, 1083), (817, 1083)], PALE)
    for j, (value, tag) in enumerate((("8", "Passenger seats"), ("4", "Ski baskets"), ("3.81 m", "Grip above floor"))):
        u = 204+246*j
        d.words(u, 1133, value, 31, INK, 700, "middle")
        d.words(u, 1170, tag, 19, MID, 500, "middle")
    d.words(916, 206, "02    /    BOARDING SIDE", 20, INK, 700, spacing=1)
    d.words(1514, 206, "DOORS OPEN", 17, Q, 600, "end", 1)
    plate(d, opened, (916, 235, 598, 327), -10, 3, {"Q_Carrier"})
    d.words(1215, 604, "The doors move out, then slide apart in 1.6 seconds.", 20, INK, 600, "middle")
    d.words(1215, 633, "1.12 m opening   •   Suspension hidden in this view", 18, MID, 500, "middle")
    d.words(916, 742, "03    /    SEATING", 20, INK, 700, spacing=1)
    d.words(1514, 742, "CUTAWAY", 17, MID, 600, "end", 1)
    plate(d, opened, (914, 768, 600, 332), 27, 42,
          {"Q_Roof", "Q_Carrier", "Q_PanoramicGlass", "Q_Door_L", "Q_Door_R", "Q_Frame"})
    d.words(1215, 1143, "Two facing rows leave the middle clear for boarding.", 20, INK, 600, "middle")
    d.words(1215, 1174, "Floor, threshold and both seat banks shown in isolation", 18, MID, 500, "middle")
    d.save(destination/"Cabin.svg",
           "Original game geometry by Elastic Band Man V2   /   RiffelbergQ.glb   •   4,794 triangles   •   Eight places per Zermatt Bergbahnen AG",
           "Technical drawings from the model. Livery and dimensions are proposals. The cabin has yet to be installed in Unreal.")


def shop(destination):
    model = ART/"Models/StationHire.glb"
    meta = json.loads(model.with_suffix(".json").read_bytes())
    source = list(meshes(model))
    d = Sheet("Station hire shop model",
              "Illustrative exterior and exposed ground floor inside the survey geometry of group 111194.")
    d.heading("04", "Station ski hire", "Proposed building study   /   group 111194")
    d.box(49, 153, 670, 1052, WHITE, 26)
    d.box(745, 153, 804, 1052, WHITE, 26)
    d.words(83, 206, "01    /    FROM THE STREET", 20, INK, 700, spacing=1)
    d.words(779, 206, "02    /    INSIDE THE SHOP", 20, INK, 700, spacing=1)
    plate(d, source, (76, 261, 615, 705), -28, 15)
    plate(d, source, (772, 251, 750, 722), 19, 56, set(meta["hide_for_plan"]))
    for x, end in ((83, 685), (779, 1515)):
        d.line([(x, 1008), (end, 1008)], PALE)
    d.words(83, 1060, "The roof and upper shell follow the survey.", 23, INK, 600)
    d.words(83, 1101, "Shutters, balconies and display windows are original", 20, MID)
    d.words(83, 1131, "designs. The proposal leaves an open entrance", 20, MID)
    d.words(83, 1161, "between the front windows.", 20, MID)
    d.words(779, 1060, "Only the ground floor is fitted out.", 23, INK, 600)
    d.words(779, 1101, "The front ski displays face the street. A central aisle leads past", 20, MID)
    d.words(779, 1131, "the fitting benches to the hire and return desks. The roof, upper", 20, MID)
    d.words(779, 1161, "storeys and ceiling are hidden for this drawing.", 20, MID)
    d.save(destination/"ShopDrawing.svg",
           "Federal Office of Topography swisstopo   /   swissBUILDINGS3D 3.0 Beta   /   tile 1348-11   /   2020 edition   •   Game fit-out by Elastic Band Man V2",
           "The building was surveyed in 2012. Its use, interior, entrance and finishes are proposals for the game.")


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("output", type=Path)
    args = parser.parse_args()
    args.output.mkdir(exist_ok=True, parents=True)
    cabin(args.output)
    shop(args.output)
