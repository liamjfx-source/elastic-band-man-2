"""Produce for Old Terrace and Corner Market. Model units are centimetres.

The crate lids are off. A shallow double course of fruit, incomplete at the
top, leaves some of each crop showing through the carrying handles. All prints
and skins are drawn here at build time. Ticket prices are set dressing.
"""
from math import cos, pi, sin, tau
from random import Random

from mathutils import Euler, Vector
from mathutils.bvhtree import BVHTree
import numpy as np
from PIL import Image, ImageDraw

import kit as k


# Crop, ticket copy, grower, paint, representative skin and roughness.
CROPS = (
    ("Apples", "Cox apples", "£2.40", "FELL FARM", "#285c4b", "#ba3930", .34),
    ("Pears", "Pears", "£2.80", "FELL FARM", "#815038", "#adba4c", .55),
    ("Oranges", "Oranges", "£1.95", "SOL VALLEY", "#b64925", "#ff8217", .49),
    ("Carrots", "Carrots", "85p", "BROOK END", "#32667a", "#e15d1f", .57),
)

# Rings (radius, height) from blossom or root to stem. Inset centres on the
# apple give a dimple at each pole. A pear has a much taller, pinched neck.
PROFILES = {
    "Apples": [(0, .15), (.32, 0), (.61, .11), (.79, .31), (.95, .70),
               (1, 1.09), (.91, 1.43), (.70, 1.72), (.44, 1.83), (.22, 1.73), (0, 1.52)],
    "Pears": [(0, .08), (.38, 0), (.71, .17), (.92, .44), (1, .85),
              (.95, 1.29), (.72, 1.81), (.52, 2.23), (.43, 2.66), (.30, 2.87), (0, 2.93)],
    "Oranges": [(0, 0)] + [(sin(i*pi/10), .94*(1-cos(i*pi/10))) for i in range(1, 10)] + [(0, 1.88)],
    "Carrots": [(0, 0), (.14, .22), (.25, 1), (.43, 2.1), (.60, 3.4),
                (.74, 4.66), (.85, 5.98), (.96, 7.24), (1, 8.6), (.95, 9.05),
                (.72, 9.37), (.35, 9.46), (0, 9.4)],
}


def _skin(crop, seed):
    """Wrap a mottled blush, lenticels, pores or transverse root scars."""
    rng = np.random.default_rng(seed)
    y, x = np.mgrid[0:160, 0:192]
    a = tau * x / 192
    v = 1. - y / 159
    mottling = (np.sin(4*a + v*27) + np.cos(12*a + v*14) + np.sin(29*a - v*65))
    noise = rng.normal(size=a.shape)
    if crop == "Apples":
        stripe = (np.sin(21*a + y*.037 + np.cos(7*a)) + np.cos(43*a - y*.022))
        blush = np.clip(.5 + .52*np.cos(a) + .12*stripe + .045*mottling, 0, 1)
        shoulder = .83 * np.abs(2*v-1)**4
        gold = np.maximum(1-blush, shoulder)
        rgb = [148 + 74*gold, 21 + 124*gold**2, 34 + 16*gold]
        spots = np.where(noise > 2.34, 55, 0)
    elif crop == "Pears":
        blush = np.clip(.42 + .41*np.sin(a) + .18*mottling + .19*v, 0, 1)
        blush_side = np.clip(.95*np.cos(a+.30) + .40*np.sin(v*5) + .05*mottling, 0, 1)
        rgb = [126 + 73*blush + 62*blush_side, 163 + 22*blush - 64*blush_side, 36 + 31*blush]
        spots = np.where(noise < -1.95, -78, 0)
    elif crop == "Oranges":
        sun = np.clip(.43 + .27*np.cos(a) + .12*mottling + .40*v, 0, 1)
        rgb = [214 + 36*sun, 70 + 70*sun, 4 + 13*sun]
        spots = np.where(noise < -1.66, -23, 0)
    else:
        ridge = np.maximum(0., np.cos(y*1.22 + .5*np.sin(4*a) + np.sin(y*.16)))**10
        sun = np.sin(a) * 13 + .5*mottling
        rgb = [206 + sun, 79 + sun + 13*v, 9 + .5*sun]
        spots = -ridge * np.maximum(0., 38 + 24*np.sin(5*a+y*.02))
    tex = np.stack(rgb, axis=-1) + (noise*6 + mottling*3 + spots)[..., None]
    tex[:, -1] = tex[:, 0]
    return Image.fromarray(np.clip(tex, 0, 255).astype(np.uint8))


