"""Stage manifest-listed public CC0 inputs in a new private directory."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
from urllib.parse import urlsplit

HERE=Path(__file__).resolve().parent
MAX_TOTAL=350*1024**2


def public_source(name, entry):
    url=urlsplit(entry["url"])
    rel=PurePosixPath(name)
    if (url.scheme!="https" or url.netloc!="dl.polyhaven.org"
            or not url.path.startswith("/file/ph-assets/") or url.query or url.fragment
            or len(rel.parts)>2 or not rel.parts
            or any(not re.fullmatch(r"[A-Za-z0-9_][A-Za-z0-9_.-]*", p) for p in rel.parts)):
        raise ValueError("Unexpected publisher path")
    size=entry["size"]
    if type(size) is not int or not 0<size<=MAX_TOTAL:
        raise ValueError("Unexpected published size")
    return rel,size


def manifest_entries():
    manifest=json.loads((HERE/"sources.json").read_text())
    for row in manifest["assets"]:
        src=row["source"] or ""
        if m:=re.fullmatch(r"https://polyhaven.com/a/([a-z0-9_]+)",src):
            name=m[1]
            if row["target"] in {"SM_Pine","SM_Fir"}:
                continue
            raw=subprocess.check_output(["curl","--fail","--silent","--show-error",
                                        "--proto","=https","--max-time","30",
                                        "https://api.polyhaven.com/files/"+name])
            d=json.loads(raw)
            if row["target"].startswith("SM_"):
                chosen=d["gltf"]["1k"]["gltf"]
                yield name,Path(urlsplit(chosen["url"]).path).name,chosen
                for file,meta in sorted(chosen["include"].items()):
                    yield name,file,meta
            else:
                chosen=d["gltf"]["1k"]["gltf"]["include"]
                for file,meta in sorted(chosen.items()):
                    if file.endswith(("_diff_1k.jpg","_arm_1k.jpg")):
                        yield name,file,meta
                normal=d["nor_dx"]["1k"]["jpg"]
                yield name,Path(urlsplit(normal["url"]).path).name,normal


def stage(root):
    root=root.resolve()
    if root.is_relative_to(HERE.parents[2]):
        raise ValueError("Choose a private staging directory outside the V2 checkout")
    entries=[]
    for name,file,meta in manifest_entries():
        file,size=public_source(file,meta)
        entries.append((name,file,size,meta))
    if sum(size for _,_,size,_ in entries)>MAX_TOTAL:
        raise ValueError("Publisher inputs exceed the staging budget; review before downloading")
    root.mkdir(parents=True,exist_ok=False)
    records=[]
    for name,file,size,meta in entries:
        path=root/name/file
        path.parent.mkdir(parents=True,exist_ok=True)
        subprocess.run(["curl","--fail","--silent","--show-error","--proto","=https",
                        "--max-time","120","--max-filesize",str(size),
                        "--output",str(path),meta["url"]],check=True)
        if path.stat().st_size != size:
            raise RuntimeError(f"Incomplete publisher file: {name}/{file}")
        with path.open("rb") as stream:
            digest=hashlib.file_digest(stream,"sha256").hexdigest()
        with path.open("rb") as stream:
            publisher=hashlib.file_digest(stream,lambda: hashlib.md5(usedforsecurity=False)).hexdigest()
        if publisher!=meta["md5"]:
            raise RuntimeError(f"Publisher checksum mismatch: {name}/{file}")
        records.append({"file":f"{name}/{file.as_posix()}","bytes":size,
                        "source":meta["url"],"license":"CC0","sha256":digest})
    payload=json.dumps({"stage":"source files only; oversized canopy sources excluded", "omitted":["pine_tree_01","fir_tree_01"],"sources":records},sort_keys=True,indent=2)
    (root/"receipt.json").write_text(payload+"\n")
    print(f"Verified {len(records)} CC0 source files ({sum(x['bytes'] for x in records)} bytes)")


if __name__=="__main__":
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument("private_new_directory",type=Path)
    stage(p.parse_args().private_new_directory)
