"""Old Terrace open-front drinks case and independent stock sets, cm, front -Y."""
from math import atan2, cos, pi, radians, sin, tau
from random import Random

import kit as k
from pantry import _FULL, _Pack, _Print, _turned


SHELVES = (35, 77, 119, 161)
PINE = "#13483a"
CREAM = "#fff2d0"
GILT = "#ddaa50"
MINT = "#7fb59b"


def _paint(name, colour, roughness=.4, metal=0., art=None):
    return k.mat("Chill"+name, colour, roughness, metal, image=art)


def _flake(p, x, y, length, ink):
    for i in range(6):
        angle = i*pi/3+pi/2

        def tip(a, b=0):
            return (x+length*(a*cos(angle)-b*sin(angle)),
                    y+length*(a*sin(angle)+b*cos(angle)))

        p.line(ink, .077*length, (x, y), tip(1.))
        for side in (-1, 1):
            p.line(ink, .061*length, tip(.54), tip(.79, side*.24))
            p.line(ink, .046*length, tip(.27), tip(.25, side*.16))
        p.disc(*tip(1.), .045*length, .045*length, ink)


def _header():
    p = _Print(1008, 104, CREAM)
    for y in (5, 99):
        p.line(GILT, 2, (12, y), (996, y))
    for side in (-1, 1):
        x = 504+side*389
        p.disc(x, 52, 42, 42, PINE)
        p.disc(x, 52, 39, 39, GILT)
        p.disc(x, 52, 36, 36, PINE)
        _flake(p, x, 52, 29, CREAM)
        for j in range(-2, 3):
            y = 52+j*9
            for direction in (-1, 1):
                p.line(MINT if j else GILT, 3., (x+direction*48, y),
                       (x+direction*(97-12*abs(j)), y))
        x = 504+side*271
        p.poly(GILT, (x-9, 52), (x, 38), (x+9, 52), (x, 66))
    p.type((506, 53), "Cold drinks", 76, "#e4c78b", "serif_bold", width=494)
    p.type((504, 50), "Cold drinks", 76, PINE, "serif_bold", width=494)
    return _paint("Header", CREAM, .28, .08, p.finish())


def _side_badge():
    p = _Print(160, 160, PINE)
    for size, colour in ((79, GILT), (76, CREAM), (70, PINE), (57, MINT), (54, PINE)):
        p.disc(80, 80, size, size, colour)
    _flake(p, 80, 80, 44, CREAM)
    for i in range(32):
        a = pi*i/16
        p.disc(80+63*cos(a), 80+63*sin(a), 2., 2., GILT)
    return _paint("FrostMedal", PINE, .32, .12, p.finish())


def _readout():
    p = _Print(112, 64, "#101b22")
    p.type((56, 32), "4°C", 46, "#90f4c6", "condensed")
    return _paint("Readout", PINE, .21, .03, p.finish())


def _tab():
    # No fixed price on a decorative display.
    p = _Print(120, 20, CREAM)
    p.type((45, 10), "OLD TERRACE", 10, PINE)
    p.line(GILT, 1., (87, 3), (87, 17))
    _flake(p, 103, 10, 8, PINE)
    return _paint("ShelfCard", CREAM, .57, art=p.finish())


def _panel(name, xyz, size, paint, art, bevel=.2):
    # The artwork sits on the actual enamel surface. No floating decals.
    ob = k.box(name, xyz, size, paint, bevel, 2, profile=.5)
    mesh = ob.data
    face = max(mesh.polygons, key=lambda f: -f.normal.y*f.area)
    mesh.materials.append(art)
    face.material_index = 1
    uv = mesh.uv_layers.new(name="Enamel")
    for j in face.loop_indices:
        v = mesh.vertices[mesh.loops[j].vertex_index].co
        uv.data[j].uv = (.5+v.x/(size[0]-2*bevel), .5+v.z/(size[2]-2*bevel))
    return ob