def _ticket(crop, title, price):
    """Watercolour produce vignette and chalk ticket on a slate background."""
    paper = "#fff2cf"
    img = Image.new("RGB", (448, 192), "#1b302f")
    draw = ImageDraw.Draw(img)
    draw.rounded_rectangle((6, 6, 441, 185), 10, outline="#99a693", width=3)
    draw.text((282, 52), title, font=k.font(43, "serif_bold"), fill=paper, anchor="mm")
    draw.line((154, 89, 410, 89), fill="#78907b", width=2)
    draw.text((240, 134), price, font=k.font(58), fill="#ffe191", anchor="mm")
    draw.text((368, 142), " / kg", font=k.font(31, "sans"), fill=paper, anchor="mm")
    if crop == "Carrots":
        for x in (61, 83, 102):
            draw.polygon([(x, 63), (x-10, 36), (x-5, 21), (x+8, 30)], "#a0bb59")
        draw.polygon([(47, 168), (52, 113), (63, 65), (76, 51), (106, 60), (111, 76),
                      (91, 116)], fill="#fa8838")
        for i in range(3):
            draw.line((64-i*5, 74+i*22, 84-i*6, 83+i*22), width=4, fill="#b94825")
    else:
        draw.line((83, 89, 64, 29), fill="#d5aa65", width=6)
        draw.polygon([(73, 51), (90, 29), (128, 23), (116, 44), (94, 56)], "#c3d877")
        if crop == "Pears":
            draw.polygon([(37, 116), (54, 84), (66, 57), (83, 56), (95, 69),
                          (114, 117)], "#dfd754")
            draw.ellipse((36, 87, 115, 160), "#dfd754")
        elif crop == "Apples":
            for x in (27, 52):
                draw.ellipse((x, 65, x+76, 156), "#ed5742")
        else:
            draw.ellipse((26, 59, 128, 161), "#ffa934")
        draw.arc((40, 88, 87, 139), 175, 246, fill=paper, width=6)
    return img.resize((224, 96), Image.Resampling.LANCZOS)


def _stamp(farm, ink):
    label = Image.new("RGB", (288, 128), "#f3ddb6")
    d = ImageDraw.Draw(label)
    d.rectangle((4, 4, 283, 123), outline=ink, width=5)
    d.ellipse((123, 15, 165, 57), "#ee9c42")
    d.polygon([(14, 59), (79, 27), (135, 51), (208, 36), (275, 59)], fill=ink)
    d.text((144, 89), farm, font=k.font(39, "condensed"), fill=ink, anchor="mm")
    return label.resize((144, 64), Image.Resampling.LANCZOS)


def _print(name, back, width, height, material, paper):
    """A screen-printed 0.3 mm plaque, flush with its backing."""
    x, z = width/2, height/2
    verts = [(a, y, b) for y in (-.03, 0) for a, b in
             ((-x, -z), (x, -z), (x, z), (-x, z))]
    faces = [(0, 1, 2, 3), (7, 6, 5, 4)]
    faces.extend((i, i+4, (i+1)%4+4, (i+1)%4) for i in range(4))
    obj = k.mesh(name, verts, faces, material,
                 uvs=[[(0, 0), (1, 0), (1, 1), (0, 1)]]*6)
    obj.data.materials.append(paper)
    for f in obj.data.polygons[1:]:
        f.material_index = 1
    obj.location = back
    return obj


