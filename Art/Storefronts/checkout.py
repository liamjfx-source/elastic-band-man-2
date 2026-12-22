"""Original static shop hardware. Centimetres, Z up, customer at -Y.

No control, payment or inventory behaviour lives in the scenery. All printed
faces use the shared shop atlas and are modelled into their own housings.
"""

from math import atan, cos, pi, sin
from random import Random

from PIL import Image, ImageDraw

import kit as k

DARK = '#172825'
IVORY = '#f4ead3'
RED = '#bb4234'
GOLD = '#e6a54c'
TEAL = '#1a7663'
MINT = '#b1ffd9'


def _paint(name, hex_code, roughness=.5, metal=0., art=None):
    return k.mat('Till'+name, hex_code, roughness, metal, image=art)


def _text(draw, xy, word, size, colour=DARK, style='bold'):
    draw.text(xy, word, fill=colour, font=k.font(size, style), anchor='mm')


def _wear(image, count=80):
    """Fine scuffs restricted to printed finishes."""
    rng = Random(34)
    draw = ImageDraw.Draw(image, 'RGBA')
    w, h = image.size
    for i in range(count):
        x, y = rng.randrange(w), rng.randrange(h)
        c = (246, 240, 213, 32) if i%2 else (20, 10, 0, 27)
        draw.line((x, y, x+rng.randrange(1, 5), y+rng.randrange(-1, 2)), c)
    return image


def _scale_face():
    # 200 divisions of 25 g. The pointer is mounted at the actual zero mark.
    side = 348
    mid = side
    img = Image.new('RGB', (side*2, side*2), '#f8efd3')
    d = ImageDraw.Draw(img)
    for r, colour, line in [(336, DARK, 3), (324, RED, 3), (267, DARK, 2),
                            (206, GOLD, 2), (198, GOLD, 1)]:
        d.ellipse((mid-r, mid-r, mid+r, mid+r), outline=colour, width=line)

    def point(step, radius):
        angle = (step/200)*2*pi
        return mid+radius*sin(angle), mid-radius*cos(angle)

    for i in range(200):
        major = i%20 == 0
        long_mark = i%4 == 0
        a = point(i, 268 if major else 283 if long_mark else 300)
        d.line((a, point(i, 318)), fill=RED if major else DARK,
               width=7 if major else 4 if long_mark else 2)
        if major:
            _text(d, point(i, 235), f"{i/40:g}", 36 if i%40 else 47,
                  RED if i == 0 else DARK, 'condensed')

    _text(d, (mid, 224), 'M A R K E T', 31, TEAL, 'serif_bold')
    _text(d, (mid, 269), 'W E I G H T', 19)
    _text(d, (mid, 429), '5 kg', 57, DARK, 'serif_bold')
    _text(d, (mid, 483), '25 g   D I V I S I O N S', 19, RED)
    for sign in (-1, 1):
        centre = mid+132*sign
        d.line((centre-36, mid, centre+36, mid), DARK, 3)
        d.polygon([(centre-11, mid), (centre, mid-6), (centre+11, mid),
                   (centre, mid+6)], fill=RED)
    return _wear(img.resize((side, side), Image.Resampling.LANCZOS), 280)


def _amount():
    """A dormant green vacuum-fluorescent readout, seen on both sides of the till."""
    img = Image.new('RGB', (294, 86), '#102925')
    d = ImageDraw.Draw(img)
    d.polygon([(0, 0), (116, 0), (54, 86), (0, 86)], fill='#16342e')
    d.polygon([(123, 0), (139, 0), (77, 86), (61, 86)], fill='#1d3d35')
    _text(d, (48, 30), 'TOTAL', 19, MINT)
    _text(d, (103, 44), '£', 43, MINT)
    for x in (126, 180, 232):
        for y in (11, 41, 71):
            c = MINT if y != 41 else '#254339'
            d.polygon([(x+6, y), (x+32, y), (x+36, y+3), (x+32, y+6),
                       (x+6, y+6), (x+2, y+3)], fill=c)
        for left in (x, x+32):
            for y in (16, 46):
                d.polygon([(left+3, y), (left+6, y+3), (left+6, y+22),
                           (left+3, y+25), (left, y+22), (left, y+3)], fill=MINT)
    d.ellipse((169, 69, 176, 76), fill=MINT)
    return img


