"""Three original travel prints for the shop walls. Centimetres, front at -Y.

The scenery is an illustration, not a map. Each print has its own ink tile.
The swept frame, bevelled mount and inked face form one closed mesh so only
the visible surfaces need drawing, even at an oblique angle in a shop window.
"""
from math import cos, pi, sin, tau
from random import Random

import numpy as np
from PIL import Image, ImageDraw

import kit as k
from menus import Print


SIZE = 624, 842
PAPER = "#fff3d4"


class Poster(Print):
    """Work in texels on the shared shop illustrator's 2x drawing surface."""

    def __init__(self, shadow, sky, horizon, seed):
        super().__init__(shadow, SIZE)
        self.shadow = shadow
        self.rng = Random(seed)
        self.seed = seed
        self.wash(0, 365, sky, horizon)

    def wash(self, top, bottom, first, last):
        strip = Image.new("RGB", (1, 2), first)
        strip.putpixel((0, 1), tuple(bytes.fromhex(last[1:])))
        self.image.paste(strip.resize((2*SIZE[0], (bottom-top)*2), Image.Resampling.BILINEAR),
                         (0, 2*top))

    def rect(self, left, top, right, bottom, ink, radius=0):
        self.pen.rounded_rectangle((2*left, 2*top, 2*right, 2*bottom), radius*2, ink)

    def cloud(self, x, y, width, height, ink):
        contour = [(0, 1), (.17, .87), (.30, .59), (.36, .61), (.48, .08), (.58, 0),
                   (.70, .52), (.78, .55), (.85, .83), (1, 1), (.51, .95)]
        self.shape([(x+u*width, y+v*height) for u, v in contour], ink)
        self.line([(x+width*.25, y+height+5), (x+width*.88, y+height+5)], ink, 1.4)

    def caption(self, name, accent):
        # Optical width is fixed across the series. Track the capitals before
        # condensing so even the smallest counter survives the first few mips.
        face = k.font(204, "condensed")
        letters = Image.new("L", (2000, 250))
        pen = ImageDraw.Draw(letters)
        x = 0
        for letter in name:
            pen.text((x, 0), letter, font=face, fill=255)
            x += face.getlength(letter) + 13
        letters = letters.crop(letters.getbbox()).resize((1088, 144), Image.Resampling.LANCZOS)
        self.image.paste(PAPER, (80, 1394, 1168, 1538), letters)
        for side in (-1, 1):
            self.line([(312+side*41, 805), (312+side*176, 805)], accent, 2)
            self.oval(312+side*184, 805, 2, 2, accent)

    def final(self):
        # A sparse, warm paper tooth visible through the inks. The exporter
        # supplies the finer bump and satin roughness variation for all stock.
        image = np.asarray(super().final(), dtype=np.float32)
        rng = np.random.default_rng(self.seed)
        grain = rng.normal(0, 3.1, image.shape[:2])
        grain += 18 * (rng.random(image.shape[:2]) < .021)
        return Image.fromarray(np.clip(image+grain[..., None], 0, 255).astype(np.uint8))


def _bridge(p):
    shadow, stone, rim, red = "#29243a", "#994a40", "#ffbe72", "#5e3342"
    # Stonework is cut around three distinct elliptical arches, keeping the
    # far bank visible underneath. Each ring has a projecting keystone.
    def deck(x):
        return 260+.00037*(x-300)**2

    def arch(cx, rx, ry, outset=0, start=0, end=pi):
        angles = [start+(end-start)*i/36 for i in range(37)]
        return [(cx-(rx+outset)*cos(t), 424-(ry+outset)*sin(t)) for t in angles]

    spans = [(-29, 184, 77, 86, 83), (184, 419, 301, 100, 108), (419, 654, 536, 98, 90)]
    for a, b, x, rx, ry in spans:
        arc = arch(x, rx, ry)
        top = [(u, deck(u)) for u in range(b, a-1, -1)]
        p.shape([(a, 450), (x-rx, 450)] + arc + [(x+rx, 450), (b, 450)] + top, stone)
        p.shape(arc + arch(x-8, rx-10, ry-14)[::-1], shadow)
        p.line([(x+rx-9, 423), (x+rx-9, 451)], shadow, 18)
        p.line(arch(x, rx, ry, 14), rim, 2)
        for i in range(23):
            low, high = i*pi/23, (i+.88)*pi/23
            ring = arch(x, rx, ry, 19 if i == 11 else 12, low, high)
            p.shape(ring + arch(x, rx, ry, 0, low, high)[::-1],
                    rim if i == 11 else p.rng.choice([red, "#d57248", "#b05440"]))
        p.line(arc, red, 3)
    for x in (184, 419):
        p.rect(x-11, deck(x), x+11, 450, red)
        p.shape([(x-17, 419), (x, 395), (x+17, 419), (x+17, 450), (x-17, 450)], shadow)
        p.shape([(x, 395), (x+17, 419), (x+17, 450), (x, 450)], "#d57248")
        p.line([(x-15, 418), (x+15, 418)], rim, 2)
    for dy, width, ink in ((18, 6, red), (12, 4, rim), (9, 20, shadow), (-10, 3, rim)):
        edge = [(u, deck(u)+dy) for u in range(0, 625, 2)]
        p.shape(edge+[(u, v-width) for u, v in reversed(edge)], ink)
    for u in range(5, 624, 9):
        p.line([(u, deck(u)-6), (u, deck(u)+2)], red, 3)
    for x in (41, 184, 301, 419, 561):
        y = deck(x)-8
        p.line([(x, y), (x, y-32)], shadow, 3)
        p.shape([(x-4, y-30), (x-7, y-43), (x, y-50), (x+7, y-43), (x+4, y-30)], shadow)
        p.line([(x, y-33), (x, y-42)], PAPER, 6)
        p.line([(x-5, y), (x+5, y)], shadow, 8)
    for x in (119, 126, 218, 354, 360, 369, 491):
        y = deck(x)-19
        p.oval(x, y-3, 2.3, 2.8, shadow)
        p.line([(x, y), (x+1, y+12)], shadow, 5)


