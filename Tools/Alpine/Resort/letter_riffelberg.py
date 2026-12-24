"""Add the cabin name to the fixed end rail without altering any donor vertices or animations.
Run with Blender 4.3+: blender -b -t 4 -P letter_riffelberg.py -- input.glb output.glb
Uses Blender's bundled Bfont; no reference image or operator logo is embedded.
"""
import bpy
import hashlib
import json
import math
import pathlib
import struct
import sys

DONOR_SHA = "c55363507b0d052331c7bc5ce96f6601e2de1506dfbee3eaf2e061f51f1775e6"
NAME = "Riffelberg-Express"

def digest(data):
    return hashlib.sha256(data).hexdigest()

def unpack(data):
    magic, version, length, jlen, jtype = struct.unpack_from("<4sIIII", data)
    assert (magic, version, length, jtype) == (b"glTF", 2, len(data), 0x4e4f534a)
    d = json.loads(data[20:20+jlen])
    blen, btype = struct.unpack_from("<II", data, 20+jlen)
    assert btype == 0x004e4942 and 28+jlen+blen == len(data)
    return d, data[28+jlen:]

def pack(doc, binary):
    raw = json.dumps(doc, separators=(",", ":"), ensure_ascii=True).encode("utf8")
    raw += b" " * (-len(raw) % 4)
    binary += b"\0" * (-len(binary) % 4)
    return (struct.pack("<4sIIII", b"glTF", 2, 28+len(raw)+len(binary),
                        len(raw), 0x4e4f534a) + raw +
            struct.pack("<II", len(binary), 0x004e4942) + binary)

def glyphs():
    bpy.ops.wm.read_factory_settings(use_empty=True)
    bpy.ops.object.text_add()
    ob = bpy.context.object
    ob.data.body = NAME
    ob.data.resolution_u = 4
    bpy.ops.object.convert(target="MESH")
    mesh = ob.data
    mesh.calc_loop_triangles()
    pts = [(float(v.co.x), float(v.co.y)) for v in mesh.vertices]
    lo = [min(p[i] for p in pts) for i in (0, 1)]
    hi = [max(p[i] for p in pts) for i in (0, 1)]
    mid = [(a+b)/2 for a,b in zip(lo,hi)]
    # The existing fixed dark rail is only 125 mm high, with 1.898 m
    # of straight span. Keep the lettering inside it, no door attachment.
    xy = [((p[0]-mid[0])*1.55/(hi[0]-lo[0]),
           (p[1]-mid[1])*.100/(hi[1]-lo[1])+.6025) for p in pts]
    return xy, [tuple(t.vertices) for t in mesh.loop_triangles]

def apply(src, dest):
    raw = pathlib.Path(src).read_bytes()
    if digest(raw) != DONOR_SHA:
        raise ValueError("Expected the exact #97 silver donor")
    if pathlib.Path(dest).exists():
        raise FileExistsError(dest)
    doc, bin0 = unpack(raw)
    assert len(doc["buffers"]) == 1 and doc["buffers"][0]["byteLength"] == len(bin0)
    frame = next(i for i,n in enumerate(doc["nodes"]) if n["name"] == "Q_Frame")
    assert "children" not in doc["nodes"][frame] and "translation" not in doc["nodes"][frame]
    original_mesh_count = len(doc["meshes"])
    orig_nodes = len(doc["nodes"])
    xy, tris = glyphs()
    mat_id = len(doc["materials"])
    doc["materials"].append({"name":"Q_Riffelberg_Name_Yellow", "pbrMetallicRoughness":{
        "baseColorFactor":[.95,.66,.013,1], "metallicFactor":0, "roughnessFactor":.55}})
    binary = bytearray(bin0)

    def access(values, fmt, gltype, ctype, target, bounds=False):
        binary.extend(b"\0" * (-len(binary) % 4))
        off = len(binary)
        for row in values:
            binary.extend(struct.pack(fmt,*row))
        vi = len(doc["bufferViews"])
        doc["bufferViews"].append({"buffer":0,"byteOffset":off,"byteLength":len(binary)-off,"target":target})
        a = {"bufferView":vi,"componentType":ctype,"count":len(values),"type":gltype}
        if bounds:
            a["min"] = [min(v[i] for v in values) for i in range(len(values[0]))]
            a["max"] = [max(v[i] for v in values) for i in range(len(values[0]))]
        ai = len(doc["accessors"]); doc["accessors"].append(a); return ai

    children = []
    for side in (1,-1):
        # Fixed outer surface slopes inward 8 mm across the 125 mm rail.
        # A 1.8 mm offset avoids z-fighting without floating nameplates.
        pts = [(side*(1.368-.008*(v-.54)/.125+.0018),v,-side*u) for u,v in xy]
        norm = math.sqrt(1 + .064**2)
        normals = [(side/norm,.064/norm,0)]*len(pts)
        # Bfont triangles can be oppositely wound depending on tessellator.
        # Ensure front faces point outward relative to the 2D glyph plane.
        indices = []
        for a,b,c in tris:
            p,q,r=xy[a],xy[b],xy[c]
            cross=(q[0]-p[0])*(r[1]-p[1])-(q[1]-p[1])*(r[0]-p[0])
            if abs(cross)<1e-12: continue
            indices.extend((i,) for i in ((a,b,c) if cross>0 else (a,c,b)))
        pos = access(pts,"<fff","VEC3",5126,34962,True)
        normal = access(normals,"<fff","VEC3",5126,34962)
        ind = access(indices,"<I","SCALAR",5125,34963)
        name = "Q_Name_Fixed_End_" + ("PositiveX" if side==1 else "NegativeX")
        mesh_id = len(doc["meshes"])
        doc["meshes"].append({"name":name,"primitives":[{"attributes":{"POSITION":pos,"NORMAL":normal},
            "material":mat_id,"indices":ind,"mode":4}]})
        children.append(len(doc["nodes"]))
        doc["nodes"].append({"name":name,"mesh":mesh_id})
    doc["nodes"][frame]["children"]=children
    doc["buffers"][0]["byteLength"]=len(binary)
    out=pack(doc, bytes(binary))
    check, new_bin=unpack(out)
    baseline,_=unpack(raw)
    assert new_bin[:len(bin0)]==bin0 and check["animations"]==baseline["animations"]
    assert check["meshes"][:original_mesh_count]==baseline["meshes"]
    assert all(a==b for i,(a,b) in enumerate(zip(check["nodes"][:orig_nodes],baseline["nodes"])) if i!=frame)
    assert check["nodes"][frame]["children"]==children
    assert check["materials"][:len(baseline["materials"])]==baseline["materials"]
    pathlib.Path(dest).write_bytes(out)
    print("Lettering complete",digest(out),len(xy),"vertices per end",len(indices)//3,"triangles per end")

if __name__ == "__main__":
    apply(*sys.argv[sys.argv.index("--")+1:])
