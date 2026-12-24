"""Shop greenery. Solid foliage and slip-decorated stoneware, built in cm."""
from math import cos, pi, radians, sin, tau
from random import Random

from mathutils import Vector
import numpy as np
from PIL import Image, ImageDraw

import kit as k

UP = Vector((0., 0., 1.))


def _paint(label, colour, roughness, *, image=None, metal=0., grain="fine"):
    return k.mat("Plant"+label, colour, roughness, metal, image=image, grain=grain)


def _rgb(pixels):
    return Image.fromarray(np.clip(np.rint(pixels), 0, 255).astype(np.uint8))


def _blade_paint(tint, rib, seed, *, fern=False, back=False):
    # A narrow raised midrib, fine secondary veins sweeping towards the tip,
    # and small variations in chlorophyll between the veins. UV +V faces the tip.
    w, h = (48, 96) if fern else (128, 240)
    y, x = np.mgrid[:h, :w]
    t = 1-y/(h-1)
    u = 2*x/(w-1)-1
    r = np.abs(u)
    veins = 8 if fern else 23
    phase = (t-.08*r-.036*r*r)*veins + .22*np.sign(u)
    phase += .29*np.sin(11*t+seed+1.1*u) + .052*np.cos(33*t+u)
    side = np.maximum(np.cos(tau*phase), 0)**10
    line = .045 if fern else .022
    midrib = np.clip(1.6-(r/line)/(.92-.39*t), 0, 1)
    shade = 6*np.sin(pi*t) + (side*19 + 3*np.sin(tau*phase))*(1.-.7*r)
    shade += 15*r**6 + 4*np.sin(7*u+seed)*np.cos(13*t+u)
    shade += np.random.default_rng(seed).normal(0., 1.8, (h, w))
    field = np.array(list(bytes.fromhex(tint))) + shade[..., None]
    rib_colour = np.array(list(bytes.fromhex(rib))) + (t*27-12)[..., None]
    field += (rib_colour-field)*midrib[..., None]
    return _paint(tint+"Skin", "#"+tint, .46 if fern or back else .32, image=_rgb(field))


def _glaze():
    # Amber slip pools in the grooves, thinning to honey on the raised ribs.
    y, x = np.mgrid[:192, :80]
    a = tau*x/79
    mottling = np.sin(4*a + .09*y) + np.sin(3*a + .14*y) + np.cos(.23*y)
    value = 14*np.cos(a) + 2.6*mottling + 8*np.cos(pi*y/191)
    value += np.random.default_rng(485).normal(0., 1.6, x.shape)
    return _rgb((203, 124, 45) + value[..., None]*[1.1, 1., .53])


def _frieze():
    # One repeat of a hand-painted, two-colour honeysuckle on a cream ground.
    tile = Image.new("RGB", (448, 448), "#eeddb9")
    d = ImageDraw.Draw(tile)
    jade, green, honey = "#214d43", "#557764", "#c38c42"
    for edge in (18, 430):
        d.line((0, edge, 448, edge), jade, width=10)
    d.line((224, 165, 224, 343), jade, width=10)
    for sign in (-1, 1):
        def stroke(points, colour):
            d.polygon([(224+sign*x, y) for x, y in points], fill=colour)
        stroke(((0, 350), (50, 257), (87, 225), (169, 203),
                (140, 256), (112, 286), (69, 299)), jade)
        stroke(((0, 346), (51, 291), (133, 235), (76, 286)), "#eeddb9")
        stroke(((0, 214), (53, 137), (102, 125), (84, 172), (59, 196)), green)
        stroke(((0, 339), (41, 370), (77, 377), (127, 358),
                (171, 304), (224, 286), (224, 300), (178, 321),
                (139, 372), (94, 394), (43, 391), (0, 365)), green)
        x = 224+sign*154
        d.ellipse((x-16, 134, x+16, 166), fill=honey)
    d.polygon([(224, 54), (253, 118), (224, 185), (195, 118)], fill=honey)
    d.ellipse((203, 321, 245, 363), fill=honey)
    return tile.resize((112, 112), Image.Resampling.LANCZOS)


