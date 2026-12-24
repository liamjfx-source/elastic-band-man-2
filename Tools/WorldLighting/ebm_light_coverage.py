"""Conservative fixture layout for measured, explicitly approved untreated rooms.
Centimetres, lumens, kelvin. No Unreal dependency; no claim of measured lux.
"""
import math
import re

PROFILES = {
    'home': (2850, 700, 300, 42, 42),
    'hotel': (2900, 900, 300, 45, 45),
    'retail': (3500, 1800, 300, 90, 28),
    'ski_hire': (3500, 1800, 300, 100, 24),
    'hospital': (4000, 1800, 300, 60, 60),
    'ward': (3700, 1000, 300, 60, 60),
    'corridor': (3500, 900, 300, 70, 22),
    'arcade': (3500, 1200, 300, 60, 60),
    'workshop': (4000, 1400, 300, 90, 24),
}
ID = re.compile(r'[a-zA-Z0-9][a-zA-Z0-9_.-]{0,79}\Z')


def vector(v, n):
    return isinstance(v, list) and len(v) == n and all(type(x) in (int, float) and math.isfinite(x) and abs(x) <= 1e8 for x in v)


def inside(p, bounds, padding=0):
    return all(bounds[i]-padding <= p[i] <= bounds[i+3]+padding for i in range(3))


def intersects(a, b):
    return all(a[i] < b[i+3] and b[i] < a[i+3] for i in range(3))


def decision(room, lights, tier='desktop'):
    """Only empty, surveyed rectangular rooms with an independent constant circuit.
    Other rooms remain in the inventory, not silently replaced or declared complete.
    """
    def hold(reason): return {'id': room.get('id'), 'status': reason, 'fixtures': []}
    if not isinstance(room.get('id'), str) or not ID.fullmatch(room['id']):
        raise ValueError('Room ID must be stable ASCII')
    if room.get('status') == 'accepted': return hold('preserve_accepted')
    if room.get('status') != 'untreated' or room.get('approved') is not True:
        return hold('survey_or_approval_pending')
    if room.get('existing_fittings') != 'none':
        return hold('existing_fitting_review')
    if room.get('circuit') != 'independent_always_on':
        return hold('circuit_review_required')
    if room.get('shape') != 'flat_rectangular' or room.get('profile') not in PROFILES:
        return hold('specialist_layout_required')
    b = room.get('bounds_cm')
    if not vector(b, 6) or any(b[i+3] <= b[i] for i in range(3)):
        return hold('invalid_bounds')
    if not all(isinstance(room.get(k), str) and room[k] for k in ('floor_actor', 'ceiling_actor')):
        return hold('missing_support_identity')
    # Off, manually controlled, scheduled and previously placed lights also count.
    # Treat ambiguous spill from adjacent rooms as a review, never automatic duplication.
    for light in lights:
        p, radius = light.get('location_cm'), light.get('radius_cm')
        if not vector(p, 3) or not isinstance(radius, (int, float)) or not math.isfinite(radius) or radius < 0:
            return hold('invalid_light_inventory')
        if inside(p, b, 25): return hold('existing_light_preserved')
        if radius and all(b[i]-radius <= p[i] <= b[i+3]+radius for i in range(3)):
            return hold('nearby_light_review')
    k, lumens, spacing, w, d = PROFILES[room['profile']]
    dx, dy, dz = (b[i+3]-b[i] for i in range(3))
    if dz < 244 or dx < w+100 or dy < d+100:
        return hold('headroom_or_fit_review')
    # Full ceiling housing occupies 10 cm, lower lens 4 cm. 2.3m clear minimum.
    nx, ny = max(1, math.ceil(dx/spacing)), max(1, math.ceil(dy/spacing))
    cap = 24 if tier == 'desktop' else 4
    if nx*ny > cap: return hold('split_into_measured_zones')
    fixtures=[]
    for ix in range(nx):
        for iy in range(ny):
            x=b[0]+dx*(ix+.5)/nx; y=b[1]+dy*(iy+.5)/ny
            fixtures.append(dict(id=f"{room['id']}.{ix+1}.{iy+1}",
                position_cm=[x,y,b[5]-14], dimensions_cm=[w,d,10], kelvin=k,
                lumens=lumens, radius_cm=min(500, max(250, dz*1.6)),
                shadowed=(tier=='desktop' and ix==nx//2 and iy==ny//2)))
    return {'id':room['id'], 'status':'candidate', 'fixtures':fixtures}


def plan(rooms, lights, tier='desktop'):
    if tier not in ('desktop','reduced'): raise ValueError('Invalid tier')
    if not isinstance(rooms,list) or not isinstance(lights,list): raise ValueError('Invalid inventory')
    seen=set(); result=[]
    if any(not isinstance(r,dict) for r in rooms) or any(not isinstance(l,dict) for l in lights): raise ValueError('Invalid record')
    for room in rooms:
        if room.get('id') in seen: raise ValueError('Duplicate room ID')
        seen.add(room.get('id'))
        out=decision(room,lights,tier)
        if out['status']=='candidate':
            b=room['bounds_cm']
            if any(other is not room and vector(other.get('bounds_cm'),6) and intersects(b,other['bounds_cm']) for other in rooms):
                out={'id':room['id'],'status':'overlapping_room_review','fixtures':[]}
        result.append(out)
    return result
