"""Five shelf-size sets for the high street, including original packaging art.

Build in Blender with the rest of the storefront assets. Each layout is in cm,
faces -Y, and sits on z=0. No brand scans, alpha cards or font files are needed.
"""

from math import atan2, cos, pi, sin
from random import Random

from PIL import Image, ImageDraw

import kit as k


CREAM = '#fff2d1'
GOLD = '#f6bf5e'
INK = '#202838'


class _Print:
    """Illustrate at three times the final size for small type and curved rules."""

    def __init__(self, width, height, paper):
        self.size = width, height
        self.image = Image.new('RGB', (3 * width, 3 * height), paper)
        self.draw = ImageDraw.Draw(self.image)

    def finish(self):
        return self.image.resize(self.size, Image.Resampling.LANCZOS)

    def type(self, xy, word, size, colour, family='bold', width=500):
        font = k.font(3 * size, family)
        if font.getlength(word) > 3 * width:
            font = k.font(int(3 * size * 3 * width / font.getlength(word)), family)
        x, y = xy
        self.draw.text((3 * x, 3 * y), word, fill=colour, font=font, anchor='mm')

    def disc(self, x, y, rx, ry, colour):
        self.draw.ellipse(((x-rx)*3, (y-ry)*3, (x+rx)*3, (y+ry)*3), fill=colour)

    def poly(self, colour, *pts):
        self.draw.polygon([(3*x, 3*y) for x, y in pts], fill=colour)

    def band(self, y, height, colour):
        self.draw.rectangle((0, y*3, self.image.width, (y+height)*3), fill=colour)

    def line(self, colour, width, *pts):
        self.draw.line([(3*x, 3*y) for x, y in pts], fill=colour,
                       width=max(1, round(3*width)), joint='curve')

    def leaf(self, x, y, dx, dy, colour, vein):
        self.poly(colour, (x, y), (x+dx*.23-dy*.21, y+dy*.23+dx*.21),
                  (x+dx*.6-dy*.2, y+dy*.6+dx*.2), (x+dx, y+dy),
                  (x+dx*.65+dy*.18, y+dy*.65-dx*.18),
                  (x+dx*.28+dy*.15, y+dy*.28-dx*.15))
        self.line(vein, 1, (x, y), (x+dx*.78, y+dy*.78))


def _preserve(i):
    name, fruit, deep = (
        ('RASPBERRY', '#d83545', '#8b1440'),
        ('MARMALADE', '#f49e2d', '#bc4916'),
        ('BLACKCURRANT', '#6c4b93', '#412551'),
    )[i]
    p = _Print(222, 149, CREAM)
    for x in (0, 222):
        p.disc(x, 74, 39, 114, deep)
        p.disc(x, 74, 34, 108, fruit)
        p.disc(x, 74, 30, 99, deep)
    for y in (0, 141):
        p.band(y, 8, deep)
        p.band(y+3, 1, GOLD)
    p.type((111, 27), 'Briar Quay', 21, deep, 'serif_bold', width=134)
    for side in (-1, 1):
        for j in range(4):
            p.leaf(111+side*(19+j*8), 73-2*j, side*(10+j%2*7), -15+4*j,
                   '#24604c' if j%2 else '#559548', '#d1bf66')
        p.line('#605d31', 1, (111+side*17, 76), (111+side*44, 66))
    if i == 1:
        p.disc(111, 65, 25, 25, deep)
        p.disc(111, 65, 23, 23, '#ffdc8c')
        for j in range(8):
            a = j*pi/4
            p.poly(fruit, (111+3*cos(a), 65+3*sin(a)),
                   *((111+21*cos(a+b), 65+21*sin(a+b)) for b in (-.34, 0, .34)))
        p.leaf(111, 45, 20, -5, '#24604c', '#bbce60')
    elif i == 0:
        for y, n in ((78, 2), (69, 3), (60, 4), (51, 3)):
            for j in range(n):
                x = 111+(j-(n-1)*.5)*11.5
                p.disc(x, y, 7.5, 8.5, deep)
                p.disc(x-1, y-2, 6, 6, fruit)
                p.disc(x-2, y-4, 2, 1.5, '#ffab97')
        p.leaf(110, 48, 20, -4, '#3a733b', '#bfd462')
        p.leaf(111, 48, -18, -6, '#398252', '#bfd462')
    else:
        for x, y in ((99, 57), (111, 72), (124, 59)):
            p.disc(x, y, 14, 14, deep)
            p.disc(x-2, y-3, 11, 10, fruit)
            p.disc(x-4, y-6, 4, 2, '#b498c9')
            p.line(INK, 2, (x, y+6), (x+4, y+9), (x+5, y+5))
        p.leaf(106, 46, 19, -3, '#2e613b', '#bfd462')
    p.type((111, 102), name, 19, deep, width=132)
    p.line(GOLD, 1, (54, 116), (168, 116))
    p.type((111, 128), 'SMALL BATCH   /   340 g', 9, INK)
    return p.finish()