def _punt(p):
    ink, sun, red = p.shadow, "#ffc56a", "#cd3d28"
    # Straw boater, striped jersey, long quant pole and a scalloped parasol.
    p.oval(110, 591, 25, 3, sun)
    p.oval(110, 590, 19, 2, ink)
    p.line([(200, 366), (110, 591)], ink, 4)
    p.line([(202, 366), (147, 503)], sun, 1.5)
    p.shape([(270, 552), (236, 552), (226, 511), (213, 553), (180, 553),
             (196, 544), (205, 488), (234, 488), (248, 541)], ink)
    p.shape([(201, 445), (214, 435), (228, 448), (234, 493), (202, 493)], PAPER)
    for i in range(6):
        p.line([(202, 456+i*6), (226+i, 452+i*6)], red, 3)
    p.oval(207, 429, 9, 12, ink)
    p.shape([(200, 427), (195, 434), (202, 435)], ink)
    p.rect(193, 412, 214, 421, sun, 2)
    p.line([(189, 426), (223, 419)], ink, 6)
    p.line([(207, 447), (187, 440), (177, 421)], ink, 8)
    p.line([(221, 455), (198, 473), (158, 471)], ink, 8)
    p.line([(221, 450), (212, 464)], PAPER, 11)
    p.line([(375, 534), (399, 443)], ink, 3)
    canopy = [(341, 471), (353, 454), (376, 444), (399, 443), (426, 455),
              (441, 473), (448, 499), (427, 488), (417, 490), (400, 480),
              (387, 482), (373, 473), (359, 475), (349, 470)]
    p.shape(canopy, red)
    p.shape([(359, 475), (373, 453), (399, 443), (382, 459), (374, 473)], PAPER)
    p.shape([(399, 443), (410, 459), (417, 490), (400, 480), (403, 461)], PAPER)
    p.line([(399, 443), (401, 437)], ink, 3)
    for x, y in ((318, 509), (359, 501)):
        p.oval(x, y, 10, 11, ink)
        p.shape([(x-6, y+5), (x+9, y+5), (x+16, 555), (x-16, 555)], ink)
    p.oval(349, 495, 5, 5, ink)
    p.line([(305, 503), (331, 503)], ink, 4)
    p.rect(310, 495, 325, 502, ink, 2)
    p.line([(312, 522), (303, 536), (289, 538)], ink, 6)
    p.line([(361, 517), (374, 533), (382, 516)], ink, 6)
    p.shape([(105, 540), (203, 549), (392, 549), (488, 536), (449, 563),
             (409, 567), (176, 567), (129, 559)], ink)
    p.line([(119, 546), (205, 555), (392, 555), (466, 545)], sun, 2)
    for i in range(33):
        x, y = p.rng.randint(148, 400), p.rng.randint(569, 596)
        p.line([(x, y), (x+p.rng.randint(19, 62), y)], ink, p.rng.randint(1, 4))


