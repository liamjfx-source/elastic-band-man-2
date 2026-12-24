"""Fitted shop woodwork for the retained Old Terrace shelf and counter blocks.

The shelf frame is empty in the three measured 240 x 78 x 23 cm deck volumes.
The counter facing has a flat rear mounting surface 3 cm behind its pivot.
"""
from math import cos, pi, sin
from PIL import Image, ImageDraw

import kit as k


def _lettering(counter):
    """Two enamel designs sharing the green, gilt and cream of the storefront."""
    w, h = (700, 224) if counter else (936, 80)
    ink, gold, cream, leaf = "#103e35", "#f5c562", "#fff4d8", "#89ba95"
    im = Image.new("RGB", (2*w, 2*h), ink)
    pen = ImageDraw.Draw(im)
    if counter:
        for inset, weight in ((14, 5), (27, 2)):
            pen.rounded_rectangle((inset, inset, 2*w-inset, 2*h-inset), 44,
                                  outline=gold, width=weight)
        # A hand-painted row of three terraced houses under the rising sun.
        pen.ellipse((w-65, 48, w+65, 178), fill=gold)
        for i in range(11):
            a = pi*(.07+.086*i)
            pen.line([(w+cos(a)*75, 113-sin(a)*75),
                      (w+cos(a)*105, 113-sin(a)*78)], fill=gold, width=3)
        for offset in (-1, 1, 0):
            x, y = w+offset*92, 109+abs(offset)*10
            pen.rectangle((x+18, y-27, x+31, y), fill=cream)
            pen.polygon([(x-46, y+49), (x-46, y+1), (x, y-34), (x+46, y+1),
                         (x+46, y+49)], fill=ink, outline=cream, width=4)
            pen.rectangle((x-7, y+27, x+7, y+49), fill=gold)
            for dx in (-24, 24):
                for dz in (7, 30):
                    pen.rectangle((x+dx-5, y+dz, x+dx+5, y+dz+12), fill=cream)
        for side in (-1, 1):
            for y, stop in ((128, 380), (145, 490)):
                pen.line([(w+side*165, y), (w+stop*side, y)], fill=gold, width=3)
                x = w+(stop+15)*side
                pen.polygon([(x-8, y), (x, y-6), (x+8, y), (x, y+6)], fill=cream)
        pen.text((w, 254), "OLD TERRACE", anchor="mm", font=k.font(125, "serif_bold"), fill=cream)
        pen.text((w, 364), "G R O C E R S", anchor="mm", font=k.font(57), fill=gold)
        for side in (-1, 1):
            for length in range(3):
                pen.line([(w+side*273, 354+length*10),
                          (w+side*(542-length*41), 354+length*10)], fill=cream, width=3)
    else:
        face = k.font(112, "serif_bold")
        pen.text((w+3, h+4), "Old Terrace Stores", anchor="mm", font=face, fill="#845827")
        pen.text((w, h-1), "Old Terrace Stores", anchor="mm", font=face, fill=cream)
        # Mirrored oak sprays, gold spines, fruit and a pair of lozenges.
        for s in (-1, 1):
            x = w + s*609
            pen.polygon([(x-14, h), (x, h-16), (x+14, h), (x, h+16)], fill=gold)
            pen.line([(w+s*642, h), (w+s*888, h)], fill=gold, width=4)
            for i in range(5):
                x = w+s*(665+i*42)
                for t in (-1, 1):
                    y = h+t*(46-4*abs(2-i))
                    pen.polygon([(x, h+t*4), (x+s*28, h+t*15),
                                 (x+s*36, y), (x+s*13, y-t*8)],
                                fill=leaf if i % 2 else cream)
                    pen.line([(x, h+t*3), (x+s*25, y-t*10)], fill=gold, width=2)
            x = w + s*894
            pen.ellipse((x-8, h-8, x+8, h+8), fill=gold)
    return k.mat("Terrace" + ("Cartouche" if counter else "Fascia"), ink, .37, .08,
                 image=im.resize((w, h), Image.Resampling.LANCZOS))


