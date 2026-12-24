"""Old Terrace Stores newsagent's rack. All copy and illustrations are original.

The face of each cover is part of the bound volume. Folded papers use just
the upper half of the broadsheet's tile. Coordinates are centimetres, Z up.
"""
from math import cos, pi, radians, sin, tan, tau

from PIL import Image, ImageDraw

import kit as k
from menus import Print, _print_on


class _Cover(Print):
    """Set display type to an exact bounding box, including the descenders."""

    def title(self, rect, text, colour, style="condensed"):
        x, y, right, bottom = rect
        font = k.font(108, style)
        l, t, r, b = font.getbbox(text)
        mask = Image.new("L", (r-l, b-t))
        ImageDraw.Draw(mask).text((-l, -t), text, 255, font=font)
        ink = mask.resize(((right-x)*2, (bottom-y)*2), Image.Resampling.LANCZOS)
        self.image.paste(colour, (2*x, 2*y, 2*right, 2*bottom), ink)


CREAM, GOLD, INK = "#fff2d2", "#ffbf53", "#152336"


def _fascia():
    green = "#124238"
    p = _Cover(green, (488, 72))
    p.title((65, 21, 425, 57), "Papers & Magazines", "#633f24", "serif_bold")
    p.title((64, 19, 424, 55), "Papers & Magazines", CREAM, "serif_bold")
    for y in (5, 67):
        p.line([(21, y), (467, y)], GOLD, 1)
    for x in (33, 455):
        for i in range(9):
            a = pi*(i+1)/10
            p.line([(x+r*cos(a), 37-r*sin(a)) for r in (16, 22 if i % 2 else 25)], GOLD, 2)
        p.oval(x, 37, 13, 13, GOLD)
        p.shape([(x-21, 37), (x+21, 37), (x+21, 55), (x-21, 55)], green)
        for i in range(4):
            dx = 23-5*i
            p.line([(x-dx, 37+5*i), (x+dx, 37+5*i)], CREAM, 2)
    return p.final()


def _post():
    """A local weekly with a riverside woodcut, brief and two-column story."""
    paper, red = "#efe9d8", "#b82e30"
    p = _Cover(paper, (268, 346))
    p.shape([(7, 6), (261, 6), (261, 51), (7, 51)], red)
    p.title((13, 11, 253, 44), "Terrace Post", "#fffaf2", "serif_bold")
    p.title((9, 55, 258, 62), "THURSDAY     •     OLD TERRACE & DISTRICT     •     No. 814", INK)
    p.line([(7, 66), (260, 66)], INK, 2)
    p.title((9, 71, 258, 102), "OTTERS BACK", INK)
    p.title((9, 106, 258, 136), "ON THE BECK", INK)
    p.title((9, 142, 259, 152), "First sighting of cubs in twenty years", red, "serif_bold")
    # Evening light and the cut bank, drawn inside the newsprint margins.
    p.shape([(8, 158), (259, 158), (259, 266), (8, 266)], "#f5ba76")
    p.oval(193, 194, 29, 29, "#fff8c6")
    for start, step, shade in ((192, 8, "#ab7763"), (202, 11, "#395463")):
        points = [(8+x, start-5*sin(x*.07)-7*sin(x*.013+2)) for x in range(0, 252, step)]
        p.shape(points+[(259, start), (259, 212), (8, 212)], shade)
    reed, water = "#174451", "#55a9a2"
    p.shape([(8, 207), (259, 207), (259, 266), (8, 266)], water)
    for j in range(13):
        x = 192+6*sin(j*2)
        p.line([(x-15+j, 208+4*j), (x+26-j, 208+4*j)], GOLD if j % 2 else CREAM, 2)
    for i in range(21):
        x, h = 13+11*i, 6+3*sin(i)
        p.line([(x, 232+h), (x+7, 232+h)], reed, 1)
    for x, y, size in ((79, 219, 1), (157, 239, .65)):
        def oval(a, b, w, h, colour):
            p.oval(x+a*size, y+b*size, w*size, h*size, colour)

        oval(0, 15, 52, 5, reed)
        oval(-18, 11, 27, 6, "#452f2a")
        oval(-14, -15, 6, 6, "#5b392c")
        oval(13, -14, 6, 6, "#5b392c")
        oval(0, -2, 21, 20, "#8a5535")
        oval(2, 6, 17, 11, "#e6b774")
        for s in (-1, 1):
            oval(s*9+3, -6, 3, 3, INK)
            oval(s*9+4, -7, 1, 1, CREAM)
            oval(s*5+4, 4, 7, 5, CREAM)
            for j in range(3):
                p.line([(x+(4+s*10)*size, y+(4+j)*size),
                        (x+(4+s*26)*size, y+(j*4-2)*size)], INK, .7)
        oval(4, 1, 4, 3, INK)
        p.line([(x-32*size, y+16*size), (x+24*size, y+16*size)], CREAM, 1.5)
    for s in (-1, 1):
        for i in range(11):
            x, y = 133+s*(122-i*2), 183+42*abs(sin(i*4)) + i*3
            p.line([(x, 266), (x-s*4, y)], reed, 1.5)
            p.oval(x-s*4, y, 1.5, 6, reed)
    p.title((9, 270, 252, 277), "A family of otters at dusk near the old mill footbridge", INK, "serif")
    for x, story in [(9, ("Walkers along the beck", "have spotted two cubs",
                          "playing in the reeds", "beside the old mill.")),
                     (139, ("Volunteers who cleared", "the banks last spring",
                            "say they are delighted", "to see the family."))]:
        for i, text in enumerate(story):
            p.pen.text((2*x, 566+20*i), text, font=k.font(18, "serif"), fill=INK)
    p.line([(8, 325), (260, 325)], INK, 1)
    p.title((9, 329, 257, 339), "INSIDE    •    Sport, gardens and the weekend diary", red)
    return p.final()


