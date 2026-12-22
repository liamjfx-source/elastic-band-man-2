"""Original bakery counter stock. Blender units are centimetres.

Each removable display has its own bottom pivot. Scratches in the crust, folded
pastry ridges and the flutes on the tarts are modelled into the food's surface.
"""
from math import cos, pi, sin, tau
from random import Random

from mathutils import Vector
import numpy as np
from PIL import Image, ImageDraw

import kit as k


def _oven(kind, seed):
    """Bake grain into UVs following the actual stations used by the meshes.

    The split opens out over the crown and runs out in a point. Bake colour
    falls away under the loaf. Flour collects unevenly on the outer skin.
    """
    rng = np.random.default_rng(seed)
    w, h = 192, 128

    def noise(x, y):
        field = rng.normal(size=(y, x)).astype("f")
        return np.asarray(Image.fromarray(field).resize((w, h), Image.Resampling.BICUBIC))

    def saturate(x):
        return np.clip(x, 0, 1)

    def blend(base, colour, strength):
        return base + (colour-base)*saturate(strength)[..., None]

    a, u = np.mgrid[tau:0:128j, 0:1:192j]
    speck, tint, grain = noise(w, h), noise(9, 10), noise(52, 39)
    t = np.sin(a)
    if kind in ("Butter", "Amber"):
        # Nine rolled turns, each spanning four stations. Thin lines of
        # butter separate the darker egg wash and the exposed flakes.
        q = (35*u + .074*grain + .119*tint + .05*speck) % 4.
        shell = np.array([241., 157., 62.])
        rgb = blend(shell, [167, 57, 12] if kind == "Butter" else [139, 48, 12],
                    .18+t*.63+.14*tint+.09*grain)
        rgb = blend(rgb, [117, 45, 8], 1-1.59*np.minimum(q, 4-q))
        rgb = blend(rgb, [255, 204, 121], 1.07-1.21*abs(q-1.19))
        rgb = blend(rgb, [246, 179, 78], .6-3.45*abs(q-2.19))
        rgb = blend(rgb, [99, 40, 12], -t-.3)
        rgb += (speck*8+grain*7)[..., None]
    else:
        baton = kind == "Baton"
        station_count = {"Baton": 22, "Granary": 26, "Malt": 33}[kind]
        pitch = 6 if baton else 7
        origin = 3.56 if baton else 6.37
        if baton:
            t = -t
        q = station_count*u + .213*tint + .11*grain + .116*speck
        d = np.minimum.reduce([abs(q-origin-pitch*i) for i in range(4 if kind == "Malt" else 3)])
        size = saturate(1.28*t-.08+.067*grain)
        rim = np.abs(d-size*1.66)
        base = np.array([116., 52., 19.])
        crust = [199, 107, 39] if kind == "Granary" else [219, 133, 51]
        rgb = blend(base, crust, .73+t*.41+tint*.16)
        rgb = blend(rgb, [135, 48, 16], .48*t+.14*tint+.29*grain)
        rgb = blend(rgb, [102, 39, 16], (1.03-rim)*size)
        rgb = blend(rgb, [229, 149, 64], (1.64*size-d)*1.65)
        rgb = blend(rgb, [255, 213, 140], (1.17*size-d)*1.5)
        flour = .22 if kind == "Malt" else .046
        dust = (flour+.19*tint+.146*grain+.13*speck)*saturate(t+.68)*saturate(d-1.63*size)
        rgb = blend(rgb, [255, 238, 216], dust)
        rgb += (speck*10 + grain*11 + tint*6 - 54*(speck < -2.06))[..., None]
    rgb[-1] = rgb[0]
    image = Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8))
    return k.mat("Bake"+kind, "#bd7125", .42 if kind in ("Butter", "Amber") else .64, image=image)