def _case():
    green = _paint("Green", PINE, .32, .16)
    cream = _paint("Enamel", "#f1dfb9", .36, .12)
    dark = _paint("Gasket", "#142b2b", .68)
    inside = _paint("Liner", "#294344", .53, .17)
    gold = _paint("Gilt", GILT, .31, .74)
    steel = _paint("Steel", "#b6c6c7", .34, .67)
    nickel = _paint("Rack", "#596b6d", .49, .48)
    light = _paint("Diffuser", "#f5fffa", .19)
    badge = _side_badge()
    card = _tab()
    parts = []

    def box(name, xyz, size, material, bevel=.1, segments=1):
        ob = k.box(name, xyz, size, material, bevel, segments, profile=.5)
        parts.append(ob)
        return ob

    def pin(name, xyz, radius, depth, material):
        ob = k.cylinder(name, xyz, radius, depth, material, 10, .045)
        ob.rotation_euler.x = pi/2
        parts.append(ob)

    # Recessed toe kick, louvred compressor compartment and temperature display.
    box("Kick board", (0, 2., 2.), (166., 68., 4.), dark, .48)
    box("Compressor housing", (0, 1., 18.125), (174., 76., 28.25), green, 1.55, 3)
    box("Air intake", (0, -37.41, 18.), (158., 1.14, 22.), cream, .48, 2)
    box("Dark vent", (-12, -38.04, 18.), (126., .26, 17.6), dark)
    for i in range(8):
        blade = box("Intake louvre", (-12, -38.38, 10.58+i*2.11),
                    (125.6, .32, 1.31), nickel, .07)
        blade.rotation_euler.x = radians(22)
    for x in (-45., 21.):
        box("Grille retainer", (x, -38.41, 18.), (1.1, 1.02, 18.6), cream, .14)
    box("Thermostat plate", (65., -38.22, 18.), (19., .56, 17.5), green, .24)
    parts.append(_panel("Temperature", (65., -38.67, 21.), (12.7, .48, 7.25),
                        dark, _readout(), .18))
    pin("Control collar", (62., -38.46, 14.), 2.34, .56, steel)
    pin("Temperature dial", (62., -38.72, 14.), 1.89, .52, dark)
    pin("Pilot lamp", (69., -38.65, 14.), .88, .58, _paint("Pilot", "#7bde93", .19))
    for sign in (-1, 1):
        for z in (9., 27.):
            pin("Slotted screw", (sign*77., -38., z), .65, .36, steel)
            slot = box("Slot", (sign*77., -38.19, z), (.84, .08, .11), dark, 0)
            slot.rotation_euler.y = sign*.63

    # The canopy sits above the 34 cm tall stock envelope on the top shelf.
    box("Canopy", (0, 1., 208.5), (176., 76., 23.), green, 1.9, 3)
    box("Fascia trim", (0, -37.35, 208.5), (166., 1.1, 19.95), gold, .51, 2)
    parts.append(_panel("Shop sign", (0, -38.4, 208.5), (163., 1.2, 17.6),
                        cream, _header(), .52))
    box("Interior back", (0, 34., 114.625), (160., 10., 164.75), inside, .25)
    for sign in (-1, 1):
        box("Insulated end", (83.5*sign, 1.25, 114.625), (7., 75.5, 164.75),
            green, 1., 2)
        box("Side liner", (79.85*sign, -2., 115.), (.6, 62., 163.), inside)
        box("Jamb", (83.5*sign, -37., 114.625), (5.4, 1.4, 164.75), cream, .47, 2)
        box("Seal", (81.1*sign, -37.91, 115.), (1.34, .81, 162.), dark, .25)
        box("Vertical strip", (81.1*sign, -38.4, 115.), (.72, .33, 159.8), light, .14)
        box("Gold piping", (85.*sign, -37.9, 114.625), (.62, .57, 163.), gold, .18)
        # Raised medallion on each side with narrow speed lines.
        for z in (45., 48., 181., 184.):
            box("Coach line", (87.2*sign, 1., z), (.62, 60., .71), gold, .16)
        disc = _turned("Snowflake badge", [(0., 19., gold), (.59, 19., gold),
                                           (1., 18.34, gold)], sides=32, seal=badge)
        disc.rotation_euler.y = sign*pi/2
        disc.location = (87.*sign, 1., 133.)
        parts.append(disc)

    # Air return and shelf standards in the shadow of the back wall.
    for x in (-76., 0., 76.):
        box("Adjustable upright", (x, 28.08, 114.7), (3.29, 2., 164.6), nickel)
        for j in range(19):
            box("Bracket aperture", (x, 27.06, 38.6+8.4*j), (1.14, .12, 2.6), dark, 0)
    for z in (*SHELVES, 198.):
        if z != 198.:
            box("Shelf deck", (0, -3., z-1.375), (160., 60., 2.75), steel, .24, 2)
            box("Shelf rail", (0, -34., z-1.1), (159.6, 2.45, 3.8), cream, .34, 2)
            box("Ticket channel", (0, -35.24, z-1.1), (158., .43, 2.45), green, .14)
            box("Rolled edge", (0, -35.46, z+.25), (158., .51, .54), gold, .16)
            for x in (-57., -19., 19., 57.):
                box("Card clip", (x, -35.63, z-1.12), (12.8, .39, 2.25), steel, .09)
                parts.append(_panel("Stock tab", (x, -35.88, z-1.12), (11.61, .22, 1.95),
                                    cream, card, .049))
        if z != SHELVES[0]:
            canopy = z == 198.
            depth = -1.45 if canopy else -3.19
            box("Lamp hood", (0, -31., z+depth), (157.5, 4., 1.03), nickel, .22)
            box("Lamp strip", (0, -31., z+depth-.66), (154., 2.44, .47), light, .18)
            for x in (-38., 38.):
                for dz in (-7.2, -9.1, -11.):
                    box("Air return", (x, 28.96, z+dz), (63., .18, .8), dark, .07)
    return parts


