"""Old Terrace shop windows. The sill, mullion and glazing stay with the building.

Centimetres, Z up. Viewed from the pavement (-Y), each surround has two feet
on the sill and a clear 320 x 135.5 cm opening below the sign.
"""
from math import cos, hypot, pi, sin, tau
from PIL import Image, ImageDraw

import kit as k
from menus import Print
from terrace import _panel


GREEN, IVORY, GOLD = "#103e35", "#fff4d8", "#f5c562"
LABEL = 1856, 114
SIGN_Z = 148.375


def _spray(bread):
    """One end of the fascia. The opposite end receives its mirror image."""
    p = Print(GREEN, (272, LABEL[1]))
    amber, sage = "#cf8a34", "#82bf8e"

    def leaf(x, y, dx, dy, breadth, base, highlight):
        # Two inks meet along the midrib of each leaf or ear of grain.
        scale = breadth/hypot(dx, dy)
        for side, colour in ((1, base), (-1, highlight)):
            u, v = -side*scale*dy, side*scale*dx
            p.shape([(x+t*dx+u*sin(pi*t), y+t*dy+v*sin(pi*t))
                     for t in (i/12 for i in range(13))], colour)

    p.shape([(10, 57), (23, 49), (36, 57), (23, 65)], GOLD)
    p.shape([(238, 57), (251, 49), (264, 57), (251, 65)], GOLD)
    if bread:
        for d in (-1, 1):
            # A pair of bowed wheat stalks with individual kernels and awns.
            p.line([(228, 57), (190, 57), (154, 57+12*d), (48, 57+27*d)], GOLD, 3)
            for j in range(6):
                x, y = 160-j*16, 57+d*(11+j*2.3)
                for side in (-1, 1):
                    dx, dy = -23, side*13+3*d
                    p.line([(x+dx, y+dy), (x-38, y+dy+side*3)], amber, 1.6)
                    leaf(x, y, dx, dy, 4.6, GOLD, IVORY if side == d else amber)
            leaf(72, 57+d*24, -34, 5*d, 4.4, GOLD, IVORY)
            leaf(208, 57+d*2, -44, 31*d, 8, GOLD, sage)
        leaf(173, 57, -68, 0, 4.6, sage, GOLD)
    else:
        # An apple in six overlapping brush strokes and two fruiting branches.
        p.line([(44, 57), (217, 57)], GOLD, 3)
        for d in (-1, 1):
            leaf(71, 57, -26, 29*d, 6.5, GOLD, IVORY)
            leaf(98, 57, -34, 42*d, 8, sage, GOLD)
            leaf(173, 57, 33, 37*d, 8, GOLD, IVORY)
            leaf(200, 57, 24, 28*d, 6.5, GOLD, sage)
        for x in (41, 224):
            p.oval(x, 57, 4, 4, IVORY)
        p.oval(118, 57, 23, 27, GOLD)
        p.oval(149, 57, 23, 27, GOLD)
        p.oval(123, 72, 22, 23, GOLD)
        p.oval(145, 72, 22, 23, GOLD)
        p.oval(134, 65, 31, 23, GOLD)
        p.line([(135, 48), (131, 26), (121, 16)], GREEN, 6)
        p.line([(134, 33), (130, 21), (123, 16)], IVORY, 3)
        leaf(136, 29, 34, -16, 7, sage, GOLD)
        p.line([(104, 58), (105, 49), (110, 41), (116, 39)], IVORY, 5)
        p.line([(158, 68), (153, 80), (144, 86)], amber, 5)
    return p.image


