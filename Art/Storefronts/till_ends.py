"""Matched ends for the retained Old Terrace till. Centimetres, Z up.

Both rest on the floor, face -Y and have a flat mounting surface at Y=3.
The painted delivery bicycle and stationery drawers are scenery.
"""
from math import cos, pi, sin, tau

import kit as k
from menus import Print, _print_on
from terrace import _panel, _stud


GREEN, INK, CREAM, GOLD = "#103e35", "#092d26", "#fff4d8", "#f5c562"
LEAF, COPPER, RED = "#89ba95", "#ab622e", "#dc4d32"


def _wheel(p, x):
    """Cream-wall tyres, alternating crossed spokes and a short mudguard."""
    def rim(radius, a):
        return (x+radius*cos(a), 224+radius*sin(a))

    for radius, shade in ((67, INK), (63, CREAM), (57, COPPER), (54, GOLD), (52, GREEN)):
        p.oval(x, 224, radius, radius, shade)
    for i in range(24):
        a = tau*i/24
        p.line([rim(9, a+(-.55 if i % 2 else .55)), rim(52, a)], LEAF, 1.35)
    p.line([rim(69, pi*(1.02+.84*i/48)) for i in range(49)], GOLD, 5)
    p.line([rim(72, pi*(1.02+.84*i/48)) for i in range(49)], CREAM, 1.5)


def _basket(p):
    """Three loaves, apples and pears carried in a woven willow basket."""
    for x, y in ((332, 46), (356, 37), (375, 55)):
        p.line([(x-26, y+64), (x, y)], COPPER, 19)
        p.line([(x-22, y+54), (x, y)], GOLD, 14)
        p.oval(x, y, 7., 7., GOLD)
        for i in range(4):
            a, b = x-4*i, y+10*i
            p.line([(a-6, b), (a+3, b+5)], CREAM, 3)
    for i, (x, y) in enumerate(((288, 75), (321, 70), (344, 79), (302, 81), (325, 86))):
        pear = i in (0, 4)
        p.oval(x, y, 15, 15, INK)
        p.oval(x, y, 13, 13, "#a7c54c" if pear else RED)
        if pear:
            p.oval(x, y-8, 8, 12, "#a7c54c")
        stem = y-18 if pear else y-10
        p.line([(x, stem+2), (x-3, stem-8)], INK, 3)
        p.shape([(x-2, stem-4), (x+2, stem-13), (x+15, stem-15),
                 (x+10, stem-8)], LEAF)
        p.oval(x-7, y-4, 2, 3, CREAM)
    p.shape([(262, 88), (368, 88), (356, 144), (275, 144)], COPPER)
    for i in range(10):
        p.line([(268+10.5*i, 89), (278+8*i, 141)], GOLD, 3.)
    for i in range(6):
        y = 96+i*7
        for j in range(5):
            x = 266+1.45*i+(j*2+i % 2)*(10-1.8*i/5)
            p.line([(x, y), (x+8, y)], CREAM, 2)
    p.line([(260, 88), (370, 88)], GOLD, 8)
    p.line([(260, 86), (370, 86)], CREAM, 2)
    p.line([(274, 142), (356, 142)], GOLD, 5)


