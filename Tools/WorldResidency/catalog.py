"""Reproduce #213's native ABI and the additional slots of one cold child."""
from __future__ import annotations

import hashlib
import math
from pathlib import Path

from basis import (Context, MIB, POLICY, asset, code, digest, header, item_tag,
                   object_path, require, verify_file)
from freeze import text
from stage import ROOTS, complete, measured, packed
from selection import request


def trace_inputs(ctx,plan):
    complete(ctx,"survey")
    for row in ctx.items.values():
        verify_file(ctx.parent/"geometry"/row["proxy"]["file"],row["proxy"]["sha256"])
    proposal=request(ctx,plan["proposal"])
    for source in measured(ctx,proposal):
        for shape in (source["far"],source["medium"]):
            if shape:
                verify_file(ctx.out/"shapes"/shape["file"],shape["sha"])
    packed(ctx,plan)
    for key in ("clone","assemble","audit"):
        complete(ctx,key)
        ctx.receipt(key)
    rec = ctx.receipt("audit")
    graph = ctx.receipt("graph")
    require(rec["hard_pins"]==graph["hard_pins"]==0 and rec["parked"]==112 and
            rec["registry"]=="fresh-process-hard-package-closure" and
            rec["graph"]==digest(ctx.path("graph")) and rec["assembly"]==digest(ctx.path("assemble")) and
            rec["clone"]==digest(ctx.path("clone")) and rec["sha256"]==ctx.receipt("assemble")["sha256"] and
            rec["protected"]==code(ctx.take("survey")["protected"]) and
            rec["census"]==code(ctx.take("survey")["census"]) and all(graph["gates"].values()),"Invalid audit")
    require(set(rec["assets"])=={ctx.material}|{r[s] for r in plan["items"] for s in ("high","low")} and
            set(rec["packages"])=={r["package"] for r in plan["cells"]},"Staged files changed")
    lengths = {}
    for key,sha in {ctx.map:rec["sha256"],**rec["packages"]}.items():
        path = asset(ctx.content,key,True)
        verify_file(path,sha)
        lengths[key] = path.stat().st_size
    for key,sha in {**plan["source_assets"],**rec["assets"]}.items():
        verify_file(asset(ctx.content,key),sha)
    verify_file(ctx.out/"pristine_child.umap",ctx.receipt("clone")["sha256"])
    return rec,lengths


def packed_header(ctx,plan):
    table = {r["uid"]:r for r in plan["items"]}
    inherited = plan["inherited"]
    require(plan["cells"][:inherited]==ctx.base["cells"] and inherited==len(ctx.base["cells"]),
            "Parent cell order changed")
    packed = []
    owners = []
    declared = {}
    for group_id,(path,indices) in enumerate(sorted(plan["shared"].items())):
        require(len(indices)>1 and sorted(set(indices))==indices and indices[0]>=inherited and
                indices[-1]<len(plan["cells"]),"Invalid shared ownership")
        declared[path]=(group_id,len(owners),len(indices))
        owners.extend(indices)
    watched=[]
    for key,indices in sorted(ctx.receipt("graph")["monitored_objects"].items()):
        require(key.startswith("/Game/") and key.count(".")==1 and
                not any(ch in key for ch in ('"','\\','\n','\r','\x00')) and indices and
                indices==sorted(set(indices)) and 0<=indices[0]<=indices[-1]<len(plan["cells"]),
                "Malformed asset registry export")
        watched.append('    {TEXT("'+key+'"), '+str(len(owners))+', '+str(len(indices))+'},')
        owners.extend(indices)
    for i,cell in enumerate(plan["cells"]):
        for j,uid in enumerate(cell["items"]):
            row = table[uid]
            window = row["region"]=="alpine"
            original = text(object_path(row["source"])) if window else 'TEXT("")'
            pose = row["rotation"]+row["scale"]
            require((i<inherited)==(uid in ctx.items) and row["lead"]==(j==0) and
                    (not window or len(cell["items"])==1) and len(pose)==6 and
                    all(math.isfinite(x) for x in pose) and min(row["scale"])>0, "Invalid packed slot")
            shared = declared.get(row["high"],(-1,0,0))
            fields = [original,str(row["lead"]).lower(),str(window).lower(),*map(str,pose),*map(str,shared)]
            packed.append("    {" + ", ".join(fields) + "},")
    fingerprint = text("EBM_DS_PLAN_"+ctx.req["parent_plan"])
    lines = ["namespace EBMDS::Packed","{",
             "struct FSlot { const TCHAR* Source; bool Lead, Window; double Pitch,Yaw,Roll,X,Y,Z; int32 Shared,First,Users; };",
             "static constexpr int32 SharedCount = " + str(len(declared)) + ";",
             "static constexpr int32 Owners[] = {"+",".join(map(str,owners or [-1]))+"};",
             "static constexpr TCHAR ParentTag[] = " + fingerprint + ";",
             "static constexpr int32 Inherited = " + str(inherited) + ";",
             "static constexpr int32 FineLimit = " + str(ctx.budget["forest_rows"]) + ";",
             "static constexpr int64 CanopyReserve = " + str(ctx.budget["forest_mib"]*MIB) + "LL;",
             "struct FWatch { const TCHAR* Path; int32 First,Users; };",
             "static constexpr int32 WatchCount = "+str(len(watched))+";",
             "static constexpr FWatch Watch[] = {",*watched,'    {TEXT(""),0,0}',"};",
             "static constexpr FSlot Slots[] = {",*packed,"};",
             "static_assert(UE_ARRAY_COUNT(Slots)==UE_ARRAY_COUNT(Catalog::Items));","}",""]
    return "\n".join(lines)


