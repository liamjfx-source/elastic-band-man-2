"""Collect the public, source-only Sports Day handoffs into a fresh staging tree.

This is not a native installer. It does not run the art helpers, apply host
patches, change saves, open maps, or write to a game project.
"""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import subprocess
import urllib.request

HERE=Path(__file__).resolve().parent
DATA=json.loads((HERE/'STAGE.json').read_text(encoding='utf-8-sig'))
ROOT='https://raw.githubusercontent.com/liamjfx-source/elastic-band-man-2/'
MAX=3000000


def relative(s):
    if not re.fullmatch(r'(Source|Tools|Design)/(?:[a-zA-Z0-9_]+/)*[a-zA-Z0-9_]+\.(h|cpp|inl|json|py|md|patch)',s):
        raise ValueError('Unexpected source path '+s)
    return PurePosixPath(s)


def read_where(args,row):
    path=relative(row['file'])
    if row['pr']==0:
        return (HERE.parents[1]/path).read_bytes()
    commit=DATA['pins'][str(row['pr'])]
    if not re.fullmatch('[0-9a-f]{40}',commit):
        raise ValueError('Expected a pinned original handoff')
    if args.repo:
        return subprocess.check_output(['git','-C',str(args.repo),'show',commit+':'+str(path)])
    if args.tree:
        return (args.tree/path).read_bytes()
    with urllib.request.urlopen(ROOT+commit+'/'+str(path),timeout=45) as resp:
        return resp.read(MAX+1)


def check(data,expected,path):
    digest=hashlib.sha256(data).hexdigest()
    if digest!=expected:
        raise ValueError('Different source at '+str(path)+'. Preserve local changes in a separate tree.')


def prepare(args):
    if DATA.get('schema')!=1:raise ValueError('Unknown staging index')
    target=args.out
    if target.exists() or target.is_symlink() or not target.parent.is_dir():
        raise ValueError('Use a new folder in an existing staging area')
    base=target.parent.resolve()
    for folder in (base,*base.parents):
        if any(folder.glob('*.uproject')):
            raise ValueError('Keep the staging area outside all game projects')
    # Collect and validate small text files before creating even the output root.
    content={}
    for row in DATA['rows']:
        path=relative(row['file'])
        if path in content:raise ValueError('Duplicate staging path '+str(path))
        raw=read_where(args,row)
        if len(raw)>MAX or b'\x00' in raw:raise ValueError('Expected a small text source '+str(path))
        data=raw.decode('utf-8-sig').replace('\r\n','\n')
        check(data.encode('utf-8'),row['sha256'],path)
        for before,after in row.get('join',()):
            if data.count(before)!=1:raise ValueError('Private compatibility review needed at '+str(path))
            data=data.replace(before,after)
        data=data.encode('utf-8')
        check(data,row.get('joined_sha256',row['sha256']),path)
        content[path]=data
    target.mkdir()
    for path,data in content.items():
        p=target/path
        p.parent.mkdir(parents=True,exist_ok=True)
        with p.open('xb') as f:f.write(data)
    print(f'{len(content)} text sources in {target}. No project modified.')


if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out',type=Path)
    src=parser.add_mutually_exclusive_group()
    src.add_argument('--repo',type=Path,help='Local Git object database with the pinned donor commits')
    src.add_argument('--tree',type=Path,help='Pristine, unjoined public source roots collected earlier')
    prepare(parser.parse_args())
