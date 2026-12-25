"""Prepare a private Moonbus delta, first for a survey, then an approved receipt.
Always read a pristine #203 output stage. Never run against a working project.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import math
from pathlib import Path

HERE = Path(__file__).resolve().parent
PIN = json.loads((HERE / 'STAGE.json').read_text(encoding='utf-8-sig'))
SOURCE = 'Source/ElasticBandManV2/'
KEYS = ['works', 'market', 'clinic', 'exchange', 'harbour', 'crown']


def require(valid, why):
    if not valid:
        raise SystemExit('Moonbus stage stopped. ' + why)


def digest(file):
    with file.open('rb') as stream:
        return hashlib.file_digest(stream, 'sha256').hexdigest()


def sha(value):
    return hashlib.sha256(value.encode('utf-8')).hexdigest()


def text(file):
    return file.read_text(encoding='utf-8-sig')


def downstream(data, change, name):
    mark = '+++ b/' + name + '\n'
    require(change.count(mark) == 1, 'Missing source change for ' + name)
    part = change.split(mark)[1].split('\n--- ', 1)[0] + '\n'
    for group in ('\n' + part).split('\n@@ ')[1:]:
        rows = group.split('\n', 1)[1].splitlines(keepends=True)
        old = ''.join(row[1:] for row in rows if row[0] in ' -')
        new = ''.join(row[1:] for row in rows if row[0] in ' +')
        require(old and old in data, 'Changed host near ' + name)
        data = data.replace(old, new, 1)
    return data


def stage_sources(stage):
    receipt = json.loads(text(stage / 'receipt.json'))
    require(all(receipt[k] == PIN[k] for k in ('package', 'map_sha256', 'manifest_sha256')),
            'Use the original #203 output for the surveyed H01')
    plan = SOURCE + 'MeridianPassage/H01Plan.inl'
    require(sha(text(stage / plan)) == receipt['outputs'][plan], 'Private air plan changed')
    delta = text(HERE / 'Road.patch')
    result = {}
    for name, expected in (PIN['inputs'] | PIN['unchanged']).items():
        source = text(stage / name)
        require(sha(source) == expected and receipt['outputs'][name] == expected,
                'Use the unmodified #203 stage, then reconcile private edits on ' + name)
        if name in PIN['inputs']:
            result[name] = downstream(source, delta, name)
            require(sha(result[name]) == PIN['outputs'][name], 'Unexpected road delta on ' + name)
    for name in ('H01Road.h', 'H01Road.cpp'):
        result[SOURCE + 'MeridianRoadPassage/' + name] = text(HERE / name)
    return result


def road_data(path):
    require(digest(path) == PIN['manifest_sha256'], 'Changed original pack_EastReachesM02 manifest')
    service = json.loads(text(path))['service']
    hubs, rows = service['hubs'], service['navigation']
    require([h['id'] for h in hubs] == KEYS and 6 <= len(rows) <= 25000, 'Different city graph')
    courts = [[*h['centre'], h['yaw']] for h in hubs]
    for row in rows:
        require(len(row) == 8 and all(math.isfinite(f) and abs(f) <= 3500 for f in row[:2]) and
                all(type(k) is int and -1 <= k < len(rows) for k in row[2:]), 'Invalid street row')
    for col in range(2, 8):
        require(sum(row[col] == i for i, row in enumerate(rows)) == 1, 'Uncertain court entrance')
    code = sha(json.dumps([courts, rows], separators=(',', ':'), allow_nan=False))
    return courts, rows, code


def accept(path, approved, signature):
    require(bool(path) == bool(approved), 'Supply both --report and --reviewed-sha256 or neither')
    if not path:
        return ''
    raw = path.read_bytes()
    require(0 < len(raw) < 1024 * 1024 and hashlib.sha256(raw).hexdigest() == approved,
            'Receipt is different from the reviewed bytes')
    doc = json.loads(raw.decode('utf-8-sig'))
    require(doc['schema'] == 1 and doc['service_released'] is False and
            all(doc.get(k) == v for k, v in signature.items()), 'Wrong world, graph or implementation')
    expected = [(a, b) for a in range(6) for b in range(6) if a != b]
    require(doc['passed'] == 30 and len(doc['pairs']) == 30, 'All 30 ordered routes must pass')
    for (a, b), row in zip(expected, doc['pairs'], strict=True):
        require((row['from'], row['to']) == (a, b) and row['clear'] is True and 'failure' not in row,
                'Missing, duplicated or blocked leg')
        length, ride, skip = row['length_cm'], row['ride_steps'], row['skip_steps']
        require(math.isfinite(length) and 3000 <= length <= 900000 and
                all(type(n) in (int, float) and math.isfinite(n) and n == int(n) for n in (ride, skip)) and
                ride * 24 + .001 >= length and skip * 87 + .001 >= length and
                (ride - 1) * 10 < length + .001 and (skip - 1) * 36 < length + .001 and
                row['contact_samples'] == 5 * (ride + skip), 'Incomplete ground and sweep coverage')
    return approved


def table(courts, rows, sig, grant):
    out = ['// Private original graph. Do not publish.', 'namespace H01RoadPlan', '{']
    for name, value in [('MapHash', sig['map_sha256']), ('ManifestHash', sig['manifest_sha256']),
                        ('Implementation', sig['source_sha256']), ('GraphHash', sig['graph_sha256']),
                        ('Grant', grant)]:
        out.append('static constexpr TCHAR ' + name + '[]=TEXT("' + value + '");')
    out += ['static constexpr double Courts[6][3]={']
    out += ['    {' + ','.join(map(str, row)) + '},' for row in courts]
    out += ['};', 'struct FRow { double X,Y; int32 Next[6]; };', 'static constexpr FRow Rows[]={']
    out += ['    {' + ','.join(map(str, row[:2])) + ',{' + ','.join(map(str, row[2:])) + '}},'
            for row in rows]
    return '\n'.join(out + ['};', '}', ''])


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--air', required=True, type=Path, help='Unmodified private #203 stage')
    p.add_argument('--manifest', required=True, type=Path)
    p.add_argument('--content', required=True, type=Path, help='Isolated H01 Content')
    p.add_argument('--out', required=True, type=Path, help='Fresh sibling directory')
    p.add_argument('--report', type=Path)
    p.add_argument('--reviewed-sha256')
    opt = p.parse_args()
    stage, manifest, content, out = [v.resolve() for v in (opt.air, opt.manifest, opt.content, opt.out)]
    require(not out.exists() and all(not out.is_relative_to(root)
            for root in (stage, content.parent, manifest.parent, HERE.parents[1])), 'Use a new folder outside the donors')
    level = content / (PIN['package'].removeprefix('/Game/') + '.umap')
    require(digest(level) == PIN['map_sha256'], 'Different native H01 level')
    result = stage_sources(stage)
    courts, rows, city = road_data(manifest)
    signature = {k: PIN[k] for k in ('map_sha256', 'manifest_sha256')}
    hashes = PIN['unchanged'] | {k: sha(v) for k, v in result.items()}
    signature.update(source_sha256=sha(json.dumps(hashes, sort_keys=True)), graph_sha256=city)
    grant = accept(opt.report, opt.reviewed_sha256, signature)
    result[SOURCE + 'MeridianRoadPassage/H01RoadPlan.inl'] = table(courts, rows, signature, grant)
    args = '-EBMMeridianBus -EBMH01Road=' + grant if grant else '-EBMH01RoadSurvey'
    result['additional-args.txt'] = args + '\n'
    info = dict(signature, reviewed=grant, air=PIN['air'], files={k: sha(v) for k, v in result.items()})
    result['road-receipt.json'] = json.dumps(info, indent=2) + '\n'
    out.mkdir(parents=True, exist_ok=False)
    for name, data in result.items():
        item = out / name
        item.parent.mkdir(parents=True, exist_ok=True)
        with item.open('xb') as handle:
            handle.write(data.encode('utf-8'))
    print('Private source delta only. Append to the matching #203 isolated arguments:', args)


if __name__ == '__main__':
    main()

