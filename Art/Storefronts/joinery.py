"""Freestanding shop fittings for window bays and counter islands."""
from math import pi
from PIL import Image, ImageDraw

import kit as k


def sign(name, caption, sub, shade):
    bg = Image.new("RGB", (1200, 372), shade)
    d = ImageDraw.Draw(bg)
    cream, gold = "#fff1ce", "#edbf76"
    d.rounded_rectangle((8, 8, 1192, 364), 36, outline=gold, width=7)
    d.rounded_rectangle((22, 22, 1178, 350), 25, outline=gold, width=2)
    face = k.font(112, "serif_bold")
    face = k.font(min(112, int(112*855/face.getlength(caption))), "serif_bold")
    d.text((600, 154), caption, font=face, fill=cream, anchor="mm")
    d.text((600, 276), sub, font=k.font(43), fill=gold, anchor="mm")
    for s in (-1, 1):
        # Two curved sprigs, with a different silhouette at each end.
        for y in range(5):
            x = 600 + s*(494 - y*4)
            t = 251-y*34
            d.line((x, t+26, x-s*4, t-34), fill=gold, width=5)
            d.polygon([(x, t), (x+s*30, t-8), (x+s*35, t-24), (x+s*19, t-22)], fill=gold)
            d.polygon([(x-s*2, t-8), (x-s*31, t-14), (x-s*39, t-29), (x-s*22, t-26)], fill=gold)
        for y in (120, 252):
            d.ellipse((600+s*531-4, y-4, 600+s*531+4, y+4), fill=cream)
    return k.mat("Shop" + name + "Type", shade, .4, .10,
                 image=bg.resize((600, 186), Image.Resampling.LANCZOS))


def build_counter(name, width, depth, height, colour, caption, sub, *, steps=False):
    pieces = []
    paint = k.mat("Shop" + name + "Enamel", colour, .41, .08)
    elm = k.mat("ShopStainedElm", "#b56c3a", .48, grain="wood")
    honey = k.mat("ShopBeech", "#d7a169", .43, grain="wood")
    light = k.mat("ShopOak", "#c48c57", .38, grain="wood")
    brass = k.mat("ShopMetal", "#c29148", .30, .79)
    recess = k.mat("ShopBacking", "#26282b", .67)
    trim = k.mat("ShopTrim", "#eee0c8", .39)

    def part(label, pos, size, mat, edge=.2, segments=1):
        pieces.append(k.box(label, pos, size, mat, edge, segments))
        return pieces[-1]

    def fascia(label, w, d, center_y, z):
        # Four staggered butcher-block strips with a continuous bullnose.
        for i, tone in enumerate((honey, light, honey, light)):
            part(label + " stave", (0, center_y + (i-1.5)*d*.25, z-1.75), (w, d*.25, 3.5), tone, .085)
        for side in (-1, 1):
            part(label + " edge", (side*(w*.5+.65), center_y, z-1.75), (1.3, d, 3.5), elm, .19, 2)

    part("Kick plinth", (0, 0, 4), (width-15, depth-12, 8), recess, .48)
    part("Shoe", (0, 0, 9.6), (width-6., depth-5, 3.2), paint, .36, 2)
    part("Shoe inlay", (0, 0, 11.52), (width-6.6, depth-5.5, .64), brass, .09)
    top, base = height-7., 11.84
    front = -depth*.5 + 3.
    # The panels and edge rails meet a dark recessed carcass.
    clear = width-19.2
    part("Carcass", (0, 0, (top+base)*.5), (width-9., depth-9., top-base), paint, .17)
    for side in (-1, 1):
        part("Front stile", (side*(clear*.5 + 2.25), front+.75, (top+base)*.5),
             (4.5, 1.5, top-base), paint, .20, 2)
        part("Side return", (side*(width*.5-4.), 0, (top+base)*.5),
             (1, depth-9., top-base), paint, .12, 2)
        for z in (base+6, top-6):
            part("Brass return", (side*(width*.5-3.41), 0, z), (.18, depth-10, .8), brass, .05)
    n = round(clear/4.35)
    for i in range(n):
        x = clear*((i+.5)/n-.5)
        part("Beadboard", (x, front+1, (top+base)*.5),
             (clear/n-.08, 1., top-base), paint, .21, 2)
    part("Neck", (0, 0, top+1.6), (width-5, depth-4., 3.2), paint, .44, 2)
    part("Counter brass line", (0, 0, top+3.35), (width-4, depth-3., .3), brass, .06)
    fascia("Counter", width-2.6, depth, 0, height)
    if steps:
        part("Rear riser", (0, 19, height+7.25), (width-5, 35.5, 14.5), paint, .3)
        part("Fine timber line", (0, 1.05, height+11.5), (width-6, .40, .65), brass, .07)
        fascia("Second course", width-2.6, 38., 19., height+18.)
    # Self-contained enamel shop plaque with physical brass studs.
    y = front+.5
    z = (base+top)*.5
    part("Plaque surround", (0, y-.38, z), (63., .76, 20.8), brass, .24, 2)
    face = part("Enamel ground", (0, y-.91, z), (61., .30, 19.35), paint, .11)
    lettering = sign(name, caption, sub, colour)
    # Print directly onto the outward bevel face, avoiding decal flicker.
    mesh = face.data
    mesh.materials.append(lettering)
    layer = mesh.uv_layers.new(name="Print")
    panel = min(mesh.polygons, key=lambda p: p.normal.y)
    panel.material_index = 1
    for i in panel.loop_indices:
        v = mesh.vertices[mesh.loops[i].vertex_index].co
        layer.data[i].uv = (.5 + v.x/60.78, .5 + v.z/19.13)
    for side in (-1, 1):
        for height_offset in (-8.25, 8.25):
            stud = k.cylinder("Button screw", (side*30.97, y-.80, z+height_offset),
                              .31, .16, trim, sides=10, bevel=.045)
            stud.rotation_euler.x = pi*.5
            pieces.append(stud)
        for f in (base+8.4, top-8.4):
            part("Rail", (0., y-.55, f), (clear, 1.10, .74), brass, .10)
    return pieces


def build():
    return {
        "OrchardStep": build_counter("Orchard", 110., 76., 88., "#165449",
                                     "GREENGROCER", "L O C A L   H A R V E S T", steps=True),
        "BakeCounter": build_counter("Bakery", 164., 80., 96., "#74332c",
                                     "BAKERY", "B R E A D   &   P A S T R Y"),
        "CafeCounter": build_counter("Cafe", 152., 72., 94., "#174d53",
                                     "ROOKFOLD", "C O F F E E   H O U S E"),
        "Checkout": build_counter("Till", 144., 64., 91., "#23402e",
                                  "THANK YOU", "F O R   S H O P P I N G   L O C A L"),
    }