def _football():
    p = _Cover("#1657a9", (144, 205))
    for i in range(6):
        p.shape([(i*27, 0), (i*27+12, 0), (i*27-36, 205), (i*27-48, 205)], "#12488e")
    p.title((9, 7, 135, 14), "THE LOCAL FOOTBALL WEEKLY", CREAM)
    p.title((7, 20, 136, 51), "Full Time", "#fffffa")
    p.oval(82, 111, 54, 54, INK)
    p.oval(76, 107, 54, 54, "#b1d2e3")
    p.oval(70, 101, 47, 47, "#fff9ec")
    # A pentagonal patch and five foreshortened neighbours on the ball.
    def point(i, r, d=0):
        a = (i+.35)*tau/5+d
        return 73+r*cos(a), 104+r*sin(a)

    p.shape([point(i, 17) for i in range(5)], INK)
    for i in range(5):
        p.line([point(i, 17), point(i, 35)], INK)
        p.shape([point(i, r, d) for r, d in [(34, 0), (43, -.32), (51, -.2),
                                               (52, .19), (42, .31)]], INK)
        p.line([point(i, 43, .3), point(i+1, 43, -.32)], INK)
    p.shape([(0, 151), (144, 145), (144, 179), (0, 180)], "#d42835")
    p.title((9, 155, 132, 174), "Cup fever", CREAM)
    p.title((10, 184, 134, 195), "DERBY DAY SPECIAL", CREAM)
    return p.final()


def _crosswords():
    p = _Cover("#c73555", (144, 205))
    for i in range(18):
        a = tau*i/18
        p.shape([(72, 116)]+[(72+220*cos(v), 116+220*sin(v)) for v in (a, a+.16)], "#e44256")
    p.title((10, 8, 134, 15), "TEA BREAK PUZZLES", CREAM)
    p.title((8, 22, 135, 50), "Inklings", "#fff9e6", "serif_bold")
    p.shape([(10, 60), (134, 60), (134, 156), (10, 156)], INK)
    for j, row in enumerate(("..X...X..", ".X..X..X.", "...XXX...", "X.X...X.X",
                             "...XXX...", ".X..X..X.", "..X...X..")):
        for i, tile in enumerate(row):
            if tile == ".":
                x, y = 12+13.5*i, 62+13.5*j
                p.shape([(x, y), (x+12, y), (x+12, y+12), (x, y+12)], CREAM)
    # Graphite pencil with sharpened point, ferrule and eraser.
    p.line([(66, 127), (122, 71)], GOLD, 13)
    p.line([(62, 124), (119, 67)], "#fff2ab", 3)
    p.line([(116, 77), (122, 71)], "#b3bfc1", 13)
    p.line([(122, 71), (128, 65)], "#e58776", 13)
    p.shape([(61, 122), (71, 132), (55, 138)], "#de935d")
    p.shape([(55, 138), (58, 131), (62, 135)], INK)
    p.title((9, 163, 135, 182), "Crosswords", GOLD)
    p.title((11, 189, 133, 197), "PLUS WORD SEARCHES", CREAM)
    return p.final()