def _handle(x, material):
    """Solid 7 mm end board. The oval handhold goes all the way through."""
    right = [(16.2, 5.25), (16.2, 6.5), (16.2, 8), (16.2, 9.7),
             (16.05, 10.15), (15.6, 10.3), (11, 10.3)]
    outer = right + [(-y, z) for y, z in reversed(right)]
    arc = [(5 + 1.32*cos(i*pi/6), 7.85 + 1.32*sin(i*pi/6)) for i in range(-3, 4)]
    inner = arc + [(-y, z) for y, z in reversed(arc)]
    n = len(outer)
    verts = [(x+dx, y, z) for dx in (.35, -.35) for y, z in outer+inner]
    faces = []
    for i in range(n):
        j = (i+1) % n
        front = (i, j, n+j, n+i)
        faces.extend([front, tuple(a+2*n for a in reversed(front)),
                      (i, 2*n+i, 2*n+j, j), (n+j, 3*n+j, 3*n+i, n+i)])
    return k.mesh("Handhold", verts, faces, material)


def _crate(objects, index, ticket, stamp, paint):
    oak = k.mat("OrchardOak", "#c5905c", grain="wood")
    ash = k.mat("OrchardAsh", "#e3b881", grain="wood")
    timber = k.mat("OrchardWeathered", "#ab7547", grain="wood")
    steel = k.mat("OrchardSteel", "#82796b", .48, .75)
    cork = k.mat("OrchardBacking", "#b9955d", .82)
    add = objects.append
    for i in range(5):
        add(k.box("Tray floor", (0, (i-2)*6.2, .95), (45.1, 6.13, .7), (oak, ash)[i%2], .05))
    for s in (-1, 1):
        add(k.box("Runner", (s*18, 0, .30), (4.5, 30.8, .60), timber, .07))
        add(k.box("End board", (s*22.90, 0, 2.8), (.70, 32.4, 4.4), oak, .06))
        add(_handle(s*22.90, paint if index % 2 else ash))
        add(k.box("Kick rail", (0, s*15.85, 1.75), (45.1, .70, 2.30), timber, .07))
        add(k.box("Painted rail", (0, s*15.85, 4.70), (45.1, .70, 3), paint, .08))
        for b in (-1, 1):
            add(k.box("Corner batten", (s*21.70, b*14.65, 5.80), (1.70, 1.70, 9), ash, .12))
            for z in (1.75, 4.7):
                nail = k.cylinder("Clout", (s*21.70, b*16.23, z), .16, .07, steel, sides=7)
                nail.rotation_euler.x = pi/2
                add(nail)
    x = (-1 if index in (1, 2) else 1) * (8.8 + index*.67)
    add(_print("Grower panel", (-x, -16.20, 4.7), 6.27, 2.79, stamp, cork))
    tag = [k.box("Price holder", (0, 0, 0), (14.25, .21, 6.25), cork, .08),
           _print("Chalk ticket", (0, -.105, 0), 14., 6., ticket, cork)]
    k.transform(tag, (x, -16.305, 3.93), (0, .025*(-1)**index, 0))
    objects.extend(tag)
    add(k.box("Spring clip", (x, -15.95, 6.77), (1.7, .77, .20), steel, .05))
    add(k.box("Clip back", (x, -15.62, 6.45), (1.7, .12, .52), steel, .03))


def _body(crop, x, y, radius, rng, sign):
    """Slightly irregular loft with a welded polar seam and a split print UV."""
    profile = PROFILES[crop]
    root = crop == "Carrots"
    segments = 10 if root else 12
    yaw = rng.uniform(-.045, .045) if root else rng.uniform(0, tau)
    tilt = .155 if crop == "Pears" else .08
    roll = -sign*pi/2 if root else rng.uniform(-tilt, tilt)
    if root and sign == -1:
        yaw += .17 if x < 0 else -.13
    rotation = Euler((roll, rng.uniform(-tilt, tilt), yaw)).to_matrix()
    angle = rng.uniform(0, tau)
    length = radius * rng.uniform(.94, 1.06)
    offset = profile[-1][1]*.5 if root else 0
    center = Vector((x, y, 0))

    def point(r, h, t):
        a = angle + t*tau
        lobe = .032 if crop == "Apples" else .016
        width = radius*r * (1 + lobe*cos(5*a + angle) + .009*sin(a*3-h*4))
        return center + rotation @ Vector((width*cos(a) + radius*.05*sin(2*h),
                                           width*sin(a), length*(h-offset)))

    verts = [point(*profile[0], 0)]
    for r, h in profile[1:-1]:
        verts.extend(point(r, h, j/segments) for j in range(segments))
    verts.append(point(*profile[-1], 0))
    z0 = min(p.z for p in verts)
    for p in verts:
        p.z -= z0
    faces, uvs = [], []
    top = len(profile)-1
    for i in range(top):
        for j in range(segments):
            u, un = j/segments, (j+1)/segments
            v, vn = i/top, (i+1)/top
            a, b = (i-1)*segments + 1 + j, (i-1)*segments + 1 + (j+1) % segments
            if i == 0:
                faces.append((0, b+segments, a+segments))
                uvs.append((((u+un)/2, v), (un, vn), (u, vn)))
            elif i == top-1:
                faces.append((a, b, len(verts)-1))
                uvs.append(((u, v), (un, v), ((u+un)/2, vn)))
            else:
                # Resolve each non-planar quad once. Blender's poly BVH and
                # the exporter can otherwise choose different diagonals.
                faces.extend([(a, b, b+segments), (a, b+segments, a+segments)])
                uvs.extend([((u, v), (un, v), (un, vn)), ((u, v), (un, vn), (u, vn))])
    return verts, faces, uvs


