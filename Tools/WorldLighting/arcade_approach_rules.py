"""Repair only the exact authored Rivercrest approach fixtures. cm, lm, K."""
import math
import re

FOLDER = 'Northern Reach/Valley Theme Park/Rivercrest Arcade/Lighting'
TAGS = {'EBM_RIVERCREST_ARCADE_GEOMETRY', 'EBM_VALLEYPARK'}
LENS_MATERIAL = '/Game/Generated/ValleyPark/Arcade/M_RivercrestArcade_Amber.M_RivercrestArcade_Amber'
STAND_MATERIAL = '/Game/Generated/ValleyPark/Arcade/M_RivercrestArcade_Metal.M_RivercrestArcade_Metal'


def vec(p):
    return isinstance(p, list) and len(p) == 3 and all(type(x) in (float, int) and math.isfinite(x) and abs(x) < 1e8 for x in p)


def match(row, kind):
    # Unreal may suffix a duplicate label with a number. Scope by actual
    # original folder, tags, material, and authored dimensions as well.
    if not re.fullmatch(r'Arcade approach lamp '+kind+r'(?:[ _]?[0-9]+)?', row.get('label','')):
        return False
    size = [36, 36, 33] if kind == 'lens' else [15, 15, 325]
    material = LENS_MATERIAL if kind == 'lens' else STAND_MATERIAL
    return (row.get('folder') == FOLDER and TAGS.issubset(row.get('tags', []))
            and row.get('material') == material and row.get('mesh') == '/Engine/BasicShapes/Cube.Cube'
            and vec(row.get('position')) and vec(row.get('size'))
            and all(abs(a-b) <= 1.5 for a,b in zip(row['size'],size)))


def plan(rows, lights):
    if any(not vec(l.get('location_cm')) for l in lights):
        raise ValueError('Invalid local light inventory')
    poles = [r for r in rows if match(r, 'stand')]
    lenses = [r for r in rows if match(r, 'lens')]
    if not lenses: raise ValueError('No exact existing approach lamp lenses found')
    if len({r['path'] for r in lenses+poles}) != len(lenses+poles):
        raise ValueError('Duplicate actor paths')
    out=[]; used=set()
    for lens in sorted(lenses,key=lambda r:r['path']):
        p=lens['position']
        pairs=[a for a in poles if math.hypot(a['position'][0]-p[0],a['position'][1]-p[1])<=3
               and abs(p[2]-a['position'][2]-169)<=3]
        row={'lens':lens['path'],'position_cm':[p[0],p[1],p[2]-20], 'status':'candidate'}
        if len(pairs)!=1 or pairs[0]['path'] in used:
            row['status']='support_review'
        else:
            pole=pairs[0];used.add(pole['path']);row['stand']=pole['path']
            row['base_cm']=[pole['position'][0],pole['position'][1],pole['position'][2]-162.5]
            # Treat off lights as existing, and reject nearby coverage to
            # avoid duplicating a successor developer's more generous lamp.
            near=[l for l in lights if math.dist(l['location_cm'],row['position_cm'])<=250]
            if near: row['status']='existing_light_review'
        out.append(row)
    # Reject coincident candidates even if the source has separate actor IDs.
    for r in out:
        if r['status']=='candidate' and any(q is not r and math.dist(r['position_cm'],q['position_cm'])<100 for q in out):
            r['status']='duplicate_review'
    return out
