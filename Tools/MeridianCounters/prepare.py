"""Stage original K01 and H01 shop source only, outside the private project."""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
PIN = json.loads((HERE / 'STAGE.json').read_text(encoding='utf-8-sig'))
FOLDER = 'Source/ElasticBandManV2/KitePost/'

def require(ok, why):
    if not ok:
        raise SystemExit('Counters stopped. ' + why)


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def normal(data):
    return data.decode('utf-8-sig').replace('\r\n', '\n')


def digest(text):
    return hashlib.sha256(text.encode('utf-8')).hexdigest()


def read_inputs(repo):
    result = {}
    for name, record in PIN['inputs'].items():
        ref = record['head'] + ':' + name
        proc = subprocess.run(['git', '-C', str(repo), 'show', ref], capture_output=True)
        require(proc.returncode == 0, 'Fetch the pinned commit for ' + ref)
        value = normal(proc.stdout)
        require(digest(value) == record['sha256'], 'Different source ' + ref)
        result[name] = value
    return result


def overlay(text, patch, name):
    """Apply only a requested original file, never a world or host hunk."""
    mark = '+++ b/' + name + '\n'
    if mark not in patch:
        return text
    require(patch.count(mark) == 1, 'Ambiguous patch for ' + name)
    body = patch.split(mark, 1)[1].split('\n--- ', 1)[0] + '\n'
    for group in ('\n' + body).split('\n@@ ')[1:]:
        lines = group.split('\n', 1)[1].splitlines(keepends=True)
        old = ''.join(s[1:] for s in lines if s[0] in ' -')
        new = ''.join(s[1:] for s in lines if s[0] in ' +')
        require(old and old in text, 'Missing original hunk for ' + name)
        text = text.replace(old, new, 1)
    return text



def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--content', required=True, type=Path, help='Private H01 candidate Content')
    cli.add_argument('--repo', type=Path, default=HERE.parents[1], help='Clone with #104 and #139')
    cli.add_argument('--out', type=Path, help='New staging folder outside the project and clone')
    cli.add_argument('--shop-args', action='store_true', help='Hash H01 before an isolated launch')
    args = cli.parse_args()
    require(bool(args.out) != args.shop_args, 'Use either --out or --shop-args')
    content, repo = args.content.resolve(), args.repo.resolve()
    level = content / (PIN['package'].removeprefix('/Game/') + '.umap')
    require(level.is_file() and sha(level) == PIN['map_sha256'], 'Expected unchanged H01')
    if args.shop_args:
        print('-EBMKitePost -EBMH01Shops=' + PIN['map_sha256'])
        return
    out = args.out.resolve()
    require(not out.exists() and all(not out.is_relative_to(base)
            for base in (content.parent, repo, HERE)), 'Choose a fresh sibling folder')
    result = read_inputs(repo)
    change = normal((HERE / 'Counters.patch').read_bytes())
    for name, expected in PIN['outputs'].items():
        result[name] = overlay(result[name], change, name)
        require(digest(result[name]) == expected, 'Unexpected composed file ' + name)
    result[FOLDER + 'H01Makers.inl'] = (
        '// Private build product. Do not commit.\nnamespace H01Makers\n{\n'
        'static constexpr TCHAR Package[]=TEXT("' + PIN['package'] + '");\n'
        'static constexpr TCHAR Hash[]=TEXT("' + PIN['map_sha256'] + '");\n'
        'static constexpr int64 Bytes=' + str(level.stat().st_size) + 'LL;\n}\n')
    result[FOLDER + 'OpenCounter.inl'] = normal((HERE / 'OpenCounter.inl').read_bytes())
    for name in ('Host.inc', 'Menu.patch'):
        result['Host/' + name] = normal((HERE / name).read_bytes())
    info = dict(schema=1, package=PIN['package'], map_sha256=PIN['map_sha256'],
                files={k: digest(v) for k, v in result.items()})
    out.mkdir(parents=True, exist_ok=False)
    for name, source in result.items():
        dest = out / name
        dest.parent.mkdir(parents=True, exist_ok=True)
        with dest.open('xb') as handle:
            handle.write(source.encode('utf-8'))
    (out / 'receipt.json').write_text(json.dumps(info, indent=2) + '\n', encoding='utf-8')
    print('Private H01 counter source prepared. No editor, profile or map changes.')


if __name__ == '__main__':
    main()

