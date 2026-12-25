"""S01. Original weather geometry. Source dimensions in centimetres."""
from math import cos, sin, tau

PAINT = {
    'water': '76bedc', 'glint': 'c4edff', 'foam': 'e8fbff',
    'snow': 'eaf6ff', 'shadow': 'b0cfe9', 'frost': 'fcffff',
    'bark': '763923', 'amber': 'fca822', 'edge': 'ffd864',
    'rust': 'd24b1d', 'wine': 'ac2824', 'vein': 'ffbe4f',
    'petal': 'ffb3c0', 'tip': 'fff2f0', 'rose': 'f37d9f'
}
GLOW = {'glint': .013, 'foam': .006, 'frost': .004}


def drop(f):
    # Local +Z is the direction of travel. Narrow tail, bright leading tip.
    m = f.Mesh()
    m.tube((0, 0, -10), (0, 0, 4), .038, 'water', 4, .18)
    m.tube((0, 0, 4), (0, 0, 6), .18, 'glint', 4, .066)
    return m


def ripple(f):
    m = f.Mesh()
    for begin, end, length in [(0., .27, 6), (.31, .53, 5), (.57, .96, 9)]:
        p = [(cos(tau*(begin+(end-begin)*i/length)), sin(tau*(begin+(end-begin)*i/length)))
             for i in range(length+1)]
        m.band(f.ring(p, .11, factor=8.8), f.ring(p, .18, factor=8.1), 'glint', False)
        m.band(f.ring(p, .18, factor=8.1), f.ring(p, .03, factor=7.7), 'water', False)
    for x, y in ((2.2, .4), (-1.3, -1.1), (-.6, 1.5)):
        m.tube((x, y, .08), (x*1.46, y*1.46, 2.25), .29, 'foam', 4, .045)
    return m


def crystal(f):
    m = f.Mesh()
    # Faceted six-point silhouette. Each side is a real folded surface.
    rim = [(r*cos(tau*i/12.), r*sin(tau*i/12.), .08*(i%3))
           for i in range(12) for r in [1.05 if i%2 == 0 else .46]]
    for a, b in zip(rim, rim[1:]+rim[:1]):
        m.face([(0, 0, .41), a, b], 'frost')
        m.face([(0, 0, -.25), b, a], 'snow')
    return m


def drift(f):
    m = f.Mesh()
    for x, y, width, depth, height, phase in [
        (-4, 0, 35, 21, 4, .7), (17, 11, 16, 12, 3, .2),
        (-23, -10, 15, 14, 2, .43), (26, -8, 11, 7, 2, .98),
        (-24, 15, 8, 6, 1.7, .1), (38, -2, 4, 4, .9, .5)
    ]:
        outline = []
        for i in range(14):
            a = tau*i/14
            r = 1.+.07*cos(3*a+phase)-.12*sin(5*a-2*phase)
            outline.append((r*width*cos(a), r*depth*sin(a)))
        outer = f.ring(outline, -.7, x, y)
        low = f.ring(outline, .21*height, x, y, .93)
        top = f.ring(outline, .85*height, x-1, y, .6)
        m.band(outer, low, 'shadow')
        m.band(low, top, 'snow')
        for a, b in zip(top, top[1:]+top[:1]):
            m.face([(x-1., y+1., height), a, b], 'frost')
    return m


def folded(f, ribs, base, mid, high):
    # A ridge along the spine and a turned lip on either side.
    m = f.Mesh()
    for s in (-1., 1.):
        for i, (a, b) in enumerate(zip(ribs, ribs[1:])):
            x, w, z, lift = a
            xx, ww, zz, lift2 = b
            p = [(x, 0., z), (xx, 0., zz), (xx, ww*s, zz+lift2), (x, w*s, z+lift)]
            if s < 0:
                p.reverse()
            colour = high if i == len(ribs)-2 else mid if i%3 or s > 0 else base
            m.face(p, colour)
            m.face([(u, v, h-.045) for u, v, h in reversed(p)], base)
    return m


def maple(f):
    ribs = [(-5, .35, -.4, .1), (-5.6, 3.7, -.3, .85), (-3.8, 2.8, 0, .3),
            (-3.45, 4.15, .1, .8), (-2.5, 3.3, .2, .67), (.25, 5.9, .33, .65),
            (-.2, 3.6, .44, .3), (1.1, 4.1, .5, .1), (.8, 2.1, .61, -.28),
            (3.5, 2.6, .76, -.52), (2.9, 1.15, .9, -.41), (6., .04, 1.5, .05)]
    m = folded(f, ribs, 'rust', 'amber', 'edge')
    m.tube((-8.3, 0., -1.1), (-4., 0., -.05), .115, 'bark', 5, .08)
    for start, end in [((-4, 0, .02), (3.8, 0, 1.12)), ((-4, 0, .02), (-.1, 5.4, .95)),
                       ((-4, 0, .02), (-.1, -5.4, .95))]:
        m.tube(start, end, .07, 'vein', 4, .022)
    return m


def rowan(f):
    shape = [(-5., .1, .38, 0), (-4., 1.3, .08, .48), (-2., 1.8, -.38, .94),
             (.5, 2.05, -.48, 1.21), (2.4, 1.48, -.22, .9), (4.6, .06, .63, .05)]
    m = folded(f, shape, 'wine', 'rust', 'amber')
    m.tube((-7., 0., .9), (-3., 0., .03), .096, 'bark', 4, .042)
    return m


def blossom(f):
    return folded(f, [(-2.3, .13, .27, .06), (-.2, 1.4, -.28, .38),
                      (1.1, 1.8, -.14, .7), (1.9, 1.35, .32, .72),
                      (2.22, .36, .52, .56)], 'rose', 'petal', 'tip')


def make(f):
    parts = {'Drop':drop(f), 'Ripple':ripple(f), 'Flake':crystal(f), 'Drift':drift(f),
             'Maple':maple(f), 'Rowan':rowan(f), 'Blossom':blossom(f)}
    for part in parts.values():
        part.points = [(x*.01, y*.01, z*.01) for x, y, z in part.points]
    return parts

