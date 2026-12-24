"""Two fitted dressers in centimetres. The backing at Y=18 receives a menu."""
from math import cos, pi, sin
from random import Random

from PIL import Image, ImageDraw

import kit as k


def _tile_print(river):
    """A ceramic maker's wave or a hand-painted ear of wheat, on the actual tile."""
    base, ink = ("#287473", "#b3e1c8") if river else ("#fff1d4", "#994635")
    size = (192, 384) if river else (384, 216)
    tile = Image.new("RGB", size, base)
    pen = ImageDraw.Draw(tile)
    if river:
        for y in (40, 192):
            for j in range(3):
                r = 81 - 17*j
                pen.arc((96-r, y-r, 96+r, y+r), 0, 180, ink, 6)
            pen.ellipse((85, y+3, 107, y+25), "#efbb65")
            pen.arc((-80, y+66, 80, y+226), 270, 360, ink, 5)
            pen.arc((112, y+66, 272, y+226), 180, 270, ink, 5)
    else:
        pen.line(((38, 162), (101, 119), (265, 95), (345, 53)), ink, 6)
        for i in range(7):
            x, y = 96+29*i, 121-4*i
            for side in (-1, 1):
                pen.polygon(((x, y), (x+8, y+side*31), (x+29, y+side*49),
                             (x+23, y+side*15)), ink if i % 2 else "#db9c48")
        for x, y in ((53, 63), (331, 142)):
            pen.ellipse((x-10, y-10, x+10, y+10), ink)
        pen.rounded_rectangle((6, 6, 377, 209), 20, outline="#dba962", width=4)
    return tile.resize(tuple(n//2 for n in size), Image.Resampling.LANCZOS)


def _paint_tile(obj, image):
    me = obj.data
    face = max((f for f in me.polygons if f.normal.y < -.9999), key=lambda f: f.area)
    me.materials.append(image)
    face.material_index = 1
    w, h = [2*max(abs(me.vertices[i].co[axis]) for i in face.vertices) for axis in (0, 2)]
    uv = me.uv_layers.new(name="Ceramic")
    for i in face.loop_indices:
        v = me.vertices[me.loops[i].vertex_index].co
        uv.data[i].uv = (.5+v.x/w, .5+v.z/h)


def _loft(name, rings, trim, face):
    """A stack of matching counterclockwise contours with a material at each bevel."""
    n = len(rings[0])
    quads = []
    for j in range(len(rings)-1):
        for i in range(n):
            a, b = j*n+i, j*n+(i+1) % n
            quads.append((a, b, b+n, a+n))
    quads += [tuple(reversed(range(n))), tuple(range(n*(len(rings)-1), n*len(rings)))]
    obj = k.mesh(name, [v for ring in rings for v in ring], quads, trim[0])
    for mat in (*trim[1:], face):
        if mat.name not in obj.data.materials:
            obj.data.materials.append(mat)
    for f in obj.data.polygons[:-2]:
        f.material_index = obj.data.materials.find(trim[f.index//n].name)
    obj.data.polygons[-1].material_index = obj.data.materials.find(face.name)
    return obj


def _field(x, z, width, height, river, p):
    """A round-topped coffee cupboard or a pointed ogee inlaid bakery door."""
    if river:
        outline = [(-1, -1), (1, -1)]
        outline += [(cos(i*pi/16), .65+.35*sin(i*pi/16)) for i in range(17)]
    else:
        outline = [(-1, -1), (1, -1), (1, .85), (.84, .85), (.68, .86),
                   (.48, .91), (.34, .97), (.20, .993), (0, 1),
                   (-.20, .993), (-.34, .97), (-.48, .91), (-.68, .86),
                   (-.84, .85), (-1, .85)]
    # A stepped ogee bead encloses the slightly recessed panel.
    rings = [[(x+dx*(width/2-inset), -16-depth, z+dz*(height/2-inset))
              for dx, dz in outline] for inset, depth in
             ((0, 0), (.48, .49), (1, .65), (1.28, .65), (1.8, .42), (2.5, .18))]
    return _loft("Raised panel", rings, [p["shadow"], p["paint"], p["gold"],
                                        p["paint"], p["shadow"]], p["field"])


def _fluted_post(x, bottom, top, p, river):
    # Actual carved channels catch grazing sunlight. No separate applied strips.
    cuts = 5 if river else 3
    profile = [(x-3.9, 18), (x-3.9, 11.5), (x-3.55, 11.15)]
    # Keep sample points off the inflections to avoid sliver triangles on the end caps.
    steps = 10
    profile += [(x-3+6*i/(cuts*steps), 11.15+.51*sin(pi*i/steps)**2)
                for i in range(cuts*steps+1)]
    profile.extend(((x+3.55, 11.15), (x+3.9, 11.5), (x+3.9, 18)))
    rings = [[(u, v, z) for u, v in profile] for z in (bottom, top)]
    return _loft("Fluted stile", rings, [p["paint"] if river else p["wood"]], p["wood"])


def _splashback(box, p, river):
    box("Grout bed", (0, 17.8, 126), (144, .4, 36), p["mortar"])
    tiles = p["ceramic"]
    rng = Random(28 if river else 38)
    last = None
    for row in range(2 if river else 4):
        if river:
            cuts = [-72+9*n for n in range(17)]
            height = 18
        else:
            cuts = [-72, *range(-64 if row % 2 else -56, 72, 16), 72]
            height = 9
        for i, (a, b) in enumerate(zip(cuts, cuts[1:])):
            # Hand-laid brick bond and uneven glaze build up a broken highlight.
            shade = rng.choice([q for q in range(len(tiles)) if q != last])
            last = shade
            d = .88 + rng.randrange(5)*.03
            ob = box("Glazed tile", ((a+b)/2, 17.6-d/2, 108+height*(row+.5)),
                     (b-a-.27, d, height-.27), tiles[shade], .19)
            if ((river and i in ((2, 6, 10, 14) if row else (1, 5, 9, 13)))
                    or (not river and row == 2 and i in (1, 4, 7))):
                _paint_tile(ob, p["motif"])
    box("Capping strip", (0, 17.22, 145.3), (144.1, 1.56, 2.6), p["wood"], .18, 2)
    box("Capping bead", (0, 16.29, 145.3), (142.7, .3, .56), p["gold"], .08)


def _cabinet(river):
    paints = {}

    def finish(name, colour, rough=.44, metal=0., **kw):
        return k.mat("Dresser"+name, colour, rough, metal, **kw)

    tag = "River" if river else "Larch"
    paints["paint"] = finish(tag+"Enamel", "#145258" if river else "#823532", .38)
    paints["field"] = finish(tag+"Field", "#1b6666" if river else "#9a4840", .41)
    paints["shadow"] = finish(tag+"Reveal", "#0b3436" if river else "#4c2026", .6)
    paints["wood"] = finish(tag+"Oak", "#bd8051" if river else "#85472c", .4, grain="wood")
    paints["top"] = finish(tag+"Top", "#daa36c" if river else "#b57943", .32, grain="wood")
    paints["gold"] = finish("BrushedBrass", "#e5ae5e", .28, .82)
    paints["antique"] = finish("RichBronze", "#805231", .34, .73)
    paints["dark"] = finish("Kickboard", "#302928", .63)
    paints["mortar"] = finish("Grout", "#bcb29c", .86)
    palette = (("#2c7773", "#458d84", "#36877d", "#53968b", "#247776", "#468079") if river
               else ("#f4e0bb", "#ead3a8", "#f7e0c6", "#e6c5a4", "#eed8ba", "#fae7c6"))
    paints["ceramic"] = [finish(tag+"Glaze"+str(i), tone, .19+.018*i)
                         for i, tone in enumerate(palette)]
    paints["motif"] = finish(tag+"Motif", palette[0], .23, image=_tile_print(river))
    p = paints
    pieces = []

    def box(label, pos, dims, material, bevel=0, segments=1):
        item = k.box(label, pos, dims, material, bevel, segments, profile=.5)
        pieces.append(item)
        return item

    def handle(x, z, halfspan, vertical=False):
        """Two collars and an arched brass pull with a little finger space."""
        def point(u, y):
            return (x, y, z+u) if vertical else (x+u, y, z)
        for end in (-halfspan, halfspan):
            foot = k.cylinder("Rosette", point(end, -16.26), 1.64, .52,
                              p["antique"], 12, .1)
            foot.rotation_euler.x = pi/2
            pieces.append(foot)
        rail = [(-halfspan, -16.52), (-halfspan, -18.76), (-halfspan+.42, -19.84),
                (-halfspan+1.35, -20.3), (halfspan-1.35, -20.3),
                (halfspan-.42, -19.84), (halfspan, -18.76), (halfspan, -16.52)]
        pieces.append(k.tube("Brass bow", [point(u, y) for u, y in rail], .72, p["gold"], sides=10))

    # Recessed toe board and a narrow metal shoe under the painted plinth.
    box("Toe kick", (0, 3, 4), (150, 32, 8), p["dark"], .3)
    box("Brass shoe", (0, 1.75, 8.28), (159, 38.5, .56), p["gold"], .08)
    box("Pedestal", (0, 1.75, 10.28), (160, 39.5, 3.44), p["wood"], .38, 2)
    box("Carcase", (0, 4.25, 57), (158, 35.5, 90), p["shadow"], .32)
    for s in (-1, 1):
        box("Lower stile", (75.35*s, -15.5, 57), (6.4, 4, 90), p["paint"], .32, 2)
        box("Brass fillet", (75.35*s, -17.67, 57), (.57, .34, 84), p["gold"], .09)
    box("Fascia", (0, 2, 102.7), (160, 40, 1.4), p["paint"], .15)
    box("Counter neck", (0, 1, 103.7), (161, 42, .6), p["gold"], .08)
    box("Solid oak top", (0, 0, 106), (164, 44, 4), p["top"], .55, 3)

    count = 3 if river else 4
    for i in range(count):
        width = 144/count
        x = (i-(count-1)/2)*width
        z = 57 if river else 46
        height = 89.2 if river else 67.2
        box("Painted door", (x, -14.75, z), (width-.62, 2.5, height), p["paint"], .24, 2)
        pieces.append(_field(x, z, width-11.5, height-13, river, p))
        if river:
            handle(x, 98.26, 7.25)
        else:
            handle(x+(14.9 if i % 2 == 0 else -14.9), 64.6, 5.5, vertical=True)
    if not river:
        for s in (-1, 1):
            box("Pastry drawer", (s*36, -14.75, 91), (71.38, 2.5, 21.2), p["wood"], .4, 2)
            handle(s*36, 91, 8)
            for end in (-1, 1):
                box("Drawer bead", (s*36, -16.16, 91+end*7.75),
                    (66, .32, .48), p["gold"], .1)

    # The existing enamel boards fasten directly to this plane.
    box("Menu backing", (0, 20, 172), (160, 4, 128), p["paint"], .25)
    _splashback(box, p, river)
    for side in (-1, 1):
        x = side*76.6
        pieces.append(_fluted_post(x, 116., 228., p, river))
        for z in (111.5, 232.5):
            box("Stile block", (x, 13.8, z), (8.8, 8.4, 7), p["paint"], .34, 2)
        for z in (115.5, 228.5):
            box("Brass collar", (x, 13.75, z), (9., 8.5, 1), p["gold"], .18, 2)

    box("Cornice", (0, 15.5, 240), (160, 13, 8), p["wood"], .21)
    box("Ovolo", (0, 14.25, 244.38), (162, 15.5, .76), p["gold"], .14, 2)
    box("Crown", (0, 13, 246.38), (164, 18, 3.24), p["wood"], .64, 3)
    if river:
        # Twelve scallops with a thin gilded return along the lower edge.
        shape = [(-79+158*i/144, 239.25-2.6*sin(pi*(i % 12)/12)) for i in range(145)]
        shape.extend(((79, 244), (-79, 244)))
        rings = [[(x, y, z) for x, z in shape] for y in (9., 7.65)]
        pieces.append(_loft("Scalloped valance", rings, [p["gold"]], p["paint"]))
    else:
        for i in range(-13, 14):
            box("Dentil", (5.76*i, 7.87, 240), (3.45, 2.26, 5.3), p["wood"], .16)
        box("Gilt braid", (0, 8.53, 236.78), (158, .94, .85), p["gold"], .1)
    return pieces


def build():
    return {"LarchDresser": _cabinet(False), "RiverDresser": _cabinet(True)}