def _palette():
    mat = k.mat
    return dict(
        oak=mat("BakeOak", "#a16139", .60, grain="wood"),
        ash=mat("BakeAsh", "#ca915d", .54, grain="wood"),
        lime=mat("BakeLime", "#d8a677", .59, grain="wood"),
        brass=mat("BakeBrass", "#d6a34d", .26, .84),
        enamel=mat("BakeEnamel", "#194748", .28),
        lip=mat("BakeLip", "#558082", .32),
        china=mat("BakeChina", "#f3ead7", .22),
        paper=mat("BakePaper", "#e5d6bd", .74, grain="paper"),
        kraft=mat("BakeKraft", "#bb8550", .78, grain="paper"),
        fold=mat("BakeFold", "#d5a269", .79, grain="paper"),
        shell=mat("BakeShell", "#c67829", .54, grain="skin"),
        flake=mat("BakeFlake", "#eda346", .49, grain="skin"),
        jam=mat("BakeJam", "#8f1823", .42),
        icing=mat("BakeIcing", "#fff5e2", .36, grain="fine"),
        cherry=mat("BakeCherry", "#c51e31", .24, grain="skin"),
        glaze=mat("BakeGlaze", "#e1363b", .23, grain="skin"),
        crust=mat("BakeCrust", "#bd6d29", .56, grain="skin"),
        oat=mat("BakeOat", "#eec380", .69, grain="fine"),
        pepita=mat("BakePepita", "#745531", .58, grain="fine"),
        granary=_oven("Granary", 23),
        malt=_oven("Malt", 34),
        baton=_oven("Baton", 47),
        butter=_oven("Butter", 58),
        amber=_oven("Amber", 75),
    )


def _wrap(name, rings, skin, ends):
    n, m = len(rings[0]), len(rings)-1
    cap = [(.5+.45*cos(j*tau/n), .5+.45*sin(j*tau/n)) for j in range(n)]
    uv = [list(reversed(cap))]
    for i in range(m):
        for j in range(n):
            uv.append([(i/m, j/n), (i/m, (j+1)/n), ((i+1)/m, (j+1)/n), ((i+1)/m, j/n)])
    return _loft(name, rings, [skin]*m, ends, ends, uv+[cap])


def _loft(name, rings, paints, bottom, top, uvs=None):
    """Loft closed sections CCW viewed from the last end, including two caps."""
    n = len(rings[0])
    points = [v for row in rings for v in row]
    faces = [tuple(reversed(range(n)))]
    slots = [bottom]
    for i, colour in zip(range(0, len(points)-n, n), paints, strict=True):
        for j in range(n):
            a, b = i+j, i+(j+1) % n
            faces.append((a, b, b+n, a+n))
            slots.append(colour)
    faces.append(tuple(range(len(points)-n, len(points))))
    slots.append(top)
    obj = k.mesh(name, points, faces, bottom, smooth=True, uvs=uvs)
    indices = {bottom: 0}
    for face, paint in zip(obj.data.polygons, slots, strict=True):
        if paint not in indices:
            indices[paint] = len(indices)
            obj.data.materials.append(paint)
        face.material_index = indices[paint]
    obj.data.polygons[0].use_smooth = obj.data.polygons[-1].use_smooth = False
    return obj


def _round(profile, sides, name):
    rings = [[(r*cos(tau*j/sides), r*sin(tau*j/sides), h) for j in range(sides)]
             for r, h, _ in profile]
    return _loft(name, rings, [c for _, _, c in profile[:-1]], profile[0][2], profile[-1][2])


def _rounded_rect(w, d, r, z):
    return [(sx*(w/2-r) + r*cos((i+j/4)*pi/2),
             sy*(d/2-r) + r*sin((i+j/4)*pi/2), z)
            for i, (sx, sy) in enumerate([(1, 1), (-1, 1), (-1, -1), (1, -1)])
            for j in range(5)]


