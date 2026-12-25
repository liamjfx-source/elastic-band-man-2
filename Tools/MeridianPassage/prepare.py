"""Assemble a text-only, private H01 passenger candidate. Python 3.11+, Git.
Nothing here opens Unreal, writes Content, grants old M02, or edits a donor.
"""
from __future__ import annotations

import argparse
import hashlib
import json
from pathlib import Path
import subprocess

HERE = Path(__file__).resolve().parent
PIN = json.loads((HERE / 'STAGE.json').read_text(encoding='utf-8-sig'))
MODULE = 'Source/ElasticBandManV2/'
LOCAL = MODULE + 'MeridianPassage/'
STOPS = ['works', 'market', 'clinic', 'exchange', 'harbour', 'crown']


def require(ok, why):
    if not ok:
        raise SystemExit('Passage stopped. ' + why)


def sha(path):
    with path.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def normal(data):
    return data.decode('utf-8-sig').replace('\r\n', '\n')


def digest(text):
    return hashlib.sha256(text.encode('utf-8')).hexdigest()


def city(content, manifest):
    level = content / (PIN['package'].removeprefix('/Game/') + '.umap')
    require(level.is_file() and sha(level) == PIN['map_sha256'], 'Different or missing H01 level ' + str(level))
    require(manifest.is_file() and sha(manifest) == PIN['manifest_sha256'], 'Expected the original #104 M02 manifest.json')
    doc = json.loads(manifest.read_text(encoding='utf-8-sig'))
    require(doc['revision'] == 'EastReachesM02' and doc['origin_cm'] == PIN['origin_cm']
            and doc['yaw'] == PIN['yaw'], 'Unexpected source transform')
    require({'Swift', 'Rotor'} <= {m['name'] for m in doc['meshes'] if m['kind'] == 'Vehicle'},
            'Original vehicle references missing')
    service = doc['service']
    require(service['schema'] == 1 and [h['id'] for h in service['hubs']] == STOPS
            and [a['height'] for a in service['air']] == [92, 171, 276, 352], 'Different service plan')
    return level, service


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
    """Apply only a requested original file, never a city, car or host hunk."""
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


def parts(key, data):
    # MSVC length limits apply to each literal. An array prevents coalescing.
    serialized = json.dumps(data, ensure_ascii=True, separators=(',', ':'), allow_nan=False)
    require(')H01"' not in serialized, 'Invalid plan delimiter')
    chunks = ['    R"H01(' + serialized[i:i + 6000] + ')H01",' for i in range(0, len(serialized), 6000)]
    return 'static const ANSICHAR* const ' + key + '[]={\n' + '\n'.join(chunks) + '\n};\n'


def private_plan(level, service):
    result = '// Private build input. Do not commit.\nnamespace H01Plan\n{\n'
    result += 'static constexpr TCHAR Package[]=TEXT("' + PIN['package'] + '");\n'
    result += 'static constexpr TCHAR MapHash[]=TEXT("' + PIN['map_sha256'] + '");\n'
    result += 'static constexpr int64 MapBytes=' + str(level.stat().st_size) + 'LL;\n'
    require([row['id'] for row in PIN['primary']] == STOPS, 'Different #202 stand order')
    result += 'static constexpr double Primary[6][4]={\n'
    for row in PIN['primary']:
        result += '    {' + ','.join(map(str, [*row['world_cm'], row['yaw_deg']])) + '},\n'
    result += '};\n'
    result += parts('Air', {k: service[k] for k in ('schema', 'hubs', 'air')})
    return result + '}\n'


def assemble(repo, level, service):
    files = read_inputs(repo)
    result = {}
    delta = normal((HERE / 'H01.patch').read_bytes())
    for name, expected in PIN['joined'].items():
        value = files[name]
        if name.startswith(MODULE + 'MeridianTaxi/'):
            for patch in ('MeridianJoin/modules.patch', 'CityBus/after_141.patch', 'SkyWays/after_150.patch'):
                value = overlay(value, files['Tools/' + patch], name)
        require(digest(value) == expected, 'Unexpected donor composition for ' + name)
        value = overlay(value, delta, name)
        require(digest(value) == PIN['outputs'][name], 'Unexpected passenger source for ' + name)
        result[name] = value
    for name, value in files.items():
        if name.startswith('Tools/') and (name.endswith('.py') or name.endswith('/with_148.patch')):
            result[name] = value
    for name in ('H01Passage.h', 'H01Passage.cpp', 'H01RoadNode.h'):
        result[LOCAL + name] = normal((HERE / name).read_bytes())
    result[LOCAL + 'H01Plan.inl'] = private_plan(level, service)
    result['Host/H01.inc'] = normal((HERE / 'H01.inc').read_bytes())
    return result


def main():
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument('--content', type=Path, required=True, help='Isolated H01 project Content folder')
    cli.add_argument('--manifest', type=Path, required=True, help='Private pack_EastReachesM02/manifest.json')
    cli.add_argument('--repo', type=Path, default=HERE.parents[1], help='Git clone with the five donor heads')
    cli.add_argument('--out', type=Path, help='New sibling directory outside all project trees')
    cli.add_argument('--air-args', action='store_true', help='Read-only digest gate immediately before a private launch')
    args = cli.parse_args()
    content, manifest, repo = args.content.resolve(), args.manifest.resolve(), args.repo.resolve()
    require(args.air_args != bool(args.out), 'Choose exactly one of --out or --air-args')
    level, service = city(content, manifest)
    if args.air_args:
        print('-EBMMeridianTaxis -EBMH01Air=' + PIN['map_sha256'])
        return
    dest = args.out.resolve()
    require(not dest.exists() and all(not dest.is_relative_to(root) for root in
            (content.parent, repo, manifest.parent, HERE)), 'Choose an unused sibling folder outside the donors')
    products = assemble(repo, level, service)
    receipt = dict(schema=1, package=PIN['package'], map_sha256=PIN['map_sha256'],
                   manifest_sha256=PIN['manifest_sha256'], outputs={k: digest(v) for k, v in products.items()})
    dest.mkdir(parents=True, exist_ok=False)
    for name, data in products.items():
        item = dest / name
        item.parent.mkdir(parents=True, exist_ok=True)
        with item.open('xb') as output:
            output.write(data.encode('utf-8'))
    (dest / 'receipt.json').write_text(json.dumps(receipt, indent=2) + '\n', encoding='utf-8')
    print('Staged private passenger source only. Keep receipt.json and H01Plan.inl private.')


if __name__ == '__main__':
    main()

