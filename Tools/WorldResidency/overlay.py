"""Private, deterministic, reversible native fit. No action starts Unreal."""
from __future__ import annotations

import argparse
import difflib
import hashlib
from pathlib import Path

from basis import (HERE, MODULE, POLICY, Context, code, digest, module_inventory, private,
                   read, require, verify_file)
from catalog import validated
from hooks import API, CAT, RUN, edits

INCLUDES = ("WindowOwners.inl","LocalCanopy.inl","ResidencyWatch.inl")


def output(ctx,stamp):
    before = ctx.req["files"]
    targets = edits(ctx)
    lines,compiled,notes = [],{},{}
    for key,u in sorted(targets.items()):
        compiled[key]=u.render()
        notes[key]=u.summary
        lines.extend(difflib.unified_diff(u.src.splitlines(True),u.dst.splitlines(True),
                     "a/"+MODULE+"/"+key,"b/"+MODULE+"/"+key,n=4))
    compiled[CAT]=(ctx.out/"DistrictStreamCatalog.inl").read_bytes()
    notes[CAT]=["sealed Q catalog replacing only the copied pilot catalog"]
    for name in INCLUDES:
        path = "DistrictStream/"+name
        require(path not in before and not (ctx.module/path).exists(),"Conflicting prior fit "+path)
        compiled[path]=(HERE/"Runtime"/name).read_bytes()
        notes[path]=["new private include for the isolated child"]
    records = {key:dict(before=before.get(key), after=hashlib.sha256(raw).hexdigest(),changes=notes[key])
               for key,raw in compiled.items()}
    reference = {}
    for key,sha in POLICY["reviewed_reference_sha256"].items():
        normalized = hashlib.sha256((ctx.module/key).read_bytes().replace(b"\r\n",b"\n")).hexdigest()
        reference[key]=dict(archive=sha, actual=before[key], matches=sha in {before[key],normalized})
    patch = "".join(lines).encode("utf-8")
    info = dict(schema=1,seal=stamp["seal"],project=ctx.req["project"],map=ctx.map,
                baseline=ctx.req["fit"],files=records,source_drift=reference,
                review=digest(ctx.path("proposed")),patch=hashlib.sha256(patch).hexdigest())
    return info,compiled,patch


def generate(folder):
    ctx,stamp=validated(folder)
    info,compiled,patch=output(ctx,stamp)
    out=ctx.out/"fit"
    out.mkdir(exist_ok=False)
    for key,raw in compiled.items():
        target=out/MODULE/key
        target.parent.mkdir(parents=True,exist_ok=True)
        with target.open("xb") as f:
            f.write(raw)
    with (out/"delta.patch").open("xb") as f:
        f.write(patch)
    ctx.put("fit/inventory",**info)
    print("WR_OVERLAY",digest(ctx.path("fit/inventory")),info["source_drift"])


def current(path):
    return digest(path) if path.is_file() else None


def apply(folder,review):
    ctx,stamp=validated(folder)
    info,compiled,_=output(ctx,stamp)
    verify_file(ctx.path("fit/inventory"),review)
    require(ctx.take("fit/inventory")==dict(request=ctx.token,**info),"Fit no longer reproduces")
    verify_file(ctx.out/"fit"/"delta.patch",info["patch"])
    backup=ctx.out/"before"
    backup.mkdir(exist_ok=False)
    pairs=[]
    for name,row in info["files"].items():
        src=ctx.out/"fit"/MODULE/name
        dest=(ctx.module/name).resolve()
        require(dest.is_relative_to(ctx.module) and current(dest)==row["before"] and
                not dest.with_name(dest.name+".wr_new").exists(),"Changed or invalid destination "+name)
        verify_file(src,row["after"])
        if row["before"]:
            path=backup/MODULE/name
            path.parent.mkdir(parents=True,exist_ok=True)
            with path.open("xb") as f:
                f.write(dest.read_bytes())
            verify_file(path,row["before"])
        pairs.append((name,dest,row))
    # An interrupted candidate is never launchable. Preserve the entire
    # original fit and the failed candidate. Restore using a fresh copy.
    ctx.put("fit/prepared",inventory=review,seal=stamp["seal"])
    for name,dest,row in pairs:
        temp=dest.with_name(dest.name+".wr_new")
        with temp.open("xb") as f:
            f.write(compiled[name])
        verify_file(temp,row["after"])
        require(current(dest)==row["before"],"Concurrent change "+name)
        temp.replace(dest)
    expected=dict(ctx.req["files"])
    expected.update({name:row["after"] for name,row in info["files"].items()})
    require(module_inventory(ctx.module)==expected,"Different native source tree")
    ctx.put("fitted",inventory=review,seal=stamp["seal"],source=code(expected))
    print("WR_FITTED",ctx.map,review,stamp["seal"])


def verified(folder):
    ctx,stamp=validated(folder,True)
    rec=ctx.take("fitted")
    fit=ctx.take("fit/inventory")
    require(rec["inventory"]==digest(ctx.path("fit/inventory"))==ctx.take("fit/prepared")["inventory"]
            and rec["seal"]==fit["seal"]==stamp["seal"] and ctx.map==fit["map"] and
            ctx.req["project"]==fit["project"],"Wrong native fit")
    verify_file(ctx.out/"fit"/"delta.patch",fit["patch"])
    expected=dict(ctx.req["files"])
    require(set(fit["files"])=={CAT,API,RUN,POLICY["window_loader"],POLICY["tree_source"],
            *("DistrictStream/"+name for name in INCLUDES)},"Unexpected patch surface")
    for name,row in fit["files"].items():
        require(row["before"]==expected.get(name),"Different donor "+name)
        if row["before"]:
            verify_file(ctx.out/"before"/MODULE/name,row["before"])
        verify_file(ctx.out/"fit"/MODULE/name,row["after"])
        expected[name]=row["after"]
    require(module_inventory(ctx.module)==expected and code(expected)==rec["source"] and
            expected[CAT]==stamp["files"]["DistrictStreamCatalog.inl"],"Private source diverged")
    for path,sha in ctx.req["fit"]["camera"].items():
        verify_file(ctx.project/path,sha)
    return ctx,stamp


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("stage",type=Path)
    modes=cli.add_mutually_exclusive_group()
    modes.add_argument("--apply",metavar="REVIEWED_INVENTORY_SHA256")
    modes.add_argument("--verify",action="store_true")
    args=cli.parse_args()
    folder=private(args.stage)
    if args.apply:
        apply(folder,args.apply)
    elif args.verify:
        context,sealed=verified(folder)
        print("WR_VERIFIED",context.map,sealed["seal"])
    else:
        generate(folder)