def _band_details(p, width, height, tint, copy, capacity):
    # Small side copy and a stock code block on the far side of each wrap.
    p.type((77, height*.34), copy, 13, tint, "serif_bold", width=88)
    p.line(tint, 1., (42, height*.5), (112, height*.5))
    p.type((77, height*.67), capacity, 15, tint)
    x = width-79
    code = Random(39)
    for i in range(24):
        p.line(tint, code.choice((.83, 1.32, 2.11)), (x-35+3*i, height*.31),
               (x-35+3*i, height*.58))
    p.type((x, height*.7), "PLEASE RECYCLE", 9, tint)


def _juice_wrap(i):
    name, fruit, dark, light = (
        ("APPLE", "#a8bf43", "#175034", "#f5dc82"),
        ("ORANGE", "#ff8a26", "#b33c15", "#ffde73"),
        ("BERRY", "#c93c64", "#63234a", "#ffa393"),
    )[i]
    p = _Print(432, 168, CREAM)
    _band_details(p, 432, 168, dark, "Fresh press", "1 LITRE")
    p.band(0., 8., dark)
    p.band(160., 8., dark)
    p.band(3., 2., fruit)
    p.band(163., 2., fruit)
    p.disc(216, 84, 89, 114, fruit)
    p.disc(216, 84, 84, 107, dark)
    p.disc(216, 82, 62, 41, CREAM)
    p.type((216, 24), "Pipmoor", 26, CREAM, "serif_bold", width=123)
    p.type((216, 141), name, 23, CREAM, "condensed", width=118)
    for s in (-1, 1):
        p.leaf(216+s*38, 88, s*14, -19, "#337655", "#9bc572")
        p.leaf(216+s*38, 88, s*17, 3, "#679449", CREAM)
    if i == 0:
        for s in (-1, 1):
            p.disc(216+10*s, 86, 20, 25, "#6a9b35")
            p.disc(216+10*s, 84, 18, 23, fruit)
        p.disc(201, 79, 5, 9, "#e9e977")
        p.line("#70452b", 3., (216, 69), (214, 56), (210, 50))
        p.leaf(216, 61, 22, -11, PINE, MINT)
    elif i == 1:
        p.disc(216, 83, 32, 32, fruit)
        p.disc(216, 83, 28, 28, "#fff0a8")
        for j in range(9):
            a = tau*j/9
            p.poly(fruit, (216+4*cos(a), 83+4*sin(a)),
                   *((216+26*cos(a+b), 83+26*sin(a+b)) for b in (-.3, 0, .3)))
            p.line(light, 1.8, (216+13*cos(a), 83+13*sin(a)), (216+22*cos(a), 83+22*sin(a)))
        p.leaf(234, 59, 15, -6, PINE, MINT)
    else:
        for x, y in ((201, 69), (224, 87), (201, 100)):
            p.disc(x, y, 12, 12, "#453063")
            p.disc(x-3, y-4, 6, 5, "#8276a0")
        for j, n in enumerate((3, 4, 3, 2, 1)):
            for m in range(n):
                x, y = 226+(m-(n-1)/2)*9, 67+j*8
                p.disc(x, y, 6, 6, dark)
                p.disc(x, y-1, 5, 5, fruit)
                p.disc(x-1, y-2, 2, 2, light)
        p.leaf(226, 64, -21, -14, PINE, MINT)
        p.leaf(226, 64, 15, -10, PINE, MINT)
    return _paint("Press"+str(i), dark, .49, art=p.finish())


