"""Stage public EB2 source into a NEW directory. Never edits an installed game."""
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
ROOT = PurePosixPath(INDEX['moduleRoot'])
HOOK = ROOT / 'AdventureJoin/EBMAdventureHooks.h'
GROUPS = {
    'modules': ('Modules', 'modules.patch'),
    'menus': ('ReferenceMenu', 'menu_public_to_hud.patch'),
    'worldReference': ('ReferenceWorldOnly', 'world_reference.patch'),
    'pose': ('ReferenceShot', 'pose.patch'),
    'calderwick': ('OptionalCalderwick', 'calderwick.patch'),
}


def canonical(data: bytes) -> bytes:
    return data.decode('utf-8-sig').replace('\r\n', '\n').encode('utf-8')


def checked(data: bytes, digest: str, path: PurePosixPath) -> bytes:
    normal = canonical(data)
    if hashlib.sha256(normal).hexdigest() != digest:
        raise ValueError(f'Source differs from pinned receipt for {path}. Keep both versions separate.')
    return normal


def name(row: dict) -> PurePosixPath:
    item = row['file']
    if not re.fullmatch(r'[A-Za-z0-9_/]+\.(?:h|cpp|inl)', item) or item.startswith('/'):
        raise ValueError(item)
    if not re.fullmatch('[a-f0-9]{40}', row['commit']):
        raise ValueError('Expected a pinned Git commit')
    return ROOT / item


def read_source(args, row: dict) -> bytes:
    path = name(row)
    rev = row['commit']
    if args.tree:
        data = (args.tree / path).read_bytes()
    elif args.public:
        url = f'https://raw.githubusercontent.com/liamjfx-source/elastic-band-man-2/{rev}/{path}'
        with urllib.request.urlopen(url, timeout=45) as response:
            data = response.read(2_000_000)
    else:
        data = subprocess.check_output(['git', '-C', str(args.repo), 'show', f'{rev}:{path}'])
    return checked(data, row['base'], path)


def stage(args) -> None:
    if args.out.exists() or args.out.is_symlink():
        raise FileExistsError('Choose a new staging directory outside the game.')
    selected = args.parts or ['modules', 'menus', 'worldReference', 'pose']
    with tempfile.TemporaryDirectory(prefix='EB2-public-source-') as directory:
        workspace = Path(directory)
        for key in dict.fromkeys(selected):
            label, patch = GROUPS[key]
            part = workspace / label
            for row in INDEX[key]:
                destination = part / name(row)
                destination.parent.mkdir(parents=True, exist_ok=True)
                destination.write_bytes(read_source(args, row))
            subprocess.run(['git', 'apply', '--no-index', '--whitespace=nowarn', '-'],
                           cwd=part, input=canonical((HERE / patch).read_bytes()), check=True)
            for row in INDEX[key]:
                path = name(row)
                checked((part / path).read_bytes(), row['joined'], path)
            if key == 'modules':
                target = part / HOOK
                target.parent.mkdir(parents=True, exist_ok=True)
                target.write_bytes(canonical((HERE.parents[1] / HOOK).read_bytes()))
        # Publish only a complete staging tree. No installed project is an input.
        shutil.copytree(workspace, args.out, dirs_exist_ok=False)
    print(f'Staged public source in {args.out}. ReferenceWorldOnly is for line comparison only.')


if __name__ == '__main__':
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('out', type=Path)
    sources = parser.add_mutually_exclusive_group(required=True)
    sources.add_argument('--repo', type=Path, help='Local Git clone containing the pinned objects')
    sources.add_argument('--tree', type=Path, help='Source-only donor root with Source/ElasticBandManV2')
    sources.add_argument('--public', action='store_true', help='Read pinned public GitHub files without credentials')
    parser.add_argument('--parts', choices=list(GROUPS), nargs='+')
    stage(parser.parse_args())