def _bracken():
    """A fox amongst layered fern fronds."""
    spruce, chestnut, rust = "#133f34", "#8f381f", "#e45b27"
    p = _Cover(spruce, (184, 258))
    p.oval(92, 136, 82, 82, "#94ba83")
    for i in range(12):
        x = 3+i*16
        p.line([(x, 189), (x+5*sin(i), 90+16*cos(i*7))], "#5c8c5d", 3)
    p.shape([(31, 258), (33, 196), (84, 145), (158, 183), (181, 258)], chestnut)
    p.shape([(40, 153), (25, 67), (76, 108), (118, 102), (161, 61),
             (148, 150), (90, 204)], rust)
    for s in (-1, 1):
        p.shape([(92+s*x, y) for x, y in ((45, 119), (60, 78), (29, 109))], INK)
        p.shape([(92+s*x, y) for x, y in ((0, 206), (65, 159), (57, 158),
                 (71, 146), (58, 146), (59, 132), (22, 153), (3, 180))], CREAM)
        p.shape([(92+s*x, y) for x, y in ((11, 152), (45, 132), (36, 147), (21, 155))], INK)
        p.oval(92+s*26, 146, 5, 5, GOLD)
        p.oval(92+s*26, 146, 2, 4, INK)
        for i in range(3):
            p.line([(92+s*15, 176+i*3), (92+s*39, 171+i*6)], chestnut, 1)
        for j in range(9):
            x, y = 92+s*(88-.79*j*j), 113+j*15
            p.shape([(x, y+14), (x-s*24, y-10), (x-s*2, y-3), (x+s*21, y-16),
                     (x+s*7, y+14)], "#227355" if j % 2 else spruce)
    p.shape([(82, 178), (101, 178), (92, 188)], INK)
    p.title((12, 8, 171, 16), "THE COUNTRYSIDE JOURNAL", GOLD)
    p.title((8, 23, 175, 53), "Bracken", CREAM, "serif_bold")
    p.title((14, 215, 169, 237), "Town foxes", CREAM, "serif_bold")
    p.title((26, 242, 157, 250), "A NIGHT IN THE GARDEN", GOLD)
    return p.final()


def _loop():
    p = _Cover("#7de4ca", (184, 258))
    p.oval(145, 118, 56, 56, "#ffe471")
    for i, ink in enumerate(("#418d97", "#126278", "#163d4a")):
        p.shape([(x, 137+i*28+18*sin(x*.028+i)) for x in range(0, 188, 4)]
                + [(184, 258), (0, 258)], ink)
    p.title((8, 8, 175, 47), "Big Loop", INK)
    p.title((10, 53, 173, 62), "MOUNTAIN BIKING QUARTERLY", INK)
    rear, front = (44, 162), (141, 134)
    for x, y in (rear, front):
        for i in range(16):
            a = tau*i/16
            p.line([(x, y), (x+36*cos(a), y+36*sin(a))], "#c0e4cc", .8)
        circle = [(x+35*cos(tau*i/48), y+35*sin(tau*i/48)) for i in range(49)]
        p.line(circle, INK, 7)
        p.line(circle, "#ebd49d", 1.2)
    seat, crank, head = (62, 113), (87, 153), (110, 88)
    frame = [rear, seat, head, (115, 98), crank, rear]
    p.line([front, (115, 98), (105, 76), (119, 69)], INK, 6)
    p.line([seat, (55, 101), (67, 98), (46, 103)], INK, 5)
    for colour, width in ((INK, 7), ("#ff663d", 4)):
        p.line(frame, colour, width)
        p.line([seat, crank], colour, width)
    p.oval(*crank, 9, 9, INK)
    p.line([crank, (95, 166), (102, 165)], CREAM, 2.5)
    p.title((10, 211, 174, 235), "Into the hills", CREAM)
    p.title((12, 242, 172, 251), "RIDGE TRAILS FOR BEGINNERS", GOLD)
    return p.final()