def _rings(name, sections, paint):
    # Sections wind counterclockwise looking back towards the first section.
    n = len(sections[0])
    sides = []
    for row in range(len(sections)-1):
        for j in range(n):
            a, b = row*n+j, row*n+(j+1) % n
            sides.append((a, b, b+n, a+n))
    end = n*len(sections)
    sides.extend((tuple(reversed(range(n))), tuple(range(end-n, end))))
    ob = k.mesh(name, [p for ring in sections for p in ring], sides, paint, smooth=True)
    for cap in ob.data.polygons[-2:]:
        cap.use_smooth = False
    return ob


def _ceramic(name, profile, sides, paint, bands, *, decoration=None):
    """Turn a closed pot. Each profile row gives radius, height and optional fluting."""
    sections = []
    for radius, z, *fluting in profile:
        ring = []
        for j in range(sides):
            a = tau*j/sides
            r = radius + (fluting[0]*cos(pi*j/2) if fluting else 0)
            ring.append((r*sin(a), -r*cos(a), z))
        sections.append(ring)
    ob = _rings(name, sections, paint)
    mesh = ob.data
    for swatch, rows in bands:
        slot = len(mesh.materials)
        mesh.materials.append(swatch)
        for row in rows:
            for j in range(sides):
                mesh.polygons[row*sides+j].material_index = slot
    if decoration:
        art, first, last, repeat = decoration
        slot = len(mesh.materials)
        mesh.materials.append(art)
        uv = mesh.uv_layers.new(name="Slip")
        low = profile[first][1]
        length = profile[last][1]-low
        for row in range(first, last):
            for j in range(sides):
                face = mesh.polygons[row*sides+j]
                face.material_index = slot
                for i, loop in enumerate(face.loop_indices):
                    u = (j % repeat + int(i in (1, 2)))/repeat
                    v = (profile[row+int(i >= 2)][1]-low)/length
                    uv.data[loop].uv = (u, v)
    return ob


def _pots(fern):
    clay = _paint("Clay", "#ac6041", .66)
    if fern:
        glaze = _paint("BottleGreen", "#215044", .27)
        accent = _paint("Bone", "#eeddb9", .34)
        frieze = _paint("Honeysuckle", "#eeddb9", .34, image=_frieze())
        profile = [(9.4, 1.27), (9.78, 1.6), (9.78, 3.6), (10.12, 4.2),
                   (11.5, 5.6), (12.6, 7.6), (12.84, 8.), (13.33, 9.25),
                   (14.1, 13.), (14.16, 16), (13.97, 18.2), (14., 18.63),
                   (14., 19.23), (14.6, 19.9), (14.6, 21.48), (14.1, 22.),
                   (13.23, 22.), (12.86, 21.6), (12.86, 18.6)]
        pot = _ceramic("Planter", profile, 40, glaze,
                       [(clay, (0, 1)), (accent, (3, 4, 11, 15))],
                       decoration=(frieze, 6, 10, 4))
        scale = .69
    else:
        glaze = _paint("Ochre", "#d48935", .32)
        accent = _paint("Brass", "#dca75d", .32, metal=.8)
        amber = _paint("AmberSkin", "#ca7e30", .34, image=_glaze())
        profile = [(14.2, 1.27), (14.9, 1.78), (15., 4.65), (15.96, 5.56),
                   (16.3, 6.24), (16.6, 7.6, .46), (19.42, 30.6, .46),
                   (19.83, 32.), (20.2, 32.72), (20.2, 33.27), (21.2, 33.96),
                   (21.2, 35.44), (20.6, 36.), (19.53, 36.), (19., 35.44), (19., 31.)]
        pot = _ceramic("Planter", profile, 80, glaze,
                       [(clay, (0, 1, 2)), (accent, (8,))], decoration=(amber, 4, 7, 4))
        scale = 1.
    tray = [(14.75, 0), (15.53, .24), (15.62, .55), (17.38, 1.03),
            (18.62, 3.39), (18.82, 4.15), (18.5, 4.48), (17.7, 4.48),
            (17.31, 4.1), (16.11, 1.6), (15.68, 1.27)]
    saucer = _ceramic("Saucer", [(r*scale, z) for r, z in tray], 36,
                      glaze, [(clay, (0, 1)), (accent, (5,))])
    return [saucer, pot]


