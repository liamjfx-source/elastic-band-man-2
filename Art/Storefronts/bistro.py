"""Riverside two-seat café furniture and an oxeye daisy posy, in centimetres."""
from math import cos, pi, sin, sqrt, tau

from mathutils import Vector
import numpy as np
from PIL import Image

import kit as k


def _turn(name, profile, paint, sides=24, *, bands=None, closed=False):
    """Turn a solid or an open-centred ring from a radius/height section."""
    angles = [i*tau/sides for i in range(sides)]
    vertices = [(r*cos(a), r*sin(a), z) for r, z in profile for a in angles]
    count = len(profile) if closed else len(profile)-1
    faces = []
    for j in range(count):
        a, b = j*sides, ((j+1) % len(profile))*sides
        for i in range(sides):
            q = (i+1) % sides
            faces.append((a+i, a+q, b+q, b+i))
    if not closed:
        faces.extend((tuple(reversed(range(sides))), tuple(range(count*sides, (count+1)*sides))))
    obj = k.mesh(name, vertices, faces, paint, smooth=True)
    me = obj.data
    for p in me.polygons:
        if abs(p.normal.z) > .99999:
            p.use_smooth = False
    for row, material in (bands or {}).items():
        if material.name not in me.materials:
            me.materials.append(material)
        for poly in me.polygons[row*sides:(row+1)*sides]:
            poly.material_index = me.materials.find(material.name)
    return obj


def _strip(name, vertices, paint, smooth=False):
    """Join successive four-point ribbon sections with enclosed ends."""
    faces = [(3, 2, 1, 0)]
    for a in range(0, len(vertices)-4, 4):
        for j in range(4):
            q = (j+1) % 4
            faces.append((a+j, a+q, a+4+q, a+4+j))
    faces.append(tuple(range(len(vertices)-4, len(vertices))))
    return k.mesh(name, vertices, faces, paint, smooth=smooth)


def _walnut():
    """Twelve matched veneer leaves around the grain of the centre boss."""
    y, x = (np.mgrid[:240, :240]-119.5)/119.5
    r = np.hypot(x, y)
    theta = np.arctan2(y, x)
    leaf = (theta * 12 / tau) % 2
    offset = (np.abs(1-leaf)-.5)*tau/12
    l, w = r*np.cos(offset), r*np.sin(offset)
    grain = w + .038*np.cos(l*5.) + .017*np.cos(12*l+w*4) + .03*l
    bands = np.sin(grain*126 + 3*np.sin(grain*33)) + .53*np.sin(grain*248)
    light = 11*bands + 14*np.sin(grain*21) + np.where(leaf < 1, 7., -7.)
    light += np.random.default_rng(486).normal(0., 2., x.shape)
    colour = np.array([166., 92., 52.]) + light[:, :, None]*[1., .74, .49]
    dark = np.logical_or((r > .86) & (r < .93), (r > .13) & (r < .173))
    colour[dark] *= [.55, .52, .55]
    for radius, width in ((.145, .008), (.87, .009), (.92, .009)):
        colour[abs(r-radius) < width] = (239., 189., 108.)
    return k.mat("BistroMarquetry", "#a65c34", .33, image=Image.fromarray(colour.astype(np.uint8)))


def _table(iron, brass):
    rim = k.mat("BistroWalnut", "#8e442e", .37, grain="wood")
    foot = k.mat("BistroRubber", "#292d2c", .78)
    deck = _turn("Walnut bullnose", [(31.5, 71.4), (33.5, 71.4), (34.8, 72.1),
                 (35, 72.4), (35, 72.9), (34.9, 73.1), (34.9, 73.65), (35, 73.82),
                 (35, 74.44), (34.88, 74.78), (34.48, 75), (33.84, 75), (33.45, 75)],
                 rim, 64, bands={5: brass, 11: brass})
    me = deck.data
    me.materials.append(_walnut())
    lid = me.polygons[-1]
    lid.material_index = len(me.materials)-1
    uv = me.uv_layers.new(name="Veneer")
    for i in lid.loop_indices:
        p = me.vertices[me.loops[i].vertex_index].co
        uv.data[i].uv = (.5+p.x/66.9, .5+p.y/66.9)

    stem = _turn("Foundry standard", [
        (3.6, 5), (4.4, 5.5), (4.4, 6.45), (4.85, 6.65), (4.85, 7.4),
        (4.5, 7.6), (4.5, 11.5), (5.3, 12), (5.3, 13.6), (4.75, 14.2),
        (3.5, 15.2), (3.24, 17.1), (3.6, 17.6), (3.6, 18.6), (3.2, 19.1),
        (2.82, 19.3), (2.82, 54), (3.22, 54.3), (3.72, 54.8), (3.72, 56),
        (3.17, 56.45), (3.3, 58), (4.3, 60.1), (4.82, 61), (4.82, 62.3),
        (4.3, 62.65), (4.25, 65.7), (5.2, 67), (6.6, 68.4), (7., 69.98)],
        iron, 24, bands={3: brass, 12: brass, 18: brass, 23: brass})
    mount = k.cylinder("Cast spider plate", (0, 0, 70.52), 14.4, 2.14, iron, 28, .24)
    out = [deck, stem, mount]
    for i in range(10):
        a = tau*i/10
        out.append(k.cylinder("Raised flute", (2.8*cos(a), 2.8*sin(a), 36.6),
                              .3, 35.5, iron, 6))
    for i in range(4):
        glide = _turn("Table glide", [(2.33, 0), (2.5, .21), (2.5, .63), (2.74, .75),
                      (2.74, 1.38), (2.42, 1.75), (1.76, 2.1)], iron, 16,
                      bands={0: foot, 1: foot, 3: brass})
        glide.location.x = 23.7
        leg = k.tube("Curved toe", [(3.1, 0, 9.64), (7.2, 0, 9.24), (12, 0, 7.4),
                     (17.9, 0, 6.62), (21.2, 0, 6.14), (22.74, 0, 5.32),
                     (23.6, 0, 3.8), (23.7, 0, 1.36)], 1.89, iron, 10)
        brace = k.tube("Knee scroll", [(2.6, 0, 16), (5, 0, 17.5), (7.85, 0, 17.6),
                       (11.23, 0, 16.53), (14.1, 0, 14.6), (16.7, 0, 11.62),
                       (18.7, 0, 7.29)], .8, iron, 8)
        mount_bolt = k.cylinder("Table bolt", (11, 0, 69.27), .85, .55, brass, 8, .07)
        out += k.transform([glide, leg, brace, mount_bolt], rotation=(0, 0, pi/4+i*pi/2))
    return out