def _juice(i):
    name, hue, shade, light = (
        ('APPLE', '#97c94d', '#105e43', '#eaf7b4'),
        ('ORANGE', '#ff9838', '#9e3316', '#ffe8a4'),
        ('PEAR', '#d0da4a', '#226060', '#fff9b5'),
    )[i]
    p = _Print(172, 380, shade)
    p.disc(86, 102, 127, 154, hue)
    for x in range(-12, 200, 24):
        p.disc(x, 21, 3, 3, shade)
    p.type((86, 69), 'Pipmoor', 32, shade, 'serif_bold', width=153)
    p.type((86, 100), 'O R C H A R D S', 11, shade)
    p.disc(86, 197, 78, 78, light)
    p.disc(86, 198, 72, 72, CREAM)
    if i == 1:
        p.disc(85, 203, 58, 58, hue)
        p.disc(85, 203, 52, 52, light)
        for j in range(10):
            a = j*pi/5
            p.poly(hue, (85+6*cos(a), 203+6*sin(a)),
                   *((85+48*cos(a+b), 203+48*sin(a+b)) for b in (-.28, 0, .28)))
            p.line('#eb6619', 1.7, (85+20*cos(a), 203+20*sin(a)),
                   (85+40*cos(a), 203+40*sin(a)))
    else:
        if i == 0:
            for x in (68, 104):
                p.disc(x, 206, 36, 48, hue)
            for x in (68, 104):
                p.disc(x-1, 203, 30, 39, light)
        else:
            p.disc(85, 189, 24, 38, hue)
            p.disc(85, 220, 45, 36, hue)
            p.disc(85, 190, 19, 30, light)
            p.disc(85, 220, 39, 30, light)
        p.line(shade, 4, (88, 175), (83, 151), (75, 143))
        for side in (-1, 1):
            p.leaf(86+side*4, 223, side*8, -19, shade, shade)
    p.leaf(84, 155, 42, -18, '#236345', hue)
    p.leaf(83, 152, -29, -13, '#4c9042', light)
    p.type((86, 303), name, 33, CREAM, width=152)
    p.type((86, 330), 'PRESSED JUICE', 14, CREAM)
    p.line(hue, 2, (20, 349), (152, 349))
    p.type((86, 363), 'PURE FRUIT     1 LITRE', 10, light)
    return p.finish()