def _compost(fern):
    radius, z, count = (12.94, 19.9, 29) if fern else (19.08, 32.8, 42)
    soil = _paint("Loam", "#533a2c", .94, grain="skin")
    grit = [_paint("Grit"+str(i), col, .78) for i, col in enumerate(
        ("#ceb898", "#9d7961", "#776a55", "#a66942"))]
    # Bark chips and perlite in a darker ring where soil meets the glaze.
    y, x = np.mgrid[:176, :176]
    noise = np.random.default_rng(825).normal(0., 10., y.shape)
    falloff = ((x-88)**2+(y-88)**2)/88**2
    mulch = _rgb((88, 62, 45)+(noise-17*falloff**3)[..., None])
    draw = ImageDraw.Draw(mulch)
    rng = Random(861)
    for i in range(1300):
        x, y = rng.randrange(176), rng.randrange(176)
        colour = rng.choice(("#846041", "#875739", "#483324", "#2c2119", "#483324"))
        draw.line((x, y, x+rng.randrange(-2, 3), y+rng.randrange(-2, 3)), fill=colour)
        if i % 13 == 0:
            draw.point((x, y), "#c3b29d")
    mix = _paint("MulchSkin", "#543b29", .91, image=mulch)
    compost = k.cylinder("Compost", (0, 0, z-.5), radius, 1., soil, 40)
    data = compost.data
    data.materials.append(mix)
    uv = data.uv_layers.new(name="Mulch")
    cap = data.polygons[1]
    cap.material_index = 1
    for loop in cap.loop_indices:
        point = data.vertices[data.loops[loop].vertex_index].co
        uv.data[loop].uv = (.5+point.x/(2*radius), .5+point.y/(2*radius))
    parts = [compost]
    # Small irregular river gravel embedded in the compost. Leave space for roots.
    rng = Random(9181)
    for i in range(count):
        a = i*2.4 + rng.uniform(-.05, .05)
        inner = .27 if fern else .11
        r = (radius-1.7)*(inner+(1.-inner)*i/count)**.5
        size = rng.uniform(.45, 1.12)
        rings = []
        for h, scale in ((-.45, .73), (.08, 1.), (.65, .6)):
            ring = []
            for j in range(4):
                phi = a+pi*j/2
                s = scale*size*rng.uniform(.84, 1.1)
                ring.append((r*cos(a)+1.2*s*cos(phi), r*sin(a)+s*sin(phi),
                             z+size*(h+rng.uniform(-.08, .08))))
            rings.append(ring)
        parts.append(_rings("Gravel", rings, rng.choice(grit)))
    return parts


def _shoot(name, path, radii, paint, sides=6):
    """Sweep a tapering branch with a continuous frame, including curled tips."""
    rings = []
    across = Vector((0., 1., 0.))
    for i, (p, radius) in enumerate(zip(path, radii, strict=True)):
        axis = (path[min(i+1, len(path)-1)]-path[max(0, i-1)]).normalized()
        normal = axis.cross(across).normalized()
        across = normal.cross(axis)
        rings.append([p+radius*(cos(tau*j/sides)*across+sin(tau*j/sides)*normal)
                      for j in range(sides)])
    return _rings(name, rings, paint)


def _blade(name, sections, upper, lower, edge):
    """A closed leaf. Matching diagonals keep curved, thin surfaces apart."""
    n = len(sections[0])//2
    faces, slots, uv = [], [], []

    def add(poly, slot, pairs=()):
        faces.append(poly)
        slots.append(slot)
        uv.append(pairs or [(0, 0)]*len(poly))

    for i in range(len(sections)-1):
        lo, hi = i*2*n, (i+1)*2*n
        for j in range(n-1):
            rect = [(j, i), (j+1, i), (j+1, i+1), (j, i+1)]
            for order in ((0, 1, 2), (0, 2, 3)):
                corners = [rect[k] for k in order]
                pairs = [(x/(n-1), y/(len(sections)-1)) for x, y in corners]
                add(tuple(2*n*y+x for x, y in corners), 1, pairs)
                add(tuple(2*n*(y+1)-1-x for x, y in reversed(corners)), 0, pairs[::-1])
        add((lo+n-1, lo+n, hi+n, hi+n-1), 2)
        add((hi-1, lo, hi, hi+2*n-1), 2)
    for j in range(n-1):
        cap = (j, j+1, 2*n-j-2, 2*n-j-1)
        add(cap[::-1], 2)
        add(tuple(hi+c for c in cap), 2)
    ob = k.mesh(name, [p for section in sections for p in section], faces, upper,
                smooth=True, uvs=uv)
    ob.data.materials.append(lower)
    ob.data.materials.append(edge)
    for face, slot in zip(ob.data.polygons, slots):
        face.material_index = slot
        face.use_smooth = slot != 2
    return ob


