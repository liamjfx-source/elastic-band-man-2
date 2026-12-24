"""Riffelberg Express material-only livery correction, after original #85.

Keep the author's exact GLB geometry, seats, rig, animations and binary.
Original operator photo reference (no photo embedded):
https://www.gornergrat.ch/en/products/gornergrat-rundfahrt
https://www.skiresort.info/ski-resort/zermatt-breuil-cervinia-valtournenche-matterhorn/ski-lifts/l92970/
"""
import argparse
import copy
import hashlib
import json
from pathlib import Path
import struct

ORIGINAL_SHA = "4bfe00859e5ce01d8192afb094eef31d7eed4eab4421e24acd71123238c93a9a"
BODY = ("Q_Frame", "Q_Roof", "Q_Door_L", "Q_Door_R")
SILVER = {"name":"Riffelberg_Silver",
          "pbrMetallicRoughness":{"baseColorFactor":[0.51,0.535,0.56,1],
                                    "metallicFactor":0.76,"roughnessFactor":0.32}}
BAND = {"name":"Riffelberg_Silver_Trim",
        "pbrMetallicRoughness":{"baseColorFactor":[0.64,0.66,0.68,1],
                                  "metallicFactor":0.65,"roughnessFactor":0.34}}


def digest(raw):
    return hashlib.sha256(raw).hexdigest()


def read_glb(raw):
    magic, ver, size = struct.unpack_from("<4sII",raw)
    if magic!=b"glTF" or ver!=2 or size!=len(raw):
        raise ValueError("bad GLB header")
    count, kind = struct.unpack_from("<I4s",raw,12)
    if kind!=b"JSON" or count%4:
        raise ValueError("bad GLB JSON chunk")
    end=20+count
    bsize,bkind=struct.unpack_from("<I4s",raw,end)
    if bkind!=b"BIN\0" or end+8+bsize!=len(raw):
        raise ValueError("unexpected GLB chunks")
    return json.loads(raw[20:end]),raw[end:]


def recolour(original):
    if digest(original)!=ORIGINAL_SHA:
        raise ValueError("not original #85 cabin GLB")
    d,binary=read_glb(original)
    before=copy.deepcopy(d)
    byname={m["name"]:i for i,m in enumerate(d["materials"])}
    silver=len(d["materials"])
    d["materials"].extend([SILVER,BAND])
    overrides=[]
    for mesh in d["meshes"]:
        if mesh["name"] not in BODY:
            continue
        for prim in mesh["primitives"]:
            old=prim["material"]
            new=silver if old==byname["poppy"] else silver+1 if old==byname["snow"] else old
            if new!=old:
                prim["material"]=new
                overrides.append((mesh["name"],old,new))
    if len(overrides)!=7 or {x[0] for x in overrides}!=set(BODY):
        raise ValueError("unexpected exterior material layout")
    # Every other JSON field must be byte-for-byte equivalent as parsed.
    restored=copy.deepcopy(d)
    restored["materials"]=before["materials"]
    for mesh, prior in zip(restored["meshes"],before["meshes"]):
        for p,q in zip(mesh["primitives"],prior["primitives"]):
            p["material"]=q["material"]
    if restored!=before:
        raise ValueError("non-material source mutation")
    js=json.dumps(d,separators=(",",":"),ensure_ascii=False).encode()
    js+=b" "*((-len(js))%4)
    raw=struct.pack("<4sII",b"glTF",2,20+len(js)+len(binary))+struct.pack("<I4s",len(js),b"JSON")+js+binary
    after,newbin=read_glb(raw)
    assert newbin==binary and after["animations"]==before["animations"]
    return raw,overrides


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("original",type=Path)
    p.add_argument("output",type=Path)
    args=p.parse_args()
    raw,overrides=recolour(args.original.read_bytes())
    with args.output.open("xb") as out:
        out.write(raw)
    print("Corrected SHA256:",digest(raw),"material overrides:",overrides)


if __name__=="__main__":
    main()
