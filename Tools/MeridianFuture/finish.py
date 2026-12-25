"""Meridian exterior design, in #101 local metres. Original profiles and signage."""
from math import cos, sin, pi, tau, sqrt
from forms import PAINT, GLOW, ring, rounded, circle, add, mul, sub, cross, norm
from plan import offset

# sRGB for direct and indirect light. Alpha encodes the lens response, never opacity.
PALETTE = dict(PAINT, porcelain='e3eff4', enamel='f5f5ef', satin='93afbd',
               titanium='4b6479', ink='101c35', cold='123055', reef='196885',
               cobalt='195499', petrol='10516b', bluefog='46749a', iris='5348a8',
               midnight='15315b', rail='92a2ae', spruce='15634e', tea='5b9d48',
               juniper='357940', spring='8abe52', maple='bf4f43', petal='ffabc7',
               azalea='ce5273', butter='ffe5ac', honey='ffa746', aqua='34f3ff',
               citron='c8ff66', blossom='ff599e', lilac='ac8cff', skybeam='479bff',
               jade='4cffbd', ember='ff795d', snow='e2fbff', daylamp='ffedc7',
               ripples='127b94', tyre='22293a', darkroad='253448')
MASK = dict(GLOW, butter=.52, honey=.74, aqua=.89, citron=.61, blossom=.91,
            lilac=.88, skybeam=.84, jade=.69, ember=.79, snow=.66, daylamp=.36)
# No brand logos. Facade, secondary glass, route colour, contrast, canopy species.
WARDS = {
    'mills':   ('petrol', 'bluefog', 'honey', 'aqua',    'maple'),
    'weavers': ('cobalt', 'reef',    'aqua',  'butter',  'petal'),
    'kilns':   ('cold',   'cobalt',  'ember', 'snow',    'maple'),
    'academy': ('reef',   'bluefog', 'jade',  'skybeam', 'spring'),
    'water':   ('petrol', 'reef',    'aqua',  'blossom', 'petal'),
    'canopy':  ('cold',   'petrol',  'jade',  'citron',  'tea'),
    'pearl':   ('cobalt', 'bluefog', 'lilac', 'aqua',    'petal'),
    'port':    ('reef',   'cobalt',  'aqua',  'honey',   'spruce'),
    'orbit':   ('midnight','cobalt', 'skybeam','lilac',  'spring'),
    'zenith':  ('cold',   'iris',    'blossom','aqua',   'petal'),
    'bay':     ('bluefog','petrol',  'honey', 'jade',    'juniper'),
}


def place(target, source, pos, yaw):
    for k, mesh in source.items():
        target[k].paste(mesh, pos, yaw)


def step_frame(origin, yaw):
    def local(x, y, z):
        return (*offset(origin, yaw, x, y), z)
    return local


def ribbon(m, path, radius, paint, sides=6):
    """Swept strut with continuous rings. Avoids an end cap at each bend."""
    closed = path[0] == path[-1]
    rows = []
    before = None
    for i, p in enumerate(path):
        prev = path[i-1] if i else path[-2] if closed else p
        after = path[i+1] if i+1 < len(path) else path[1] if closed else p
        t = norm(sub(after, prev))
        # Parallel-transport an orthogonal normal for steeply spiralling lines.
        n = before if before is not None else ((1, 0, 0) if abs(t[2]) > .92 else (0, 0, 1))
        u = norm(cross(t, n))
        v = norm(cross(u, t))
        before = v
        rows.append([add(p, add(mul(v, x), mul(u, y))) for x, y in circle(radius, radius, sides)])
    if closed:
        rows[-1] = rows[0]
    m.loft(rows, paint, not closed)


