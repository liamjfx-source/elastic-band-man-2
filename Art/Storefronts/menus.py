"""Illustrated high street menus and a reversible Rookfold counter sign.

Dimensions in centimetres. The wall signs are flush on +Y, with slotted
brass fasteners and a recessed enamel face. All lettering is part of the
actual surface, so no extra transparent material or floating decal is needed.
"""
from math import cos, pi, sin, tau
from functools import partial
from PIL import Image, ImageDraw

import kit as k


class Print:
    """Work in final texels and supersample the hand-drawn contours."""

    def __init__(self, colour, size=(960, 588)):
        self.size = size
        self.image = Image.new("RGB", tuple(n*2 for n in size), colour)
        self.pen = ImageDraw.Draw(self.image)

    def line(self, points, ink, width=2):
        self.pen.line([(2*x, 2*y) for x, y in points], fill=ink, width=round(2*width), joint="curve")

    def shape(self, points, ink):
        self.pen.polygon([(2*x, 2*y) for x, y in points], ink)

    def oval(self, x, y, rx, ry, ink):
        self.pen.ellipse((2*(x-rx), 2*(y-ry), 2*(x+rx), 2*(y+ry)), ink)

    def label(self, x, y, words, size, ink, style, limit):
        font = k.font(size*2, style)
        text = self.pen.textbbox((0, 0), words, font=font)
        w, h = text[2]-text[0], text[3]-text[1]
        if w > limit*2 or not (0 <= x-w/4 <= x+w/4 <= self.size[0]
                               and 0 <= y-h/4 <= y+h/4 <= self.size[1]):
            raise ValueError("Oversize shop lettering " + words)
        self.pen.text((2*x-text[0]-w/2, 2*y-text[1]-h/2), words, font=font, fill=ink)

    def final(self):
        return self.image.resize(self.size, Image.Resampling.LANCZOS)


def _larch():
    """A railway-poster view up the pass, in layered snow and forest colours."""
    cream, ice, blue, pine = "#fff1d5", "#e8efde", "#55818d", "#123e43"
    berry, gold, crust = "#7e2629", "#cd8d3e", "#a85329"
    p = Print(cream)
    p.shape([(0, 0), (332, 0), (332, 588), (0, 588)], "#82b7b6")
    p.oval(119, 143, 85, 85, "#ffce75")
    for x, y, size in [(13, 102, 51), (139, 149, 76), (213, 76, 55)]:
        p.line([(x, y), (x+size, y)], cream, 3)
        p.line([(x+size*.5, y-7), (x+size*1.5, y-7)], cream, 2)
    for x, y in [(169, 60), (194, 45), (194, 75)]:
        p.line([(x-11, y-4), (x-5, y-3), (x, y+1), (x+4, y-5), (x+11, y-8)], pine, 2.6)
    p.shape([(0, 201), (75, 159), (129, 181), (243, 104), (332, 165),
             (332, 389), (0, 389)], blue)
    p.shape([(27, 190), (75, 159), (129, 181), (108, 184), (91, 177), (61, 191),
             (72, 175), (46, 187)], ice)
    p.shape([(104, 198), (157, 158), (181, 150), (243, 104), (332, 165), (285, 148),
             (281, 160), (238, 123), (222, 161), (218, 151), (195, 182), (145, 190)], cream)
    p.shape([(0, 291), (166, 188), (328, 259), (332, 399), (0, 391)], "#28606a")
    p.shape([(0, 264), (60, 207), (82, 210), (166, 188), (223, 213), (172, 209),
             (126, 242), (140, 214), (90, 253), (99, 230), (0, 299)], ice)

    def fir(x, base, h, ink):
        p.line([(x, base), (x, base-h*.8)], ink, max(2, h*.028))
        for i in range(5):
            y, r = base-h+h*i*.146, h*(.075+i*.026)
            p.shape([(x, y), (x+r, y+h*.32), (x, y+h*.277),
                     (x-r, y+h*.32)], ink)

    for i in range(19):
        fir(8+17*i, 360, 73+29*sin(i*4)+i*2, "#174e52")
    p.shape([(0, 321), (125, 356), (242, 352), (332, 316), (332, 588), (0, 588)], ice)
    p.shape([(0, 403), (124, 374), (224, 382), (332, 334), (332, 588), (0, 588)], "#9fc9c5")
    # Lit chalet, snow-loaded roof and a path winding down to the foreground.
    p.shape([(106, 363), (106, 318), (231, 318), (231, 363)], berry)
    p.shape([(186, 363), (186, 317), (209, 284), (232, 316), (232, 363)], crust)
    p.shape([(121, 304), (121, 266), (135, 266), (135, 304)], berry)
    p.shape([(92, 322), (120, 280), (210, 280), (182, 322)], pine)
    p.line([(90, 319), (118, 276), (209, 276), (240, 319)], cream, 9)
    p.line([(177, 322), (209, 277), (238, 318)], berry, 6)
    for x in (119, 145, 171, 209):
        y = 310 if x == 209 else 341
        p.line([(x, y-8), (x, y+8)], "#ffca60", 13)
        p.line([(x-7, y), (x+7, y)], berry, 2)
        p.line([(x, y-8), (x, y+8)], berry, 2)
    p.line([(209, 334), (209, 363)], berry, 18)
    p.shape([(201, 363), (218, 363), (172, 385), (212, 396), (151, 433), (284, 481),
             (139, 588), (0, 588), (160, 492), (66, 436), (175, 397), (153, 385)], cream)
    for args in [(306, 419, 198), (258, 432, 129), (33, 500, 258), (81, 444, 112),
                 (310, 587, 300), (260, 607, 163), (33, 643, 240)]:
        fir(*args, pine)
    p.shape([(332, 0), (960, 0), (960, 588), (332, 588)], cream)
    p.line([(335, 0), (335, 588)], gold, 6)
    p.label(646, 72, "Larch Bakery", 72, berry, "serif_bold", 572)
    p.line([(405, 135), (572, 135)], gold, 2)
    p.line([(720, 135), (887, 135)], gold, 2)
    p.oval(646, 143, 52, 5, berry)
    p.oval(646, 130, 48, 16, crust)
    p.oval(646, 128, 46, 13, gold)
    for x in (624, 646, 668):
        p.line([(x+5, 116), (x, 121), (x-6, 132)], cream, 5)
    for y, caption in ((180, "F R O M   T H E   O V E N"), (347, "O N   T H E   C O U N T E R")):
        p.label(646, y, caption, 23, berry, "condensed", 500)
    for y, item in ((231, "Sourdough"), (282, "Baguettes"), (401, "Butter croissants"),
                    (454, "Cherry Bakewells"), (507, "Carrot cake")):
        p.label(646, y, item, 43, pine, "serif", 542)
    for side in (-1, 1):
        x = 646 + side*22
        p.line([(x, 556), (x+side*64, 556), (x+side*110, 549)], gold, 3)
        for n in range(6):
            a = x+side*n*15
            y = 556-max(0, n-2)
            for d in (-1, 1):
                p.shape([(a, y), (a+side*9, y+d*13), (a+side*16, y+d*16),
                         (a+side*13, y+d*6)], gold)
    p.shape([(637, 556), (646, 548), (655, 556), (646, 564)], berry)
    return p.final()