def _juice_factory():
    labels = [_juice_wrap(i) for i in range(3)]
    glass = [_paint("Juice"+str(i), hue, .21) for i, hue in enumerate(
             ("#bb8d32", "#ec8d24", "#7e213f"))]
    lids = [_paint("Lid"+str(i), hue, .31, .18) for i, hue in enumerate(
             ("#346243", "#c5491c", "#712a63"))]
    gilt = _paint("CapFoil", "#e6b55f", .29, .7)
    p = _Print(72, 72, PINE)
    p.disc(36, 36, 33, 33, GILT)
    p.disc(36, 36, 30, 30, PINE)
    p.type((36, 38), "P", 36, CREAM, "serif_bold")
    p.leaf(36, 21, 15, -7, MINT, CREAM)
    seal = _paint("PressStamp", PINE, .36, .2, p.finish())

    def make(i):
        body, lid = glass[i], lids[i]
        return [_turned("Press bottle", [
            (0., 4.02, body), (.24, 4.46, body), (.78, 4.65, body),
            (2.85, 4.65, body), (14.24, 4.65, body, labels[i], 16),
            (16.61, 4.65, body), (17.6, 4.46, body), (18.95, 3.47, body),
            (20.8, 2.26, body), (21.75, 2., body), (23.7, 2., body),
            (23.9, 2.41, gilt), (24.21, 2.41, gilt), (24.35, 2.32, lid),
            (25.41, 2.32, lid), (25.61, 2.18, gilt),
        ], sides=16, seal=seal)]
    return make


def _water_wrap(i):
    name, deep, sky, lake = (
        ("STILL", "#1a4063", "#91d3db", "#4690bf"),
        ("SPARKLING", "#115049", "#90d4b7", "#209c91"),
    )[i]
    paper = "#f0efe0"
    p = _Print(448, 128, paper)
    _band_details(p, 448, 128, deep, "Mineral water", "2 LITRES")
    p.band(0, 4, sky)
    p.band(5, 2, deep)
    p.band(122, 6, deep)
    p.disc(224, 64, 94, 99, deep)
    p.disc(224, 67, 89, 96, lake)
    p.disc(224, 64, 85, 96, deep)
    p.type((224, 21), "Merefell", 29, paper, "serif_bold", width=131)
    p.type((224, 106), name, 17, paper, width=113)
    # A woodcut of a fell reflected in a tarn.
    p.disc(224, 66, 67, 24, sky)
    p.disc(254, 57, 10, 10, "#f9ce74")
    p.poly(lake, (158, 69), (190, 48), (228, 68), (242, 55), (288, 69))
    p.poly(deep, (165, 72), (201, 54), (221, 39), (244, 64), (259, 54), (288, 72))
    p.poly(paper, (199, 59), (221, 39), (238, 60), (224, 52),
           (222, 58), (215, 52))
    for j, (y, w) in enumerate(((72, 57), (77, 43), (81, 24), (85, 16))):
        x = 224+3*(-1)**j
        p.line(paper if j % 2 else lake, 2, (x-w, y), (x+w, y))
    if i:
        for x, y, r in ((160, 88, 4), (167, 96, 2), (155, 98, 3),
                        (283, 43, 3), (288, 34, 5), (278, 32, 2)):
            p.disc(x, y, r, r, sky)
            p.disc(x+.3, y+.4, r*.6, r*.6, deep)
    return _paint("WaterLabel"+str(i), paper, .38, art=p.finish())