def _rubber_leaf(node, angle, elevation, size, phase, top, back, edge, stalk):
    a, tilt = radians(angle), radians(elevation)
    ray = Vector((cos(a), sin(a), 0.))
    span = UP.cross(ray)
    base = node + ray*(4.9+.82*sin(phase)) + UP*(3.6+sin(tilt)*1.8)
    # Shorter leaves on the outward-facing side of each secondary crown.
    p = base.xy.dot(ray.xy)
    reach = min(size*cos(tilt), (34**2-base.xy.length_squared+p*p)**.5-p)
    rise = size*sin(tilt)
    arch = size*(.16+.03*cos(phase))
    bend = size*.081*sin(phase)
    sections = []
    for i in range(10):
        t = i/9
        mid = base + ray*(reach*t) + UP*(rise*t+arch*sin(pi*t)) + span*(bend*t*t)
        travel = (ray*reach+UP*(rise+arch*pi*cos(pi*t))+span*(2*bend*t)).normalized()
        normal = travel.cross(span).normalized()
        twist = .4*sin(phase*1.8) + .34*sin(phase+t*3.7)
        side = cos(twist)*normal.cross(travel) + sin(twist)*normal
        normal = travel.cross(side)
        width = (.238+.028*sin(2*phase))*size*(.019+sin(pi*t)**.65)*(1.2-.4*t)
        section = []
        for surface in (-1, 1):
            for u in (-1., -.5, 0., .5, 1.):
                q = -surface*u
                offset = q*width*(1.+q*.06*sin(phase+3*t))
                # Low midrib, gently convex shoulders and a rippling margin.
                roll = .21*abs(q) - q*q*(.24+.092*sin(phase+9*t+q))
                section.append(mid+side*offset+normal*(width*roll+surface*.056))
        sections.append(section)
    petiole = _shoot("Petiole", [node, node.lerp(base, .57)+UP*.38, base],
                      (.37, .26, .21), stalk)
    return [petiole, _blade("Ficus leaf", sections, top, back, edge)]


# Crown nodes from oldest to newest. The shorter stems lean out from under
# the taller stem, with their youngest leaves opening towards the window.
CROWNS = (
    ((1, 2, 32), (6, 4, 130),
     (72, 221, 44, 107, -112, 23, 244, -90, 63, 226, -34, 98, -125, 12, 149, -76)),
    ((-3, .2, 32), (-11, -1, 104),
     (184, -54, 89, 223, -59, 129, -178, 49, 173, -58, 85, 215)),
    ((2, -2, 32), (10, -10, 78),
     (-30, -165, 44, -76, 43, 179, -51, 79)),
)

# Extra nodes where the stems clear the lower crown. Each node lies at the
# midpoint of a particular pair of stem rings, facing a gap in the canopy.
WINDOW_LEAVES = (
    (0, 11, 15, -8, 24, 1.),
    (0, 14, -26, 2, 24, 2.4),
    (0, 15, -159, 5, 24, -.84),
    (0, 16, 36, 33, 24, 1.16),
    (1, 11, -140, 16, 20, -3.3),
)


