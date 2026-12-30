"""Read a cold isolated UE recipient against the *original* source packet.

No editor, process, log or save access. Never use a recipient's Python code.
A pair of self-reported JSON files alone is insufficient. Compare the approved
sources, donor, media inputs and actual output files as well. A match records
consistency with the receipts only. It cannot prove rendering or gameplay.
"""
import argparse
import json
import math
from pathlib import Path
import contract as rules
import stage

need=stage.require


def report(author,cold):
    engine=author["engine"]
    need(engine.startswith("5.9.") and cold["engine"]==engine,"Engine mismatch")
    need(author["level"]==rules.MAP and set(author["packages"])==set(rules.products()) and
         cold["packages"]==author["packages"],"Map or package mismatch")
    acl=rules.NATIVE["acl"]
    pins=cold["compression"]
    need(set(acl)==set(pins) and all(pins[k][0]>0 and pins[k][1]==v for k,v in acl.items()),
         "ACL package mismatch")
    edges=cold["edges"]
    need(all(isinstance(refs,list) and len(set(refs))==len(refs) for refs in edges.values()),
         "Malformed or repeated dependency")
    rules.validate_edges(edges)
    spec=rules.NATIVE["rig"]
    rig=cold["character"]
    bones=rig["bones"]
    skeleton={"root","pelvis","spine_01","spine_02","spine_03","neck_01","head"}
    skeleton.update(name+"_"+side for side in ("l","r")
                    for name in ("clavicle","upperarm","lowerarm","hand","thigh","calf","foot"))
    skeleton.update(f"{finger}_0{n}_r" for finger in ("index","middle","ring","thumb") for n in range(1,4))
    need(len(bones)==len(set(bones))==spec["bones"] and bones[0]=="root" and
         skeleton<=set(bones) and sorted(rig["morphs"])==sorted(spec["morphs"]) and
         rig["material"]==spec["palette"],"Hero identity mismatch")
    clips={k.rsplit("/",1)[1] for k,v in rules.character().items() if v=="AnimSequence"}
    need(len(clips)==spec["clips"] and set(rig["poses"])==clips and
         all(math.isfinite(v) and v>0 for v in rig["poses"].values()),"Wrong clip table")
    need(cold["media"]==dict(sounds=45,textures=54,styles=23),"Missing finishes or sound")
    recipe=rules.read(stage.ROOT/"Assets/Broadcast.v1.json")
    reel=cold["sequence"]
    need(reel["director"].startswith(rules.MAP+".") and reel["fps"]==recipe["fps"] and
         reel["end"]==recipe["end"] and reel["channels"]==7 and
         reel["key_count"]==len(recipe["camera"])*7,"Wrong sequence or director")
    return dict(engine=engine,level=rules.MAP,chapter=len(author["packages"]),
                references=len(edges),acl=len(pins),clips=len(clips),bones=len(bones),
                media=cold["media"],camera_keys=reel["key_count"])


def compare(root):
    need(not root.is_relative_to(stage.ROOT.parents[1]) and root.is_dir(),
         "Point to a separate recipient, outside this source packet")
    need(stage.public_inputs(stage.ROOT)==stage.public_inputs(root),
         "Different recipient source. Compare with the pinned packet.")
    count=rules.confirm_inputs(root,authored=True)
    raw=root/"PrivateIntake"
    author=rules.read(raw/"author.json")
    cold=rules.read(raw/"cold.json")
    need(cold["authored"]==stage.receipt(raw/"author.json"),"Cold receipt binds a different author pass")
    result=report(author,cold)
    for package,pin in author["packages"].items():
        need(pin[0]>0 and stage.receipt(root/rules.file_for(package))==pin,"Changed package "+package)
    result.update(sealed=count,receipts={k:stage.receipt(raw/(k+".json")) for k in
                                         ("stage","ready","author","cold")})
    result["scope"]="File and report consistency only. Native visuals, controls and saves still require inspection."
    print(json.dumps(result,indent=2))


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("--recipient",required=True,type=stage.clean)
    try:
        compare(p.parse_args().recipient)
    except (KeyError,ValueError,TypeError,AttributeError,IndexError,OSError) as error:
        raise SystemExit(f"INCOMPLETE — {error}") from error
