"""Use -B -S. No editor or third-party Python packages. No game assets.

When both private arguments are supplied, also read the real narration and
cache in a scratch directory. Only the mechanics of storing file receipts
use a synthetic text input. No fake rig, native asset, or original game
project is copied or loaded. That case cannot certify the donor or UE.
"""
import argparse
import ast
import contextlib
import io
import sys
import tempfile
from pathlib import Path
from unittest.mock import patch

ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/"Tools"))
import contract
import attest
import stage
import prepare
import pin


def test(ok,label):
    if not ok:
        raise RuntimeError(label)


def refuse(call,label):
    try:
        call()
    except (ValueError, FileNotFoundError, FileExistsError):
        return
    raise AssertionError("Accepted "+label)


def public():
    for path in ROOT.glob("Tools/*.py"):
        ast.parse(path.read_text(encoding="utf8"),str(path))
    test((ROOT/pin.TARGET).read_bytes()==pin.table().encode("utf8"),"public manifest stale")
    code=stage.public_inputs(ROOT)
    test(len(stage.borrowed(ROOT.parents[1]))==2 and len(stage.INTAKE["library"])==4,"source contract")
    hero=contract.character()
    acl=list(stage.NATIVE["acl"])
    packages=contract.products()
    test(len(set(packages)|set(hero))==156 and len(acl)==2 and
         len(set(acl))==2 and len(prepare.expected_media())==98,"package cardinality")
    test([contract.package_for(contract.file_for(p)) for p in packages]==list(packages),"canonical path")
    # Exercise only the validator against synthetic edges. Real edges must
    # be obtained cold on the private UE host, never inferred from this set.
    edges={k:[] for k in sorted({*hero,*packages})}
    mesh=stage.NATIVE["rig"]["mesh"]
    other=next(k for k in packages if k.endswith("M_Glass"))
    edges[mesh]=acl+["/Script/Engine","/Engine/Default"]
    edges[contract.GAME+"/Surfaces/M_TV"]=[contract.FEED]
    test(contract.validate_edges(edges)==2,"expected closure")
    # Schema consistency only. Exercise a deliberately synthetic dictionary
    # in memory without producing author, cold or gameplay receipts.
    recipe=contract.read(ROOT/"Assets/Broadcast.v1.json")
    spec=stage.NATIVE["rig"]
    bones=["root","pelvis","spine_01","spine_02","spine_03","neck_01","head"]
    bones.extend(a+"_"+side for a in ("clavicle","upperarm","lowerarm","hand","thigh","calf","foot")
                 for side in ("l","r"))
    bones.extend(f"{finger}_0{n}_r" for n in range(1,4) for finger in ("index","middle","ring","thumb"))
    bones+=[f"schema{x}" for x in range(spec["bones"]-len(bones))]
    clips={k.rsplit("/",1)[1]:1 for k,v in hero.items() if v=="AnimSequence"}
    rig=dict(bones=bones,morphs=spec["morphs"],material=spec["palette"],poses=clips)
    source=dict(engine="5.9.schema-test",level=contract.MAP,packages={k:None for k in packages})
    sequence=dict(fps=100,end=4500,channels=7,key_count=7*len(recipe["camera"]),director=contract.MAP+".schema")
    fixture=dict(engine=source["engine"],packages=source["packages"],edges=edges,character=rig,
                 compression={k:[1,v] for k,v in stage.NATIVE["acl"].items()},sequence=sequence,
                 media=dict(sounds=45,textures=54,styles=23))
    test(attest.report(source,fixture)["references"]==156,"report schema")
    for variant in (dict(engine="5.8"),dict(compression={}),dict(packages={}),
                    dict(edges={**edges,mesh:[*acl,other]}),dict(character={**rig,"poses":{}}),
                    dict(character={**rig,"bones":bones[1:]}),dict(character={**rig,"material":"other"}),
                    dict(sequence={**sequence,"key_count":1}),dict(sequence={**sequence,"director":other}),
                    dict(media={})):
        refuse(lambda:attest.report(source,{**fixture,**variant}),"inconsistent report "+next(iter(variant)))
    check=lambda e: lambda: contract.validate_edges(e)
    for target,link in [(mesh,other),(mesh,"/Game/LocalTown/Sky"),(other,"/Game/Unlisted"),
                       (other,"/Game/Characters/ClassicCoil/SK_Coil"),(other,acl[1]),
                       (contract.MAP,other),(mesh,"/OtherPlugin/Private"),(other,"/EngineFake/T")]:
        refuse(check({**edges,target:[*edges[target],link]}),f"pin {target} -> {link}")
    refuse(check({k:v for k,v in edges.items() if k!=other}),"incomplete census")
    refuse(check({**edges,mesh:acl[:1]}),"incomplete compression set")
    with tempfile.TemporaryDirectory(prefix="bte-test-") as temp:
        root=Path(temp)
        file=root/"text"
        file.write_text("fixture",encoding="utf8")
        stage.check(root,{"text":stage.receipt(file)})
        refuse(lambda: stage.check(root,{"../text":stage.receipt(file)}),"escaped path")
        refuse(lambda: stage.check(root,{"text":[7,"0"*64]}),"changed bytes")
        item=root/"Isolated.uproject"
        item.write_text("fixture",encoding="utf8")
        refuse(lambda: stage.neutral(root),"working project as staging target")
        link=root/"alias"
        try:
            link.symlink_to(file)
        except OSError:
            pass
        else:
            refuse(lambda: stage.clean(link),"link instead of export")
    print(f"Source checks {len(code)} recipient inputs, 2 pinned headers, {len(packages)} planned assets, "
          f"{len(hero)} donor entries, 10 negative closure cases and 10 report inconsistencies. No UE load.")