def _cane(index, warp, paint):
    """A flat reed alternately passes above and below perpendicular reeds."""
    pitch, half = 2.6, .94
    y = index*pitch
    limit = sqrt(18.65**2-y*y)
    levels = []
    for j in range(-7, 8):
        high = (index+j) % 2 == warp
        z = 44.77 + (.12 if high else -.12)
        for edge in (-half, half):
            x = j*pitch+edge
            if not levels or levels[-1][0] < limit:
                if x <= -limit:
                    levels = [(-limit, z)]
                else:
                    levels.append((min(limit, x), z))
    vertices = [(x, y+side, z+dz) for x, z in levels
                for side, dz in ((-half, -.08), (half, -.08), (half, .08), (-half, .08))]
    reed = _strip("Cane warp" if warp else "Cane weft", vertices, paint)
    if warp:
        reed.rotation_euler.z = pi/2
    return reed


def _chair(iron, brass):
    cherry = k.mat("BistroOxBlood", "#773632", .32, grain="wood")
    edge = k.mat("BistroCherry", "#aa5035", .4, grain="wood")
    colours = [k.mat("BistroCane"+str(i), c, .52, grain="wood")
               for i, c in enumerate(("#d59155", "#edb364", "#ce8640", "#efc278"))]
    seat = _turn("Bent seat rail", [(17.32, 40.6), (17.68, 40.1), (20.14, 40.1),
                 (20.75, 40.7), (20.75, 42.7), (20.61, 42.9), (20.61, 43.29),
                 (20.75, 43.49), (20.75, 44.22), (20.5, 44.74), (20., 45),
                 (17.87, 45), (17.32, 44.91)], cherry, 40, closed=True,
                 bands={5: brass, 10: edge})
    out = [seat]
    for warp in (True, False):
        for index in range(-6, 7):
            out.append(_cane(index, warp, colours[2*(index % 2)+int(warp)]))
    for sign in (-1, 1):
        for rear in (False, True):
            foot = _turn("Chair ferrule", [(1.18, 0), (1.38, .18), (1.38, .61),
                         (1.54, .73), (1.54, 3.15), (1.44, 3.31)],
                         brass, 12, bands={0: iron, 1: iron})
            x, y = (13.5, 19.5) if rear else (16.35, -16.35)
            foot.location = (sign*x, y, 0)
            out.append(foot)
            if not rear:
                out.append(k.tube("Front spindle", [(sign*x, y, 2.55),
                                  (sign*15.33, -15.33, 17.71), (sign*13.27, -13.27, 41.43)],
                                  1.43, cherry, 10))
    # The outer bentwood hoop runs from one back foot all the way over to the other.
    leg = [(13.5, 19.5, 2.55), (13.56, 16.94, 19.76), (14.76, 15.18, 37.33),
           (14.9, 15.1, 42.1), (14.98, 15.54, 48.82), (15.6, 18.86, 63.93)]
    crown = [(16.*cos(pi*i/20), 20.4+3*sin(pi*i/20), 70+16*sin(pi*i/20))
             for i in range(21)]
    out.append(k.tube("Back hoop", leg+crown+[(-x, y, z) for x, y, z in reversed(leg)],
                      1.45, cherry, 10))
    splat = [(15.86, 20.4, 70.2), (13.18, 20.8, 70.45), (11.5, 21.04, 69.8),
             (10.26, 21.13, 68.56), (9.44, 21.16, 66.74), (7.67, 19.93, 57)]
    arch = [(6.5*cos(pi*i/12), 19.9+.15*sin(pi*i/12), 52.-6.5*sin(pi*i/12))
            for i in range(13)]
    out.append(k.tube("Loop splat", splat+arch+[(-x, y, z) for x, y, z in reversed(splat)],
                      1.12, edge, 8))
    for sign in (-1, 1):
        stud = k.cylinder("Splat rivet", (0, 0, 0), .55, .51, brass, 10, .07)
        out += k.transform([stud], (sign*16, 19.07, 70.3), (pi/2, 0, 0))
    out.append(k.tube("Foot rail", [(20.38*cos(i*tau/36), 20.38*sin(i*tau/36), 19.5)
                                     for i in range(36)], 1.04, cherry, 8, cyclic=True))
    return out