def _river():
    ink, gold = "#102c39", "#ffd17a"
    p = Poster(ink, "#d75248", "#ffbf54", 312)
    p.oval(410, 194, 111, 111, "#fff4af")
    for args in [(-39, 54, 275, 44), (110, 105, 223, 18), (456, 54, 243, 19),
                 (387, 156, 297, 14), (4, 173, 168, 14)]:
        p.cloud(*args, "#ffb36c")
    for x, y, r in ((181, 157, 28), (234, 121, 17), (276, 133, 11), (295, 101, 9)):
        p.shape([(x-r, y-.3*r), (x-.39*r, y-.27*r), (x, y), (x+.36*r, y-.47*r),
                 (x+r, y-.65*r), (x+.48*r, y-.32*r), (x, y+.26*r), (x-.5*r, y-.16*r)], ink)
    p.shape([(0, 227), (57, 215), (113, 235), (189, 245), (416, 341), (546, 237),
             (624, 201), (624, 447), (0, 447)], "#b95549")
    for x in range(0, 624, 22):
        y = 361-abs(x-433)*.31+p.rng.randint(-9, 9)
        p.rect(x, y, x+22, 447, "#76394a")
        p.rect(x+8, y-9, x+13, y, "#76394a")
    for x, y in ((83, 139), (573, 166)):
        p.shape([(x-18, 420), (x-18, y+61), (x-12, y+62), (x, y),
                 (x+12, y+62), (x+18, y+61), (x+18, 420)], "#76394a")
        p.line([(x-22, y+61), (x+22, y+61)], "#76394a", 6)
        for dx in (-11, -3, 5, 13):
            p.rect(x+dx-2, y+68, x+dx+1, y+85, "#f49157", 1)
    p.line([(83, 128), (83, 146)], "#76394a", 2)
    p.shape([(83, 128), (98, 132), (83, 134)], "#76394a")
    p.shape([(0, 357), (189, 392), (399, 353), (554, 343), (624, 293),
             (624, 450), (0, 450)], "#ef854b")
    for x in range(0, 624, 24):
        y = 414-abs(385-x)*.04+p.rng.randint(-10, 7)
        p.rect(x, y, x+24, 450, "#80404a")
        p.shape([(x-2, y), (x+12, y-12), (x+26, y)], "#80404a")
        for dx in (5, 15):
            p.rect(x+dx, y+4, x+dx+4, y+12, gold)
    for x, height in ((33, 53), (51, 44), (228, 51), (240, 42), (378, 56), (516, 47)):
        p.oval(x, 410-height/2, 8, height/2, "#523142")
        p.line([(x, 409), (x, 450)], "#523142", 4)
    p.line([(0, 443), (624, 443)], "#523142", 15)
    _bridge(p)
    # Reflect the actual spans and far bank in broken, wind-blown strips.
    p.wash(450, 672, "#ec804d", "#196572")
    reflection = p.image.crop((0, 528, 1248, 900)).transpose(Image.Transpose.FLIP_TOP_BOTTOM)
    for i in range(0, 370, 4):
        strip = reflection.crop((0, i, 1248, i+3))
        p.image.paste(strip, (p.rng.randint(-10, 10), 900+i), Image.new("L", strip.size, 219-i//2))
    for _ in range(358):
        x, y = p.rng.randrange(624), p.rng.randrange(450, 668)
        inklet = p.rng.choice(["#24727c", ink, "#e48458", "#194858"])
        if abs(x-410) < (y-450)*.37+35 or (247 < x < 370 and 490 < y < 526):
            inklet = p.rng.choice([gold, "#ffb454", PAPER])
        p.line([(x-6, y), (x+p.rng.randrange(3, 33), y)], inklet, p.rng.randrange(1, 4))
    _punt(p)
    p.shape([(0, 577), (142, 640), (231, 668), (396, 665), (549, 633),
             (624, 570), (624, 681), (0, 681)], ink)
    for side in (-1, 1):
        for i in range(53):
            x = 312+side*p.rng.randrange(150, 323)
            y = p.rng.randrange(516, 615)+(312-abs(x-312))*.66
            dx = p.rng.randrange(-66, 47)
            leaf = [(x+dx*t*t, 671+(y-671)*t) for t in (j/12 for j in range(13))]
            p.shape(leaf+[(u+j*.8, v) for j, (u, v) in enumerate(reversed(leaf))], ink)
        for x, y, dx in ((46, 515, 12), (63, 538, -4), (99, 579, -15)):
            u = 312+side*(312-x)
            p.line([(u, 668), (u+dx, y)], ink, 3)
            p.line([(u+dx*.8, y+30), (u+dx, y+4)], ink, 7)
    p.caption("RIVERSIDE", gold)
    p.oval(312, 800, 10, 10, gold)
    p.rect(285, 803, 340, 810, ink)
    for y in (805, 813):
        p.line([(282+i, y+2*sin(i*pi/10)) for i in range(61)], gold, 3)
    return p.final()


def _fir(p, x, base, height, colour, snow=None):
    p.line([(x, base), (x, base-.8*height)], colour, max(1, height*.03))
    for j in range(7):
        y = base-height*(1-.112*j)
        w = height*(.04+.017*j)*p.rng.uniform(.85, 1.15)
        d = height*.26
        p.shape([(x, y), (x+w, y+d), (x+.25*w, y+d*.86), (x+.49*w, y+d),
                 (x-w, y+d), (x-w*.47, y+d*.54)], colour)
        if snow:
            p.shape([(x, y), (x+w*.78, y+d*.8), (x+w*.26, y+d*.55),
                     (x+w*.28, y+d*.65)], snow)


def _gondola(p):
    ink, chrome, red = p.shadow, "#bde6df", "#df3027"
    # Two wire ropes, grip wheels and a rigid hanger above the cabin roof.
    for y, slope, width in ((327, .384, 3), (300, .49, 6)):
        p.line([(0, y), (624, y-624*slope)], ink, width)
    p.line([(128, 276), (128, 306)], ink, 4)
    p.rect(104, 301, 154, 346, "#a63443", 7)
    p.rect(109, 306, 149, 330, ink, 3)
    p.line([(128, 303), (128, 333)], "#a63443", 3)
    p.line([(106, 333), (152, 333)], PAPER, 2)
    p.line([(369, 116), (448, 77)], ink, 10)
    for x in (366, 387, 428, 449):
        y = 300-.49*x
        p.oval(x, y, 11, 11, ink)
        p.oval(x, y, 5, 5, chrome)
        p.oval(x, y, 2.8, 2.8, ink)
    p.line([(406, 97), (451, 188), (430, 243)], ink, 19)
    p.line([(413, 98), (457, 188), (438, 237)], chrome, 3)
    p.oval(406, 96, 14, 14, ink)
    p.oval(406, 96, 6, 6, chrome)
    p.line([(343, 262), (374, 223), (466, 219), (491, 245)], ink, 9)
    for x in range(382, 462, 18):
        p.line([(x, 225), (x, 243)], ink, 4)

    # A deep red return, cream pinstriping and sky reflected in curved glazing.
    p.shape([(384, 240), (533, 227), (551, 233), (563, 246), (572, 357),
             (568, 431), (555, 460), (539, 475), (371, 499), (319, 472),
             (304, 447), (292, 370), (295, 302), (304, 281)], ink)
    p.shape([(302, 297), (309, 283), (380, 245), (387, 259), (374, 478),
             (362, 485), (321, 463), (307, 431), (298, 369)], "#982333")
    p.shape([(377, 248), (539, 233), (555, 245), (566, 358), (561, 431),
             (548, 455), (532, 469), (374, 491), (360, 470), (352, 377),
             (355, 290), (363, 259)], red)
    p.line([(382, 251), (530, 237), (547, 241)], PAPER, 6)
    p.shape([(309, 297), (353, 274), (342, 373), (307, 367)], ink)
    p.line([(311, 355), (314, 304), (339, 289)], "#3784a2", 5)
    p.shape([(379, 268), (536, 252), (545, 262), (554, 354), (366, 378),
             (368, 301)], ink)
    p.shape([(385, 273), (533, 258), (543, 329), (486, 306), (469, 324),
             (430, 303), (374, 347), (376, 301)], "#18628b")
    for x, w in ((438, 21), (476, 9), (524, 15)):
        y = 273-.1*(x-385)
        p.shape([(x, y), (x+w, y-w*.1), (x+w-43, y+61), (x-43, y+63)], "#65b7cb")
    p.line([(376, 354), (427, 310), (487, 348), (516, 321), (544, 339)], "#3986a5", 3)
    p.line([(446, 260), (448, 370)], ink, 12)
    p.line([(446, 260), (448, 370)], "#b32c28", 7)
    p.line([(536, 260), (545, 344)], chrome, 4)
    p.line([(300, 379), (355, 391)], "#d67b5b", 7)
    p.line([(355, 391), (565, 365)], PAPER, 7)
    p.line([(374, 474), (519, 454), (547, 439)], "#9b2330", 6)
    p.line([(562, 370), (557, 430), (545, 453)], "#ffbe6a", 5)
    def point(r, a):
        return 457+r*cos(a), 421+r*sin(a)

    for i in range(6):
        angle = i*pi/3
        p.line([(457, 421), point(28, angle)], PAPER, 4)
        for sign in (-1, 1):
            p.line([point(14, angle), point(22, angle+sign*.34)], PAPER, 3)


def _alpine():
    snow, ice, blue, ink = "#fff6df", "#cceade", "#2a6da2", "#0e2545"
    p = Poster(ink, "#123f8b", "#54c6dd", 812)
    p.cloud(-60, 124, 228, 24, ice)
    p.cloud(264, 170, 311, 16, ice)
    p.cloud(371, 133, 366, 19, snow)
    # Leeward cliff in blue planes, lit snowfields slanting into the valley.
    p.shape([(0, 276), (61, 217), (83, 222), (118, 148), (152, 126), (206, 43),
             (225, 74), (246, 82), (279, 143), (308, 161), (356, 231),
             (462, 306), (551, 223), (624, 181), (624, 553), (0, 553)], ice)
    p.shape([(0, 276), (61, 217), (83, 222), (118, 148), (152, 126), (206, 43),
             (189, 142), (203, 132), (162, 252), (225, 204), (194, 282),
             (232, 245), (181, 327), (0, 433)], blue)
    p.shape([(0, 276), (77, 242), (49, 285), (121, 210), (104, 247),
             (163, 170), (111, 304), (0, 423)], "#214883")
    p.shape([(37, 245), (61, 216), (82, 221), (119, 146), (152, 125), (206, 43),
             (169, 129), (126, 169), (93, 238), (66, 226)], snow)
    p.shape([(206, 43), (225, 74), (246, 82), (279, 143), (308, 161), (356, 231),
             (308, 195), (328, 237), (268, 189), (231, 127), (248, 207),
             (203, 132), (189, 142)], snow)
    p.shape([(206, 43), (229, 90), (239, 95), (250, 132), (226, 102)], blue)
    p.shape([(244, 104), (284, 151), (273, 147), (305, 192), (270, 167)], blue)
    for x, y, h in ((169, 147, 59), (142, 173, 42), (128, 165, 69), (81, 264, 66)):
        p.shape([(x, y), (x-h*.21, y+h*.71), (x-h*.18, y+h*.45),
                 (x-h*.66, y+h), (x-h*.23, y+h*.19)], ice)
    p.shape([(0, 282), (59, 303), (157, 379), (259, 330), (315, 270), (397, 322),
             (502, 275), (624, 201), (624, 596), (0, 596)], "#5498b8")
    p.shape([(0, 330), (53, 377), (181, 411), (274, 349), (301, 311), (308, 329),
             (355, 279), (421, 373), (624, 284), (624, 610), (0, 610)], snow)
    for x in range(-6, 630, 7):
        _fir(p, x, 506-abs(237-x)*.4, p.rng.randrange(23, 63), "#357393")
    p.shape([(0, 375), (46, 399), (232, 484), (505, 379), (624, 317),
             (624, 684), (0, 684)], ice)
    p.shape([(0, 573), (143, 519), (288, 489), (438, 431), (624, 350),
             (624, 689), (0, 689)], snow)
    for x, y, w in ((132, 463, 27), (170, 472, 36), (216, 485, 21)):
        p.shape([(x, y), (x+w, y), (x+w*1.6, y+5), (x+w*.4, y+5)], "#75b9c6")
        p.rect(x, y-12, x+w, y, "#9b393d")
        p.rect(x+4, y-20, x+7, y-11, "#9b393d")
        p.shape([(x-3, y-12), (x+5, y-19), (x+w-6, y-19),
                 (x+w+3, y-12)], ink)
        p.line([(x+2, y-15), (x+w-6, y-15)], snow, 3)
        for dx in (4, 11, 18):
            p.rect(x+dx, y-9, x+dx+2, y-4, "#ffca6f")
    for x in range(-10, 635, 15):
        _fir(p, x, 637-abs(264-x)*.49, p.rng.randrange(50, 115), "#20517a", "#73b4c2")
    p.shape([(0, 486), (152, 545), (248, 574), (484, 599), (624, 663),
             (624, 690), (0, 690)], "#75b9c6")
    p.shape([(0, 494), (125, 541), (258, 596), (409, 607), (624, 661),
             (624, 700), (0, 700)], snow)
    _gondola(p)
    for x, height in ((10, 356), (64, 267), (119, 174), (159, 207), (199, 148),
                      (252, 92), (371, 101), (442, 132), (488, 96), (540, 188), (612, 295)):
        _fir(p, x, 672, height, ink, "#29688e")
    p.shape([(0, 579), (134, 619), (298, 659), (410, 640), (624, 587),
             (624, 705), (0, 705)], ink)
    accent = "#ff7550"
    p.caption("HIGH RIDGE", accent)
    p.oval(329, 798, 6, 6, accent)
    p.line([(282, 814), (295, 797), (301, 804), (311, 791), (329, 814),
            (282, 814)], accent, 3)
    p.line([(301, 804), (293, 814)], accent, 3)
    return p.final()


def _clocktower(p):
    copper, jade, brick, gold = "#194a53", "#4f9485", "#b35039", "#f2ad59"
    p.rect(240, 159, 358, 426, brick)
    p.rect(336, 159, 358, 426, "#7f3937")
    p.rect(252, 163, 327, 410, gold)
    p.shape([(225, 150), (259, 117), (271, 80), (331, 80), (342, 117),
             (371, 150)], copper)
    p.shape([(225, 150), (260, 116), (271, 80), (308, 80), (311, 112),
             (335, 150)], jade)
    p.shape([(226, 150), (262, 115), (275, 84), (272, 115), (248, 150)], "#87c29b")
    p.line([(294, 65), (294, 15)], p.shadow, 3)
    p.oval(294, 27, 5, 5, gold)
    p.shape([(257, 64), (282, 45), (294, 30), (304, 46), (343, 64)], copper)
    p.rect(265, 63, 335, 94, gold)
    for x in (277, 294, 311, 327):
        p.rect(x-4, 68, x+4, 88, copper, 4)
    for y, width in ((64, 79), (94, 83), (150, 146), (241, 137), (329, 130)):
        p.line([(300-width/2, y), (300+width/2, y)], PAPER, 6)
        p.line([(303-width/2, y+6), (297+width/2, y+6)], brick, 6)
    for x in (247, 330, 353):
        p.line([(x, 163), (x, 352)], gold, 4)
    for x in (267, 289, 311):
        p.rect(x-7, 262, x+7, 317, PAPER, 7)
        p.rect(x-5, 267, x+5, 317, copper, 5)
    for r, ink in ((40, brick), (37, p.shadow), (31, PAPER)):
        p.oval(289, 198, r, r, ink)
    for j in range(12):
        a = tau*j/12
        p.line([(289+r*cos(a), 198+r*sin(a)) for r in (24, 30)], p.shadow, 2.5)
    p.line([(275, 190), (289, 198), (303, 180)], p.shadow, 4)
    p.oval(289, 198, 3, 3, brick)
    p.rect(262, 389, 306, 427, copper)
    p.oval(284, 389, 22, 21, copper)
    p.line([(284, 382), (284, 427)], jade, 3)
    for x, y, r in ((244, 385, 27), (229, 375, 19), (256, 383, 16), (252, 367, 14)):
        p.oval(x, y, r, r, copper)
        p.oval(x-3, y-r*.43, r*.69, r*.67, jade)
    p.line([(245, 427), (245, 381)], copper, 6)


def _terraces(p, side):
    """Project the sash windows, chimney pots, blinds and fascia onto one street."""
    light, dark, shade = "#ffe6b1", p.shadow, "#79383d"
    fronts = ["#b84e36", "#24635d", "#9e3838", "#245565"]
    brick = ["#db673d", "#f69951", "#c55943", "#eb924c"]
    for i in range(10, -1, -1):
        near, far = 1/(1+.51*i), 1/(1+.51*(i+1))
        wall = brick[i % 4] if side < 0 else shade
        trim = fronts[(i+side) % 4]

        def point(u, v):
            t = near*(1-u)+far*u
            return 288+side*385*t, 425+t*v

        def panel(a, top, b, bottom, ink):
            p.shape([point(a, top), point(b, top), point(b, bottom), point(a, bottom)], ink)

        # Chimney stacks on the party walls and a continuous slate roof.
        eaves = -274 + (i % 3)*10
        panel(.72, eaves-149, .89, eaves-25, wall)
        panel(.70, eaves-150, .91, eaves-142, shade)
        for u in (.73, .83):
            panel(u, eaves-177, u+.044, eaves-150, "#ad4632")
            panel(u-.008, eaves-180, u+.05, eaves-173, dark)
        panel(0, eaves-89, 1, eaves, "#394454")
        panel(0, eaves, 1, 169, wall)
        panel(0, eaves, 1, eaves+14, shade)
        panel(0, eaves-5, 1, eaves, light)
        panel(.955, eaves, 1, 159, shade if side < 0 else dark)
        for a in (.095, .545):
            for top in (eaves+38, -121):
                panel(a-.022, top-7, a+.34, top+4, light)
                panel(a, top, a+.31, top+74, light)
                panel(a+.035, top+4, a+.27, top+68, dark)
                panel(a+.055, top+9, a+.27, top+40, "#438188" if side < 0 else "#bc7056")
                panel(a+.137, top+3, a+.161, top+68, light)
                panel(a, top+31, a+.31, top+36, light)
                panel(a-.025, top+72, a+.345, top+78, light)
        panel(0, -22, 1, 169, trim)
        panel(.04, 15, .93, 152, dark)
        panel(.075, 35, .68, 120, "#327777" if side < 0 else "#f4ac61")
        for a in (.18, .36, .55):
            panel(a, 84+a*36, a+.095, 120, "#b34632" if side > 0 else light)
        panel(.31, 27, .35, 125, dark)
        panel(.69, 14, .73, 156, trim)
        panel(.75, 41, .9, 88, light)
        for j in range(10):
            u, v = j/10, (j+1)/10
            offset = side*28*near
            x, y = point(u, 34)
            a, b = point(v, 34)
            p.shape([point(u, -17), point(v, -17), (a-offset, b), (a-offset, b+9*far),
                     (x-offset, y+9*near), (x-offset, y)], light if j % 2 else trim)
        panel(0, -25, 1, -19, light)


def _bus(p):
    dark, red, oxblood, glass = p.shadow, "#e63429", "#8a2630", "#214951"
    p.shape([(275, 371), (330, 312), (426, 430), (425, 502),
             (328, 504), (275, 464)], oxblood)
    for y in (465, 493):
        x = 299 if y == 465 else 341
        p.oval(x, y, 10, 23, dark)
    p.oval(443, 495, 13, 26, dark)
    p.shape([(278, 411), (332, 402), (332, 410), (278, 416)], PAPER)
    for bottom, top, slope in ((398, 368, 11), (449, 424, 2)):
        for i in range(4):
            x = 280+i*11
            y = top-i*slope
            p.shape([(x, bottom+i), (x, y), (x+8, y-slope*.7), (x+8, bottom+i)], dark)
    p.rect(320, 308, 472, 504, red, 23)
    p.rect(332, 320, 460, 394, dark, 11)
    p.rect(336, 325, 456, 375, glass, 9)
    p.rect(332, 415, 460, 458, glass, 7)
    for y in (330, 418):
        p.shape([(342, y), (389, y), (358, y+26), (342, y+26)], "#578e88")
        p.shape([(402, y), (435, y), (407, y+21), (402, y+21)], "#578e88")
        for x in (356, 418, 434):
            p.oval(x, y+24, 5, 6, dark)
            p.rect(x-8, y+28, x+8, y+40, dark, 3)
        p.line([(396, y-2), (396, y+41)], red, 6)
    p.line([(320, 406), (472, 406)], PAPER, 8)
    p.rect(371, 465, 421, 495, dark, 5)
    for y in range(469, 495, 6):
        p.line([(376, y), (416, y)], "#a58164", 2)
    for x in (349, 443):
        p.oval(x, 478, 10, 10, oxblood)
        p.oval(x, 478, 7, 7, PAPER)
    p.line([(324, 499), (467, 499)], dark, 7)
    p.line([(322, 494), (465, 494)], "#dca259", 3)
    p.line([(338, 314), (446, 314)], "#ffae67", 3)


def _street_life(p):
    ink, sun = p.shadow, "#ffbd67"
    # Cast-iron lamp with a gilded collar and broad glazed lantern.
    p.rect(57, 213, 68, 575, ink)
    p.rect(49, 491, 76, 581, ink, 9)
    for y, w in ((210, 19), (225, 10), (489, 12), (562, 17), (581, 22)):
        p.line([(62-w, y), (62+w, y)], ink, 8)
        p.line([(62, y-4), (62+w, y-4)], sun, 3)
    p.shape([(46, 211), (29, 130), (62, 105), (95, 130), (78, 211)], ink)
    p.shape([(39, 140), (86, 140), (74, 201), (51, 201)], PAPER)
    p.line([(62, 133), (62, 203)], ink, 5)
    p.line([(26, 130), (99, 130)], ink, 7)
    p.oval(62, 101, 6, 8, ink)
    for x, y, h, coat, d in ((218, 475, 58, ink, 1), (237, 466, 52, "#a32a32", 1),
                              (140, 510, 104, "#286363", 1), (179, 501, 114, ink, 1),
                              (505, 533, 86, "#266560", -1), (551, 572, 120, "#ce661e", -1)):
        def at(dx, dy):
            return x+dx*d*h, y-dy*h

        p.oval(x-7, y+2, h*.26, h*.023, "#813e37")
        p.oval(*at(.025, .895), h*.069, h*.091, ink)
        p.line([at(.064, .9), at(.113, .874), at(.042, .872)], ink, h*.03)
        p.line([at(-.13, .031), at(-.04, .214), at(0, .46),
                at(.113, .025)], ink, h*.071)
        for u in (-.13, .113):
            p.line([at(u, .019), at(u+.075, .017)], ink, h*.041)
        p.shape([at(a, b) for a, b in [(-.09, .77), (0, .82), (.095, .79),
                                        (.075, .57), (.125, .35), (-.159, .35)]], coat)
        p.line([at(-.056, .76), at(-.036, .59), at(.087, .53)], ink, h*.048)
        p.line([at(-.064, .81), at(.093, .79)], sun, h*.04)
        if coat != ink:
            p.line([at(-.073, .94), at(.15, .94)], ink, h*.041)
            p.oval(*at(.013, .974), h*.056, h*.044, ink)
    # A basket bicycle leaning against the post in the long shadows.
    for x in (58, 185):
        for r, c in ((38, ink), (34, PAPER), (32, ink)):
            p.line([(x+r*cos(i*pi/32), 607+r*sin(i*pi/32)) for i in range(65)], c, 4)
        p.oval(x, 607, 5, 5, ink)
    p.line([(57, 607), (96, 556), (168, 553), (115, 608), (57, 607)], ink, 5)
    p.line([(116, 608), (91, 539)], ink, 5)
    p.line([(76, 540), (107, 540)], ink, 8)
    p.line([(185, 607), (159, 529), (144, 526)], ink, 6)
    p.oval(115, 606, 11, 11, ink)
    for x, y in ((174, 512), (203, 513), (184, 503), (192, 519), (203, 503)):
        p.line([(189, 532), (x, y)], "#2c645a", 4)
        p.oval(x, y, 6, 6, PAPER)
        p.oval(x, y, 2, 2, sun)
    p.shape([(167, 526), (213, 526), (207, 553), (175, 553)], "#a7492e")
    p.line([(167, 526), (213, 526)], sun, 4)
    for x in range(173, 210, 7):
        p.line([(x, 531), (x+(190-x)*.26, 552)], sun, 2)


def _terrace():
    ink, sun = "#2c2433", "#ffbe60"
    p = Poster(ink, "#157389", "#ffdfa7", 776)
    p.cloud(-89, 76, 384, 61, PAPER)
    p.cloud(336, 41, 357, 92, PAPER)
    p.cloud(300, 144, 234, 29, PAPER)
    p.rect(0, 322, 624, 448, "#436867")
    _clocktower(p)
    p.wash(425, 677, "#f5b866", "#e97e43")
    p.shape([(282, 425), (308, 425), (659, 678), (-36, 678)], "#8a5b51")
    p.shape([(282, 425), (302, 425), (472, 662), (46, 673)], "#f19954")
    p.shape([(301, 425), (624, 515), (624, 633), (131, 673), (425, 533)], "#493446")
    p.shape([(0, 502), (166, 544), (376, 587), (0, 622)], "#a64c39")
    p.shape([(284, 425), (624, 558), (624, 672)], "#b75b43")
    p.line([(279, 428), (0, 638)], PAPER, 4)
    p.line([(284, 425), (624, 672)], "#ff8b50", 4)
    for dy in (0, 32, 71):
        p.shape([(235-dy, 552+dy), (251-dy, 552+dy), (235-dy, 572+dy), (217-dy, 572+dy)], PAPER)
    for side in (-1, 1):
        _terraces(p, side)
    p.shape([(314, 473), (475, 499), (536, 524), (227, 528)], ink)
    _bus(p)
    _street_life(p)
    p.shape([(0, 608), (139, 647), (559, 595), (486, 582), (624, 571),
             (624, 700), (0, 700)], ink)
    p.caption("OLD TERRACE", sun)
    p.line([(289, 805), (312, 790), (335, 805)], sun, 3)
    p.line([(296, 801), (296, 815), (328, 815), (328, 801)], sun, 3)
    p.rect(308, 804, 316, 815, sun)
    p.line([(325, 797), (325, 791)], sun, 3)
    return p.final()


def _frame(name, wood, brass, shadow, board, print_ink):
    # Sweep a mitred moulding from the wall towards the viewer, then turn
    # inward through the stepped brass bead to the cotton mount. Each row
    # gives half width, Y, and the material of the strip that ends there.
    profile = [
        (37.70, 2., wood), (38., 1.70, wood), (38., -1.55, wood),
        (37.96, -1.72, wood), (37.86, -1.87, wood), (37.72, -1.96, wood),
        (37.55, -2., wood), (37.05, -2., wood), (36.96, -1.93, brass),
        (36.73, -1.93, brass), (36.65, -2., brass), (36.32, -2., wood),
        (36.17, -1.95, wood), (36.03, -1.80, wood), (35.90, -1.51, wood),
        (35.78, -1.41, wood), (35.52, -1.35, wood), (35.36, -1.35, shadow),
        (35.25, -1.48, brass), (35.07, -1.48, brass), (34.96, -1.35, brass),
        (34.96, -.62, shadow), (34.84, -.5, shadow),
    ]
    # The 62.4 by 84.2 cm aperture is optically centred (5 mm extra lift).
    rings = [(x, x+12, 50, y, m) for x, y, m in profile]
    # A 2:1 cut leaves the ink clear at 60 degrees off the viewing axis.
    rings.extend([(31.64, 42.54, 50.5, -.5, board), (31.2, 42.1, 50.5, -.28, board)])
    vertices, faces, slots = [], [(3, 2, 1, 0)], [wood]
    for x, h, z, y, paint in rings:
        start = len(vertices)
        vertices.extend([(-x, y, z-h), (x, y, z-h), (x, y, z+h), (-x, y, z+h)])
        if start:
            for i in range(4):
                a, b = start+i, start+(i+1) % 4
                faces.append((a-4, b-4, b, a))
                slots.append(paint)
    faces.append(tuple(range(len(vertices)-4, len(vertices))))
    slots.append(print_ink)
    frame = k.mesh(name, vertices, faces, wood)
    mesh = frame.data
    for paint in (brass, shadow, board, print_ink):
        mesh.materials.append(paint)
    for face, paint in zip(mesh.polygons, slots, strict=True):
        face.material_index = mesh.materials.find(paint.name)
    uv = mesh.uv_layers.new(name="Print")
    for index, pair in zip(mesh.polygons[-1].loop_indices, [(0, 0), (1, 0), (1, 1), (0, 1)]):
        uv.data[index].uv = pair
    return [frame]


def build():
    walnut = k.mat("PrintWalnut", "#693823", .42, grain="wood")
    ebony = k.mat("PrintEbony", "#312629", .48, grain="wood")
    brass = k.mat("PrintBrass", "#dfaa56", .28, .76)
    shadow = k.mat("PrintRebate", "#241e20", .67)
    board = k.mat("PrintMount", "#fff2d9", .8, grain="paper")
    assets = {}
    for name, wood, artwork in (("RiverPrint", ebony, _river), ("AlpinePrint", walnut, _alpine),
                                ("TerracePrint", ebony, _terrace)):
        ink = k.mat("Print" + name.removesuffix("Print"), PAPER, .64, image=artwork())
        assets[name] = _frame(name, wood, brass, shadow, board, ink)
    return assets