def _ledge():
    p = _Cover("#65245d", (184, 258))
    p.shape([(0, 95), (184, 23), (184, 145), (0, 217)], "#e24060")
    for i in range(7):
        p.line([(0, 103+9*i), (184, 31+9*i)], "#ff8162", 2)
    p.title((11, 12, 175, 53), "LEDGE", "#b7ffcf")
    p.title((12, 59, 121, 67), "PARK • STREET • SKATE", CREAM)
    # The deck, two trucks and four wheels in the board's own frame.
    def pt(x, y):
        return 96+.8*x+.6*y, 139-.6*x+.8*y

    for r, ink in ((31, INK), (28, GOLD), (25, "#ff7641")):
        p.line([pt(-55, 0), pt(55, 0)], ink, r*2)
        for x in (-55, 55):
            p.oval(*pt(x, 0), r, r, ink)
    p.shape([pt(x, y) for x, y in ((-7, -27), (18, -27), (2, -4), (22, -4),
                                    (-16, 28), (-3, 5), (-19, 5))], INK)
    for x in (-51, 51):
        p.line([pt(x, -25), pt(x, 25)], INK, 9)
        p.line([pt(x, -25), pt(x, 25)], "#a9d4cf", 4)
        for s in (-1, 1):
            p.oval(*pt(x, s*22), 9, 9, INK)
            p.oval(*pt(x, s*22), 6, 6, CREAM)
            p.oval(*pt(x, s*22), 2, 2, INK)
    p.title((9, 217, 175, 239), "SKATE AFTER SIX", CREAM)
    p.title((10, 245, 174, 252), "THE LOCAL CREW AT SUNSET", "#b7ffcf")
    return p.final()


def _high_path():
    p = _Cover("#1a577e", (184, 258))
    p.oval(55, 113, 43, 43, "#ff9866")
    p.shape([(0, 112), (63, 146), (129, 67), (184, 140), (184, 258), (0, 258)], "#89c6cc")
    p.shape([(81, 125), (129, 67), (184, 140), (151, 114), (154, 133),
             (126, 89), (129, 116), (111, 101)], "#fff5e8")
    p.shape([(0, 175), (72, 111), (143, 177), (184, 144), (184, 258), (0, 258)], "#447085")
    p.shape([(23, 155), (72, 111), (119, 156), (91, 136), (99, 151),
             (70, 125), (54, 151), (56, 136)], CREAM)
    p.shape([(0, 147), (73, 183), (184, 157), (184, 258), (0, 258)], INK)
    for i in range(18):
        x = i*11
        y = 147+31*sin(x*pi/177)
        p.shape([(x-8, y+9), (x, y-22+10*sin(i*3.7)), (x+8, y+9)], INK)
    p.shape([(91, 183), (118, 191), (91, 197), (112, 208), (73, 208),
             (83, 198), (112, 191)], "#6db9c1")
    p.title((8, 13, 175, 45), "High Path", CREAM, "serif_bold")
    p.title((17, 53, 167, 61), "A WALKER’S COMPANION", GOLD)
    p.title((11, 218, 173, 237), "Alpine light", CREAM, "serif")
    p.title((25, 244, 159, 251), "CROSSING THE PASS", GOLD)
    return p.final()


def _map():
    p = _Cover(CREAM, (172, 113))
    for j in range(12):
        p.line([(i, 11*j+6*sin(j*.65+i*.1)) for i in range(2, 173, 2)], "#e5be87", 1)
    p.line([(128, -4), (141, 33), (122, 58), (137, 83), (111, 116)], "#6abcbd", 13)
    p.line([(56, -4), (68, 26), (153, 52), (110, 98), (96, 86), (71, 116)], "#c64c35", 3)
    p.shape([(0, 11), (113, 11), (113, 85), (0, 85)], "#195648")
    p.title((10, 21, 100, 29), "WALKING MAP", GOLD)
    p.title((10, 35, 64, 50), "Old", CREAM, "serif_bold")
    p.title((9, 55, 103, 74), "Terrace", CREAM, "serif_bold")
    return p.final()


