"""Stage the one Meridian visual authoring tree outside the game. No bake or import."""
import argparse
import hashlib
import json
from pathlib import Path, PurePosixPath
import re
import shutil
import subprocess
import tempfile
from urllib.request import urlopen

HERE = Path(__file__).resolve().parent
INDEX = json.loads((HERE / 'STAGE.json').read_text(encoding='utf-8-sig'))
PUBLIC = 'https://raw.githubusercontent.com/liamjfx-source/elastic-band-man-2/'
TOOLS = 'Tools/MeridianFuture/'


def path(key):
    if not re.fullmatch(r'(?:Tools|Art|Source)/(?:[A-Za-z0-9_]+/)*[A-Za-z0-9_]+\.(?:py|cpp|h|json|patch)', key):
        raise ValueError('Unexpected source path ' + key)
    return PurePosixPath(key)


def checked(raw, digest, label):
    data = raw.decode('utf-8-sig').replace('\r\n', '\n').encode('utf-8')
    if hashlib.sha256(data).hexdigest() != digest:
        raise ValueError(f'Changed source {label}. Keep it separate from this stage.')
    return data


def fetch(args, row):
    file = path(row['file'])
    sha = INDEX['pins'][str(row['pr'])]
    if not re.fullmatch('[0-9a-f]{40}', sha):
        raise ValueError('Expected a pinned revision')
    if args.repo:
        data = subprocess.check_output(['git', '-C', str(args.repo), 'cat-file', 'blob', f'{sha}:{file}'])
    elif args.tree:
        data = (args.tree / file).read_bytes()
    else:
        with urlopen(f'{PUBLIC}{sha}/{file}', timeout=45) as response:
            data = response.read(1_000_001)
        if len(data) > 1_000_000:
            raise ValueError(str(file))
    return checked(data, row['sha256'], file)


def apply(work, patch, omit_editor=False):
    # Only the immutable deltas selected here are eligible. Never use a
    # three-way fallback or silently accept a changed authoring file.
    cmd = ['git', 'apply', '--no-index', '--whitespace=nowarn']
    if omit_editor:
        cmd.append('--exclude=' + TOOLS + 'install_editor.py')
    subprocess.run(cmd + ['-'], cwd=work, input=patch, check=True)


def stage(args):
    out = args.out
    if out.exists() or out.is_symlink() or not out.parent.is_dir():
        raise ValueError('Use a new output folder in an existing private workspace')
    parent = out.parent.resolve()
    if any(any(p.glob('*.uproject')) or (p / '.git').exists() for p in (parent, *parent.parents)):
        raise ValueError('Choose a staging location outside Unreal and Git')
    with tempfile.TemporaryDirectory(prefix='MeridianText-') as directory:
        work = Path(directory)
        hooks = {}
        for row in INDEX['sources']:
            data = fetch(args, row)
            if 'out' not in row:
                hooks[row['file']] = data
                continue
            target = work / path(row['out'])
            target.parent.mkdir(parents=True, exist_ok=True)
            with target.open('xb') as handle:
                handle.write(data)
        for name in ('GardenInstaller.patch', 'P01.patch'):
            hooks[name] = checked((HERE / name).read_bytes(), INDEX['local'][name], name)
        # The two upstream installer changes were authored against the same
        # editor body. Rejoin their guards and tags at the Night Glass body.
        apply(work, hooks['Tools/CloudWalk/after_108.patch'], omit_editor=True)
        apply(work, hooks['Tools/NightGlass/after_160.patch'])
        apply(work, hooks['GardenInstaller.patch'])
        apply(work, hooks['P01.patch'])
        result = INDEX['outputs']
        if {p.relative_to(work).as_posix() for p in work.rglob('*') if p.is_file()} != set(result):
            raise ValueError('Unexpected staged file list')
        for key, digest in result.items():
            file = work / path(key)
            data = file.read_bytes()
            if checked(data, digest, key) != data:
                raise ValueError('Expected LF text ' + key)
        shutil.copytree(work, out, dirs_exist_ok=False)
    print(f'{len(result)} visual source files in {out}. Keep the pack in a fresh sibling folder.')
    print('Use Tools/MeridianFuture/bake.py with --cloud-walk --night-glass glide --pulse-stops.')
    print('M02 services stay disabled.')


if __name__ == '__main__':
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('out', type=Path)
    src = cli.add_mutually_exclusive_group(required=True)
    src.add_argument('--repo', type=Path, help='Git clone containing the five recorded PR commits')
    src.add_argument('--tree', type=Path, help='Read-only folder with STAGE.json input files at their original paths')
    src.add_argument('--public', action='store_true', help='Use only the pinned public GitHub source URLs')
    stage(cli.parse_args())

