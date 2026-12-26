"""Private opt-in settings and comparison against an actual exported package list."""
from __future__ import annotations
import argparse
from pathlib import Path
import re

from basis import digest, private, read, require, verify_file, write
from overlay import verified


def names(file):
    keys=file.read_text(encoding="utf-8-sig").splitlines()
    require(keys and all(re.fullmatch(r"/[A-Za-z0-9_]+/[^.:\r\n]+",key) for key in keys),
            "Expected one actual long package name per line without extension")
    return set(keys)


def generate(ctx,stamp,platform,base,folder):
    require(re.fullmatch(r"[a-zA-Z0-9_.-]+",base) and not base.startswith(("EBM_Q","EBM_DS_")),
            "Supply the actual native device profile name")
    profile="EBM_"+ctx.rev+"_"+platform
    plan=ctx.plan()
    budget=plan["policy"]
    values=["r.TextureStreaming=1","r.Streaming.LimitPoolSizeToVRAM=1",
            "r.Streaming.FullyLoadUsedTextures=0","r.Streaming.UsePerTextureBias=1",
            "r.Streaming.PoolSize="+str(budget["texture_pool_mib"]),
            "r.Streaming.MaxTempMemoryAllowed="+str(budget["texture_temp_mib"])]
    if ctx.tier=="Phone":
        values+=["r.Streaming.MipBias=1","r.MaxAnisotropy=2","r.MotionBlurQuality=0",
                 "r.DepthOfFieldQuality=0","r.SSR.Quality=0"]
    maps=[ctx.map]+[c["package"] for c in plan["cells"]]
    require(set(maps)==names(ctx.out/"maps.txt"),"Cook list changed")
    ini=["[DeviceProfiles]","+DeviceProfileNameAndTypes="+profile+","+platform,"",
         "["+profile+" DeviceProfile]","DeviceType="+platform,"BaseProfileName="+base,
         *("+CVars="+value for value in values)]
    packaging=["[/Script/UnrealEd.ProjectPackagingSettings]","bCookAll=False",
               *('+MapsToCook=(FilePath="'+p+'")' for p in maps)]
    folder.mkdir(exist_ok=False)
    issued={}
    for key,body in (("DefaultDeviceProfiles.fragment.ini",ini),("DefaultGame.fragment.ini",packaging)):
        with (folder/key).open("xb") as out:
            out.write(("\n".join(body)+"\n").encode("utf-8"))
        issued[key]=digest(folder/key)
    write(folder/"receipt.json",dict(seal=stamp["seal"],files=issued,profile=profile,base=base,
          platform=platform,values=values,labels=stamp["labels"],maps=len(maps)))
    print("WR_COOK_INPUTS",profile,len(maps),"private editor labels",len(stamp["labels"]))


def compare(ctx,stamp,platform,inventory,folder):
    receipt=read(folder/"receipt.json")
    require(receipt["seal"]==stamp["seal"] and receipt["platform"]==platform,"Wrong cook")
    for key,sha in receipt["files"].items():
        verify_file(folder/key,sha)
    required=names(ctx.out/"required.txt")
    inventory=private(inventory)
    actual=names(inventory)
    missing=required-actual
    excluded=actual & names(ctx.out/"excluded.txt")
    alternate={p for p in actual if
               (p.startswith(("/Game/DistrictStream/","/Game/WorldResidency/")) and p not in required) or
               (p.startswith(ctx.map[:-3]) and p!=ctx.map)}
    ok=not (missing or excluded or alternate)
    doc=dict(seal=stamp["seal"],platform=platform,inventory=digest(inventory),required=len(required),
             missing=sorted(missing),excluded=sorted(excluded),other=sorted(alternate),packages_match=ok)
    path=folder/("comparison_"+doc["inventory"]+".json")
    write(path,doc)
    require(ok,"Unexpected or missing cook content. Review "+str(path))
    print("WR_PACKAGES_ONLY",platform,doc["inventory"])


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("stage",type=Path)
    cli.add_argument("platform",choices=["Windows","Android","IOS"])
    mode=cli.add_mutually_exclusive_group(required=True)
    mode.add_argument("--profile")
    mode.add_argument("--inventory",type=Path)
    args=cli.parse_args()
    ctx,stamp=verified(args.stage)
    require(args.platform=="Windows" or ctx.tier=="Phone","Use a separately sealed phone build")
    folder=ctx.out/("cook_"+args.platform)
    if args.profile:
        generate(ctx,stamp,args.platform,args.profile,folder)
    else:
        compare(ctx,stamp,args.platform,args.inventory,folder)