ANGLE = radians(10)
ROOT = (0., -8., 8.+2.8*sin(ANGLE))
# The topmost edge is 0.32 cm in from the crown's bevel.
TOP = (154.-ROOT[2]-(8.5-.32)*sin(ANGLE))/cos(ANGLE)


def _copy(title, centre, width, height, thickness, p, fold=None):
    """Eight bands around a rounded spine with a stepped fore edge.

    The normal binding is at the left. A newsprint half-fold places the
    crease along the bottom (front page) or the top (reverse).
    """
    a, b = (height/2, width/2) if fold else (width/2, height/2)
    verts, faces, colours = [], [(0, 1, 2, 3)], [2]
    for i in range(9):
        angle = (i-4)*pi/8
        y = sin(angle)*thickness/2
        left = -a+(1-cos(angle))*thickness/2
        right = a-(0, .08, .045, .06, .09, .045, .06, .08, 0)[i]
        for x, z in ((left, -b), (right, -b), (right, b), (left, b)):
            if fold == "front":
                x, z = -z, x
            elif fold == "reverse":
                x, z = z, -x
            verts.append((x, y, z))
        if i:
            for j in range(4):
                u, v = (i-1)*4+j, (i-1)*4+(j+1) % 4
                faces.append((v, u, u+4, v+4))
                colours.append(int(i in (1, 4, 7) and j != 3))
    faces.append((35, 34, 33, 32))
    colours.append(0)
    ob = k.mesh("Copy "+title, verts, faces, p["paper"])
    ob.location = centre
    me = ob.data
    me.materials.append(p["edge"])
    me.materials.append(p[title])
    for j, (face, slot) in enumerate(zip(me.polygons, colours, strict=True)):
        face.material_index = slot
        face.use_smooth = 0 < j <= 32 and j % 4 == 0
    uv = me.uv_layers.new(name="Print").data
    bottom, top = {"front": (.5, 1.), "reverse": (0., .5)}.get(fold, (0., 1.))
    for i, (x, y) in enumerate(((0, bottom), (1, bottom), (1, top), (0, top))):
        uv[(i+int(fold == "reverse")-int(fold == "front")) % 4].uv = x, y
    return ob


def _wedge(name, x, width, points, colour):
    """Triangular end grain for the braces and the pitch of the seat."""
    verts = [(x+side*width/2, y, z) for side in (-1, 1) for y, z in points]
    faces = [(2, 1, 0), (3, 4, 5), (0, 1, 4, 3), (1, 2, 5, 4), (2, 0, 3, 5)]
    return k.mesh(name, verts, faces, colour)