def _settle(verts, faces, support):
    """Seat the second course on the actual lofts below, including taper."""
    hi = support[1] + .01
    tree = support[0]

    def intersects(z):
        test = [(p.x, p.y, p.z+z) for p in verts]
        return bool(tree.overlap(BVHTree.FromPolygons(test, faces)))

    lo = hi - .4
    while not intersects(lo):
        hi, lo = lo, lo-.4
        if lo < 0:
            raise ValueError("Unsupported produce")
    for _ in range(14):
        m = (lo+hi)*.5
        if intersects(m):
            lo = m
        else:
            hi = m
    return hi


def _leaf(start, delta, width, paint, *, frond=False):
    """Closed, folded leaf with a raised midrib and a shaded return face."""
    side = Vector((-delta.y, delta.x, 0)).normalized()
    widths = (.17, .75, .34, 1., .44, .98, .38) if frond else (.44, 1., .85, .43)
    verts = [start]
    for i, span in enumerate(widths, 1):
        t = i/(len(widths)+1)
        hub = start + t*delta + Vector((0, 0, 3.3*t*(1-t)))
        rise = Vector((0, 0, width*.16))
        verts.extend([hub+width*span*side, hub+rise, hub-width*span*side, hub-rise])
    verts.append(start+delta)
    faces = []
    for j in range(4):
        a, b = 1+j, 1+(j+1) % 4
        faces.append((0, b, a))
        for _ in range(len(widths)-1):
            faces.append((a, b, b+4, a+4))
            a, b = a+4, b+4
        faces.append((a, b, len(verts)-1))
    return k.mesh("Frond" if frond else "Leaf", verts, faces, paint, smooth=True)


def _crown(objects, crop, tip, sign, leafy, rng):
    wood = k.mat("OrchardStem", "#5d3d22", .84)
    herb = k.mat("OrchardHerb", "#68872c", .67)
    green = k.mat("OrchardGreen", "#375f29", .50)
    if crop == "Carrots":
        # Join the three frond tips to a short central crown entering the
        # root. Their leaves otherwise meet the vegetable at a single point.
        axis = Vector((0, sign, 0))
        objects.append(k.tube("Stalk", [tip-.18*axis, tip+.15*axis], .14, herb, sides=6))
        for j in (-1, 0, 1):
            delta = Vector((j*1.25, sign*rng.uniform(3.5, 4.7), rng.uniform(2, 4.7)))
            objects.append(_leaf(tip, delta, .64, green if j else herb, frond=True))
        return

    a = rng.random()*tau
    if crop == "Oranges":
        root = tip + Vector((0, 0, .13))
        verts = [root, tip-Vector((0, 0, .10))]
        faces = []
        for j in range(10):
            t, r = a+j*tau/10, (.21 if j%2 else .46)
            verts.append(tip + Vector((r*cos(t), r*sin(t), .11-.23*r)))
            b, c = j+2, (j+1)%10+2
            faces.extend([(0, b, c), (1, c, b)])
        objects.append(k.mesh("Calyx", verts, faces, herb))
    else:
        stem = 1.58 if crop == "Pears" else 1.84
        root = tip + Vector((.31*cos(a), .31*sin(a), stem))
        mid = root.lerp(tip, .51) + Vector((.18*sin(a), -.18*cos(a), 0))
        objects.append(k.tube("Stalk", [tip - Vector((0, 0, .10)), mid, root], .105, wood, sides=5))
    if leafy:
        delta = Vector((3.55*cos(a), 3.55*sin(a), rng.uniform(.50, 1.25)))
        # Seat the leaf's point inside the stem/calyx. Touching the exact
        # end cap left intermittent gaps after rounding and triangulation.
        base = root.lerp(tip, .5) if crop == "Oranges" else root.lerp(mid, .07)
        objects.append(_leaf(base, delta, 1.01, rng.choice((green, herb))))