SEA, FOAM, SUN, TIDE = "#11363f", "#fff2d5", "#ffc16c", "#62c5b7"


def _wave(p, x, y, w, count, height, ink, thickness):
    p.line([(x+w*i/96, y+height*sin(tau*i*count/96)) for i in range(97)], ink, thickness)


def _riverside():
    """Riverside's enamel cup above the river in the evening light."""
    p = Print(SEA)
    p.label(268, 88, "RIVERSIDE", 84, FOAM, "condensed", 475)
    p.label(268, 164, "C O F F E E", 39, SUN, "bold", 305)
    for x in (46, 408):
        _wave(p, x, 164, 84, 2, 4, TIDE, 4)
    for y, item in ((246, "Espresso"), (307, "Flat white"), (368, "Cappuccino")):
        p.label(268, y, item, 49, FOAM, "serif", 457)
    p.line([(70, 424), (245, 424)], TIDE)
    p.oval(268, 424, 6, 6, TIDE)
    p.line([(291, 424), (466, 424)], TIDE)
    p.label(268, 471, "R O O K F O L D   B E A N S", 25, SUN, "condensed", 450)
    p.label(268, 522, "Light or dark roast", 38, FOAM, "serif", 462)
    p.oval(728, 249, 191, 191, SUN)
    # Translate the river into a pattern that repeats on the takeaway sleeve.
    p.shape([(535, 225), (960, 225), (960, 588), (535, 588)], SEA)
    for i in range(14):
        y = 229+i*25
        _wave(p, 536, y, 480, 6, 7, TIDE if i % 3 else "#2a8489", 6)
    arc = [pi*i/48 for i in range(49)]
    handle = [(828+rx*sin(t), 327+ry*cos(t)) for rx, ry, curve in
              ((70, 64, arc), (49, 43, arc[::-1])) for t in curve]
    p.shape(handle, FOAM)
    p.line([(786, 380), (830, 380)], FOAM, 21)
    p.oval(714, 439, 173, 24, SEA)
    p.oval(714, 429, 171, 25, "#df7950")
    p.oval(714, 421, 168, 23, FOAM)
    p.oval(714, 420, 122, 14, "#b95133")
    p.line([(714, 391), (714, 414)], FOAM, 130)
    p.oval(714, 414, 65, 9, FOAM)
    p.shape([(714+132*cos(t), 269+143*sin(t)) for t in arc], FOAM)
    p.oval(714, 269, 132, 26, "#f9e3ba")
    p.oval(714, 267, 121, 20, "#ac542e")
    p.oval(719, 272, 102, 14, "#613626")
    p.line([(601, 305), (612, 332), (635, 363)], "#e19351", 9)
    _wave(p, 648, 338, 137, 2, 9, SEA, 8)
    _wave(p, 648, 362, 137, 2, 9, SEA, 8)
    for x, z in [(668, 46), (714, 73), (760, 40)]:
        trail = [(x+10*sin(tau*i/44), 216-i*z/40) for i in range(41)]
        p.shape([(u-5, v) for u, v in trail]+[(u+5, v) for u, v in reversed(trail)], FOAM)
    return p.final()