def _tea(i):
    title, sky, sun, hill, dusk, dark = (
        ('Breakfast', '#d34a34', '#ffdf91', '#e99355', '#a93336', '#542239'),
        ('Earl Grey', '#34599a', '#f4edc0', '#7186cc', '#3f4381', '#192b52'),
        ('Wild Mint', '#187666', '#fff5bc', '#78b37c', '#16837c', '#164044'),
    )[i]
    p = _Print(396, 173, sky)
    for y in (4, 167):
        p.band(y, 1, GOLD)
    for x in (92, 304):
        p.line(GOLD, 1, (x, 14), (x, 65))
    p.type((198, 26), 'H I G H   R I D G E', 12, CREAM)
    p.type((198, 52), title, 25, CREAM, 'serif_bold', width=144)
    p.disc(194, 111, 35, 35, sun)
    if i == 1:
        p.disc(182, 102, 28, 28, sky)
        for x, y in ((150, 91), (174, 81), (237, 87), (253, 95), (266, 75)):
            p.line(CREAM, 1.3, (x-2, y), (x+2, y))
            p.line(CREAM, 1.3, (x, y-2), (x, y+2))
    else:
        for x, y in ((142, 85), (242, 77), (253, 85)):
            p.line(dark, 1.4, (x-5, y), (x, y+3), (x+5, y-1))
    p.poly(hill, (0, 60), (52, 98), (120, 77), (180, 123), (217, 115),
           (256, 84), (298, 91), (369, 69), (396, 76), (396, 164), (0, 164))
    p.poly(dusk, (0, 106), (83, 84), (155, 120), (186, 126), (232, 116),
           (283, 100), (360, 97), (396, 92), (396, 164), (0, 164))
    # The arcaded railway viaduct follows the valley on all three tins.
    for x in range(106, 264, 22):
        p.disc(x, 137, 17, 18, dark)
        p.disc(x, 137, 9, 12, dusk)
    p.band(137, 29, dark)
    p.line(dark, 6, (94, 119), (274, 119))
    for x in (135, 147, 159, 171, 183):
        p.poly(dark, (x, 117), (x, 111), (x+10, 111), (x+10, 117))
        p.line(sun, 1.5, (x+2, 113), (x+7, 113))
    p.poly(dark, (195, 117), (195, 106), (202, 106), (202, 111),
           (211, 111), (211, 107), (215, 107), (215, 117))
    for j in range(6):
        p.disc(213-j*6, 102-4*j, j+1, j*.6+1, CREAM)
    for x, height in ((87, 52), (100, 65), (120, 41), (132, 30), (252, 36),
                      (265, 46), (281, 73), (299, 60), (323, 43)):
        for layer in range(3):
            y = 142-height+layer*height*.3
            p.poly(dark, (x, y), (x-height*.21, y+height*.5),
                   (x+height*.21, y+height*.5))
    p.type((198, 152), 'LOOSE LEAF    /    125 g', 10, CREAM)
    for x in (49, 347):
        p.type((x, 37), 'TEA', 17, CREAM, 'serif_bold')
        p.type((x, 54), 'BLEND  0'+str(i+1), 8, CREAM)
    return p.finish()


def _oats(i):
    name, hue, shade, wheat, foot = (
        ('OATS', '#f7ab2d', '#373b61', '#fff2ad', 'THICK ROLLED'),
        ('GRANOLA', '#ad3555', '#351f45', '#ffa85a', 'BERRY & SEED'),
        ('CRUNCH', '#33768f', '#143758', '#ffe983', 'HONEY & NUT'),
    )[i]
    p = _Print(214, 316, hue)
    p.band(6, 1, CREAM)
    p.disc(107, 25, 62, 29, shade)
    p.type((107, 26), 'Mill Hollow', 16, CREAM, 'serif_bold', width=98)
    p.type((107, 95), name, 47, CREAM if i else shade, 'condensed', width=196)
    p.type((107, 129), foot, 13, CREAM if i else shade)
    p.disc(107, 214, 67, 67, wheat)
    p.poly('#cd732d', (0, 205), (32, 209), (96, 238), (180, 210), (214, 198),
           (214, 292), (0, 292))
    p.poly(shade, (0, 231), (44, 227), (128, 256), (214, 219),
           (214, 316), (0, 316))
    # Tiny timber mill and turning sails, in silhouette against the rising sun.
    p.poly(shade, (97, 243), (103, 198), (112, 192), (121, 198), (129, 243))
    for j in range(4):
        a = j*pi/2 + .58
        x, y = cos(a), sin(a)
        p.poly(shade, (112, 199), (112+40*x, 199+40*y),
               (112+40*x-8*y, 199+40*y+8*x), (112+12*x-4*y, 199+12*y+4*x))
    p.disc(112, 199, 3.5, 3.5, CREAM)
    p.poly(wheat, (108, 227), (108, 217), (114, 217), (114, 227))
    for x, side, top in ((13, 1, 163), (58, -1, 187), (162, 1, 192),
                         (201, -1, 158)):
        p.line(wheat, 2, (x, 312), (x+side*18, top))
        for j in range(6):
            for d in (-1, 1):
                p.leaf(x+side*(17-j*1.3), top+10+j*11, d*13, -16,
                       wheat, '#c88031')
    p.type((107, 278), 'BRITISH OATS', 14, CREAM)
    p.type((107, 299), '500 g', 12, CREAM)
    p.band(309, 1, wheat)
    return p.finish()