def _sourdough(p, rng, count):
    # The displaced stations on each side of a burst form the raised ear.
    profile = [(-.99, 0), (-.93, 0), (-.84, 0)]
    for i in range(count):
        centre = (i-(count-1)/2)*1.58/count+rng.uniform(-.017, .017)
        width = rng.uniform(.094, .124)
        for off, lift in [(-1., 0), (-.75, .42), (-.48, .04), (-.13, -.83),
                          (.48, -.47), (.85, .41), (1., 0)]:
            profile.append((centre+width*off, lift))
    profile.extend([(.84, 0), (.93, 0), (.99, 0)])
    rings = []
    length, breadth = rng.uniform(9.2, 9.88), rng.uniform(5.69, 6.2)
    height = rng.uniform(8.35, 9.65)
    phase = rng.random()*tau
    for u, lift in profile:
        w = (1-u*u)**.46
        b = max(0., .73-w)**2*.88
        ring = []
        for j in range(20):
            a = tau*j/20
            c, s = cos(a), sin(a)
            shift = (.24*c+.035*sin(phase+4*u))*(1-u*u)
            x = length*(u+shift)
            y = w*c*breadth*(1+.034*sin(phase+u*7+a*3))
            z = max(b, .412+.588*w*s)
            z = height*z + (lift+.16*sin(phase+3*a+5*u))*max(0., s)**1.2
            ring.append((x, y, z))
        rings.append(ring)
    return _wrap("Hand scored loaf", rings, p["granary" if count == 3 else "malt"], p["crust"])


