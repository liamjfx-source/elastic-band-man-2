"""Collect the VillageJoin public text into a new folder outside a project."""
from __future__ import annotations
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import tempfile
import urllib.request

HERE = Path(__file__).resolve().parent
INDEX = json.loads((HERE / 'STAGE.json').read_text(encoding='utf-8'))
REPO = 'https://raw.githubusercontent.com/liamjfx-source/elastic-band-man-2/'
LABELS = dict(modules='Additions', book='BookReference', art='ArtSource', instructions='ReadFirst')
LIMIT = 4000000


def relative(s):
    if not re.fullmatch(r'(Source|Tools|Design)/(?:[a-zA-Z0-9_]+/)*[a-zA-Z0-9_]+\.(cpp|h|inl|patch|inc|json|py|md)', s):
        raise ValueError('Unexpected source location ' + s)
    return PurePosixPath(s)


def checked(raw, digest, name):
    data = raw.decode('utf-8-sig').replace('\r\n', '\n').encode('utf-8')
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f'Changed input or result for {name}. Leave both versions separate.')
    return data


def read(args, row):
    rev = INDEX['pins'][str(row['pr'])]
    file = relative(row['file'])
    if not re.fullmatch('[a-f0-9]{40}', rev):
        raise ValueError('Expected a pinned Git commit')
    if args.tree:
        data = (args.tree / file).read_bytes()
    elif args.repo:
        data = subprocess.check_output(['git', '-C', str(args.repo), 'show', f'{rev}:{file}'])
    else:
        with urllib.request.urlopen(f'{REPO}{rev}/{file}', timeout=45) as resp:
            data = resp.read(LIMIT+1)
        if len(data) > LIMIT:
            raise ValueError(f'Unexpected size for {file}')
    return checked(data, row['sha256'], file)


def helper(name):
    file = relative(name)
    return checked((HERE.parents[1] / file).read_bytes(), INDEX['helpers'][name], file)


def put(root, name, data):
    path = root / relative(name)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('xb') as f:
        f.write(data)


def module(archive, row):
    # #145 published these as complete new files. Accept precisely that
    # shape only and require the SHA of the extracted UTF-8 source as well.
    key = b'--- /dev/null\n+++ b/' + str(relative(row['file'])).encode() + b'\n'
    if archive.count(key) != 1:
        raise ValueError('Absent or ambiguous module ' + row['file'])
    block = archive.split(key, 1)[1].split(b'\n--- ', 1)[0]
    header, data = block.split(b'\n', 1)
    if not re.fullmatch(rb'@@ -0,0 \+1,\d+ @@', header):
        raise ValueError('Expected a complete file ' + row['file'])
    lines = data.split(b'\n')
    if lines and lines[-1] == b'':
        lines.pop()
    if len(lines) != int(header.split(b'+1,')[1].split()[0]) or any(not s.startswith(b'+') for s in lines):
        raise ValueError('Unexpected archive structure ' + row['file'])
    return checked(b''.join(s[1:] + b'\n' for s in lines), row['base'], row['file'])


def prepare(args):
    out = args.out
    if out.exists() or out.is_symlink() or not out.parent.is_dir():
        raise ValueError('Choose a new folder under an existing parent.')
    for parent in (out.parent.resolve(), *out.parent.resolve().parents):
        if any(parent.glob('*.uproject')):
            raise ValueError('Choose a working folder outside the game.')
    with tempfile.TemporaryDirectory(prefix='EB2-Village-') as temp:
        work = Path(temp)
        for key in dict.fromkeys(args.parts or LABELS):
            base = work / LABELS[key]
            rows = INDEX['parts'][key]
            if key == 'book':
                book = json.loads(helper('Tools/VillageJoin/BOOK.json'))
                if book['sha'] != INDEX['pins']['145']:
                    raise ValueError('Expected the named #145 host')
                archives = {r['file']: read(args, r) for r in rows}
                for row in book['modules']:
                    put(base, row['file'], module(archives[row['archive']], row))
                patch = helper('Tools/VillageJoin/book.patch')
                subprocess.run(['git', 'apply', '--no-index', '--whitespace=nowarn', '-'],
                               cwd=base, input=patch, check=True)
                for row in book['modules']:
                    checked((base / relative(row['file'])).read_bytes(), row['joined'], row['file'])
                continue
            for row in rows:
                put(base, row['file'], read(args, row))
            if key == 'modules':
                patch = helper('Tools/VillageJoin/modules.patch')
                subprocess.run(['git', 'apply', '--no-index', '--whitespace=nowarn', '-'],
                               cwd=base, input=patch, check=True)
                for row in rows:
                    original = base / relative(row['file'])
                    checked(original.read_bytes(), row.get('joined', row['sha256']), row['file'])
                for path in INDEX['helpers']:
                    if path.startswith('Source/'):
                        put(base, path, helper(path))
            if key == 'instructions':
                for path in INDEX['helpers']:
                    if path.startswith('Tools/'):
                        put(base, path, helper(path))
                guide = 'Design/VillageJoin/DOT.md'
                put(base, guide, (HERE.parents[1] / guide).read_bytes())
        shutil.copytree(work, out, dirs_exist_ok=False)
    print('Staged text only at', out)
    print('Compare BookReference to the six native files. Leave all later private changes intact.')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path)
    sources = cli.add_mutually_exclusive_group(required=True)
    sources.add_argument('--public', action='store_true', help='Pinned public GitHub text, no authentication')
    sources.add_argument('--repo', type=Path, help='Git clone with the exact public revisions')
    sources.add_argument('--tree', type=Path, help='Root containing upstream public files at their recorded paths')
    cli.add_argument('--parts', nargs='+', choices=list(LABELS))
    prepare(cli.parse_args())