def _placements(crop, rng):
    # A lightly picked-over second course. Pear necks rise above their tray.
    if crop == "Carrots":
        for j in range(10):
            yield 0, (j-4.5)*4.30, rng.uniform(-.30, .30), rng.uniform(1.78, 1.96), 1
        for j in (-4, -3, -2, -1, 1, 2, 3, 4):
            yield 1, j*4.30, rng.uniform(-.55, 1.), rng.uniform(1.76, 1.92), -1
    else:
        for j in range(4):
            for i in range(5):
                if crop == "Pears":
                    if (i, j) == (3, 1):
                        continue
                    x = (i-2)*8.2 + rng.uniform(-.42, .42) + (.31 if j%2 else -.31)
                    y = (j-1.5)*7.41 + rng.uniform(-.22, .22)
                    yield 0, x, y, rng.uniform(3.08, 3.45), 1
                else:
                    yield (0, (i-2)*8.25 + rng.uniform(-.28, .28),
                           (j-1.5)*7.41 + rng.uniform(-.12, .12), rng.uniform(3.19, 3.49), 1)
        if crop != "Pears":
            for place in rng.sample(range(12), 7):
                col, row = place % 4, place // 4
                yield (1, (col-1.5)*8.25 + rng.uniform(-.35, .35),
                       (row-1)*7.41 + rng.uniform(-.10, .10), rng.uniform(3.25, 3.55), 1)


def _fill(objects, seed, crop, skin):
    rng = Random(seed)
    deck, planks = [], []
    for board in objects:
        if board.name.startswith("Tray floor"):
            board.data.calc_loop_triangles()
            planks.extend(tuple(i+len(deck) for i in f.vertices) for f in board.data.loop_triangles)
            deck.extend(v.co + board.location for v in board.data.vertices)
    base = BVHTree.FromPolygons(deck, planks), max(v.z for v in deck)
    points, polys = [], []
    support = None
    for layer, x, y, radius, sign in _placements(crop, rng):
        verts, faces, tex = _body(crop, x, y, radius, rng, sign)
        if layer:
            if support is None:
                support = BVHTree.FromPolygons(points, polys), max(v.z for v in points)
            z = _settle(verts, faces, support)
        else:
            z = _settle(verts, faces, base)
            polys.extend(tuple(i+len(points) for i in f) for f in faces)
            points.extend(verts)
        for p in verts:
            p.z += z
        objects.append(k.mesh(crop, verts, faces, skin, smooth=True, uvs=tex))
        leafy = rng.random() < .55 and (layer or crop == "Pears")
        _crown(objects, crop, verts[-1], sign, leafy, rng)