def _bark_paint():
    y, x = np.mgrid[:224, :96]
    angle = tau*x/95
    grain = 4*np.sin(8*angle+.025*y) + 3*np.sin(13*angle-.041*y)
    grain += np.random.default_rng(285).normal(0., 4., grain.shape)
    # Fallen leaves leave pale narrow scars around the stem.
    mark = np.mod(y+2.6*np.sin(2*angle+.08*y), 56.)
    grain += np.where(mark < 3., 31., np.where(mark < 6., -20., 0.))
    wood = _rgb((123, 94, 68)+grain[..., None])
    d = ImageDraw.Draw(wood)
    rng = Random(141)
    for _ in range(115):
        x, y = rng.randrange(96), rng.randrange(224)
        d.line((x, y, x+rng.randrange(1, 6), y), fill="#ad9474")
    return _paint("BarkSkin", "#7b5e44", .69, image=wood)


def _ficus():
    leaves = [_blade_paint(tint, vein, i+26) for i, (tint, vein) in enumerate((
        ("214936", "bf885b"), ("2b5538", "ce8c67"), ("507436", "d7bc70")))]
    back = _blade_paint("556c42", "dfa074", 19, back=True)
    edge = _paint("Margin", "#668545", .44)
    stalk = _paint("Petiole", "#95563e", .46)
    bark = _bark_paint()
    fresh = _paint("NewStem", "#826743", .59)
    bud = _paint("Stipule", "#c94239", .36)
    seam = _paint("StipuleEdge", "#f58b59", .45)
    parts = _pots(False)+_compost(False)
    for branch, (root, peak, turns) in enumerate(CROWNS):
        root, peak = Vector(root), Vector(peak)
        path = [root, root.lerp(peak, .028)]
        sizes = [1.68, 1.21]
        for i in range(len(turns)):
            f = i/(len(turns)-1)
            t = (1-f)*.27 + f
            waviness = Vector((sin(9*t+branch), cos(6*t-branch), 0))
            path.append(root.lerp(peak, t) + 1.6*waviness*sin(pi*t))
            sizes.append(.98-.56*f)
        trunk = _shoot("Ficus stem", path, sizes, fresh, 8)
        trunk.data.materials.append(bark)
        uv = trunk.data.uv_layers.new(name="Scars")
        for i, face in enumerate(trunk.data.polygons[:8*(len(path)-5)]):
            row, j = divmod(i, 8)
            face.material_index = 1
            for corner, loop in enumerate(face.loop_indices):
                u = (j+int(corner in (1, 2)))/8
                v = (row % 4+int(corner >= 2))/4
                uv.data[loop].uv = (u, v)
        parts.append(trunk)
        for i, angle in enumerate(turns):
            t = i/(len(turns)-1)
            phase = i*2.173+branch
            elevation = -32+66*t+7*sin(phase)
            size = (25.5+2.35*cos(phase)-branch*1.73)*(1-.24*t**6)
            leaf = leaves[2 if t > .91 else (i+branch) % 2]
            parts.extend(_rubber_leaf(path[i+2], angle, elevation, size,
                                      phase, leaf, back, edge, stalk))
        for stem, row, angle, elevation, size, phase in WINDOW_LEAVES:
            if stem == branch:
                node = path[row].lerp(path[row+1], .5)
                parts.extend(_rubber_leaf(node, angle, elevation, size,
                                          phase, leaves[row % 2], back, edge, stalk))
        # A new leaf is wrapped in a scarlet stipule, split along one edge.
        a = radians(turns[-1]+133)
        tip = UP*(14.5-branch*1.6)
        lean = Vector((cos(a), sin(a), 0.))*3.7
        spear = _shoot("Stipule", [peak + t*tip + t*t*lean for t in (0, .13, .42, .78, 1)],
                       (.32, .9, 1.06, .55, .055), bud, 7)
        spear.data.materials.append(seam)
        for i in range(4):
            spear.data.polygons[i*7+3].material_index = 1
        parts.append(spear)
    return parts


def _pinna(base, direction, normal, length, width, curl, front, back, edge):
    side = normal.cross(direction).normalized()
    sections = []
    for travel, breadth, bend in ((0, .044, 0), (.44, 1., .13), (1., .068, curl)):
        mid = base+length*(direction*travel+normal*bend)
        section = []
        for surface in (-1, 1):
            for x in (-1., 0., 1.):
                corner = side*(-surface*x*breadth*width)
                fold = normal*(.12*abs(x)*width*breadth)
                section.append(mid+corner+fold+normal*(surface*.038))
        sections.append(section)
    return _blade("Pinna", sections, front, back, edge)


