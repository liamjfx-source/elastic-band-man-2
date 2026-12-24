"""Rookfold coffee service for a high street bakery, in centimetres.

All details including the manometer, hopper, sleeves and latte art are authored
here. The printed faces replace faces on the enamel, paper or glass so there
are no floating decals. These are static, unpowered counter props.
"""
from math import cos, pi, sin, sqrt, tau
from random import Random

from PIL import Image, ImageDraw

import kit as k

CREAM = '#f9efd4'
INK = '#1c2a32'
GOLD = '#dcad5f'
GREEN = '#12524c'
MINT = '#94c8b5'
ORANGE = '#dc673d'


def _bird(d, x, y, scale=1., fill=INK):
    def pts(*xy):
        return [(x+a*scale, y+b*scale) for a, b in xy]
    d.polygon(pts((-40, 28), (-21, -4), (-3, -10), (9, -25), (22, -25), (30, -14),
                  (45, -8), (24, -8), (19, 9), (9, 19), (-4, 19)), fill)
    d.polygon(pts((-21, 23), (4, 0), (12, 3), (4, 10)), '#526564')
    d.ellipse(pts((16, -18), (20, -14)), GOLD)
    d.line(pts((-2, 18), (-1, 28), (7, 28), (8, 17)), fill, max(1, int(scale*2)))
    d.line(pts((-40, 29), (41, 29)), fill, max(1, int(scale*2)))


def _badge():
    img = Image.new("RGB", (416, 96), GREEN)
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((3, 3, 412, 92), radius=13, outline=GOLD, width=3)
    d.ellipse((18, 14, 86, 82), CREAM)
    _bird(d, 50, 45, .70)
    d.text((251, 29), 'ROOKFOLD', font=k.font(45, 'serif_bold'), fill=CREAM, anchor='mm')
    d.text((251, 70), 'C O F F E E   W O R K S', font=k.font(18), fill=GOLD, anchor='mm')
    return img