def _coffee(i):
    colour, title, number = (('#ea7b42', 'Dark', '03'), ('#9acbbe', 'Light', '01'))[i]
    p = _Print(124, 179, colour)
    p.type((62, 23), 'ROOKFOLD', 16, INK, 'condensed', width=108)
    p.type((62, 42), 'C O F F E E', 10, INK)
    p.disc(62, 88, 36, 36, CREAM)
    # Folded black bird resting on the letterpress rule.
    p.poly(INK, (26, 119), (45, 87), (63, 81), (75, 66), (88, 66), (96, 77),
           (111, 83), (90, 83), (85, 100), (75, 110), (62, 110))
    p.poly('#49515b', (45, 114), (70, 91), (78, 94), (70, 101))
    p.disc(84, 75, 2.3, 2.3, colour)
    p.line(INK, 2, (64, 109), (65, 119), (73, 119), (74, 108))
    p.line(INK, 2, (13, 120), (111, 120))
    p.type((62, 138), title, 19, INK, 'serif_bold')
    p.type((62, 161), 'Nº '+number+'    /    250 g', 10, INK)
    return p.finish()


def _side():
    p = _Print(94, 230, CREAM)
    p.type((47, 15), 'PER 100 g', 10, INK)
    p.band(26, 2, INK)
    for i, (name, value) in enumerate((('Energy', '377 kcal'), ('Fat', '7.1 g'),
                                     ('Fibre', '9.8 g'), ('Protein', '12 g'),
                                     ('Salt', '0.02 g'))):
        y = 37+i*17
        p.type((22, y), name, 8, INK, 'sans')
        p.type((68, y), value, 8, INK)
        p.band(y+8, 1, '#b4aa91')
    p.type((47, 131), 'OAT FLAKES', 10, INK)
    p.type((47, 145), 'RECYCLE BOX', 8, INK, 'sans')
    rng = Random(42)
    x = 9
    while x < 85:
        w = rng.choice((1, 1, 1, 2, 3))
        p.line(INK, w, (x, 163), (x, 201))
        x += w+rng.choice((1, 1, 2))
    p.type((47, 215), '7 6 1 8 0 2 6 6', 8, INK)
    return p.finish()


def _seal(i):
    deep = ('#8b1440', '#bc4916', '#412551')[i]
    p = _Print(72, 72, deep)
    p.disc(36, 36, 35, 35, GOLD)
    p.disc(36, 36, 32, 32, deep)
    p.type((36, 36), 'BQ', 23, CREAM, 'serif_bold')
    p.leaf(30, 20, 14, -6, GOLD, CREAM)
    p.leaf(42, 52, -14, 6, GOLD, CREAM)
    return p.finish()


def _juice_side():
    p = _Print(90, 232, CREAM)
    p.type((45, 20), 'Pipmoor', 15, '#236345', 'serif_bold')
    p.leaf(45, 59, -25, -24, '#236345', '#97c94d')
    p.leaf(45, 59, 25, -23, '#4c9042', '#97c94d')
    p.type((45, 79), 'Pressed on', 12, INK, 'serif')
    p.type((45, 95), 'the farm', 12, INK, 'serif')
    p.band(115, 1, '#4c9042')
    p.type((45, 136), 'SHAKE WELL', 10, '#236345')
    p.type((45, 157), 'KEEP COOL', 10, '#236345')
    p.band(178, 1, '#4c9042')
    p.type((45, 196), 'RECYCLE', 10, INK)
    p.type((45, 211), 'WITH CAP ON', 9, INK)
    return p.finish()


def _ink(name, colour, roughness=.6, metallic=0., art=None):
    return k.mat('Pantry'+name, colour, roughness, metallic, grain='paper' if art else 'fine',
                 image=art)


_FULL = ((0, 0), (1, 0), (1, 1), (0, 1))