def _water_factory():
    labels = [_water_wrap(i) for i in range(2)]
    lids = [_paint("WaterCap"+str(i), c, .34) for i, c in enumerate(("#2269a9", "#117c63"))]
    water = [_paint("Water"+str(i), c, .2) for i, c in enumerate(("#86bdcf", "#6dbda9"))]
    ribs = [_paint("WaterRib"+str(i), c, .24) for i, c in enumerate(("#4e8aa5", "#388c80"))]
    bands = []
    for i, tone in enumerate(("#91c6d8", "#78c6b6")):
        # Modest highlights and fine beads of condensation. The mobile case
        # uses the same opaque surfaces and never sorts nested glass shells.
        p = _Print(232, 68, tone)
        for j in range(16):
            x = 14.5*j
            c = ("#b7dae6", "#a5ddd1")[i]
            p.line(c, 1.4, (x+4, 0), (x+3, 68))
        rng = Random(180+i)
        for _ in range(115):
            x, y = rng.randrange(232), rng.randrange(67)
            r = rng.uniform(.3, 1.48)
            p.disc(x, y, r, 1.17*r, ("#6295b3", "#55a595")[i])
            p.disc(x-.2*r, y-.43*r, .55*r, .58*r, "#d3f1ee")
        bands.append(_paint("Drops"+str(i)+"Skin", tone, .22, art=p.finish()))

    def make(i):
        body, groove, lid = water[i], ribs[i], lids[i]
        return [_turned("Water bottle", [
            (0., 4.13, groove), (.5, 4.95, groove), (1.19, 5.18, body),
            (2.1, 5.18, body), (2.52, 4.94, groove), (2.91, 5.14, body),
            (10.8, 5.14, body, bands[i], 16), (11.24, 4.98, groove),
            (20.44, 4.98, body, labels[i], 16), (20.82, 5.12, groove),
            (23.62, 5.12, body), (24.93, 4.78, body), (27.79, 2.51, body),
            (28.61, 1.71, body), (29.47, 1.71, body), (29.59, 1.91, groove),
            (29.93, 1.91, lid), (31.5, 1.91, lid), (31.74, 1.67, lid),
        ], sides=16)]
    return make


MILK = (
    ("WHOLE", "#185186", "#7dbad8"),
    ("SEMI-SKIMMED", "#177751", "#91cf85"),
    ("STRAWBERRY", "#b93954", "#f7999a"),
)


def _dairy_face(i):
    word, deep, pale = MILK[i]
    p = _Print(144, 288, "#fff6df")
    p.band(0, 7, deep)
    p.band(12, 2, pale)
    p.type((72, 37), "Larkfield", 26, deep, "serif_bold", width=125)
    p.type((72, 57), "D A I R Y", 13, deep)
    for s in (-1, 1):
        p.line(deep, 1.5, (72+39*s, 57), (72+56*s, 57))
    p.disc(72, 139, 61, 61, pale)
    p.disc(98, 111, 17, 17, "#ffd47b")
    p.disc(103, 114, 28, 5, CREAM)
    p.disc(89, 111, 10, 7, CREAM)
    p.poly("#aecc66", (0, 132), (35, 123), (123, 145), (144, 130), (144, 220), (0, 220))
    p.poly("#619153", (0, 161), (72, 147), (121, 139), (144, 143), (144, 219), (0, 219))
    # A piebald dairy cow standing over two rolling fields.
    ink, white = "#26372e", "#fff9e8"
    for x in (41, 52, 85, 96):
        p.line(ink, 6., (x, 156), (x, 180))
        p.line(white, 5., (x, 160), (x, 176))
    p.line(ink, 2., (40, 139), (32, 147), (28, 163))
    p.disc(28, 165, 2.5, 5, ink)
    p.disc(68, 148, 35, 20, white)
    p.disc(50, 140, 12, 10, ink)
    p.disc(61, 146, 7, 8, ink)
    p.disc(79, 158, 10, 9, ink)
    p.disc(94, 134, 10, 12, ink)
    p.disc(77, 123, 9, 4, ink)
    p.disc(114, 122, 9, 4, ink)
    p.disc(96, 132, 13, 18, white)
    p.disc(89, 125, 7, 9, ink)
    for x in (90, 102):
        p.disc(x, 130, 2.6, 2.6, white)
        p.disc(x, 130, 1.5, 1.5, ink)
    p.disc(96, 144, 11, 7, "#edaf91")
    for x in (91, 101):
        p.disc(x, 144, 1.4, 1.4, ink)
    p.disc(72, 266, 128, 77, deep)
    p.type((72, 216), word, 22, CREAM, "condensed", width=126)
    p.type((72, 244), "MILK", 24, CREAM, "serif_bold")
    p.line(pale, 1.3, (18, 262), (126, 262))
    p.type((72, 274), "1.5 LITRES", 11, CREAM)
    return _paint("Dairy"+str(i), deep, .52, art=p.finish())