def _takeaway():
    p = Print(SEA, (248, 276))
    p.label(124, 35, "TAKEAWAY", 33, FOAM, "condensed", 222)
    p.oval(124, 161, 90, 90, SUN)
    p.shape([(66, 116), (182, 116), (168, 246), (80, 246)], FOAM)
    p.shape([(68, 146), (180, 146), (174, 212), (74, 212)], "#c45234")
    for y in (166, 180, 194):
        _wave(p, 85, y, 78, 2, 5, FOAM, 4)
    p.shape([(59, 118), (66, 95), (182, 95), (189, 118)], SEA)
    p.line([(56, 118), (192, 118)], SEA, 9)
    p.line([(75, 103), (173, 103)], TIDE, 4)
    return p.final()


# A circular return prevents a stepped lip around the enamel panel.
_edge = partial(k.box, profile=.5)


def _print_on(block, paint, both=False):
    mesh = block.data
    mesh.materials.append(paint)
    uvs = mesh.uv_layers.new(name="Print")
    for side in ((-1, 1) if both else (-1,)):
        face = max((f for f in mesh.polygons if side*f.normal.y > .9999), key=lambda f: f.area)
        face.material_index = 1
        corners = [mesh.vertices[i].co for i in face.vertices]
        w, h = (max(abs(v[i]) for v in corners)*2 for i in (0, 2))
        for i in face.loop_indices:
            v = mesh.vertices[mesh.loops[i].vertex_index].co
            uvs.data[i].uv = (.5 - side*v.x/w, .5 + v.z/h)


def _board(frame, brass, ply, slot, art):
    pieces = [_edge("Wall back", (0, 1.9, 42), (131.6, 1.2, 83.6), ply, .12),
              _edge("Enamel menu", (0, -.1, 42), (124, 2.8, 76), frame, .09, 2)]
    _print_on(pieces[-1], art)
    for s in (-1, 1):
        pieces.extend([
            _edge("Frame rail", (0, -.4, 42+s*40.5), (132, 3.4, 3), frame, .31, 3),
            _edge("Frame stile", (s*64.5, -.4, 42), (3, 3.4, 78), frame, .31, 3),
            _edge("Inlaid rail", (0, -.25, 42+s*38.5), (126, 3.1, 1), brass, .17, 2),
            _edge("Inlaid stile", (s*62.5, -.25, 42), (1, 3.1, 76), brass, .17, 2)
        ])
        for end in (-1, 1):
            x, z = s*64.5, 42+end*40.5
            for name, r, y, d in (("Washer", .92, -2.19, .18), ("Screw", .63, -2.375, .19)):
                stud = k.cylinder(name, (x, y, z), r, d, brass, sides=16, bevel=.05)
                stud.rotation_euler.x = pi/2
                pieces.append(stud)
            head = k.box("Slot", (x, -2.485, z), (1, .03, .14), slot, .012)
            head.rotation_euler.y = end*.23+s*.69
            pieces.append(head)
    return pieces


def build():
    walnut = k.mat("MenuWalnut", "#78422e", .41, grain="wood")
    petrol = k.mat("MenuTeal", "#126463", .36, .13)
    brass = k.mat("MenuBrass", "#cd974f", .29, .76)
    dark = k.mat("MenuSlot", "#302528", .62)
    bakery = k.mat("MenuBakery", "#fff1d5", .48, image=_larch())
    coffee = k.mat("MenuCoffee", SEA, .44, image=_riverside())
    takeaway = k.mat("MenuTakeaway", SEA, .49, image=_takeaway())
    stand = [
        _edge("Plinth", (0, 0, .25), (18, 6.8, .5), walnut, .16, 2),
        _edge("Brass edge", (0, 0, .575), (17.85, 6.65, .15), brass, .05),
        _edge("Rounded foot", (0, 0, 1.225), (18, 6.8, 1.15), walnut, .24, 3),
        _edge("Sign", (0, 0, 11.15), (16.8, .6, 18.7), petrol, .08, 2),
    ]
    _print_on(stand[-1], takeaway, both=True)
    for s in (-1, 1):
        stand.append(_edge("Clip", (0, s*.65, 2.1), (16.35, .7, .6), brass, .08, 2))
    return {"LarchMenu": _board(walnut, brass, walnut, dark, bakery),
            "RiversideMenu": _board(petrol, brass, walnut, dark, coffee),
            "CafeTent": stand}