def _rack(p):
    parts = []

    def board(name, centre, size, colour, edge=.12, seg=1):
        ob = k.box(name, centre, size, p[colour], edge, seg, profile=.5)
        parts.append(ob)
        return ob

    # The plinth is horizontal. Everything above it, including the hard
    # supports which compensate for the rake, is made in shelf coordinates.
    board("Foot", (0, 0, 1.6), (96, 37, 3.2), "shadow", .35, 2)
    board("Skirting", (0, 0, 4.7), (99, 40, 3), "green", .27, 2)
    board("Plinth line", (0, 0, 6.45), (99.4, 41, .5), "gold", .08)
    board("Seat", (0, 0, 7.35), (100, 42, 1.3), "oak", .21, 2)
    base_count = len(parts)
    parts.append(_wedge("Raked sill", 0, 98, [(-8.5, -11.3*tan(ANGLE)), (2.8, 0), (-8.5, 0)], p["green"]))
    for i in range(10):
        board("Back stave", (9.1*(i-4.5), 1.4, (TOP-2)/2), (9.1, 2.8, TOP-2),
              "green" if i % 2 else "shadow", .18)
    for side in (-1, 1):
        parts.append(_wedge("Rear brace", side*43, 4, [(2.8, 0), (22.95, 20.15*tan(ANGLE)),
                                                       (2.8, 116)], p["green"]))
        x = side*47.25
        board("Stile", (x, -2.85, (TOP-2)/2), (3.5, 11.3, TOP-2), "oak", .24, 2)
        board("Inlaid reed", (x, -8.72, 72), (1.7, .44, 142), "green", .17, 2)
        for z in (4, 33, 70, 121, 140):
            boss = k.cylinder("Brass stud", (x, -9.07, z), .68, .26, p["gold"], 12, .055)
            boss.rotation_euler.x = pi/2
            parts.append(boss)
    board("Crown", (0, -2.85, TOP-1), (99, 11.3, 2), "oak", .32, 2)
    board("Apron", (0, -4.25, 3), (91, 8.5, 6), "green", .22, 2)
    board("Kick strip", (0, -8.77, 2.9), (89, .54, 1), "gold")
    board("Sign surround", (0, -2.6, 133), (91, 5.2, 20), "oak", .35, 2)
    board("Sign inlay", (0, -5.55, 133), (89, .7, 15.5), "gold")
    sign = board("Masthead", (0, -6.3, 133), (87.8, .8, 13.2), "green", .15, 2)
    _print_on(sign, p["Fascia"])

    def shelf(z, dividers, rail):
        board("Shelf", (0, -4.25, z-1.3), (91, 8.5, 2.6), "oak", .15, 2)
        board("Shelf nosing", (0, -8.85, z-1.3), (90.8, .7, 1.1), "gold", .2, 2)
        bar = k.cylinder("Guard", (0, -7.25, z+rail), .45, 91, p["gold"], 12)
        bar.rotation_euler.y = pi/2
        parts.append(bar)
        for x in dividers:
            board("Divider", (x, -3.25, z+2.4), (.64, 6.5, 4.8), "green", .18)
            parts.append(k.cylinder("Socket", (x, -7.25, z+.36), .65, .72, p["gold"], 10, .09))
            span = rail-.45-.72
            parts.append(k.cylinder("Wire upright", (x, -7.25, z+.72+span/2), .36, span, p["gold"], 10))

    def stack(title, x, z, w, h, thickness, count, fold=None):
        # Small differences in alignment between successive copies expose
        # the pages at the sides without tipping them off their shelf.
        for i, offset in enumerate((.24, -.46, .08, .41, -.26, .14)[:count]):
            center = (x+offset, -(i+.5)*thickness, z+h/2)
            parts.append(_copy(title, center, w, h, thickness, p, fold))

    shelf(9.5, (-13.9, 13.9), 3.5)
    stack("Post", -29.5, 9.5, 29.5, 19, 1.15, 5, "front")
    stack("Map", 0, 9.5, 25.5, 16.75, .8, 6)
    stack("Post", 29.5, 9.5, 29.5, 19, 1.15, 4, "reverse")
    shelf(39., (-22.4, 0, 22.4), 7.5)
    for i, (title, count) in enumerate((("Bracken", 5), ("Ledge", 3), ("Loop", 6), ("Path", 4))):
        stack(title, (i-1.5)*22.4, 39., 20.8, 29.2, .84, count)
    shelf(76., (-17.8, 17.8), 9.65)
    stack("Football", -31.35, 76., 25.2, 35.9, .87, 4)
    stack("Post", 0, 76., 33.2, 42.85, .85, 6)
    stack("Crosswords", 31.35, 76., 25.2, 35.9, .92, 5)
    k.transform(parts[base_count:], ROOT, (-ANGLE, 0., 0.))
    return parts


def build():
    paints = {
        "oak": k.mat("NewsOak", "#a86639", .44, grain="wood"),
        "shadow": k.mat("NewsShadow", "#10332c", .59),
        "green": k.mat("NewsGreen", "#15493c", .41),
        "gold": k.mat("NewsBrass", "#e1b060", .32, .77),
        "paper": k.mat("NewsPaper", "#efe6cc", .81),
        "edge": k.mat("NewsEdge", "#bbae95", .74)
    }
    for key, art in (("Fascia", _fascia), ("Post", _post), ("Football", _football),
                     ("Crosswords", _crosswords), ("Bracken", _bracken), ("Ledge", _ledge),
                     ("Loop", _loop), ("Path", _high_path), ("Map", _map)):
        roughness = {"Post": .79, "Map": .65, "Fascia": .33}.get(key, .43)
        paints[key] = k.mat("News"+key, CREAM, roughness, image=art())
    return {"MorningStand": _rack(paints)}
