"""Package or verify just this opt-in source tree plus its two approved headers.

No fetched files, editor, compilation, cache, generated art or recordings.
The manifest identifies the approved Git tree, including files outside this
packet. Verify its archive digest against a separate trusted receipt as well.
"""
import argparse
import hashlib
import json
from pathlib import Path
import re
import subprocess
import zipfile
import stage

REPO=stage.ROOT.parents[1]
LOCAL="Chapters/BornToEscape/"
META="BornToEscape-Source.json"
HEADERS=set(stage.NATIVE["borrowed"])


def eligible(name):
    if name in HEADERS:
        return True
    if not name.startswith(LOCAL) or not re.fullmatch(r"[A-Za-z0-9_./-]+",name):
        return False
    key=name[len(LOCAL):]
    if key in {"Makefile",".gitattributes",".gitignore","README.md","BornToEscape.uproject",
               "Content/BornToEscape/README.md"}:
        return True
    p=Path(key)
    allowed={"Source":{".cpp",".h",".cs"},"Config":{".ini"},"Tools":{".py"},
             "Tests":{".cpp",".py",".h"},"Docs":{".md"},"Assets":{".json"}}
    return (p.as_posix()==key and ".." not in p.parts and len(p.parts)>1 and
            p.suffix in allowed.get(p.parts[0],()))


def git(*args):
    return subprocess.check_output(["git",*args],cwd=REPO)


def record(data):
    return [len(data),hashlib.sha256(data).hexdigest()]


def read(revision):
    stage.require(re.fullmatch("[0-9a-f]{40}",revision),"Supply the approved remote commit")
    return revision


def build(out,revision,tree):
    # Both revisions can describe the same tree in a connector mirror.
    read(revision)
    stage.require(git("rev-parse","HEAD^{tree}").decode().strip()==read(tree),"Tree mismatch")
    table={}
    selected=git("ls-tree","-r","-z","HEAD","--",LOCAL,*sorted(HEADERS))
    for entry in selected.decode().rstrip("\0").split("\0"):
        descriptor,name=entry.split("\t")
        stage.require(descriptor.startswith("100644 blob ") and eligible(name),"Unexpected member "+name)
        data=git("show","HEAD:"+name)
        stage.require(b"\r" not in data and b"\0" not in data and (b"libfile"+b"_") not in data,"Noncanonical input")
        data.decode("utf-8")
        table[name]=record(data)
    check(table)
    stamp={"format":1,"base":stage.INTAKE["base"],"commit":revision,"tree":tree,"members":table}
    stage.neutral(out.parent)
    stage.require(out.suffix==".zip" and not out.is_relative_to(REPO),"Write a new ZIP outside the checkout")
    with zipfile.ZipFile(out,"x",compression=zipfile.ZIP_DEFLATED,compresslevel=9) as bundle:
        def put(name,data):
            item=zipfile.ZipInfo(name,(2026,12,30,0,0,0))
            item.create_system=3
            item.external_attr=0o100644<<16
            bundle.writestr(item,data,compress_type=zipfile.ZIP_DEFLATED,compresslevel=9)
        for name,expected in sorted(table.items()):
            data=git("show","HEAD:"+name)
            stage.require(record(data)==expected,"Source changed during assembly")
            put(name,data)
        put(META,(json.dumps(stamp,sort_keys=True,indent=2)+"\n").encode())
    return verify(revision,tree,out)


def check(table):
    stage.require(HEADERS<=set(table) and all(eligible(k) for k in table),"Missing header or invalid member")
    stage.require(len(set(k.casefold() for k in table))==len(table),"Ambiguous Windows paths")
    for key,sha in stage.NATIVE["borrowed"].items():
        stage.require(table[key][1]==sha,"Borrowed header drift")
    stage.require(all(table.get(LOCAL+k)==v for k,v in stage.public_inputs(stage.ROOT).items()),
                  "Source and recipient disagree")


def verify(revision,tree,path=None):
    if path:
        with zipfile.ZipFile(path,"r") as bundle:
            stamp=json.loads(bundle.read(META))
            table=stamp["members"]
            check(table)
            names=bundle.namelist()
            stage.require(set(names)=={META,*table} and len(names)==1+len(table),"Incorrect ZIP membership")
            for k,v in table.items():
                stage.require(record(bundle.read(k))==v,"Wrong archived source "+k)
    else:
        stamp=json.loads(stage.clean(REPO/META).read_text(encoding="utf8"))
        table=stamp["members"]
        check(table)
        for k,v in table.items():
            stage.require(stage.receipt(REPO/k)==v,"Extracted source drift "+k)
        # This packet is meant to be extracted into a new empty folder once.
        stage.require(stage.regular_paths(REPO)=={META,*table},"Extra source files, use a clean extraction and -B")
    stage.require(stamp["format"]==1 and stamp["commit"]==read(revision) and stamp["tree"]==read(tree)
                  and stamp["base"]==stage.INTAKE["base"],"Review the approved commit and tree")
    print("Verified",len(table),"source files including two shared headers",revision,tree)
    if path:
        print(*stage.receipt(path))


if __name__=="__main__":
    cli=argparse.ArgumentParser()
    cli.add_argument("--commit",required=True,type=read)
    cli.add_argument("--tree",required=True,type=read)
    cli.add_argument("--create",type=stage.clean,help="Developer only. Omit to check an extracted packet.")
    args=cli.parse_args()
    if args.create:
        build(args.create,args.commit,args.tree)
    else:
        verify(args.commit,args.tree)