def crown(m, pos, r, species, seed=0):
    """Pruned cloud tree with a visible trunk and three offset evergreen pads."""
    x, y, z = pos
    m.tube((x, y, z), (x+r*.12, y, z+1.54*r), r*.105, 'charbrick', 6, r*.048)
    for j in range(3):
        a = seed*1.37 + j*2.3
        h = z + (1.04+j*.34)*r
        k = (.59-.16*j)*r
        cx, cy = x+k*cos(a), y+k*sin(a)
        m.tube((x+.08*r, y, h-.38*r), (cx, cy, h), .056*r, 'charbrick', 5, .034*r)
        p = circle((.75-.093*j)*r, (.60-.06*j)*r, 7)
        m.loft([ring(p, h-r*.1, cx, cy, .6), ring(p, h+.045*r, cx, cy),
                ring(p, h+r*.44, cx, cy, .48)], species if j else 'juniper')


def rail(m, outer, inner, base, top, paint):
    """Closed hollow horizontal band. No interior disc across an opening."""
    out = (ring(outer, base), ring(outer, top))
    ins = (ring(inner, base), ring(inner, top))
    for a, b in ((out[0], out[1]), (ins[1], ins[0]), (out[1], ins[1]), (ins[0], out[0])):
        m.band(a, b, paint)


# Drawn as original strokes in a 10 by 10 cell. Rendered in geometry so the
# game never relies on a platform font's Japanese coverage. Screen right is
# +Y when the viewer looks along the parcel's +X axis.
KANA = {
    'ミ': [((2,1),(8,2.6)), ((2,4),(7.5,5.6)), ((1.6,7.1),(8.4,9))],
    'ラ': [((2,1.3),(8,1.3)), ((1,3.8),(8.7,3.8),(7.7,6.7),(5.9,8.2),(3.3,9.1))],
    'イ': [((8.7,.9),(5.3,4),(1,6.1)), ((5.4,4),(5.4,9.4))],
    'ヒ': [((2,.8),(2,7.6),(2.8,8.4),(8.6,8.4)), ((2,4.9),(5,4),(8.1,2.4))],
    'カ': [((.9,3),(8.5,3),(8,7.3),(7.4,9),(5.9,8.5)),
           ((4.4,.6),(4,4.6),(3,7),(1,9))],
    'リ': [((2.6,.9),(2.6,5.4)), ((7.1,.7),(7,5.6),(6.1,7.5),(3.6,9.2))],
    'ソ': [((1.2,1.5),(3,4.9)), ((8.7,1.3),(7.4,5.4),(5.6,7.6),(2.7,9))],
    'フ': [((1.1,1.8),(8.6,1.8),(7.6,5),(5.5,7.6),(2.5,9.1))],
    'ェ': [((2.4,4.3),(7.6,4.3)), ((5,4.3),(5,8.5)), ((1.3,8.5),(8.7,8.5))],
    'ネ': [((4.2,.4),(6,1.4)), ((1.3,2.8),(8,2.8),(5,5.9),(.6,7.9)),
           ((5,5.9),(5,9.7)), ((6.8,5.8),(9.4,7.6))],
    'オ': [((1,3),(9,3)), ((6.8,.5),(6.8,9),(5.4,8.8)), ((6.4,3),(4.3,5.8),(1,7.9))],
    'ン': [((1.2,1.5),(4.1,3.4)), ((1.5,8.8),(4.7,7.7),(7.1,5.6),(9,2.2))],
}


def lightbox(m, at, word, size, paint):
    x, y, z = at
    high = (len(word)*1.17+.36)*size
    m.box((x,y,z), (.22, size*1.22, high), 'ink')
    for side in (-1, 1):
        m.box((x-.115, y+side*size*.588, z), (.055, .046, high-.07), paint)
        m.box((x-.114, y, z+side*(high/2-.04)), (.045, 1.18*size, .066), 'satin')
    for i, glyph in enumerate(word):
        mid = z+((len(word)-1)*.5-i)*1.17*size
        for stroke in KANA[glyph]:
            pts = [(x-.136, y+(u-5)*size*.1, mid+(5-v)*size*.1) for u,v in stroke]
            for a,b in zip(pts,pts[1:]):
                # A single chamfered stroke, raised off its enamel backing.
                m.tube(a,b,.042*size,paint,5)