def _dairy_factory():
    faces = [_dairy_face(i) for i in range(3)]
    roofs = [_paint("Roof"+str(i), row[1], .48) for i, row in enumerate(MILK)]
    caps = [_paint("DairyCap"+str(i), row[2], .32) for i, row in enumerate(MILK)]
    fold = _paint("Fold", "#fff7dc", .59)
    p = _Print(88, 160, CREAM)
    p.type((44, 21), "Larkfield", 14, PINE, "serif_bold")
    p.line(MINT, 1.5, (7, 38), (81, 38))
    _flake(p, 44, 63, 18, PINE)
    p.type((44, 94), "KEEP CHILLED", 10, PINE)
    p.type((44, 112), "Please recycle", 9, PINE)
    p.line(MINT, 1.5, (7, 122), (81, 122))
    for j in range(23):
        x = 11+3*j
        p.line(PINE, .83+.49*(j % 3), (x, 129), (x, 151))
    side = _paint("DairySide", CREAM, .52, art=p.finish())

    def make(i):
        roof, cap = roofs[i], caps[i]
        pack = _Pack()
        # Fold the shoulder panels into an indented gable and close the fin.
        def ring(a, z):
            b = a-.15
            return [(x, y, z) for x, y in ((-b, -a), (b, -a), (a, -b), (a, b),
                                           (b, a), (-b, a), (-a, b), (-a, -b))]

        foot, heel, shoulder = ring(4.16, 0.), ring(4.36, .24), ring(4.36, 20.)
        pack.face(foot[::-1], roof)
        for j in range(8):
            b = (j+1) % 8
            pack.face((foot[j], foot[b], heel[b], heel[j]), roof)
            label = faces[i] if j in (0, 4) else side
            pack.face((heel[j], heel[b], shoulder[b], shoulder[j]), fold if j % 2 else label, _FULL)
        ridge = [(x, y, 24.42) for x, y in ((-4.21, -.17), (4.21, -.17),
                                            (4.21, .17), (-4.21, .17))]
        for j, a in ((0, 0), (4, 2)):
            near, far = ridge[a+1], ridge[(a+2) % 4]
            pack.face((shoulder[j], shoulder[j+1], near, ridge[a]), roof)
            left, low, high, right = (shoulder[(j+q) % 8] for q in range(1, 5))
            crease = (near[0]*.64, 0., 22.28)
            pack.face((left, low, near), roof)
            pack.face((low, high, crease), fold)
            pack.face((low, crease, near), cap)
            pack.face((near, crease, far), fold)
            pack.face((crease, high, far), cap)
            pack.face((high, right, far), roof)
        fin = [(x, y, 25.91) for x, y, _ in ridge]
        for j in range(4):
            b = (j+1) % 4
            pack.face((ridge[j], ridge[b], fin[b], fin[j]), cap)
        pack.face(fin, fold)
        # Seat the tamper ring on the sloping face using its true inclination.
        spout = _turned("Milk closure", [
            (-.035, 1.63, fold), (.15, 1.63, fold), (.29, 1.43, cap),
            (.49, 1.44, cap), (.57, 1.39, roof), (.64, 1.47, cap),
            (1.31, 1.47, cap), (1.45, 1.33, cap), (1.45, .97, cap),
            (1.34, .91, cap),
        ], sides=16)
        k.transform([spout], (-.75, -2.265, 22.21), (atan2(4.42, 4.19), 0., 0.))
        return [pack.finish("Milk carton"), spout]
    return make


def _stock(factory, order, pitch_x, pitch_y, seed):
    """Fill a four-deep shelf with small, repeatable stocking offsets."""
    rng = Random(seed)
    parts = []
    make = factory()
    for j in range(4):
        for i, flavour in enumerate(order):
            x = (i-(len(order)-1)*.5)*pitch_x+rng.uniform(-.09, .09)
            y = (j-1.5)*pitch_y+rng.uniform(-.18, .18)
            yaw = radians(rng.uniform(-4.1, 4.1))
            parts.extend(k.transform(make(flavour), (x, y, 0.), (0., 0., yaw)))
    for axis in (0, 1):
        coords = [ob.location[axis]+(ob.rotation_euler.to_matrix() @ v.co)[axis]
                  for ob in parts for v in ob.data.vertices]
        centre = .5*(min(coords)+max(coords))
        for ob in parts:
            ob.location[axis] -= centre
    return parts


def build():
    return {
        "ColdCabinet": _case(),
        "OrchardJuices": _stock(_juice_factory, (0, 0, 1, 1, 1, 2, 2), 10.24, 10.51, 205),
        "DairyDrinks": _stock(_dairy_factory, (0, 0, 0, 1, 1, 2, 2), 10.22, 10.33, 492),
        "MineralWater": _stock(_water_factory, (0, 0, 0, 1, 1, 1), 11.88, 11.22, 714),
    }