class _Pack:
    """Print onto the actual faces of a closed container, with shared edge positions."""

    def __init__(self):
        self.ids, self.mats = {}, []
        self.faces, self.paint, self.uvs = [], [], []

    def face(self, points, paint, uv=None, smooth=False):
        if paint not in self.mats:
            self.mats.append(paint)
        self.faces.append(tuple(self.ids.setdefault(pos, len(self.ids)) for pos in points))
        self.paint.append((self.mats.index(paint), smooth))
        self.uvs.append(uv if uv is not None else [(0., 0.)] * len(points))

    def finish(self, name):
        obj = k.mesh(name, list(self.ids), self.faces, self.mats[0], uvs=self.uvs)
        for material in self.mats[1:]:
            obj.data.materials.append(material)
        for face, (index, smooth) in zip(obj.data.polygons, self.paint, strict=True):
            face.material_index = index
            face.use_smooth = smooth
        return obj


def _turned(name, profile, sides=24, seal=None):
    """Rings are (z, radius, paint below [, label, number of printed facets])."""
    model = _Pack()
    angles = [(j/sides-.5)*2*pi for j in range(sides)]
    last = None
    for z, radius, material, *wrap in profile:
        ring = [(radius*sin(a), -radius*cos(a), z) for a in angles]
        if last is None:
            model.face(ring[::-1], material)
        else:
            for j in range(sides):
                other = (j+1) % sides
                uv, colour = None, material
                if wrap:
                    label, count = wrap
                    # Jars have a front sticker. Tea caddies have an edge-to-edge wrap.
                    start = (sides-count)//2
                    if start <= j < start+count:
                        u, v = (j-start)/count, (j-start+1)/count
                        uv = ((u, 0), (v, 0), (v, 1), (u, 1))
                        colour = label
                model.face((last[j], last[other], ring[other], ring[j]),
                           colour, uv, smooth=z > last[j][2])
        last = ring
    if seal:
        model.face(ring, seal, [(.5+.5*sin(a), .5-.5*cos(a)) for a in angles])
    else:
        model.face(ring, material)
    return model.finish(name)


def _jar(i, art, top):
    body = _ink('Conserve'+str(i), ('#941d37', '#db671b', '#491e41')[i], .18)
    brass = _ink('Gilt', '#d59c4e', .31, .76)
    edge = _ink('JarFoot', '#301e25', .22)
    lid = _ink('Enamel'+str(i), ('#a01637', '#c45316', '#502451')[i], .27, .28)
    # The glass reads through highlights and the foot band. Opaque for mobile sorting.
    return [_turned('Briar Quay preserve', [
        (0, 3.19, edge), (.13, 3.45, edge), (.37, 3.58, body),
        (1.35, 3.6, body), (7.5, 3.6, body, art, 10), (8.3, 3.59, body),
        (8.64, 3.44, body), (9.02, 3.08, body), (9.25, 3.08, edge),
        (9.25, 3.47, brass), (9.46, 3.47, brass), (10.19, 3.42, lid),
        (10.31, 3.32, brass), (10.31, 2.54, lid),
    ], seal=top)]


def _caddy(i, art):
    metal = _ink('Tin'+str(i), ('#802034', '#2c3769', '#166059')[i], .31, .38)
    rim = _ink('Gilt', '#d59c4e', .31, .76)
    seam = _ink('Joint', '#30232e', .32, .12)
    return [_turned('High Ridge tea', [
        (0, 4.76, metal), (.13, 4.96, rim), (.33, 4.96, rim),
        (.48, 4.86, metal), (13.82, 4.86, metal, art, 24), (14.04, 4.86, seam),
        (14.11, 5.01, rim), (14.31, 5.01, rim), (14.43, 4.94, metal),
        (15.35, 4.94, metal), (15.45, 4.83, rim), (15.45, 4.46, rim),
        (15.34, 4.3, metal), (15.34, 3.83, metal), (15.38, 3.7, rim),
    ])]


