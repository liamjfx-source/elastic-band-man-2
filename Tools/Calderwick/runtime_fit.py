"""Merge an isolated runtime capture with the editor's site evidence.

No Unreal dependency. Keep all inputs and output in a private, per-map
working directory. The generated proposal never grants its own clearances.
"""
import argparse
import hashlib
import json
import math
from pathlib import Path

ROOT=Path(__file__).resolve().parents[2]
FIELDS=('left','lane_left','centre','lane_right','right')

def read(path):
    return json.loads(path.read_text(encoding='utf-8-sig'))

def digest(path):
    return hashlib.sha256(path.read_bytes()).hexdigest()

def save(path,data):
    with path.open('x',encoding='utf8') as f:
        json.dump(data,f,indent=2,ensure_ascii=False,allow_nan=False)
        f.write('\n')

def number(x):
    return type(x) in (float,int) and math.isfinite(x)

def native(work):
    proposal=read(work/'request.json')
    survey=read(work/'survey.json')
    probe=read(work/'probe.json')
    play=read(work/'runtime.json')
    link=dict(source=survey['source'],source_sha256=survey['source_sha256'],
              request_sha256=digest(work/'request.json'),editor_sha256=digest(work/'survey.json'),
              datum=proposal['origin_cm'][2])
    if (survey.get('request_sha256')!=link['request_sha256'] or
        any(data.get(k)!=v for data in (probe,play) for k,v in link.items())):
        raise ValueError('Inconsistent donor, request, datum or survey. Recapture the combined map.')
    if not play.get('old_road_markers') or play.get('b1_lifts',0)<2 or not play.get('actors'):
        raise ValueError('Runtime map must include both B1 terminals and the earlier boulevard.')
    if not number(play.get('world_seconds')) or play['world_seconds']<24.:
        raise ValueError('Capture must run after the combined world has started.')
    coords={point[0]:point[1:] for point in probe['probes']}
    samples={}
    if len(coords)!=len(probe['probes']):raise ValueError('Duplicate probe ID')
    for item in play['samples']:
        key=item['id']
        if key in samples or key not in coords:raise ValueError('Unexpected hit key '+key)
        if any(not number(item[k]) or abs(item[k]-target)>.015
               for k,target in zip(('x','y'),coords[key])):
            raise ValueError('Different world station '+key)
        if type(item['hit']) is not bool:raise ValueError('Missing collision result '+key)
        if item['hit']:
            if not (number(item.get('normal')) and number(item.get('z')) and item.get('label')):
                raise ValueError('Incomplete height result '+key)
        samples[key]=item if item['hit'] else None
    if coords.keys()!=samples.keys():raise ValueError('Partial capture. Capture all cells in one session.')
    rows=[]
    grade=[]
    shifts=[]
    def height(hit):return round(hit['z'],5) if hit else None
    if len(proposal['approach'])!=len(survey['samples']):raise ValueError('Incomplete editor approach')
    for i,station in enumerate(proposal['approach']):
        row={k:samples[f'road.{i}.{k}'] for k in FIELDS}
        if i==0:
            for j in range(11):
                k='seam'+str(j)
                hit=samples['road.0.'+k]
                if (not hit or hit['normal']<.65 or
                    not (hit.get('road') or hit.get('walk'))):
                    raise ValueError(f'Confirm the #37 road or shoulder surface at station {j}.')
                row[k]=hit
            if not row['centre'] or not row['centre']['road'] or row['centre']['normal']<.84:
                raise ValueError('First station must land on the #37 road itself')
        rows.append({**station,**row})
        for key,hit in row.items():
            before=survey['samples'][i][key]
            if bool(before)!=bool(hit) or (hit and abs(before['z']-hit['z'])>.05):
                shifts.append(dict(station=i,column=key,editor_z=height(before),runtime_z=height(hit)))
        fitted=dict(**station,road_z=height(row['centre']),left_z=height(row['left']),right_z=height(row['right']))
        if not i:fitted['seam_z']=[height(row['seam'+str(j)]) for j in range(11)]
        grade.append(fitted)
    grid=[hit for k,hit in samples.items() if k.startswith('grid.') and hit]
    marks=[dict(name=tag,design=p,highest=samples[f'anchor.{i}'])
           for i,(tag,p) in enumerate(proposal['anchors'])]
    return dict(schema=1,**link,probe_sha256=digest(work/'probe.json'),
                runtime_sha256=digest(work/'runtime.json'),samples=rows,
                changes=shifts,approach=grade,grid_hits=grid,landmarks=marks,
                old_road_markers=play['old_road_markers'],b1_lifts=play['b1_lifts'],
                former_combat_markers=play.get('former_combat_markers'))

def draft(work):
    if work.is_relative_to(ROOT):raise ValueError('Use a fresh private folder outside Git')
    report=work/'live_profile.json'
    dest=work/'site.json'
    if report.exists() or dest.exists():raise FileExistsError('Do not overwrite a reviewed profile')
    live=native(work)
    save(report,live)
    site=read(work/'site_editor.json')
    if site['survey_sha256']!=live['editor_sha256']:raise ValueError('Draft belongs to another map')
    site.update(approach=live['approach'],reviewed_by='',verified_surface='',runtime_reviewed=False,
                support_base_m=None,support_reviewed=False,
                probe_sha256=live['probe_sha256'],runtime_sha256=live['runtime_sha256'],
                live_profile_sha256=digest(report))
    for field in ('meridian_clear','underground_clear','airspace_clear','freight_retained',
                  'footprint_clear','corridor_reviewed','resort_clear'):
        site[field]=False
    save(dest,site)
    print('Review both actor inventories and',len(live['changes']),'road differences before fitting',dest)

if __name__=='__main__':
    parser=argparse.ArgumentParser(description=__doc__)
    parser.add_argument('work',type=Path)
    draft(parser.parse_args().work.resolve())