def _bicycle(p):
    p.oval(213, 290, 177, 6, INK)
    for x in (115, 311):
        _wheel(p, x)
    # Back carrier and parcel tied with shop twine.
    p.line([(115, 224), (75, 148), (153, 148), (115, 224)], GOLD, 4)
    p.line([(57, 147), (154, 147)], CREAM, 5)
    p.shape([(61, 108), (124, 108), (124, 144), (61, 144)], "#c8894e")
    p.line([(61, 111), (124, 111)], GOLD, 5)
    p.line([(93, 107), (93, 144)], CREAM, 4)
    p.line([(61, 126), (124, 126)], CREAM, 3)
    p.line([(93, 107), (81, 103), (82, 98), (93, 107), (102, 99),
            (107, 102), (93, 107)], CREAM, 2)
    # The head tube, rod brake, swept bars and lamp.
    p.line([(311, 224), (292, 208), (264, 139), (251, 87),
            (247, 79), (225, 79)], CREAM, 7)
    p.line([(246, 79), (219, 79)], COPPER, 10)
    p.line([(251, 90), (234, 95), (222, 91)], GOLD, 3)
    p.line([(267, 142), (356, 142)], CREAM, 4)
    p.oval(364, 143, 10, 9, "#e57439")
    p.oval(370, 142, 4, 7, CREAM)
    # Lacquer frame with a lighter pinstripe along the top of each tube.
    for path in ([(115, 224), (159, 143), (264, 132), (272, 151),
                  (203, 233), (115, 224)], [(203, 233), (151, 123)]):
        for w, col in ((12, INK), (9, RED), (3, GOLD)):
            p.line(path, col, w)
    p.shape([(133, 114), (176, 114), (182, 120), (154, 127), (136, 125)], COPPER)
    p.line([(133, 113), (161, 113), (180, 117)], CREAM, 3)
    p.line([(115, 224), (203, 233)], GOLD, 16)
    p.line([(114, 223), (203, 232)], COPPER, 8)
    for x in (115, 311):
        p.oval(x, 224, 9, 9, GOLD)
        p.oval(x, 224, 4, 4, INK)
    for r, col in ((20, CREAM), (16, COPPER), (10, GOLD), (6, INK)):
        p.oval(203, 233, r, r, col)
    p.line([(203, 233), (219, 263)], CREAM, 5)
    p.line([(209, 262), (230, 262)], GOLD, 7)
    _basket(p)


def _brand():
    """Signwritten panel. The bicycle sits on the exposed side of the window."""
    p = Print(GREEN, (984, 324))
    for d, width in ((18, 7), (34, 2)):
        p.pen.rounded_rectangle((d, d, 1968-d, 648-d), 44, outline=GOLD, width=width)
    _bicycle(p)
    for y, text, size, colour in ((105, "Old Terrace", 76, CREAM), (200, "Stores", 105, GOLD)):
        for dx, dy, ink in ((4, 6, INK), (2, 3, "#935629"), (0, 0, colour)):
            p.label(678+dx, y+dy, text, size, ink, "serif_bold", 548)
    # A diamond and mirrored sprays follow the shelf fascia's oak motif.
    for side in (-1, 1):
        for y, length in ((47, 207), (275, 175)):
            p.line([(678+side*17, y), (678+side*length, y)], GOLD, 2)
            p.shape([(669, y), (678, y-6), (687, y), (678, y+6)], GOLD)
            for n in range(4):
                x = 678+side*(length-11*n)
                p.shape([(x, y), (x+side*8, y-10), (x+side*14, y-10),
                         (x+side*10, y-3)], CREAM if n % 2 else LEAF)
                p.shape([(x, y), (x+side*8, y+10), (x+side*14, y+10),
                         (x+side*10, y+3)], LEAF if n % 2 else CREAM)
        x = 678+side*226
        p.shape([(x-21, 207), (x, 197), (x+21, 207), (x, 217)], GOLD)
        p.oval(x, 207, 4, 4, GREEN)
    return p.final()


def _frame(p):
    """Continue the six apron mouldings on the matching 395 cm long front."""
    items = [k.box("End contact board", (0, 2.2, 47.5), (202, 1.6, 95), p["green"])]
    for z, h, d, colour in ((4., 8., 4., "shade"), (8.5, 1., 4.15, "brass"),
                             (10., 2., 3.6, "oak"), (85., 2., 3.6, "green"),
                             (86.5, 1., 4.15, "brass"), (91., 8., 4.4, "oak")):
        items.append(k.box("End apron", (0, 1.4-d*.5, z), (202, d, h), p[colour],
                           min(.4, h*.18), 2, profile=.5))
    for s in (-1, 1):
        x = s*97
        items.append(k.box("End stile", (x, .1, 47.5), (5, 2.6, 73),
                           p["light"], .35, 2, profile=.5))
        for dx in (-1.25, 0, 1.25):
            items.append(k.box("End reed", (x+dx, -1.55, 47.5), (.93, .7, 65),
                               p["light" if dx else "brass"], .32, 2, profile=.5))
        for z in (13., 82.):
            _stud(items, x, -1.2, z, 1.12, .6, p["brass"])
    return items