def _carton(i, art, side, *, juice):
    """Folded cartons with bevelled edges and a tucked gable or flat top."""
    if juice:
        x, y, h = 3.71, 3.71, 16.53
        colour = _ink('Press'+str(i), ('#97c94d', '#ff9838', '#d0da4a')[i], .47)
        dark = _ink('Cap'+str(i), ('#105e43', '#bd431d', '#226060')[i], .4)
    else:
        x, y, h = 7.54, 3.36, 24.
        colour = _ink('Box'+str(i), ('#f7ab2d', '#ad3555', '#33768f')[i])
        dark = _ink('Mill'+str(i), ('#373b61', '#351f45', '#143758')[i])
    fold = _ink('Pleat', '#f4e5bc')
    pack = _Pack()

    def outline(inset, z):
        a, b, bevel = x-inset, y-inset, .1
        return [(u, v, z) for u, v in (
            (-a+bevel, -b), (a-bevel, -b), (a, -b+bevel), (a, b-bevel),
            (a-bevel, b), (-a+bevel, b), (-a, b-bevel), (-a, -b+bevel))]

    foot = outline(.09, 0.)
    base = outline(0., .1)
    edge = outline(0., h)
    pack.face(foot[::-1], dark)
    for j in range(8):
        jj = (j+1) % 8
        pack.face((foot[j], foot[jj], base[jj], base[j]), dark)
        panel = {0: art, 2: side, 4: art, 6: side}.get(j, colour)
        pack.face((base[j], base[jj], edge[jj], edge[j]), panel, _FULL)

    if not juice:
        lid = outline(.09, h+.09)
        for j in range(8):
            jj = (j+1) % 8
            pack.face((edge[j], edge[jj], lid[jj], lid[j]), colour)
        pack.face(lid, dark)
        flap = k.box('Tuck-in flap', (0, -1.28, h+.136), (2*x-.4, 3.9, .092),
                     colour, bevel=.026)
        return [pack.finish('Mill Hollow oats'), flap]

    # The front folds up to the neck. The triangular wings tuck in at each end.
    rise = 3.37
    roof = h+rise
    a, b, c, d = ((sx*(x-.1), sy*.095, roof) for sx, sy in
                  ((-1, -1), (1, -1), (1, 1), (-1, 1)))
    pack.face((edge[0], edge[1], b, a), colour)
    pack.face((edge[4], edge[5], d, c), colour)
    for start, near, far in ((1, b, c), (5, d, a)):
        p0, p1, p2, p3 = [edge[j % 8] for j in range(start, start+4)]
        middle = (near[0]*.69, 0, h+rise*.49)
        pack.face((p0, p1, near), colour)
        pack.face((p1, p2, middle), dark)
        pack.face((p1, middle, near), colour)
        pack.face((middle, far, near), dark)
        pack.face((middle, p2, far), colour)
        pack.face((p2, p3, far), colour)
    pack.face((a, b, c, d), fold)
    seam = k.box('Heat seal', (0, 0, roof+.43), (2*(x-.1), .19, .86), fold, bevel=.04)
    spout = _turned('Twist cap', [
        (-.028, 1.48, fold), (.16, 1.48, fold), (.25, 1.36, dark),
        (.85, 1.36, dark), (.96, 1.26, dark), (.96, 1.07, dark),
        (.9, .99, dark),
    ], sides=16)
    angle = atan2(rise, y-.095)
    k.transform([spout], (0., -(y+.095)*.5, h+rise*.5), (angle, 0, 0))
    return [pack.finish('Pipmoor juice'), seam, spout]