def _panel(label, x, y, z, width, height, p, *, depth=1.5, inset=3., face=None):
    """Mitred raised panel with one continuous moulded profile and a gilt fillet."""
    levels = [(0., 0., "shade"), (0., .35, "green"), (.12, .82, "light"),
              (.24, .94, "green"), (.34, .94, "brass"), (.44, .66, "shade"),
              (.64, .45, "shade"), (.92, 1., "light"), (1., 1., "green")]
    a, b = width/2, height/2
    pts, faces = [], []
    for j, (f, d, _) in enumerate(levels):
        u, v = a-f*inset, b-f*inset
        c = min(u, v, inset)*.44
        pts.extend((xx, -depth*d, zz) for xx, zz in (
            (-u+c, -v), (u-c, -v), (u, -v+c), (u, v-c),
            (u-c, v), (-u+c, v), (-u, v-c), (-u, -v+c)))
        if j:
            start = 8*(j-1)
            for i in range(8):
                m, n = start+i, start+(i+1) % 8
                faces.append((m, n, n+8, m+8))
    faces.extend((tuple(reversed(range(8))), tuple(range(len(pts)-8, len(pts)))))
    ob = k.mesh(label, pts, faces, p["green"])
    ob.location = (x, y, z)
    me = ob.data
    for j, (_, _, colour) in enumerate(levels[1:]):
        paint = p[colour]
        if paint.name not in me.materials:
            me.materials.append(paint)
        for poly in me.polygons[8*j:8*j+8]:
            poly.material_index = me.materials.find(paint.name)
    if face:
        me.materials.append(face)
        cap = me.polygons[-1]
        cap.material_index = len(me.materials)-1
        uv = me.uv_layers.new(name="Print").data
        for i in cap.loop_indices:
            point = me.vertices[me.loops[i].vertex_index].co
            uv[i].uv = (.5+point.x/(width-2*inset), .5+point.z/(height-2*inset))
    return ob


def _stud(parts, x, y, z, radius, depth, mat):
    obj = k.cylinder("Gilt boss", (x, y-depth*.5, z), radius, depth, mat, 12, .08)
    obj.rotation_euler.x = pi/2
    parts.append(obj)


def _rack(p):
    items = []

    def add(name, pos, dims, colour, bevel=.1, seg=1):
        items.append(k.box(name, pos, dims, p[colour], bevel, seg, profile=.5))

    # Side stiles bear against the ends of the three retained shelf blocks.
    for side in (-1, 1):
        x = side*123
        add("Rack stile", (x, 0, 104), (6, 83, 208), "green", .28, 2)
        end = _panel("Fielded end", 0, 0, 0, 77, 192, p, inset=5.)
        items.extend(k.transform([end], (side*126, 0, 104), (0, 0, side*pi/2)))
        for z in (6, 202):
            add("Column cap", (x, -42.5, z), (6.7, 2, 12), "oak", .24, 2)
            add("Column strap", (x, -43.7, z), (6.25, .4, 1.4), "brass", .07)
        for dx in (-1.9, 0, 1.9):
            add("Pilaster reed", (x+dx, -42.1, 104), (1.45, 1.2, 184),
                "brass" if not dx else "light", .46, 2)
    for i in range(20):
        add("Back stave", (12*i-114, 40, 104), (12, 2, 208), ("green", "sage")[i % 2], .18)

    add("Plinth", (0, 0, 3.5), (240, 77, 7), "shade", .28, 2)
    add("Drawer carcass", (0, 0, 19.5), (240, 76, 25), "oak")
    add("Bearing", (0, 0, 32.75), (240, 78, 1.5), "oak", .12)
    for x in (-80, 0, 80):
        items.append(_panel("Stock drawer", x, -38, 19.5, 78., 22.5, p, depth=1.3))
        for dx in (-8, 8):
            _stud(items, x+dx, -39.3, 19.5, 1.55, .65, p["brass"])
        grip = [(-8, 0), (-8, 1.35), (-7.55, 2.35), (-6.4, 2.85),
                (6.4, 2.85), (7.55, 2.35), (8, 1.35), (8, 0)]
        items.append(k.tube("Pull handle", [(x+dx, -39.95-dy, 19.5) for dx, dy in grip],
                            .59, p["brass"], sides=8))

    # These applied fronts stop at the deck edges. All stock rests directly
    # on the original shelves, with no second support plane or surface decal.
    for z in (45, 100, 155):
        add("Shelf facing", (0, -39.65, z), (240, 1.3, 22.8), "oak", .14)
        for x in (-80, 0, 80):
            items.append(_panel("Shelf field", x, -40.3, z, 78, 16, p, inset=2.1, depth=1.2))
        for dz in (-9.7, 9.7):
            add("Brass lip", (0, -41, z+dz), (239.6, 1.4, 1.25), "brass", .24, 2)

    add("Cornice bed", (0, 0, 209), (254, 86, 2), "oak", .25, 2)
    add("Head rail", (0, 0, 222.5), (251, 80, 25), "green", .2)
    items.append(_panel("Shop name", 0, -40, 222.5, 238, 24, p, depth=2.6, inset=2.,
                        face=_lettering(False)))
    for x in (-122, 122):
        for z in (215.5, 222.5, 229.5):
            _stud(items, x, -40, z, 1.5, .7, p["brass"])
    add("Gold line", (0, 0, 235.5), (254, 85, 1), "brass", .12)
    add("Cornice", (0, 0, 237.5), (256, 88, 3), "oak", .57, 2)
    add("Cornice cap", (0, 0, 239.5), (255, 87, 1), "green", .2)
    return items