def _reader_screen():
    img = Image.new('RGB', (164, 120), '#144346')
    d = ImageDraw.Draw(img)
    for i in range(110):
        d.line((0, i, 163, i), (21, 84-i//4, 80-i//5))
    d.polygon([(0, 0), (100, 0), (44, 120), (0, 120)], fill='#205e5a')
    d.rounded_rectangle((23, 37, 82, 79), radius=7, outline=IVORY, width=5)
    d.rectangle((26, 49, 79, 55), fill=IVORY)
    d.line((33, 68, 46, 68), IVORY, width=4)
    for r in (13, 26, 39):
        d.arc((94-r, 58-r, 94+r, 58+r), -47, 47, fill=MINT, width=5)
    d.line((18, 100, 146, 100), '#71b49d', width=2)
    return img


def _paper_slip():
    img = Image.new('RGB', (134, 158), '#fff9e7')
    d = ImageDraw.Draw(img)
    _text(d, (67, 18), 'HIGH STREET', 15, DARK, 'condensed')
    _text(d, (67, 41), 'R E C E I P T', 11)
    for y in (57, 101):
        for x in range(8, 124, 7):
            d.line((x, y, x+3, y), '#726859', 2)
    _text(d, (67, 79), 'TOTAL   £0.00', 15)
    _text(d, (67, 122), 'Thank you', 16, DARK, 'serif')
    _text(d, (67, 143), '•    •    •', 11)
    return _wear(img, 50)


def _plaque():
    img = Image.new('RGB', (240, 84), '#19473e')
    d = ImageDraw.Draw(img)
    d.rounded_rectangle((4, 4, 235, 79), radius=11, outline='#dfbb71', width=2)
    d.line((27, 20, 213, 20), '#dbb36c', 1)
    d.line((27, 65, 213, 65), '#dbb36c', 1)
    _text(d, (120, 42), 'High Street', 28, IVORY, 'serif_bold')
    for x in (19, 221):
        d.ellipse((x-3, 39, x+3, 45), fill=GOLD)
    return _wear(img, 150)


# One sheet. UV subrectangles keep all key legends in the same atlas patch.
_KEYS = ('7', '8', '9', '4', '5', '6', '1', '2', '3', '0', '.', '00',
         '£', '+', '−', '×', '%', 'PLU', 'VAT', 'Σ', '× ', '←', '✓', 'A', 'B')


def _key_style(glyph):
    if glyph == '× ':
        return RED, IVORY
    if glyph in ('←', 'VAT'):
        return GOLD, DARK
    if glyph in ('✓', 'Σ', '£'):
        return TEAL, IVORY
    if glyph.isdigit() or glyph == '.':
        return IVORY, DARK
    return '#455450', IVORY


def _key_art():
    img = Image.new('RGB', (240, 240), IVORY)
    d = ImageDraw.Draw(img)
    for i, glyph in enumerate(_KEYS):
        x, y = (i%5)*48, (i//5)*48
        bg, fg = _key_style(glyph)
        d.rectangle((x, y, x+47, y+47), fill=bg)
        name = glyph.strip()
        size = {1: 27, 2: 21, 3: 16}[len(name)]
        _text(d, (x+24, y+23), name, size, fg, 'condensed' if len(name)>1 else 'bold')
        if name == '5':
            d.line((x+17, y+39, x+31, y+39), fg, 2)
    return _wear(img, 140)


def _palette():
    return {
        'ink': _paint('Ink', DARK, .47),
        'rubber': _paint('Rubber', '#202529', .78),
        'forest': _paint('Forest', '#224f44', .31, .13),
        'biscuit': _paint('Biscuit', '#ede3cb', .42),
        'bone': _paint('Bone', IVORY, .49),
        'charcoal': _paint('Charcoal', '#455450', .5),
        'chrome': _paint('Chrome', '#dce3e2', .22, .86),
        'steel': _paint('Steel', '#aeb9bb', .36, .72),
        'brass': _paint('Brass', '#d1a356', .32, .66),
        'red': _paint('Signal', RED, .35),
        'amber': _paint('Amber', GOLD, .42),
        'teal': _paint('Teal', TEAL, .38),
        'tomato': _paint('Tomato', '#c04735', .30, .18),
        'red_edge': _paint('Edge', '#822a21', .41, .14),
        'glass': _paint('Glass', '#101c1d', .22),
        'paper': _paint('Paper', '#f7f1db', .68),
        'tray': _paint('Tray', '#b73528', .51),
        'stripe': _paint('Stripe', '#d34d32', .43),
        'dial': _paint('Dial', IVORY, .56, art=_scale_face()),
        'amount': _paint('Amount', DARK, .21, art=_amount()),
        'screen': _paint('Screen', DARK, .21, art=_reader_screen()),
        'receipt': _paint('Receipt', IVORY, .71, art=_paper_slip()),
        'badge': _paint('Plaque', DARK, .39, art=_plaque()),
        'legends': _paint('Keys', IVORY, .5, art=_key_art()),
    }


def _print(obj, ink, normal=(0, -1, 0), tile=(0., 0., 1., 1.)):
    """Apply artwork to the actual moulding, including inset key legends.

    All normal choices are local to the part. For +Z the blackboard's north
    edge lies at +Y. Turning both axes faces the cashier or the rear screen.
    """
    mesh = obj.data
    axis = max(range(3), key=lambda i: abs(normal[i]))
    direction = normal[axis]
    face = max((f for f in mesh.polygons if f.normal[axis]*direction > .9999),
               key=lambda f: f.area)
    mesh.materials.append(ink)
    face.material_index = len(mesh.materials)-1
    uv = mesh.uv_layers.active or mesh.uv_layers.new(name='Ink')
    points = [mesh.vertices[j].co for j in face.vertices]
    w, h = (0, 1) if axis == 2 else (0, 2)
    left, low = min(v[w] for v in points), min(v[h] for v in points)
    width, height = max(v[w] for v in points)-left, max(v[h] for v in points)-low
    a, b, c, d = tile
    for li, v in zip(face.loop_indices, points, strict=True):
        x, y = (v[w]-left)/width, (v[h]-low)/height
        if axis == 1 and direction > 0:
            x = 1.-x
        uv.data[li].uv = a+(c-a)*x, b+(d-b)*y
    return obj


def _key(pos, size, glyph, p, reverse=False):
    # Legends bleed into the button colour to avoid a clipped white edge.
    key_bg, _ = _key_style(glyph)
    key_mat = {RED: 'red', GOLD: 'amber', TEAL: 'teal', IVORY: 'bone'}.get(key_bg, 'charcoal')
    row, col = divmod(_KEYS.index(glyph), 5)
    lo, top = col*.2, 1.-row*.2
    uv = (lo+.009, top-.191, lo+.191, top-.009)
    obj = k.box('Button '+glyph.strip(), pos, size, p[key_mat], .12)
    _print(obj, p['legends'], (0, 0, 1), uv)
    if reverse:
        obj.rotation_euler.z = pi
    return obj


def _spin(name, profile, n=32):
    """Closed vertical lathe. Each (radius, height, paint) colours the outgoing ring."""
    verts = [(r*cos(i*pi*2/n), r*sin(i*pi*2/n), z)
             for r, z, _ in profile for i in range(n)]
    faces = [tuple(reversed(range(n)))]
    for i in range(0, len(verts)-n, n):
        for j in range(n):
            a, b = i+j, i+(j+1)%n
            faces.append((a, b, b+n, a+n))
    faces.append(tuple(range(len(verts)-n, len(verts))))
    body = k.mesh(name, verts, faces, profile[0][2])
    paints = [profile[0][2]]
    for i, (_, _, paint) in enumerate(profile):
        if paint not in paints:
            body.data.materials.append(paint)
            paints.append(paint)
        slot = paints.index(paint)
        for face in body.data.polygons[1+n*i:1+n*(i+1)]:
            face.material_index = slot
            face.use_smooth = abs(face.normal.z) < .99
    return body


def _scale(p):
    # Offset the sprung housing low on a shallow stable enamel plinth.
    red, shade, rim, satin = p['tomato'], p['red_edge'], p['chrome'], p['steel']
    parts = [_spin('Enamel base', [
        (11.4, 0, p['rubber']), (11.55, .26, p['rubber']), (11.55, .64, rim),
        (12., .64, shade), (12.06, .91, red), (11.92, 1.26, red), (11.36, 1.46, red),
        (10.82, 1.59, red), (9.28, 3.16, red), (8.63, 3.47, shade), (8.54, 3.68, shade)
    ], 40)]
    height = 14.85
    # Revolve around the horizontal spindle. Front of the clock faces the customer.
    case = _spin('Bell housing', [
        (8.85, -7.15, shade), (9.47, -7.06, red), (10.65, -6.19, red),
        (11.30, -4.46, red), (11.72, 2.76, red), (11.76, 3.32, shade),
        (11.73, 3.57, rim), (11.89, 3.89, rim), (11.92, 4.28, rim),
        (11.77, 4.60, satin), (11.46, 4.77, rim), (10.98, 4.81, rim),
        (10.70, 4.62, p['ink']), (10.67, 4.45, p['ink']), (10.67, 4.08, p['bone'])
    ], 48)
    _print(case, p['dial'], (0, 0, 1))
    needle = k.mesh('Scarlet needle',
                    [(x, y, z) for z in (4.18, 4.34)
                     for x, y in [(-.29, -1.62), (.29, -1.62), (.047, 9.94), (-.047, 9.94)]],
                    [(3, 2, 1, 0), (4, 5, 6, 7), (0, 1, 5, 4), (1, 2, 6, 5),
                     (2, 3, 7, 6), (3, 0, 4, 7)], p['red'])
    axle = _spin('Brass spindle', [(.87, 4.02, p['ink']), (.87, 4.41, p['brass']),
                                  (.71, 4.60, p['brass']), (.57, 4.68, p['brass'])], 18)
    parts.extend(k.transform([case, needle, axle], (0, 0, height), (pi/2, 0, 0)))
    stem = _spin('Scale piston', [(3.3, 25.65, red), (3.1, 26.55, shade), (2.9, 26.79, red),
                                  (1.68, 26.80, rim), (1.68, 27.87, rim), (2.8, 27.95, satin),
                                  (5.8, 28.29, satin), (6.1, 28.62, satin)], 24)
    parts.append(stem)
    # The weighing pan has a curved interior and a rolled lip. A solid disc
    # would lose the entire silhouette when viewed from player height.
    parts.append(_spin('Spun weighing pan', [
        (7.64, 28.62, satin), (9.04, 28.73, satin), (10.60, 29.03, satin),
        (12.37, 29.68, satin), (14.07, 30.69, satin), (15.52, 32.01, rim),
        (15.80, 32.13, rim), (15.88, 32.37, rim), (15.66, 32.55, rim),
        (15.40, 32.39, satin), (13.96, 31.00, satin), (12.26, 29.97, satin),
        (10.49, 29.32, satin), (8.94, 29.02, satin), (7.54, 28.92, satin)
    ], 48))
    for sign in (-1, 1):
        bolt = k.cylinder('Bezel screw', (sign*11.25, -4.81, height), .14, .09, p['ink'], 8)
        bolt.rotation_euler.x = pi/2
        parts.append(bolt)
    return parts



def _reader(p):
    # A tilting cradle with rotating stalk, joint cheeks and a small card slot.
    black, grey, silver = p['rubber'], p['charcoal'], p['steel']
    base = [
        k.box('Non-slip foot', (0, 0, .24), (10.35, 15.8, .48), black, .18, 2),
        k.box('Pedestal', (0, 0, .85), (10.15, 15.6, .74), grey, .30, 2),
        _spin('Swivel', [(4.38, 1.22, black), (4.35, 1.54, grey), (4.06, 1.76, grey),
                         (2.68, 2.07, black), (2.62, 2.19, grey), (1.8, 2.28, grey),
                         (1.8, 5.2, grey), (2.12, 5.24, silver), (2.12, 5.52, silver)], 20),
        k.box('Terminal cradle', (0, 0, 6.11), (5.83, 3.02, 1.28), black, .30)
    ]
    for sign in (-1, 1):
        joint = k.cylinder('Pivot pin', (sign*2.97, .04, 6.28), .85, .20, silver, 14, .06)
        joint.rotation_euler.y = pi/2
        base.append(joint)
    angle = pi/6
    # The housing is modelled horizontally before tilting, so every key
    # sits square on the top plane and the legends remain legible.
    shell = [
        k.box('Reader underside', (0, 0, -.70), (10.58, 18.46, 1.58), grey, .64, 2),
        k.box('Reader gasket', (0, 0, .16), (10.71, 18.56, .14), p['teal'], .05),
        k.box('Reader hood', (0, 0, .86), (10.8, 18.70, 1.26), black, .57, 3),
        k.box('Reader display bezel', (0, 4.32, 1.61), (9.04, 7.3, .24), p['glass'], .09),
        _print(k.box('Reader contactless graphic', (0, 4.42, 1.77), (8.04, 5.95, .08),
                     p['glass'], .03), p['screen'], (0, 0, 1)),
        k.box('Reader keypad inlay', (0, -3.96, 1.55), (9.1, 8.5, .12), grey, .05),
        k.box('Reader slot surround', (0, -9.28, .44), (6.8, .37, .92), grey, .12),
        k.box('Reader chip slot', (0, -9.47, .44), (5.72, .14, .36), p['glass'], .05)
    ]
    for i, glyph in enumerate(('1', '2', '3', '× ', '4', '5', '6', '←',
                                '7', '8', '9', '✓', '.', '0', '00', '£')):
        row, col = divmod(i, 4)
        shell.append(_key(((col-1.5)*2.14, -.99-row*1.98, 1.84), (1.89, 1.62, .46), glyph, p))
    for x in (-.98, -.33, .33, .98):
        shell.append(k.cylinder('Reader indicator', (x, 7.77, 1.75), .12, .06,
                                p['teal'] if x < 0 else silver, 8))
    # Keep both cradle ears inside the main body and expose their pin ends.
    axle = k.cylinder('Reader axle', (0, -.29, 6.68), 1.11, 5.28, grey, 20, .1)
    axle.rotation_euler.y = pi/2
    base.append(axle)
    return base + k.transform(shell, (0, 0, 9.08), (angle, 0, 0))


def _sloped_shell(name, centre, width, depth, depth_height, slope, paint, lip=.48):
    """Chamfered extrusion with sloping upper plane and level underside."""
    x, y, z = centre
    a, b = width*.5, depth*.5
    pts = [(-a+lip, -b), (a-lip, -b), (a, -b+lip), (a, b-lip),
           (a-lip, b), (-a+lip, b), (-a, b-lip), (-a, -b+lip)]
    vs = [(x+u, y+v, z+(depth_height+slope*v if high else 0))
          for high in (0, 1) for u, v in pts]
    fs = [tuple(reversed(range(8))), tuple(range(8, 16))]
    fs.extend((j, (j+1)%8, 8+(j+1)%8, 8+j) for j in range(8))
    return k.mesh(name, vs, fs, paint)


def _paper(p):
    # Thin, two-sided winding paper leaving the thermal printer. The front
    # follows a gently curling curve so the printed slip has no angular fold.
    # Vertices run from the tear-off slot to the trailing edge.
    path = [(-.13, 0), (-.11, 1.67), (-.31, 2.84), (-.77, 3.85),
            (-1.63, 4.73), (-2.65, 5.23), (-3.76, 5.45)]
    n = len(path)
    verts = [(x, y+layer*.06, z+layer*.06) for layer in (0, 1)
             for y, z in path for x in (-2.87, 2.87)]
    # On the front, local +X leads to -Y normal for an upright strip.
    faces = []
    for i in range(0, 2*n-2, 2):
        faces.append((i, i+1, i+3, i+2))
    faces.extend(tuple(reversed(tuple(i+2*n for i in f))) for f in faces[:])
    faces.extend([(1, 0, 2*n, 2*n+1), (2*n-2, 2*n-1, 4*n-1, 4*n-2)])
    for i in range(0, 2*n-2, 2):
        faces.extend(((i, i+2, i+2*n+2, i+2*n), (i+1, i+2*n+1, i+2*n+3, i+3)))
    ob = k.mesh('Curled receipt', verts, faces, p['paper'])
    me = ob.data
    me.materials.append(p['receipt'])
    uv = me.uv_layers.new(name='Receipt')
    # The paper curves towards the customer, so the cashier reads the back face.
    for f in me.polygons[n-1:2*(n-1)]:
        f.material_index = 1
        for li, index in zip(f.loop_indices, f.vertices):
            t, s = divmod(index-2*n, 2)
            uv.data[li].uv = (1-s, t/(n-1))
    for f in me.polygons[:2*(n-1)]:
        f.use_smooth = True
    return ob



def _till(p):
    black, steel, green, shell = p['rubber'], p['steel'], p['forest'], p['biscuit']
    parts = []
    for x in (-16., 16.):
        for y in (-14., 14.):
            parts.append(k.cylinder('Drawer pad', (x, y, .42), 1.67, .84, black, 12, .14))
    parts.extend([
        k.box('Till drawer', (0, 0, 4.78), (39.60, 35.10, 7.88), green, .60, 3),
        k.box('Drawer plinth strip', (0, 0, 1.51), (39.72, 35.22, .38), steel, .14, 2),
        k.box('Drawer lid trim', (0, 0, 8.86), (39.70, 35.18, .28), p['brass'], .10),
        k.box('Drawer lid', (0, 0, 9.60), (39.46, 34.97, 1.20), shell, .42, 2),
        k.box('Drawer aperture', (0, 17.56, 5.07), (35.43, .23, 5.82), black, .11),
        k.box('Drawer handle', (0, 17.83, 5.07), (34.90, .40, 5.32), p['charcoal'], .16),
        k.box('Drawer pull', (0, 18.10, 6.82), (32.6, .58, .73), steel, .19),
        _print(k.box('Shop nameplate', (0, -17.67, 5.18), (13.91, .24, 4.98),
                     p['brass'], .10), p['badge']),
        k.box('Keypad pedestal', (0, 1.06, 10.76), (36.97, 29.65, 1.12), green, .44, 2),
        k.box('Printer housing', (-12.17, 1.06, 15.88), (12.54, 28.60, 9.12), shell, .74, 3),
        k.box('Roll cover trim', (-12.17, -3.76, 20.57), (11.94, 16.94, .26), green, .12),
        k.box('Roll cover', (-12.17, -3.76, 21.24), (11.81, 16.80, 1.08), shell, .48, 2),
        k.box('Cutter slot', (-12.17, -.74, 21.91), (7.80, .95, .26), black, .10),
        k.box('Thermal cutter', (-12.17, -.42, 22.08), (7.68, .18, .16), steel, .06),
        _sloped_shell('Keyboard case', (6.42, 4.21, 11.32), 23.66, 22.87, 6.31,
                      -.215, shell, .55),
        k.box('Keyboard back support', (6.42, -10.22, 15.76), (23.66, 6.02, 8.88), green, .33),
    ])
    lock = k.cylinder('Drawer lock', (0, 18.11, 4.56), 1.05, .19, p['chrome'], 20, .04)
    lock.rotation_euler.x = pi/2
    parts.extend([lock, k.box('Keyway', (0, 18.23, 4.56), (.21, .09, 1.18), black, .04)])
    slip = _paper(p)
    slip.location = -12.17, -.74, 21.92
    parts.append(slip)

    # Moulded bank of operator keys, facing the staff side of the counter.
    panel = [k.box('Keybank', (0, 0, .20), (21.76, 20.48, .40), black, .16)]
    rows = ['PLU', 'VAT', 'A', 'B', '£'], ['7', '8', '9', '×', '%'], ['4', '5', '6', '−', '←'], \
           ['1', '2', '3', '+', '× '], ['0', '00', '.', 'Σ', '✓']
    for j, row in enumerate(rows):
        for i, glyph in enumerate(row):
            panel.append(_key(((2-i)*4.15, (j-2)*3.89, .87), (3.68, 3.37, .94), glyph, p, True))
    parts.extend(k.transform(panel, (6.42, 4.21, 17.63), (-atan(.215), 0, 0)))
    for x, mat in [(-15., p['teal']), (-12., p['amber']), (-9., p['red'])]:
        parts.append(k.cylinder('Feed control', (x, 7.34, 20.69), .93, .50, mat, 12, .14))

    # The mast sits behind the sloping panel and supports a double-sided display.
    pole = _spin('Display mast', [(2.82, 20.20, black), (2.72, 20.79, steel),
                                  (1.30, 21.07, p['chrome']), (1.30, 26.83, black),
                                  (1.78, 26.96, black), (1.89, 27.32, black)], 18)
    pole.location = 6.42, -10.22, 0.
    parts.extend([pole, k.box('Readout housing', (6.42, -10.22, 31.03),
                              (22.54, 4.98, 7.42), green, .73, 3)])
    for sign in (-1, 1):
        bezel = k.box('VFD bezel', (6.42, -10.22+sign*2.62, 31.03), (20.76, .26, 6.11),
                      p['glass'], .11)
        parts.append(_print(bezel, p['amount'], (0, sign, 0)))
        for i in range(8):
            parts.append(k.box('Drawer vent', (sign*19.81, -8.70+i*1.65, 4.98),
                               (.16, .56, 3.71), black, .07))
    return parts



def _tray(p):
    # Two tapered walls with through-slots and a shallow stacking flange.
    # The four baskets can nest at an exact pitch of 36 mm without a solid
    # duplicate box inside. Each wall and its slot reveals are one shell.
    gaps = set()

    def perimeter(z, inset=0., openings=False):
        a, b = 17.4+.211*z-inset, 10.90+.211*z-inset
        c = 1.31-.58*inset
        ring = []
        for first, last, count in [
                ((-a+c, -b), (a-c, -b), 9), ((a, -b+c), (a, b-c), 6),
                ((a-c, b), (-a+c, b), 9), ((-a, b-c), (-a, -b+c), 6)]:
            def point(t):
                return (first[0]+t*(last[0]-first[0]), first[1]+t*(last[1]-first[1]), z)
            ring.append(point(0.))
            for i in range(count):
                if openings:
                    gaps.add(len(ring))
                ring.extend((point((i+.19)/count), point((i+.81)/count)))
            ring.append(point(1.))
        return ring

    loops = [perimeter(0.), perimeter(1.34, openings=True), perimeter(13.4),
             perimeter(17.), perimeter(17., .36), perimeter(13.4, .36),
             perimeter(1.34, .36), perimeter(.36, .36)]
    n = len(loops[0])
    vertices = [v for ring in loops for v in ring] + [(0, 0, 0), (0, 0, .36)]
    panels = []
    for i in range(n):
        j = (i+1)%n
        panels.extend(((8*n, j, i), (8*n+1, 7*n+i, 7*n+j)))
        for band in range(7):
            if band in (1, 5) and i in gaps:
                continue
            a, b = band*n+i, band*n+j
            panels.append((a, b, b+n, a+n))
        if i in gaps:
            a, b, c, d = n+i, n+j, 6*n+j, 6*n+i
            panels.extend(((a, b, c, d), (a+n, d-n, c-n, b+n),
                           (a, d, d-n, a+n), (b, b+n, c-n, c)))
    tray = k.mesh('Slotted basket', vertices, panels, p['tray'])
    # A reinforced rim carries the stack from the outside. Keep the
    # hollow opening clear of the base and walls of the basket above.
    rings = []
    for a, z in [(20.12, 13.4), (21.19, 13.4), (21.24, 13.79), (20.20, 13.79)]:
        b = a-6.50
        r = 1.75
        rings += [(x, y, z) for x, y in [(-a+r, -b), (a-r, -b), (a, -b+r), (a, b-r),
                                          (a-r, b), (-a+r, b), (-a, b-r), (-a, -b+r)]]
    strips = []
    for j in range(4):
        a, b = 8*j, (8*j+8)%32
        for i in range(8):
            t = (i+1)%8
            strips.append((a+i, a+t, b+t, b+i))
    lip = k.mesh('Stacking lip', rings, strips, p['stripe'])
    parts = [tray, lip]
    for sign in (-1, 1):
        # Steel handles lie down against opposite ends, inside the flange pitch.
        path = [(sign*x, y, 15.24) for x, y in [
            (1.3, -14.88), (1.47, -15.18), (20.00, -15.18), (21.16, -14.75),
            (21.58, -13.75), (21.58, 13.75), (21.16, 14.75), (20.00, 15.18),
            (1.47, 15.18), (1.3, 14.88)]]
        parts.append(k.tube('Folding wire', path, .154, p['chrome'], sides=6))
        grip = k.cylinder('Grip sleeve', (sign*21.58, 0., 15.24), .42, 12.03, p['rubber'], 10, .12)
        grip.rotation_euler.x = pi/2
        parts.append(grip)
        for side in (-1, 1):
            pin = k.cylinder('Bearing', (sign*1.3, side*14.66, 15.24), .59, 1.39,
                             p['charcoal'], 10)
            pin.rotation_euler.x = pi/2
            parts.append(pin)
    return parts


def _baskets(p):
    parts = []
    for i in range(4):
        parts.extend(k.transform(_tray(p), (0, 0, 3.6*i)))
    return parts


def _center(parts):
    # Pivot at the footprint centre so counter edge clearance remains
    # invariant when the cashier rotates the register.
    from mathutils import Matrix
    coords = []
    for obj in parts:
        m = Matrix.LocRotScale(obj.location, obj.rotation_euler, obj.scale)
        coords.extend(m @ v.co for v in obj.data.vertices)
    for i in (0, 1):
        axis = [v[i] for v in coords]
        offset = .5*(max(axis)+min(axis))
        for obj in parts:
            obj.location[i] -= offset
    return parts


def build():
    p = _palette()
    return {'CounterTill': _center(_till(p)), 'CardReader': _center(_reader(p)),
            'MarketScale': _scale(p), 'BasketStack': _baskets(p)}