def payload(ctx):
    ctx.donor()
    plan = ctx.plan()
    rec,lengths = trace_inputs(ctx,plan)
    seal, cpp = header(plan,rec,lengths)
    cpp += packed_header(ctx,plan)
    maps = [ctx.map]+[c["package"] for c in plan["cells"]]
    required = set(maps)|set(rec["assets"])|{t["mesh"] for t in ctx.req["table"] if not t["window"]}
    # The 122 original, runtime-only solid/terrain paths are not visible to
    # the host registry. Require their original cook rules as well.
    tiles = {t["mesh"]:digest(asset(ctx.content,t["mesh"])) for t in ctx.req["table"]}
    require(tiles==ctx.req["tiles"],"Native terrain or visual path changed")
    physical=[t["mesh"] for t in ctx.req["table"] if not t["window"]]
    labels={}
    if ctx.req["labels"]:
        for first in range(0,len(physical),ROOTS):
            key="labels/%05d"%first
            complete(ctx,key)
            label=ctx.receipt(key)
            path=label["package"]
            require(path.startswith(ctx.root+"/Cook/PAL_"+ctx.rev+"_Native_") and path not in labels and
                    label["paths"]==physical[first:first+ROOTS],"Wrong cook label root")
            verify_file(asset(ctx.content,path),label["sha"])
            labels[path]=label["sha"]
    excluded = set(labels)|{ctx.base["source"],ctx.base["map"]}|{r["mesh"] for r in ctx.base["retired"]} | {
                r["low"] for r in ctx.items.values()}
    if ctx.tier=="Phone":
        excluded.update(r["source"] for r in ctx.items.values())
        excluded.update(plan["source_assets"])
    require(not required.intersection(excluded), "Conflicting cook list")
    files = {"DistrictStreamCatalog.inl":cpp, "runtime_roots.txt":"\n".join(physical)+"\n", "maps.txt":"\n".join(maps)+"\n",
             "required.txt":"\n".join(sorted(required))+"\n",
             "excluded.txt":"\n".join(sorted(excluded))+"\n"}
    outputs = {name:content.encode("utf-8") for name,content in files.items()}
    info = dict(schema=1,seal=seal, map=ctx.map, tier=ctx.tier, parent=ctx.req["parent_freeze"],
                audit=digest(ctx.path("audit")), plan=digest(ctx.path("plan")), tiles=tiles, labels=labels,
                files={name:hashlib.sha256(b).hexdigest() for name,b in outputs.items()})
    return info,outputs


def seal_stage(folder,review):
    ctx = Context(folder,full=True)
    verify_file(ctx.path("audit"),review)
    info,files = payload(ctx)
    for name,data in files.items():
        with (ctx.out/name).open("xb") as stream:
            stream.write(data)
    ctx.put("sealed",**info)
    print("WR_SEALED",ctx.map,info["seal"],digest(ctx.path("sealed")))


def validated(folder,fitted=False):
    ctx = Context(folder,full=True,fitted=fitted)
    info,files = payload(ctx)
    require(ctx.take("sealed")==dict(request=ctx.token,**info),"Catalog changed")
    for name,sha in info["files"].items():
        verify_file(ctx.out/name,sha)
    return ctx,info


if __name__=="__main__":
    import argparse
    p = argparse.ArgumentParser()
    p.add_argument("stage",type=Path)
    p.add_argument("--audit",required=True)
    args = p.parse_args()
    seal_stage(args.stage,args.audit)