def scratch(library,archive):
    test(stage.receipt(archive)==stage.NATIVE["media"],"private cache pin")
    lines=stage.timed_script(library)
    test(len(lines.splitlines())==18,"news timing")
    with tempfile.TemporaryDirectory(prefix="bte-scratch-") as part:
        root=Path(part)
        donor=root/"text-fixture"
        out=root/"transient"
        refuse(lambda: stage.stage(library,donor,out),"missing donor")
        test(not out.exists(),"created a directory on failed donor preflight")
        key="Content/IntakeTestOnly.txt"
        src=donor/key
        src.parent.mkdir(parents=True)
        src.write_text("not an engine package",encoding="ascii")
        testset={key:stage.receipt(src)}
        refuse(lambda: stage.stage(library,donor,out),"incorrect donor")
        test(not out.exists(),"made recipient before checking donor")
        with patch.dict(stage.INTAKE,{"private_hero":testset}),patch.object(contract,"HERO",testset),\
             patch.object(prepare,"ROOT",out),patch.object(prepare,"RAW",out/"PrivateIntake"),\
             patch.object(prepare,"DATA",out/"Content/BornToEscape/Data"):
            with contextlib.redirect_stdout(io.StringIO()):
                stage.stage(library,donor,out)
                refuse(lambda: stage.stage(library,donor,out),"overwriting staging directory")
                test(prepare.DATA.joinpath("Reporter.tsv").read_text(encoding="utf8")==lines,"timing changed")
                prepare.prepare(archive=archive)
            contract.confirm_inputs(out)
            refuse(lambda: prepare.prepare(archive=archive),"second prepare")
            tape=prepare.DATA/"Tape.tsv"
            original=tape.read_bytes()
            tape.write_bytes(original.replace(b"three lights",b"other lights"))
            refuse(lambda: contract.confirm_inputs(out),"changed caption")
            tape.write_bytes(original)
            contract.confirm_inputs(out)
            test(stage.receipt(src)==testset[key],"scratch input was written")
            (out/"Content"/"Extra.txt").write_text("unexpected",encoding="ascii")
            refuse(lambda: contract.confirm_inputs(out),"additional content")
    print("Private inputs and standard-library media path verified including 18 cues, "
          "three speech envelopes, three captions and 98 cache entries. Text-only copy fixture. No donor, Unreal or gameplay result.")


if __name__=="__main__":
    p=argparse.ArgumentParser()
    p.add_argument("--library",type=stage.clean)
    p.add_argument("--archive",type=stage.clean)
    args=p.parse_args()
    if bool(args.library)!=bool(args.archive):
        p.error("Use both --library and --archive or neither")
    public()
    if args.library:
        scratch(args.library,args.archive)