def _seeds(loaf, p, rng):
    # Bind each kernel to an upward-facing triangle so it cannot float in a cut.
    loaf.data.calc_loop_triangles()
    centres, points, faces = [], [], []
    candidates = [tri for tri in loaf.data.loop_triangles if tri.normal.z > .67 and tri.area > .36]
    rng.shuffle(candidates)
    for tri in candidates:
        centre = sum((loaf.data.vertices[i].co for i in tri.vertices), Vector()) / 3.
        if any((c-centre).length < .74 for c in centres):
            continue
        normal = tri.normal
        angle = rng.uniform(0., tau)
        u = normal.cross(Vector((cos(angle), sin(angle), 0.))).normalized()
        v = normal.cross(u)
        u *= rng.uniform(.195, .309)
        v *= rng.uniform(.112, .158)
        n = len(points)
        points.extend((centre+u, centre+v, centre-u, centre-v, centre+normal*.107, centre-normal*.069))
        for j in range(4):
            a, b = n+j, n+(j+1) % 4
            faces.extend(((a, b, n+4), (b, a, n+5)))
        centres.append(centre)
        if len(centres) == 60:
            break
    obj = k.mesh("Seeded crown", points, faces, p["oat"], smooth=True)
    obj.data.materials.append(p["pepita"])
    for face in obj.data.polygons:
        face.material_index = int(face.index // 8 % 3 == 0)
    return obj


def _loaves(p, rng):
    pieces = []
    for x in (-16., 16.):
        pieces.append(k.box("Board foot", (x, 0, .4), (3.2, 30.6, .8), p["oak"], .115))
    for i in range(7):
        pieces.append(k.box("Ash board", (0, (i-3)*4.32, 1.25), (44.38, 4.19, .9),
                            p["ash" if i in (1, 2, 5) else "lime"], .075))
    for sign in (-1, 1):
        pieces.append(k.box("End grain", (sign*22.58, 0, 1.86), (.84, 30.4, 2.12), p["oak"], .09))
        pieces.append(k.box("Apron", (0, sign*15.58, 1.86), (46, .84, 2.12), p["oak"], .09))
        for x in (-20.9, 20.9):
            pin = k.cylinder("Hammered rivet", (x, sign*16.025, 1.88), .23, .05, p["brass"], 10)
            pin.rotation_euler.x = pi/2
            pieces.append(pin)
    for j, y in enumerate((-7.34, 7.34)):
        for i, x in enumerate((-10.79, 10.79)):
            loaf = _sourdough(p, rng, 3+(i != j))
            loaf.location = (x+rng.uniform(-.15, .15), y+rng.uniform(-.14, .14), 1.7)
            loaf.rotation_euler.z = rng.uniform(-.085, .085)
            pieces.append(loaf)
            if i == j:
                seeds = _seeds(loaf, p, Random(1569+i))
                seeds.location, seeds.rotation_euler = loaf.location, loaf.rotation_euler
                pieces.append(seeds)
    return pieces


def _croissant(p, rng):
    # A curved spine gives the laminated layers a chunky centre and curled
    # tips. The larger turns end in a raised edge beside a recessed crease.
    rings = []
    glaze = p["amber" if rng.random() < .5 else "butter"]
    radius = rng.uniform(5.03, 5.36)
    width = rng.uniform(2.44, 2.86)
    height = rng.uniform(4.65, 5.36)
    curve = rng.uniform(1.69, 1.861)
    asym = rng.uniform(-.12, .12)
    for i in range(-4, 5):
        for off, fold in [(-.5, .79), (-.39, .90), (-.29, 1.), (.27, .98)]:
            u = (i+off)/4.5
            u *= 1.25-.25*u*u
            r = .104+.896*(1-abs(u)**1.82)**.95
            ring = []
            for j in range(14):
                a = tau*j/14
                c, s = cos(a), sin(a)
                angle = curve*(u+.057*c*(1-u*u))
                local = radius+c*width*r*fold
                x = local*sin(angle)
                y = 1.82-radius + local*cos(angle) + asym*u
                z = max(0., (.445+.555*s*fold)*r*height) + max(0., abs(u)-.83)*1.02
                ring.append((x, y, z))
            rings.append(ring)
    return _wrap("Laminated croissant", rings, glaze, p["crust"])


def _pastries(p, rng):
    rings = [_rounded_rect(*spec) for spec in [
        (42.1, 30.1, 1.5, 0.), (42.65, 30.65, 1.66, .21), (43.68, 31.68, 1.94, 1.28),
        (44., 32., 2.16, 1.4), (43.97, 31.97, 2.16, 1.64), (43.62, 31.62, 2., 1.76),
        (43.2, 31.2, 1.94, 1.49), (42.2, 30.2, 1.45, .37)]]
    base = p["enamel"]
    tray = _loft("Rolled enamel pan", rings, [base, base, base, p["lip"], p["lip"], base, base], base, base)
    paper = _loft("Greaseproof liner", [_rounded_rect(41.8, 29.9, 1.42, z) for z in (.37, .42)],
                  [p["paper"]], p["paper"], p["paper"])
    pieces = [tray, paper]
    for y in (-9.65, .0, 9.65):
        for x in (-13.67, .0, 13.67):
            bun = _croissant(p, rng)
            bun.location = (x+rng.uniform(-.21, .21), y+rng.uniform(-.29, .29), .42)
            bun.rotation_euler.z = rng.uniform(-.102, .102)
            pieces.append(bun)
    return pieces


def _tart(p, rng, center):
    # A fluted shortcrust lip, a fine jam edge and the domed white fondant.
    crust, icing = p["shell"], p["icing"]
    profile = [(2.53, .048, 0., crust), (2.76, .085, .19, p["flake"]),
               (3.58, .136, 2.14, crust), (3.48, .118, 2.29, p["flake"]),
               (3.19, .056, 2.22, p["jam"]), (3.12, .035, 2.08, icing),
               (2.93, .02, 2.22, icing), (1.57, .01, 2.34, icing), (.48, .00, 2.36, icing)]
    radius = rng.uniform(.919, 1.00)
    rings = []
    for r, fold, z, _ in profile:
        rings.append([((r+(-1)**j*fold)*cos(j*tau/32)*radius,
                       (r+(-1)**j*fold)*sin(j*tau/32)*radius, z) for j in range(32)])
    tart = _loft("Cherry Bakewell", rings, [c for _, _, _, c in profile[:-1]], crust, icing)
    dark, glossy = p["cherry"], p["glaze"]
    cherry = _round([(.67, 2.33, dark), (.79, 2.45, dark), (.74, 2.74, glossy),
                     (.49, 2.94, glossy), (.21, 2.99, dark), (.075, 2.91, dark)], 11, "Glacé cherry")
    cherry.location = (rng.uniform(-.23, .23), rng.uniform(-.18, .18), 0.)
    return k.transform([tart, cherry], center, (0., 0., rng.random()*tau))


def _bakewells(p, rng):
    cream, gold, green = p["china"], p["brass"], p["enamel"]
    pieces = [_round([(6.3, 0., cream), (6.48, .16, cream), (6.48, .52, gold),
                      (6.35, .6, cream), (5.9, .73, cream), (2.82, 1.66, cream),
                      (1.76, 2.63, cream), (1.7, 3.31, cream), (2.18, 4.1, cream),
                      (4.37, 5.31, cream)], 32, "Porcelain pedestal"),
              _round([(.58, 6., gold), (.49, 6.73, gold), (.37, 7.24, gold),
                      (.37, 18.4, gold), (.59, 18.73, gold)], 14, "Tier spindle"),
              _round([(.84, 19.45, gold), (.72, 20.2, gold), (.38, 20.62, gold),
                      (.38, 23.29, gold), (.73, 23.68, gold), (.68, 24.17, gold),
                      (.32, 24.55, gold)], 14, "Handle finial"),
              k.tube("Brass lift ring", [(3.*sin(j*tau/28), 0., 27.49+3.*cos(j*tau/28))
                                         for j in range(28)], .265, gold, 7, True)]
    for r, z, n, position in [(16., 6.04, 8, 11.29), (11.82, 19.46, 5, 6.87)]:
        pieces.append(_round([(r-1.8, z-.73, cream), (r-.56, z-.29, cream),
                              (r-.11, z+.19, green), (r, z+.48, green), (r, z+.61, gold),
                              (r-.16, z+.69, cream), (r-.56, z+.59, green),
                              (r-.75, z+.45, cream), (r-1.31, z, cream)],
                             40, "Gilded high tea plate"))
        for i in range(n):
            a = (i+.116)*tau/n - pi*.5
            pieces.extend(_tart(p, rng, (position*cos(a), position*sin(a), z)))
    return pieces


def _baguette(p, rng, height, sleeve, lean, phase, spin, slope):
    radius_base = rng.uniform(2.87, 3.1)
    rings, colours = [], []
    # All sleeved halves rest on the base board. The irregular cut at the
    # top of the folded bag reveals more crust at the front than at the back.
    for z, r, paint in [(0., 3.41, p["kraft"]), (.34, 3.55, p["kraft"]),
                        (sleeve-2.24, 3.76, p["enamel"]), (sleeve-1.86, 3.77, p["fold"]),
                        (sleeve, 3.81, p["fold"]), (sleeve, 3.61, p["kraft"]),
                        (sleeve-2.15, 3.42, p["kraft"]), (sleeve-2.2, 3.1, p["kraft"])]:
        row = []
        for i in range(12):
            a = i*tau/12
            level = z + (1.28*sin(a)+.29*sin(5*a+phase)) * z/sleeve
            row.append((r*cos(a), r*sin(a)+level*lean, level))
        rings.append(row)
        colours.append(paint)
    sleeve_obj = _loft("Cuffed kraft sleeve", rings, colours[:-1], p["kraft"], p["kraft"])
    profile = [(sleeve-4., 2.87, 0.)]
    step = (height-sleeve-2.2)/3
    for i in range(3):
        centre = sleeve+(i+.5)*step
        for off, lift in [(-.38, 0.), (-.25, .12), (-.11, -.41), (.121, -.33), (.237, .19), (.32, 0.)]:
            profile.append((centre+off*step, radius_base, lift))
    profile.extend([(height-1.94, 2.86, 0.), (height-.86, 2.39, 0.),
                    (height-.3, 1.71, 0.), (height, .74, 0.)])
    rings = []
    for h, r, lift in profile:
        row = []
        for i in range(14):
            a = i*tau/14
            radius = r + lift*max(0, -sin(a)) + .078*cos(phase+4*a+h*.4)
            skew = cos(a)*slope*min(1., (height-h)/2.2, (h-sleeve+4.)/3.)
            z = h+skew
            row.append((radius*cos(a+spin), radius*sin(a+spin)+z*lean, z))
        rings.append(row)
    return [_wrap("Demi baguette", rings, p["baton"], p["crust"]), sleeve_obj]


def _baker_seal(p):
    # A small hand-drawn wheat seal belongs on the basket, without a price
    # or purchase prompt. The stand can travel between different stores.
    cream = "#f7e5c7"
    image = Image.new("RGB", (256, 128), "#194748")
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((6, 6, 249, 121), 9, outline=cream, width=2)
    draw.text((148, 42), "DAILY", font=k.font(37, "serif_bold"), anchor="mm", fill=cream)
    draw.text((148, 87), "BREAD", font=k.font(37, "serif_bold"), anchor="mm", fill=cream)
    draw.line([(43, 32), (43, 103)], fill="#e4a850", width=3)
    draw.ellipse((39, 22, 47, 37), fill="#e4a850")
    for sign in (-1, 1):
        for z in range(43, 101, 13):
            draw.polygon([(43, z), (44+sign*11, z-14), (44+sign*14, z-14),
                          (44+sign*11, z-6)], fill="#e4a850")
    seal = k.mat("BakeSeal", "#194748", .52, image=image)
    plaque = k.box("Gilt placard", (0, -12.44, 8.55), (12.26, .26, 6.19), p["brass"], .079)
    mesh = plaque.data
    mesh.materials.append(seal)
    print_uv = mesh.uv_layers.new(name="Print")
    face = min(mesh.polygons, key=lambda f: f.normal.y)
    face.material_index = 1
    for i in face.loop_indices:
        v = mesh.vertices[mesh.loops[i].vertex_index].co
        print_uv.data[i].uv = (.5+v.x/12.11, .5+v.z/6.04)
    return [plaque]


def _basket(p, rng):
    pieces = [k.box("Basket floor", (0, 0, .44), (35.72, 24.63, .88), p["oak"], .1)]
    for sign in (-1, 1):
        for corner in (-1, 1):
            pieces.append(k.box("Corner batten", (17.28*sign, 11.61*corner, 8.56),
                                (.58, .61, 15.44), p["oak"], .06))
    for i in range(6):
        h = 2.05 + i*2.57
        for sign in (-1, 1):
            rail = p["ash" if (i+int(sign)) % 3 == 0 else "lime"]
            pieces.append(k.box("Splint front", (0., 12.06*sign, h), (35.93, .58, 2.26), rail, .074))
            pieces.append(k.box("Splint return", (17.71*sign, 0., h), (.58, 23.51, 2.26), rail, .074))
    for h in (2.03, 15.17):
        pieces.append(k.tube("Brass binding", _rounded_rect(36.25, 24.99, .37, h), .18, p["brass"], 6, True))
    pieces.extend(_baker_seal(p))
    # Turn each baton independently inside its cuff. Two batches have been
    # scored in opposite directions.
    cuts = [(-.49, 1.61), (.33, 1.94), (.06, -2.14), (.70, 1.88),
            (.43, -2.11), (-.76, 1.88), (.51, 1.66), (-.41, 2.02)]
    for j, y in enumerate((-4.07, 4.07)):
        for i, x in enumerate((-12.48, -4.16, 4.16, 12.48)):
            height = rng.uniform(31.8, 35.05) if j == 0 else rng.uniform(38.61, 43.98)
            sleeve = rng.uniform(18.63, 20.12) + j*2.81
            lean = (-1 if j == 0 else 1)*rng.uniform(.082, .147)
            pair = _baguette(p, rng, height, sleeve, lean, rng.random()*tau, *cuts[j*4+i])
            pieces.extend(k.transform(pair, (x, y, .88), (0., 0., rng.uniform(-.042, .042))))
    return pieces


def build():
    paints = _palette()
    return {
        "SourdoughBoard": _loaves(paints, Random(1501)),
        "ButterCroissants": _pastries(paints, Random(1519)),
        "CherryBakewells": _bakewells(paints, Random(1523)),
        "BaguetteBasket": _basket(paints, Random(1527)),
    }
