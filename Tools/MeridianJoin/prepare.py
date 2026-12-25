"""Collect Meridian text sources in a new staging folder. Never opens a game."""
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
LABELS = {'modules': 'Modules', 'reference': 'ReferenceCityOnly', 'art': 'ArtSource'}
REPO = 'https://raw.githubusercontent.com/liamjfx-source/elastic-band-man-2/'
LIMIT = 4_000_000


def path(text):
    if not re.fullmatch(r'(?:Source|Tools|Art|Design)/(?:[A-Za-z0-9_]+/)*[A-Za-z0-9_]+\.(?:cpp|h|inl|py|json|md)', text):
        raise ValueError(text)
    return PurePosixPath(text)


def canonical(data):
    return data.decode('utf-8-sig').replace('\r\n', '\n').encode('utf-8')


def checked(data, digest, file):
    result = canonical(data)
    if hashlib.sha256(result).hexdigest() != digest:
        raise ValueError(f'Unexpected source for {file}. Keep the changed version separate.')
    return result


def source(args, row):
    file = path(row['file'])
    rev = INDEX['pins'][str(row['pr'])]
    if not re.fullmatch('[a-f0-9]{40}', rev):
        raise ValueError('Expected an immutable Git revision')
    if args.tree:
        raw = (args.tree / file).read_bytes()
    elif args.repo:
        raw = subprocess.check_output(['git', '-C', str(args.repo), 'show', f'{rev}:{file}'])
    else:
        with urllib.request.urlopen(f'{REPO}{rev}/{file}', timeout=45) as response:
            raw = response.read(LIMIT + 1)
        if len(raw) > LIMIT:
            raise ValueError(f'Unexpected size for {file}')
    return checked(raw, row['before'], file)


def stage(args):
    out = args.out
    if out.exists() or out.is_symlink():
        raise FileExistsError('Choose a fresh staging folder outside the game.')
    if not out.parent.is_dir():
        raise FileNotFoundError('Choose an existing parent folder.')
    for folder in (out.parent.resolve(), *out.parent.resolve().parents):
        if any(folder.glob('*.uproject')):
            raise ValueError('Use a working directory outside the Unreal project.')
    with tempfile.TemporaryDirectory(prefix='EB2-city-') as temp:
        work = Path(temp)
        for group in dict.fromkeys(args.parts or LABELS):
            base = work / LABELS[group]
            rows = INDEX['parts'][group]
            for row in rows:
                item = base / path(row['destination'])
                item.parent.mkdir(parents=True, exist_ok=True)
                with item.open('xb') as handle:
                    handle.write(source(args, row))
            if group != 'art':
                patch = canonical((HERE / (group + '.patch')).read_bytes())
                subprocess.run(['git', 'apply', '--no-index', '--whitespace=nowarn', '-'],
                               cwd=base, input=patch, check=True)
            for row in rows:
                item = base / path(row['destination'])
                checked(item.read_bytes(), row['after'], item)
            if group == 'modules':
                for rel, digest in INDEX['helpers'].items():
                    item = path(rel)
                    data = checked((HERE.parents[1] / item).read_bytes(), digest, item)
                    (base / item).parent.mkdir(parents=True, exist_ok=True)
                    with (base / item).open('xb') as handle:
                        handle.write(data)
        # No overwrite. All upstream files and the composed diffs must agree
        # with the index before any result leaves the temporary workspace.
        shutil.copytree(work, out, dirs_exist_ok=False)
    print(f'Staged original public text under {out}. ReferenceCityOnly is for comparison.')
    print('Keep services disabled in the provisional M02 preview.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    inputs = parser.add_mutually_exclusive_group(required=True)
    inputs.add_argument('--repo', type=Path, help='Local Git clone containing the immutable commits')
    inputs.add_argument('--tree', type=Path, help='Folder with pinned upstream text at its original paths')
    inputs.add_argument('--public', action='store_true', help='Read pinned public GitHub files without credentials')
    parser.add_argument('--parts', nargs='+', choices=list(LABELS))
    stage(parser.parse_args())