def _lettering(bread):
    """Use the same ivory, gilt, viridian and serif as the inside joinery."""
    width, height = LABEL
    canvas = Image.new("RGB", (width*2, height*2), GREEN)
    end = _spray(bread)
    canvas.paste(end)
    canvas.paste(end.transpose(Image.Transpose.FLIP_LEFT_RIGHT), (2*width-end.width, 0))
    face = k.font(234, "serif_bold")
    words = ("Bread ", "&", " Pastries") if bread else ("Fruit ", "&", " Vegetables")
    letters = Image.new("RGBA", (width*2, 360))
    brush = ImageDraw.Draw(letters)
    x = 0
    for word in words:
        brush.text((x, 0), word, font=face, fill=GOLD if word == "&" else IVORY)
        x += face.getlength(word)
    letters = letters.crop(letters.getbbox())
    # Keep the descenders clear of the lower moulding, including their shade.
    h = 179 if bread else 194
    w = 2180
    letters = letters.resize((w, h), Image.Resampling.LANCZOS)
    x, y = width-w//2, height-h//2-4
    for dx, dy, colour in ((8, 10, "#082923"), (4, 5, "#ab6f2e"), (0, 0, letters)):
        canvas.paste(colour, (x+dx, y+dy, x+dx+w, y+dy+h), letters)
    return canvas.resize(LABEL, Image.Resampling.LANCZOS)


def _loft(name, location, rings, paints, *, carved=False):
    """Join closed sections, keeping end caps and bands on a single solid."""
    n = len(rings[0][0])
    faces = [tuple(reversed(range(n)))]
    colours = [rings[0][1]]
    points = []
    for row, colour in rings:
        start = len(points)
        if start:
            for j in range(n):
                a, b = start+j, start+(j+1) % n
                if carved:
                    # The lobed relief changes radius within a band. Give
                    # each facet its own true normal at the curved shoulders.
                    faces.extend([(a-n, b-n, b), (a-n, b, a)])
                    colours.extend([colour, colour])
                else:
                    faces.append((a-n, b-n, b, a))
                    colours.append(colour)
        points.extend(row)
    faces.append(tuple(range(len(points)-n, len(points))))
    colours.append(rings[-1][1])
    first, *rest = dict.fromkeys(colours)
    obj = k.mesh(name, points, faces, paints[first])
    obj.location = location
    for key in rest:
        obj.data.materials.append(paints[key])
    for f, key in zip(obj.data.polygons, colours, strict=True):
        f.material_index = obj.data.materials.find(paints[key].name)
    return obj


def _timber(name, x, profile, paints):
    # Height, width, front plane, and finish up to this line. The back plane
    # remains flush throughout, including across the quirk and cove mouldings.
    rings = []
    for z, width, front, colour in profile:
        a, b, r = width/2, 5.5, .28
        corners = [(-a+r, front), (a-r, front), (a, front+r), (a, b-r),
                   (a-r, b), (-a+r, b), (-a, b-r), (-a, front+r)]
        rings.append(([(u, v, z) for u, v in corners], colour))
    return _loft(name, (x, 0, 0), rings, paints)


def _pilaster(x, paints):
    # Integral square plinth, flared capital and unbroken shaft. The ends
    # seat directly on the retained sill and the underside of the head.
    profile = [
        (0, 17.5, -5., "shade"), (.3, 18, -5.4, "green"),
        (2.9, 18, -5.4, "green"), (3.4, 17.6, -5., "light"),
        (3.9, 17, -4.3, "brass"), (4.3, 16.9, -3.5, "shade"),
        (13, 16.9, -3.5, "green"), (13.5, 17.3, -4., "light"),
        (14, 17.9, -4.8, "green"), (15, 17.9, -4.8, "brass"),
        (15.35, 17.6, -4.6, "green"), (15.8, 17, -3.4, "light"),
        (16.6, 16.2, -2.8, "green"), (17.7, 15.8, -2.7, "shade"),
        (19., 15.8, -1.55, "green"), (118.5, 15.8, -1.55, "green"),
        (119., 16.1, -2.1, "light"), (119.8, 16.3, -3.2, "brass"),
        (120.6, 16.3, -3.2, "brass"), (121.2, 15.8, -2.6, "light"),
        (122.1, 15.8, -2.2, "shade"), (125., 16., -2.45, "green"),
        (127., 16.6, -2.9, "green"), (128.25, 17.1, -3.6, "green"),
        (129.1, 17.5, -4.5, "green"), (129.6, 17.6, -4.7, "light"),
        (130.2, 17.6, -4.7, "brass"), (130.6, 17.4, -4.25, "shade"),
        (131.3, 17.4, -4.25, "shade"), (131.8, 18, -5.1, "light"),
        (135., 18, -5.1, "green"), (135.5, 17.6, -4.7, "light"),
    ]
    items = [_timber("Sill post", x, profile, paints),
             _panel("Flute bed", x, -1.55, 68.75, 14.8, 97, paints, depth=1.15, inset=1.35)]
    for i in range(-2, 3):
        # Reed on each side of a narrower gilded spine.
        width = 1.63 if i else 1.08
        items.append(k.box("Reed", (x+2.25*i, -2.7-width*.5, 68.75),
                           (width, width, 92-1.6*abs(i)), paints["light" if i else "brass"],
                           width*.46, 3, profile=.5))
    for dx in (-4.2, 0, 4.2):
        w = 4 if not dx else 1.7
        stud = k.box("Plinth lozenge", (x+dx, -3.95, 8.65), (w, .9, w),
                     paints["brass"], .19, 2, profile=.5)
        stud.rotation_euler.y = pi/4
        items.append(stud)
    return items