def _pot(objects, origin, radius, height, clay, soil):
    """Rolled terracotta lip and a recessed soil surface in one solid mesh."""
    profile = [(.63, 0), (.68, .04), (.85, .74), (.96, .75), (1, .97),
               (.98, 1), (.89, 1), (.87, .92)]
    n = 18
    verts = [origin + Vector((r*radius*cos(t*tau/n), r*radius*sin(t*tau/n), z*height))
             for r, z in profile for t in range(n)]
    faces = [tuple(reversed(range(n)))]
    for ring in range(len(profile)-1):
        for i in range(n):
            a, b = ring*n + i, ring*n + (i+1) % n
            faces.append((a, b, b+n, a+n))
    faces.append(tuple(range(len(verts)-n, len(verts))))
    pot = k.mesh("Terracotta", verts, faces, clay)
    pot.data.materials.append(soil)
    pot.data.polygons[-1].material_index = 1
    for i, face in enumerate(pot.data.polygons[1:-1]):
        face.use_smooth = (i//n) in (1, 3, 6)
    objects.append(pot)
    return origin + Vector((0, 0, .92*height))


def _marker(objects, origin, title, wood):
    marker = Image.new("RGB", (320, 120), "#f6eccd")
    draw = ImageDraw.Draw(marker)
    ink = "#234e3c"
    draw.rectangle((4, 4, 315, 115), outline=ink, width=4)
    draw.text((160, 56), title, font=k.font(48, "serif_bold"), fill=ink, anchor="mm")
    draw.line((111, 96, 209, 96), fill="#bc8738", width=5)
    print_mat = k.mat("Orchard"+title, "#f6eccd", .80,
                      image=marker.resize((160, 60), Image.Resampling.LANCZOS))
    peg = [k.box("Bamboo stake", (0, 0, 1.8), (.54, .20, 4.0), wood, .04),
           k.box("Plant label", (0, -.18, 3.25), (5.70, .18, 2.22), wood, .045),
           _print("Herb name", (0, -.27, 3.25), 5.5, 2.06, print_mat, wood)]
    objects.extend(k.transform(peg, origin, (-.055, .045, 0)))


def _spikes(name, blades, material):
    """Small closed lanceolate leaves and petals, batched per paint."""
    verts, faces = [], []
    for a, b, width in blades:
        axis = (b-a).normalized()
        u = axis.cross(Vector((1, 0, 0)) if abs(axis.z) > .9 else Vector((0, 0, 1)))
        u = u.normalized()*width
        v = axis.cross(u)*.57
        p = a.lerp(b, .55)
        i = len(verts)
        verts.extend((a, b, p+u, p+v, p-u, p-v))
        for j in range(4):
            m, n = i+2+j, i+2+(j+1) % 4
            faces.extend(((i, n, m), (i+1, m, n)))
    return k.mesh(name, verts, faces, material, smooth=True)


def _basil(objects, base, rng):
    pale = k.mat("OrchardBasilTips", "#86ab33", .53)
    green = k.mat("OrchardBasilLeaf", "#498328", .48)
    for i in range(4):
        t = i*tau/3
        out = Vector((cos(t), sin(t), 0)) if i else Vector((0, 0, 0))
        bottom = base+out*1.1
        top = base+out*3.35+Vector((0, 0, 15 if i == 0 else rng.uniform(8, 12)))
        objects.append(k.tube("Basil shoot", [bottom, top], .13, pale, sides=5))
        for j in range(5):
            start = bottom.lerp(top, .58+j*.10)
            angle = t+j*pi/2+rng.uniform(-.45, .45)
            length = 4.45-j*.47
            for sign in (-1, 1):
                delta = Vector((length*cos(angle)*sign, length*sin(angle)*sign, j*.73-1.6))
                objects.append(_leaf(start, delta, .42*length, green if j < 4 else pale))


def _rosemary(objects, base, rng):
    sage = k.mat("OrchardSage", "#3a6343", .61)
    silver = k.mat("OrchardSilver", "#88a766", .60)
    for i in range(6):
        t = i*tau/5
        out = Vector((cos(t), sin(t), 0)) if i else Vector((0, 0, 0))
        bottom = base+out*1.53
        top = base+out*4.04+Vector((0, 0, 18 if i == 0 else rng.uniform(11, 16)))
        objects.append(k.tube("Rosemary branch", [bottom, top], .11, sage, sides=5))
        blades = []
        for j in range(10):
            start = bottom.lerp(top, .33+j*.074)
            for a in range(4):
                angle = a*pi/2+j*2.38+t
                delta = Vector((cos(angle)*1.42, sin(angle)*1.42, rng.uniform(1.4, 2.6)))
                blades.append((start, start+delta, rng.uniform(.11, .18)))
        objects.append(_spikes("Rosemary needles", blades, sage if i % 3 else silver))


def _chives(objects, base, rng):
    green = k.mat("OrchardChivesLeaf", "#548439", .60)
    violet = k.mat("OrchardChivesFlowers", "#b97aba", .59)
    pale = k.mat("OrchardChivesBud", "#e6b2df", .59)
    for i in range(35):
        t = i*2.40
        out = Vector((cos(t), sin(t), 0))
        bottom = base+out*rng.uniform(.2, 2.27)
        top = base+out*rng.uniform(2, 5)+Vector((0, 0, rng.uniform(7.5, 13.5)))
        if i < 3:
            top.z += 5
            buds = []
            for j in range(20):
                z = .1*j-.92
                r = (1-z*z)**.5
                axis = Vector((r*cos(2.4*j), r*sin(2.4*j), z))
                buds.append((top, top+axis*rng.uniform(.82, 1.19), .34))
            objects.append(_spikes("Chive blossom", buds, violet if i != 1 else pale))
        mid = bottom.lerp(top, .53)-out*.5
        objects.append(k.tube("Chive stem", [bottom, mid, top], rng.uniform(.070, .11),
                              green, sides=5))


def _herbs():
    """A narrow, freestanding windowsill tray of living kitchen herbs."""
    rng = Random(269)
    enamel = k.mat("OrchardEnamel", "#33625d", .33, .14)
    cream = k.mat("OrchardRim", "#e4ddbf", .34, .16)
    soil = k.mat("OrchardSoil", "#3b281e", .93, grain="skin")
    wood = k.mat("OrchardBamboo", "#cea66f", .58, grain="wood")
    objects = [k.box("Enamel base", (0, 0, .30), (29.8, 23.4, .60), enamel, .23, segments=2)]
    for sign in (-1, 1):
        objects.append(k.box("Enamel edge", (0, sign*11.5, 1.01), (29.8, .40, .82), enamel, .09))
        objects.append(k.box("Enamel edge", (sign*14.7, 0, 1.01), (.40, 22.60, .82), enamel, .09))
    # Mitre each corner in its own diagonal plane to avoid tube roll at the
    # closing seam. Each edge shares the same inner, outer and top samples.
    verts, faces = [], []
    for i, (sx, sy) in enumerate(((-1, -1), (1, -1), (1, 1), (-1, 1))):
        for j in range(7):
            t = j*tau/7
            verts.append((sx*(14.7+.16*cos(t)), sy*(11.5+.16*cos(t)), 1.42-.16*sin(t)))
            a, b, m = i*7, (i+1)%4*7, (j+1)%7
            faces.append((a+j, a+m, b+m, b+j))
    objects.append(k.mesh("Tray piping", verts, faces, cream, smooth=True))
    for title, x, y, r, h, hue, plant in (
        ("Basil", -7.25, -2.35, 5.32, 8.10, "#b65b33", _basil),
        ("Rosemary", .85, 4.80, 5.03, 9.50, "#a34b30", _rosemary),
        ("Chives", 7.15, -4.25, 4.70, 7.20, "#cb7843", _chives),
    ):
        clay = k.mat("Orchard"+title+"Pot", hue, .83, grain="skin")
        top = _pot(objects, Vector((x, y, .6)), r, h, clay, soil)
        _marker(objects, top + Vector((0, -.78*r, 0)), title, wood)
        plant(objects, top, rng)
    return objects


def build():
    assets = {}
    for i, (crop, title, price, farm, color, rgb, roughness) in enumerate(CROPS):
        name = "Orchard"+crop
        ticket = k.mat(name+"Ticket", "#1b302f", .76, image=_ticket(crop, title, price))
        stamp = k.mat(name+"Stamp", "#f3ddb6", .72, image=_stamp(farm, color))
        paint = k.mat(name+"Rail", color, .66, grain="wood")
        skin = k.mat(name+"Skin", rgb, roughness, image=_skin(crop, 190+i))
        objects = []
        _crate(objects, i, ticket, stamp, paint)
        _fill(objects, 127+i, crop, skin)
        assets[name] = k.transform(objects, offset=(0, .0875, 0))
    assets["OrchardHerbs"] = _herbs()
    return assets