def _delivery(p):
    items = _frame(p)
    items.append(_panel("Delivery field", 0, 1.4, 47.5, 154, 69, p, depth=1.8))
    sign = k.mat("TillBicycle", GREEN, .37, .08, image=_brand())
    items.append(_panel("Bicycle sign", 0, -.4, 47.5, 145.6, 52, p, depth=2., face=sign))
    for side in (-1, 1):
        x = side*85.7
        items.append(_panel("Side field", x, 1.4, 47.5, 15., 69, p, depth=2., inset=2.))
        for z in (22, 73):
            _stud(items, x, -.6, z, 1.15, .7, p["brass"])
        for i in range(-1, 2):
            span = 4 if i else 6.6
            diamond = k.box("Lozenge", (x, -1., 47.5+11*i), (span, .8, span),
                            p["light" if i else "brass"], .22)
            diamond.rotation_euler.y = pi/4
            items.append(diamond)
        for z in (18.8, 76.2):
            items.append(k.box("Sign fillet", (side*36.5, -.63, z), (68., .46, .86),
                               p["brass"], .19, 2, profile=.5))
    return items


def _drawer(parts, p, x, z, name):
    parts.append(_panel("Stationery drawer", x, 1.4, z, 57, 33, p, depth=1.2, inset=3.))
    # Each name slip sits on the surface of its own cast holder.
    parts.append(k.box("Label holder", (x, -.05, z+6), (21, .5, 5.5),
                       p["brass"], .21, 2, profile=.5))
    card = Print("#f6e7be", (96, 21))
    card.label(48, 10.5, name.upper(), 15, "#352621", "serif_bold", 90)
    label = k.mat("Till"+name, CREAM, .75, image=card.final())
    slip = k.box("Drawer slip", (x, -.39, z+6), (17., .18, 3.8), p["shade"], .05)
    _print_on(slip, label)
    parts.append(slip)
    for s in (-1, 1):
        _stud(parts, x+9.5*s, -.3, z+6, .37, .2, p["brass"])
        _stud(parts, x+8*s, .2, z-3, 1.6, .47, p["brass"])
    # Half-round handle fitted to the boss faces. Stay behind the cap lip.
    path = [(-8, 0), (-8, 1.), (-7.75, 1.63), (-7.2, 2.), (-6.5, 2.1),
            (6.5, 2.1), (7.2, 2.), (7.75, 1.63), (8, 1.), (8, 0)]
    parts.append(k.tube("Brass handle", [(x+dx, -.27-dy, z-3) for dx, dy in path],
                        .56, p["brass"], sides=10))


def _storage(p):
    items = _frame(p)
    for x in (-31.5, 31.5):
        items.append(k.box("Drawer stile", (x, .1, 47.5), (5, 2.6, 73),
                           p["light"], .35, 2, profile=.5))
        items.append(k.box("Inlaid stripe", (x, -1.4, 47.5), (.74, .4, 65), p["brass"], .09))
    for z, names in ((65., ("Twine", "Labels", "Stamps")), (30., ("Bags", "Paper", "Boxes"))):
        for i, name in enumerate(names):
            _drawer(items, p, 63*(i-1), z, name)
    return items


def build():
    # Match the names as well as the swatches, so the deterministic oak
    # grain in a separately packed atlas continues the same finish.
    paints = {
        "shade": k.mat("TerraceShade", "#0f2923", .59),
        "green": k.mat("TerraceGreen", "#14463a", .42),
        "light": k.mat("TerraceLight", "#26614d", .38),
        "brass": k.mat("TerraceBrass", "#dcab57", .3, .79),
        "oak": k.mat("TerraceOak", "#a26035", .46, grain="wood"),
    }
    return {"TerraceDeliveryEnd": _delivery(paints), "TerraceDrawerEnd": _storage(paints)}