def _rosette(x, paints):
    # Shallow eight-lobed flower relief inside a turned brass rim.
    profile = [(6.25, 0, 0, "shade"), (6.3, .45, 0, "green"),
               (6.15, .68, 0, "brass"), (5.72, .77, 0, "brass"),
               (5.36, .51, 0, "green"), (5.08, .4, 0, "shade"),
               (4.4, .43, .57, "shade"), (3.85, 1.10, .5, "light"),
               (2.7, 1.48, .36, "brass"), (2.35, 1.18, .1, "green"),
               (2., 1.28, 0, "shade"), (1.68, 1.79, 0, "brass"),
               (1.05, 2.09, 0, "brass"), (.53, 2.18, 0, "brass")]
    angles = [i*tau/48 for i in range(48)]
    rings = []
    for r, depth, wave, paint in profile:
        points = []
        for t in angles:
            rad = r+wave*cos(8*t)
            points.append((rad*cos(t), -depth, rad*sin(t)))
        rings.append((points, paint))
    return _loft("Carved rose", (x, -3.15, SIGN_Z), rings, paints, carved=True)


def _surround(paints, lettering):
    profile = [
        (135.5, 355.2, -3.5, "shade"), (135.8, 355.8, -4., "green"),
        (136.3, 355.8, -4., "brass"), (136.8, 355., -3.4, "light"),
        (137., 355., -2.15, "green"), (159.75, 355., -2.15, "green"),
        (160.1, 355., -2.4, "shade"), (160.35, 355.1, -3., "light"),
        (160.7, 355.2, -3.76, "green"), (161.25, 355.5, -4., "green"),
        (161.85, 355.6, -4.1, "brass"), (162.2, 355.65, -4.38, "shade"),
        (162.5, 356, -5.5, "light"), (163.73, 356, -5.5, "green"),
        (164., 355.5, -5.22, "light"),
    ]
    items = [_timber("Corniced head", 0, profile, paints),
             _panel("Painted fascia", 0, -2.15, SIGN_Z, 319.1, 22.35, paints,
                    depth=2.1, inset=1.45, face=lettering)]
    for x in (-169, 169):
        items.extend(_pilaster(x, paints))
        items.append(_panel("Corner block", x, -2.15, SIGN_Z, 16.2, 21.85, paints,
                            depth=1, inset=1.25))
        items.append(_rosette(x, paints))
    return items


def build():
    paints = {
        "shade": k.mat("SashShade", "#0f2923", .55),
        "green": k.mat("SashTimber", "#14463a", .44, grain="wood"),
        "light": k.mat("SashReed", "#26614d", .38),
        "brass": k.mat("SashBrass", "#dcab57", .3, .79),
    }
    return {name+"Sash": _surround(paints, k.mat("Sash"+name, GREEN, .38, .08,
                                                   image=_lettering(name == "Bread")))
            for name in ("Bread", "Harvest")}