def _counter(p):
    # Keep one continuous unbroken face for the back-to-counter mounting.
    items = [k.box("Contact board", (0, 2.2, 47.5), (395, 1.6, 95), p["green"])]
    for z, h, d, colour in ((4., 8., 4., "shade"), (8.5, 1., 4.15, "brass"),
                             (10., 2., 3.6, "oak"), (85., 2., 3.6, "green"),
                             (86.5, 1., 4.15, "brass"), (91., 8., 4.4, "oak")):
        items.append(k.box("Counter apron", (0, 1.4-d*.5, z), (395, d, h), p[colour],
                           min(.4, h*.18), 2, profile=.5))
    for s in (-1, 1):
        for x in (64.5, 129, 193.5):
            items.append(k.box("Counter stile", (s*x, .1, 47.5), (5., 2.6, 73),
                               p["light"], .35, 2, profile=.5))
            items.append(k.box("Inlaid stripe", (s*x, -1.4, 47.5), (.74, .4, 65),
                               p["brass"], .09))
        for x in (96.75, 161.25):
            items.append(_panel("Counter field", s*x, 1.4, 47.5, 58., 69., p, depth=2, inset=5.))
            for z in (25, 70):
                _stud(items, s*x, -.6, z, 1.15, .7, p["brass"])
            for step in (-1, 0, 1):
                width = 13.5 if not step else 7.5
                lozenge = k.box("Carved diamond", (s*x+step*16.5, -1, 47.5),
                                (width, .8, width), p["brass" if not step else "light"], .28)
                lozenge.rotation_euler.y = pi/4
                items.append(lozenge)
    items.append(_panel("Counter centre", 0, 1.4, 47.5, 122., 69., p, depth=1.8, inset=5.))
    items.append(_panel("Counter sign", 0, -.4, 47.5, 110., 39., p, depth=2., inset=3.,
                        face=_lettering(True)))
    return items


def build():
    paints = {
        "shade": k.mat("TerraceShade", "#0f2923", .59),
        "green": k.mat("TerraceGreen", "#14463a", .42),
        "light": k.mat("TerraceLight", "#26614d", .38),
        "sage": k.mat("TerraceSage", "#194a3e", .44),
        "brass": k.mat("TerraceBrass", "#dcab57", .3, .79),
        "oak": k.mat("TerraceOak", "#a26035", .46, grain="wood"),
    }
    return {"TerraceRackFrame": _rack(paints), "TerraceCounterFront": _counter(paints)}