def _blade(name, length, halfwidth, rise, material):
    """Cupped petal or leaf with a keeled underside and a rounded lip."""
    path = [(0, .1, 0.), (.35, .46, -.06), (.72, .84, .23), (.96, .64, .88), (1, .18, 1)]
    verts = []
    for t, w, h in path:
        z = h*rise
        verts.extend([(length*t, 0, z-.08), (length*t, halfwidth*w, z+.07*w),
                      (length*t, 0, z), (length*t, -halfwidth*w, z+.07*w)])
    return _strip(name, verts, material, smooth=True)


def _posy(brass):
    glaze = k.mat("BistroLagoon", "#206969", .23)
    cream = k.mat("BistroPorcelain", "#f4dfb3", .32)
    water = k.mat("BistroWater", "#213732", .17)
    stem = k.mat("BistroMallow", "#52753a", .63)
    mint = k.mat("BistroLaurel", "#83a651", .66)
    white = k.mat("BistroIvory", "#fff8e8", .55)
    rose = k.mat("BistroRose", "#f67e69", .57)
    gold = k.mat("BistroPollen", "#ed9d18", .61)
    bud = k.mat("BistroFloret", "#ffce56", .73)
    pot = _turn("Stoneware bud vase", [(2.42, 0), (2.61, .2), (2.61, .53),
                (2.77, .73), (3.49, 2.53), (3.56, 3.66), (3.48, 4.32),
                (3.31, 4.99), (3.24, 5.21), (3.05, 5.66), (2.92, 5.9),
                (2.31, 6.66), (1.79, 7.53), (1.49, 8.54), (1.47, 9.93),
                (1.66, 10.12), (1.72, 10.47), (1.59, 10.62), (1.29, 10.62),
                (1.2, 10.34), (1.16, 9.28), (1.19, 8.85)], glaze,
                bands={1: cream, 7: cream, 9: cream, 15: brass, 16: brass})
    out = [pot, k.cylinder("Water line", (0, 0, 9.45), 1.22, .19, water, 24)]
    flowers = [((-3.9, -.48, 16.9), (-.48, -.66, .68), white, 11, 2.25),
               ((.18, 1.87, 20.81), (.23, -.5, .82), rose, 8, 2.48),
               ((3.74, -.95, 17.48), (.51, -.6, .74), white, 11, 2.05)]
    for index, (end, direction, petal, count, radius) in enumerate(flowers):
        x, y, z = end
        stalk = [(.12*x, .22*y, 9.36), (.17*x, .3*y, 11.28),
                 (.5*x, .44*y, 13.52), (.8*x, .8*y, z-2), end]
        out.append(k.tube("Cut stem", stalk, .117, stem, 6))
        for i, angle in enumerate(((2.72, -2.3), (2., 1.1), (.32, -1.12))[index]):
            leaf = _blade("Laurel leaf", 4.27-i*.7, .78, .32, mint if i else stem)
            out += k.transform([leaf], stalk[1+i], (.29*(-1)**i, -.52, angle))
        face = [_turn("Daisy eye", [(.15, -.42), (.35, -.24), (.56, .04), (.53, .23),
                     (.31, .34)], gold, 14)]
        for i in range(6):
            a = i*tau/6
            face.append(k.cylinder("Daisy floret", (.32*cos(a), .32*sin(a), .311), .094,
                                   .135, bud, 6))
        for i in range(count):
            a = i*tau/count
            blade = _blade("Ray floret", radius-.28, radius*2.57/count, .47+.18*sin(a*4), petal)
            face += k.transform([blade], (.28*cos(a), .28*sin(a), .14),
                                (.08*sin(a*5), .14*cos(a*3), a))
        out += k.transform(face, end, Vector(direction).to_track_quat("Z", "Y").to_euler())
    return out


def _centre(objects):
    points = [ob.rotation_euler.to_matrix() @ v.co + ob.location
              for ob in objects for v in ob.data.vertices]
    for axis in (0, 1):
        extent = [p[axis] for p in points]
        for ob in objects:
            ob.location[axis] -= (max(extent)+min(extent))*.5
    return objects


def build():
    iron = k.mat("BistroIron", "#273235", .35, .55)
    brass = k.mat("BistroBrass", "#d9a35d", .29, .81)
    return {"BistroTable": _centre(_table(iron, brass)),
            "BistroChair": _centre(_chair(iron, brass)),
            "TablePosy": _centre(_posy(brass))}