def _pouch(i, art, rng):
    body = _ink('Bag'+str(i), ('#292e3b', '#40534c')[i], .42, .12)
    side = _ink('Fold'+str(i), ('#1c1f29', '#303b36')[i], .53)
    stitch = _ink('Seam'+str(i), ('#d96d37', '#9acbbe')[i], .42)
    valve = _ink('Valve', '#151511', .31)
    pack = _Pack()
    last = None
    # Gather the foil toward a crimped ridge. Each side folds into a gusset.
    for z, x, y, tuck in (
        (0., 4.15, 2.88, .11), (.6, 4.45, 3.25, .07),
        (3.1, 4.46, 3.42, .08), (11.8, 4.49, 3.32, .17),
        (14.6, 4.66, 2.24, .27), (16.15, 4.79, .13, .08),
        (16.28, 4.79, .12, .06), (16.51, 4.79, .12, .05),
        (17.44, 4.79, .09, .04), (17.6, 4.79, .09, .04),
    ):
        fold = x*(1-tuck)
        # Local creases stay within the nominal footprint.
        edge = y * rng.uniform(.79, .94)
        ring = [(u, v, z) for u, v in (
            (-3., -y), (3., -y), (x, -edge), (fold, 0.), (x, edge),
            (3., y), (-3., y), (-x, edge), (-fold, 0.), (-x, -edge))]
        if last:
            for j in range(10):
                nxt = (j+1) % 10
                colour = side if j in (2, 3, 7, 8) else body
                print_panel = z == 11.8 and j in (0, 5)
                if z in (16.51, 17.6):
                    colour = stitch
                pack.face((last[j], last[nxt], ring[nxt], ring[j]),
                          art if print_panel else colour, _FULL)
        else:
            pack.face(ring[::-1], side)
        last = ring
    pack.face(ring, stitch)
    # Place the valve flush with the sloping foil directly above the label.
    nozzle = _turned('One-way valve', [
        (-.012, .49, side), (.09, .49, valve), (.14, .39, valve),
        (.14, .22, side), (.1, .19, valve),
    ], sides=10)
    angle = atan2(2.8, 3.32-2.24)
    k.transform([nozzle], (0, -(3.32+2.24)/2, 13.2), (angle, 0., 0.))
    return [pack.finish('Rookfold coffee'), nozzle]


def _arrange(name, factory, rows, pitch, angle, limits=(31.5, 31.)):
    """Set-back stock, a few empty spots and individually faced products."""
    rng = Random(name)
    dx, dy = pitch
    objects = []
    for y, row in enumerate(rows):
        for x, variety in enumerate(row):
            if variety == '-':
                continue
            stock = factory(int(variety), rng)
            pos = (x*dx+rng.uniform(-.04, .04), y*dy+rng.uniform(-.08, .08), 0.)
            k.transform(stock, pos, (0., 0., rng.uniform(-angle, angle)))
            objects.extend(stock)
    points = [obj.matrix_world @ vertex.co for obj in objects for vertex in obj.data.vertices]
    lower, upper = [(f(p.x for p in points), f(p.y for p in points), f(p.z for p in points))
                    for f in (min, max)]
    if (upper[0]-lower[0] > limits[0] or upper[1]-lower[1] > limits[1]
            or abs(lower[2]) > 1e-5):
        raise ValueError((name, lower, upper))
    return k.transform(objects, tuple(-(lower[a]+upper[a])/2 for a in (0, 1)) + (0.,))


def build():
    """Create the named static groups. Each is one independently placeable asset."""
    def prints(name, draw, n=3, roughness=.56):
        return [_ink(name+str(i), CREAM, roughness, art=draw(i)) for i in range(n)]

    jams = prints('ConserveLabel', _preserve)
    seals = prints('Seal', _seal, roughness=.35)
    teas = prints('Wrap', _tea, roughness=.4)
    juices = prints('JuiceLabel', _juice, roughness=.47)
    boxes = prints('CerealLabel', _oats)
    bags = prints('CoffeeLabel', _coffee, n=2)
    farm = _ink('JuiceSide', CREAM, art=_juice_side())
    panel = _ink('CerealSide', CREAM, art=_side())

    return {
        'Preserves': _arrange('Jam', lambda i, _: _jar(i, jams[i], seals[i]),
                              ('0120', '0120', '0-2-'), (7.78, 7.78), .17),
        'TeaCaddies': _arrange('Tea', lambda i, _: _caddy(i, teas[i]),
                               ('012', '012', '-12'), (10.54, 10.34), .11),
        'JuiceCartons': _arrange('Juice', lambda i, _: _carton(i, juices[i], farm, juice=True),
                                 ('0012', '0012', '0-12'), (7.8, 8.05), .029),
        'OatBoxes': _arrange('Cereal', lambda i, _: _carton(i, boxes[i], panel, juice=False),
                             ('012', '012', '0-2'), (15.81, 7.64), .035, (48., 31.)),
        'CoffeeBags': _arrange('Coffee', lambda i, rng: _pouch(i, bags[i], rng),
                               ('011', '011', '0-1'), (10.18, 7.86), .075),
    }