def _pressure():
    image = Image.new('RGB', (192, 192), CREAM)
    d = ImageDraw.Draw(image)
    d.ellipse((3, 3, 189, 189), outline=INK, width=4)
    d.arc((12, 12, 180, 180), 286, 320, fill=GREEN, width=8)
    d.arc((12, 12, 180, 180), 349, 397, fill=ORANGE, width=8)
    for i in range(31):
        a = (140 + i * 8.65) * pi / 180
        def polar(r):
            return (96+r*cos(a), 96+r*sin(a))
        d.line([polar(77), polar(65 if i % 6 == 0 else 71)], INK, width=3 if i % 6 == 0 else 2)
        if i % 6 == 0:
            d.text(polar(51), str(i//2), anchor='mm', fill=INK, font=k.font(16, 'condensed'))
    d.text((96, 137), 'BAR', fill=INK, font=k.font(15), anchor='mm')
    d.polygon([(85, 125), (92, 92), (125, 37), (100, 102)], fill='#c9402c')
    d.ellipse((87, 87, 105, 105), INK)
    d.ellipse((92, 92, 100, 100), GOLD)
    return image


def _beans():
    """A roast viewed through the tinted hopper. Keep the back seam continuous."""
    w, h = 480, 152
    img = Image.new('RGB', (w, h), '#302828')
    d = ImageDraw.Draw(img)
    rng = Random(92)
    for j in range(8):
        for i in range(22):
            cx = (i + .5*(j % 2))*w/22 + rng.uniform(-4, 4)
            cy = j*17 + rng.uniform(21, 29)
            a = rng.uniform(-1.3, 1.3)
            roasts = ('#613824', '#834731', '#774531', '#5b3225', '#553027')
            roast = rng.choice(roasts)
            for shift in (-w, 0, w):
                def point(x, y):
                    return cx+shift+x*cos(a)-y*sin(a), cy+y*cos(a)+x*sin(a)
                d.polygon([point(11*cos(k*tau/16), 8*sin(k*tau/16)) for k in range(16)],
                          fill=roast, outline='#302423')
                d.line([point(-9, 0), point(-4, -1), point(4, 1), point(9, 0)],
                       fill='#37241b', width=2)
                d.line([point(-6, -4), point(-2, -5), point(3, -5)], '#ab7050', width=2)
    # Narrow glints on the smoked hopper, away from the back seam.
    glaze = Image.new('RGB', img.size, '#b2d9d4')
    glints = Image.new('L', img.size, 13)
    bars = ImageDraw.Draw(glints)
    for x, dx, coverage in ((115, 7, 55), (131, 29, 79), (174, 3, 110), (295, 45, 34), (358, 7, 67)):
        bars.polygon(((x, 0), (x+dx, 0), (x+dx-4, h), (x-4, h)), coverage)
    return Image.composite(glaze, img, glints)


def _foam(heart):
    """Distinct hand-poured patterns with crema, wispy arcs and a single pull."""
    image = Image.new('RGB', (396, 396), '#80421d')
    d = ImageDraw.Draw(image)
    rng = Random(36+heart)
    for r, c in ((192, '#b5652e'), (186, '#d38f50'), (178, '#c27b43'), (172, '#b16b37')):
        d.ellipse((198-r, 198-r, 198+r, 198+r), c)
    for _ in range(680):
        a, r = rng.uniform(0, tau), rng.uniform(153, 191)
        x, y, sz = 198+r*cos(a), 198+r*sin(a), rng.uniform(.2, 2.8)
        d.ellipse((x-sz, y-sz, x+sz, y+sz), rng.choice(('#985329', '#e8b07b', '#f3c896')))
    for i in range(2):
        r = 163-i*10
        d.arc((198-r, 198-r, 198+r, 198+r), 22+i*9, 166-i*7, fill='#f4d29a', width=3+i*2)
    def tulip(width, cy, hue):
        d.polygon([(198+width*sin(a)**3,
                    cy-width*(13*cos(a)-5*cos(2*a)-2*cos(3*a)-cos(4*a))/16.)
                   for a in (tau*i/120 for i in range(120))], hue)

    if heart:
        for width, y, shade in ((129,195,CREAM), (119,187,'#ce8545'), (110,177,CREAM),
                                (93,161,'#e3bc86'), (86,157,CREAM)):
            tulip(width, y, shade)
    else:
        for i in range(8):
            for sign in (-1, 1):
                # Feathered leaves curl back towards the middle of the pour.
                y = 292-i*24
                width = (124-i*8.3)*(.77 if i==0 else 1.)
                tips = []
                for j in range(51):
                    q = j/50.
                    tips.append((198+sign*width*q, y-(63-i*3.8)*q*q))
                for j in range(50,-1,-1):
                    q = j/50.
                    z = y-(63-i*3.8)*q*q - ((sin(pi*q))**.44)*17.
                    tips.append((198+sign*width*q, z))
                d.polygon(tips, CREAM)
        tulip(42, 88, CREAM)
    d.polygon(((191,129), (202,129), (200,307), (206,342), (193,311)), CREAM)
    if heart:
        image = image.transpose(Image.Transpose.ROTATE_180)
    return image.resize((198, 198), Image.Resampling.LANCZOS)


def _sleeve():
    image = Image.new('RGB', (480, 164), '#db9853')
    d = ImageDraw.Draw(image)
    for y in (5, 8, 154, 157):
        d.line([(0, y), (480, y)], INK, 2)
    d.ellipse((194, 15, 286, 107), CREAM)
    _bird(d, 239, 57, 1.05)
    d.text((240, 128), 'ROOKFOLD', font=k.font(25, "condensed"), fill=INK, anchor='mm')
    for sign in (-1, 1):
        for i in range(3):
            x = 240+sign*(100+48*i)
            y = 77+int(9*sin(i*1.7))
            d.ellipse((x-13, y-19, x+13, y+19), INK)
            d.line([(x-1, y-16), (x-3, y-6), (x+2, y+5), (x+2, y+16)], fill=GOLD, width=3)
    return image


def _packet(white):
    img = Image.new("RGB", (68, 124), CREAM if white else '#e0ac71')
    d = ImageDraw.Draw(img)
    for y in (3, 6, 117, 120):
        d.line((0, y, 68, y), GREEN)
    d.text((34, 19), "SUGAR", fill=GREEN, font=k.font(13, 'condensed'), anchor='mm')
    _bird(d, 34, 57, .64)
    d.text((34, 99), "WHITE" if white else "BROWN", fill=GREEN, font=k.font(12), anchor='mm')
    return img


def _paints():
    data = {
        "teal": (GREEN, .27, .22), "jade": ("#1a7062", .28, .15),
        "cream": (CREAM, .22, .0), "ink": (INK, .34, .05), "mint": (MINT, .22, .05),
        "brass": (GOLD, .26, .78),
        "steel": ('#c8d1d3', .26, .78), "nickel": ('#737e80', .27, .74),
        "rubber": ('#171d1e', .61, .0), "black": ('#222326', .22, .08),
        "tangerine": (ORANGE, .32, .1), "paper": ('#fff8e8', .66, .0),
        "rim": ('#5b341f', .34, .0)
    }
    p = {name: k.mat("Coffee"+name.capitalize(), *spec) for name, spec in data.items()}
    p["oak"] = k.mat("CoffeeOak", '#ac6039', .55, grain='wood')
    p["birch"] = k.mat("CoffeeBirch", '#e7c89d', .59, grain='wood')
    for name, sheet, r in [
            ("gauge", _pressure(), .2), ("badge", _badge(), .32), ("beans", _beans(), .21),
            ("heart", _foam(True), .42), ("frond", _foam(False), .42), ("sleeve", _sleeve(), .68),
            ("white", _packet(True), .7), ("brown", _packet(False), .7)]:
        p[name] = k.mat("Coffee"+name.capitalize(), CREAM, r, image=sheet)
    return p


def _turn(p, name, profile, xyz, n=20, *, cap=None):
    """Lathed, closed profile in (radius, z, material-for-next-strip) order."""
    vertices, faces, paints, uvs = [], [], [], []
    circle = [(sin(i*tau/n-pi), -cos(i*tau/n-pi)) for i in range(n)]
    for r, z, _ in profile:
        vertices.extend((r*x, r*y, z) for x, y in circle)
    faces.append(tuple(reversed(range(n))))
    paints.append(profile[0][2])
    uvs.append([(.5+.5*x, .5+.5*y) for x, y in reversed(circle)])
    for i, (_, _, material) in enumerate(profile[:-1]):
        for j in range(n):
            a, b = i*n+j, i*n+(j+1) % n
            faces.append((a, b, b+n, a+n))
            paints.append(material)
            uvs.append([(j/n, 0.), ((j+1)/n, 0.), ((j+1)/n, 1.), (j/n, 1.)])
    faces.append(tuple(range(len(vertices)-n, len(vertices))))
    paints.append(cap or profile[-1][2])
    uvs.append([(.5+.5*x, .5+.5*y) for x, y in circle])
    obj = k.mesh(name, vertices, faces, p[paints[0]], smooth=True, uvs=uvs)
    slots = {paints[0]: 0}
    for face, paint in zip(obj.data.polygons, paints, strict=True):
        if paint not in slots:
            slots[paint] = len(slots)
            obj.data.materials.append(p[paint])
        face.material_index = slots[paint]
        if abs(face.normal.z) > .95:
            face.use_smooth = False
    obj.location = xyz
    return obj


def _label(block, print_mat):
    me = block.data
    face = min(me.polygons, key=lambda f: f.normal.y)
    me.materials.append(print_mat)
    face.material_index = len(me.materials)-1
    uv = me.uv_layers.new(name="Print")
    width, height = (max(abs(me.vertices[i].co[a]) for i in face.vertices) for a in (0, 2))
    for i in face.loop_indices:
        v = me.vertices[me.loops[i].vertex_index].co
        uv.data[i].uv = (.5+.5*v.x/width, .5+.5*v.z/height)
    return block


def _cup(p, colour, xyz, angle, *, fill=None, inverted=False):
    profile = [(2.4, 0, colour), (2.66, .17, colour), (2.7, .78, colour),
               (3.24, 1.55, colour), (3.84, 3.22, colour), (4.05, 5.88, colour),
               (4.12, 6.24, 'brass'), (4.12, 6.44, 'cream'), (3.96, 6.49, 'cream'),
               (3.79, 6.35, 'cream')]
    if fill:
        profile.extend([(3.72, 5.91, "rim"), (3.68, 5.88, "rim")])
    else:
        profile.extend([(3.61, 3.35, 'cream'), (2.88, 1.55, 'cream'), (2.42, 1., 'cream')])
    cup = _turn(p, "Glazed coffee cup", profile, (0, 0, 0), 22, cap=fill)
    loop = [(3.73, 0, 5.31), (4.92, 0, 5.53), (5.6, 0, 5.32),
            (5.98, 0, 4.84), (6.06, 0, 4.09), (5.79, 0, 3.42),
            (4.66, 0, 2.49), (3.44, 0, 2.13)]
    handle = k.tube("Cup ear", loop, .43, p[colour], sides=7)
    return k.transform([cup, handle], xyz, (pi if inverted else 0., 0., angle))


def _espresso(p):
    pieces = []
    # Plinth sits on four rubber pads. Plate and fascia lap continuously onto
    # each cheek. The darker splashback gives the chrome room to reflect.
    for x in (-23, 23):
        for y in (-15.5, 10.8):
            pieces.append(k.cylinder('Machine pad', (x, y, .5), 2.3, 1., p['rubber'], 10))
    pieces.extend([
        k.box("Espresso base", (0,-2.5,2.7), (56.,35.,3.4), p["teal"], .74, 3),
        k.box("Base pinstripe", (0,-2.5,4.54), (55.55,34.62,.28), p["brass"], .11),
        k.box("Drain surround", (0,-2.5,5.14), (55.7,34.8,.92), p["steel"], .36, 2),
        k.box("Recess below bars", (0,-12.12,5.69), (48.4,13.9,.18), p["ink"], .08),
        k.box("Boiler housing", (0,5.25,19.8), (51.,20.,28.4), p["teal"], .96, 2),
        k.box("Brushed splashback", (0,-4.86,14.71), (47.6,.22,18.22), p["nickel"], .08),
        k.box("Brewing head rail", (0,-9.67,24.), (50.5,10.32,1.2), p["steel"], .38, 2),
        k.box("Control brow", (0,-9.2,29.24), (51.6,10.,9.64), p["jade"], .8, 3),
        k.box("Control stripe", (0,-14.21,25.51), (49.,.09,.31), p["brass"]),
        k.box("Porcelain crown", (0,.44,34.36), (55.8,29.6,1.52), p["cream"], .61, 2),
        k.box("Cup warmer", (0,.52,35.23), (51.2,25.,.22), p["steel"], .1),
    ])
    # Grille slats are real geometry with a recess visible between them.
    for i in range(-17, 18):
        pieces.append(k.box("Tray bar", (i*1.36,-12.12,5.96), (.82,13.82,.36), p["steel"], .09))
    for sign in (-1, 1):
        x = 26.35*sign
        pieces.append(k.box("Enamel cheek", (x,4.58,19.8), (3.1,21.4,28.4), p["jade"], 1.43, 3))
        pieces.append(k.box("Cheek return", (x-.09*sign,-9.05,28.85), (3.1,10.65,10.5), p["jade"], 1.43, 3))
        for i in range(5):
            pieces.append(k.box("Radiator vent", (27.92*sign, 5., 13.+i*1.45),
                                (.09,11.4,.74), p['ink']))
        pieces.append(k.tube('Warmer guard', [(sign*24.8,-10.,35.3), (sign*24.8,-10.,37.5),
                                               (sign*24.8,-9.24,38.), (sign*24.8,10.45,38.),
                                               (sign*24.8,11.,37.5), (sign*24.8,11.,35.3)],
                             .32, p["brass"], 8))
        # Valve knobs, steam arm, insulated grip and nozzle.
        knob = _turn(p, 'Steam control', [(2.4, 0, 'brass'), (2.55, .28, 'brass'),
                                          (2.4, .55, 'rubber'), (2.20, .75, 'black'),
                                          (2.30, 2.26, 'black'), (2.05, 2.65, 'black'),
                                          (1.35, 2.71, 'brass'), (1.17, 2.84, 'brass')],
                     (21.28*sign,-14.16,29.63), 16)
        knob.rotation_euler.x = pi/2
        pieces.extend([knob, k.box("Valve indicator", (sign*21.28,-16.9,31.17),
                                   (.19,.48,.7), p["cream"])])
        xx = 21.4*sign
        pieces.extend([
            k.cylinder("Wand joint", (xx,-11.4,22.56), 1.65, 1.68, p['nickel'], 12, .19),
            k.tube("Steam arm", [(xx,-11.4,21.74), (xx,-11.7,20.6), (sign*23.,-16.1,17.),
                                  (sign*23.,-17.2,15.), (sign*23.,-17.2,8.8)], .49, p["steel"], 10),
            k.cylinder("Steam grip", (sign*23.,-17.2,13.4), .89, 3.2, p["black"], 10),
            k.cylinder("Steam nozzle", (sign*23.,-17.2,8.25), .72, 1.24, p["nickel"], 10),
        ])
        x = 10.1*sign
        pieces.append(_turn(p, "Brew group",
                            [(1.65,18.81,"nickel"), (3.02,19.12,"steel"),
                             (3.42,19.55,"steel"), (3.52,20.65,"black"),
                             (3.86,20.85,"steel"), (4.11,21.17,"steel"),
                             (4.11,21.72,"nickel"), (3.69,21.89,"brass"),
                             (3.69,22.25,"nickel"), (4.16,22.5,"steel"),
                             (4.2,23.40,"steel")], (x,-10.,0), 18))
        pieces.append(k.tube("Twin spout", [(x-1.72,-10,16.82), (x-1.72,-10.,18.12),
                                            (x,-10.,18.81), (x+1.72,-10.,18.12),
                                            (x+1.72,-10.,16.82)], .5, p["steel"], 8))
        handle = _turn(p, "Portafilter", [(.67,0.,"nickel"), (.71,2.46,"brass"),
                                           (1.15,2.73,"brass"), (1.15,3.21,"black"),
                                           (1.05,4.18,"black"), (1.39,12.75,"black"),
                                           (1.35,13.12,"brass"), (1.19,13.41,"black"),
                                           (1.,13.72,"black")], (x,-13.31,20.08), 12)
        handle.rotation_euler = (pi*.525, 0., .16*sign)
        pieces.append(handle)
        pieces.append(k.box("Switch surround", (x,-14.32,29.83), (11.4,.46,3.63), p["steel"], .21))
        for i in range(-1, 2):
            t = x+3.42*i
            pieces.append(k.box("Brew switch", (t,-14.88,29.83), (2.97,.71,2.96),
                                p["tangerine" if i==1 else "cream"], .21))
            for j in range(2 if i==0 else 1):
                pieces.append(k.box("Dose mark", (t+j*.51-(.26 if i==0 else 0),-15.25,29.82),
                                    (.22,.055,1.2), p["teal"]))
    gauge = _turn(p, "Boiler gauge", [(3.31,0,"nickel"), (3.53,.28,"brass"),
                                      (3.53,.71,"brass"), (3.22,.93,"ink"),
                                      (3.12,.93,"ink"), (3.08,.76,"ink")],
                  (0,-14.14,29.78), 28, cap="gauge")
    gauge.rotation_euler.x = pi/2
    pieces.append(gauge)
    for rear, y, z in ((False,-4.98,12.98),(True,15.29,21.8)):
        tag = _label(k.box("Machine builder badge", (0,y,z), (17.4,.26,4.14),
                           p["brass"], .11), p["badge"])
        tag.rotation_euler.z = pi if rear else 0
        pieces.append(tag)
    for x, colour in ((-15., "cream"), (-3., "mint"), (9., "cream")):
        pieces.extend(_cup(p, colour, (x,3.2,35.34+6.49), .25 if x>0 else -.35, inverted=True))
    return pieces


def _grinder(p):
    body = [
        k.box("Grinder pad", (0,0,.245), (16.5,24.75,.49), p["rubber"], .22),
        k.box("Grinder plinth", (0,0,1.48), (17.8,26.,2.0), p["teal"], .91, 3),
        k.box("Grounds tray", (0,-7.76,2.64), (13.,9.,.32), p["nickel"], .14),
        _turn(p, "Grinder motor", [(7.37,2.48,"steel"), (7.37,3.24,"jade"),
                                    (6.42,4.43,"jade"), (6.22,17.1,"jade"),
                                    (7.37,19.62,"teal"), (7.37,21.16,"steel"),
                                    (7.1,21.55,"steel"), (7.1,23.18,"steel")],
              (0,4.34,0), 28),
        _turn(p, "Burr adjuster", [(7.12,23.18,"brass"), (7.6,23.6,"brass"),
                                     (7.6,24.17,"ink"), (7.35,24.2,"black"),
                                     (7.35,25.9,"steel"), (7.6,26.1,"steel"),
                                     (7.6,26.6,"brass"), (4.28,26.6,"nickel"),
                                     (4.28,28.42,"nickel")], (0,4.34,0), 28),
        _turn(p, "Smoked bean hopper", [(4.13,28.42,"black"), (4.14,29.25,"ink"),
                                         (8.42,32.88,"beans"), (8.5,41.85,"nickel"),
                                         (8.54,43.32,"black")], (0,4.34,0), 32),
        _turn(p, "Hopper lid", [(8.87,43.32,"black"), (8.87,44.18,"black"),
                                 (8.57,44.46,"teal"), (3.48,44.76,"brass"),
                                 (3.48,44.91,"teal"), (1.48,44.91,"black"),
                                 (1.69,45.81,"black"), (1.49,46.14,"black")],
              (0,4.34,0), 28),
        _label(k.box("Grinder name plate", (0,-2.1,7.28), (7.,2.01,1.86),
                     p["brass"], .12), p["badge"]),
        k.box("Grind chute", (0,-4.15,20.06), (6.77,8.4,4.72), p['teal'], .62, 2),
        k.box("Dispensing trim", (0,-8.33,20.24), (6.19,.41,.61), p['brass'], .17),
        _turn(p, "Grounds spout", [(2.02,13.5,"steel"), (2.04,15.38,"nickel"),
                                    (2.33,16.84,"steel"), (2.33,17.78,"nickel")],
              (0,-6.43,0), 16),
        k.box("Fork bracket", (0,-2.2,10.53), (7.4,2.37,2.41), p['rubber'], .39),
        k.box("Grind selector", (6.17,4.34,8.9), (1.2,3.95,5.6), p["ink"], .52),
        k.box("Rocker", (6.97,4.34,9.58), (.51,2.92,2.88), p['tangerine'], .18)
    ]
    for s in (-1, 1):
        body.append(k.tube("Basket cradle", [(3.14*s,-2.99,10.45), (3.48*s,-4.61,10.45),
                                              (3.58*s,-8.9,10.45), (3.58*s,-9.47,10.83)],
                           .43, p['steel'], 8))
    for i in range(36):
        a = tau*i/36
        tick = k.box("Burr dial tick", (7.35*sin(a),4.34-7.35*cos(a),25.05),
                     (.38,.23,1.38 if i%3 == 0 else .76), p["tangerine" if i==0 else "cream"])
        tick.rotation_euler.z = a
        body.append(tick)
    return body


def _porcelain(p):
    cups = []
    profile = [(4.65, 0., "cream"), (4.89, .12, "cream"), (5.01, .43, "cream"),
               (5.5, .61, "cream"), (7.68, 1.23, "brass"), (7.78, 1.34, "brass"),
               (7.78, 1.49, "cream"), (7.6, 1.58, "cream"), (7.15, 1.53, "cream"),
               (5.04, .96, "cream"), (3.71, .86, "teal"), (3.42, .86, "cream"),
               (3.17, .79, "cream")]
    for sign, fill, colour in ((-1, "heart", "teal"), (1, "frond", "mint")):
        x = 8.32*sign
        cups.append(_turn(p, "Porcelain saucer", profile, (x,0,0), 30))
        cups.extend(_cup(p, colour, (x,0,.79), (.4 if sign==1 else pi-.4), fill=fill))
        # The teaspoon follows the rising edge of the saucer.
        bowl = _turn(p, "Spoon bowl", [(.38,0.,"steel"), (.83,.15,"steel"),
                                       (1.16,.51,"steel"), (1.19,.63,"steel"),
                                       (1.12,.66,"steel"), (.78,.32,"steel"),
                                       (.38,.18,"steel")], (0,0,0), 14)
        bowl.scale.y = 1.47
        handle = k.box("Teaspoon", (0,5.83,.55), (.61,8.64,.17), p['steel'], .08)
        spoon = [bowl, handle]
        k.transform(spoon, (x+5.72*sign,2.14,1.36), (-.023, -.11*sign, pi-.095*sign))
        cups.extend(spoon)
    return cups


def _caddy(p):
    rng = Random(343)
    pieces = [
        k.box("Caddy base", (0,0,.56), (32.8,21.2,1.12), p['oak'], .22),
        _label(k.box("Caddy name plate", (0,-10.72,4.23), (13.8,.29,3.48),
                     p['brass'], .1), p['badge']),
    ]
    for sign in (-1,1):
        pieces.extend([
            k.box("Caddy lip", (0,10.15*sign,4.27), (32.77,.9,6.3), p['oak'], .1),
            k.box("Caddy side", (15.89*sign,0,4.27), (1.,19.4,6.3), p['oak'], .1),
            k.box("Inner divider", (5.23*sign,0,4.27), (.56,19.4,6.3), p['birch'], .07),
        ])
        for x in (-15.78,15.78):
            pin = k.cylinder("Brass rivet", (x,10.61*sign,4.27), .29, .12, p['brass'], 10)
            pin.rotation_euler.x = pi/2
            pieces.append(pin)
    pieces.extend([
        k.box("Packet split", (10.46,0.,4.27), (9.87,.56,6.30), p['birch'], .07),
        k.box("Stick split", (0,.22,4.27), (9.89,.65,6.30), p['birch'], .07),
    ])
    # Each stack is one continuous shell. A deep inner wall only on the top
    # cup avoids a stack of hidden and coincident bases at counter height.
    for y, count, ink in ((-4.78, 7, "mint"), (4.78, 10, "paper")):
        profile = [(3.27,1.115,"paper"), (3.29,1.54,"paper"), (3.53,4.35,"paper"),
                   (3.97,8.67,"oak"), (4.01,8.69,"sleeve"), (4.26,12.87,"paper")]
        for i in range(count):
            z = 13.14 + 1.68*i
            profile.extend([(4.26,z,ink), (4.56,z+.14,ink), (4.56,z+.47,ink),
                            (4.32,z+.58,ink), (4.11,z+.58,"paper")])
        profile.append((3.59,z-9.74,"paper"))
        pieces.append(_turn(p, "Sleeved takeaway cups", profile, (-10.47,y,0), 22))
    lids = []
    for i in range(10):
        z = 1.115 + .91*i
        lids.extend([(4.6,z,"ink"), (4.6,z+.23,"black"),
                     (4.04,z+.25,"black"), (3.81,z+.88,"black")])
    pieces.append(_turn(p, "Snap lids", lids, (0,-4.91,0), 18))
    for j in range(3):
        for i in range(8):
            height = rng.uniform(13., 15.2)
            stick = k.box("Birch stirrer", ((i-3.5)*1.10, 5.22+j*1.3,1.115+height*.5),
                          (.85,.27,height), p['birch'], .09 if j == 0 else 0)
            stick.rotation_euler.z = rng.uniform(-.3, .3)
            pieces.append(stick)
    for j in range(2):
        for i in range(11):
            x = 8.04 + j*4.85
            y = 1.24 + i*.71
            for sign, pack in ((-1, 'brown'), (1, 'white')):
                height = rng.uniform(9., 10.26)
                packet = _label(k.box("Sugar packet", (x,y*sign,1.115+height*.5),
                                      (4.26,.3,height), p['paper'], .09 if i in (0,10) else 0), p[pack])
                packet.rotation_euler.z = rng.uniform(-.025, .025)
                pieces.append(packet)
    return pieces


def _center(parts):
    """Centre on measured bounds, preserving the authored counter-contact Z."""
    from mathutils import Vector
    points = [ob.rotation_euler.to_matrix() @ Vector(tuple(a*b for a, b in zip(v.co, ob.scale)))
              + ob.location for ob in parts for v in ob.data.vertices]
    for axis in (0, 1):
        extent = [v[axis] for v in points]
        delta = (min(extent)+max(extent))*.5
        for ob in parts:
            ob.location[axis] -= delta
    return parts


def build():
    p = _paints()
    return {'EspressoMachine': _center(_espresso(p)),
            'CoffeeGrinder': _center(_grinder(p)),
            'FlatWhites': _center(_porcelain(p)),
            'CoffeeCaddy': _center(_caddy(p))}