def _frond(layer, index, angle, tones, spine):
    # Outer fronds arch over the pot. Younger fronds open progressively upwards.
    phase = 3.21*layer + index*2.37
    a = radians(angle)
    ray = Vector((cos(a), sin(a), 0.))
    span = UP.cross(ray)
    sweep = 2.35*sin(phase)
    radius = (29.8, 22., 12.)[layer]+1.39*sin(phase+1.2)
    rise = (62., 56., 40.)[layer]+2.05*cos(phase)
    drop = (63., 32., 7.)[layer]+3.2*sin(phase)
    origin = 18.94*UP + ray*(3.7-layer*1.32)
    count = 9-layer
    path = [origin]
    for i in range(count+1):
        t = .225+.775*i/count
        path.append(origin+ray*(radius*t)+UP*(rise*t-drop*t*t)+span*(sweep*t*t))
    stalk = _shoot("Rachis", path, [.212-.137*i/(count+1) for i in range(count+2)],
                   spine, 5)
    parts = [stalk]
    for i, node in enumerate(path[1:]):
        axis = (path[min(i+2, count+1)]-path[i]).normalized()
        normal = axis.cross(span).normalized()
        transverse = normal.cross(axis)
        # The last, unpaired leaflet continues the curve of the rachis.
        for hand in ((0,) if i == count else (-1, 1)):
            t = i/count
            length = (6.8-.52*layer)*(.67+.41*sin(pi*t)-.31*t)
            length *= 1.+.082*sin(phase+i*2.37+hand)
            width = (1.6-.155*layer)*(.77+.32*sin(pi*t)-.21*t)
            forward = (hand*transverse+axis*(.33+.53*t)).normalized()
            lean = .17*cos(phase+.63*i)*hand
            up = normal*cos(lean)+forward.cross(normal)*sin(lean)
            top = tones[min(2, layer+int(i > count-3))]
            curl = .052+.14*sin(phase+hand+i*.9)
            base = node+transverse*(.056*hand) if hand else node-axis*.075
            parts.append(_pinna(base, forward, up, length, width, curl, top, tones[1], spine))
    return parts


def _fern():
    leaf = [_blade_paint(tint, vein, i+13, fern=True) for i, (tint, vein) in enumerate((
        ("375c31", "739340"), ("587e34", "aec655"), ("89a847", "d8cb67")))]
    stalk = _paint("Rachis", "#7e983f", .56)
    fresh = _paint("Fiddlehead", "#b6c857", .42)
    parts = _pots(True)+_compost(True)
    for layer, angles in enumerate(((2, 48, 94, 137, 181, 224, 268, 315),
                                    (16, 87, 157, 232, 305), (48, 173, 289))):
        for i, angle in enumerate(angles):
            parts.extend(_frond(layer, i, angle, leaf, stalk))
    for sign in (-1, 1):
        # The growing tips unfurl from a tightening spiral in the crown.
        ray = Vector((sign*.9, sign*.436, 0.))
        head = (46.+sign*3)*UP+ray*4.25
        path = [UP*19.+ray*.42, UP*30+ray*1.92, UP*40+ray*3.55]
        radii = [.23, .19, .2]
        for j in range(17):
            a = j*pi/7.
            radius = 1.84-.083*j
            path.append(head + ray*(cos(a)*radius-1.84)+UP*(sin(a)*radius))
            radii.append(.23+.013*j)
        parts.append(_shoot("Fiddlehead", path, radii, fresh, 6))
    return parts


def build():
    assets = {"CafeFicus": _ficus(), "WindowFern": _fern()}
    # The pot and foliage share a floor pivot, centred on the whole silhouette.
    for parts in assets.values():
        for axis in (0, 1):
            bounds = [ob.location[axis]+v.co[axis] for ob in parts for v in ob.data.vertices]
            offset = .5*(min(bounds)+max(bounds))
            for ob in parts:
                ob.location[axis] -= offset
    return assets
