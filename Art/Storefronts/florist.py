"""Hand-built cut flowers for the high street, centimetres, front at -Y."""
from math import cos, sin, pi, tau, radians
from mathutils import Vector
from PIL import Image, ImageDraw

import kit as k


def _sign():
    # Paint the apron at twice its final size to preserve fine stems and serifs.
    cream, yellow, leaves = "#fff0c9", "#f5bd59", "#96c99d"
    board = Image.new("RGB", (1024, 224), "#254639")
    draw = ImageDraw.Draw(board)
    draw.rounded_rectangle((10, 10, 1013, 213), 21, outline=yellow, width=4)
    draw.rounded_rectangle((19, 19, 1004, 204), 13, outline="#a9bb80", width=2)
    draw.text((512, 98), "Fresh flowers", fill=cream, font=k.font(98, "serif_bold"), anchor="mm")
    draw.text((512, 171), "B Y   T H E   B U N C H", fill=yellow, font=k.font(25), anchor="mm")
    for side in (-1, 1):
        x = 512 + side*426
        draw.line((512+side*151, 171, 512+side*323, 171), fill=yellow, width=3)
        draw.line((x, 83, x, 174), fill=leaves, width=6)
        for d in (-1, 1):
            draw.polygon([(x, 166), (x+d*26, 143), (x+d*40, 105),
                          (x+d*13, 126), (x, 157)], fill=leaves)
        if side < 0:
            draw.polygon([(x-35, 55), (x-12, 71), (x, 37), (x+12, 71), (x+35, 55),
                          (x+32, 89), (x+20, 102), (x, 110), (x-25, 98)], fill="#f68078")
            draw.polygon([(x-17, 70), (x, 56), (x+17, 70), (x, 104)], fill="#ffac93")
        else:
            for i in range(6):
                dx, dz = int(23*cos(i*pi/3)), int(23*sin(i*pi/3))
                draw.ellipse((x+dx-17, 56+dz, x+dx+17, 90+dz), fill=cream)
            draw.ellipse((x-19, 54, x+19, 92), fill=yellow)
            draw.ellipse((x-12, 61, x+12, 85), fill="#e68932")
    return board.resize((512, 112), Image.Resampling.LANCZOS)


def _ticket(label, tint):
    ticket = Image.new("RGB", (448, 192), "#ffefce")
    d = ImageDraw.Draw(ticket)
    d.rounded_rectangle((8, 8, 439, 183), 14, outline=tint, width=7)
    d.text((224, 80), label, fill=tint, font=k.font(76, "serif_bold"), anchor="mm")
    d.line((88, 146, 360, 146), fill=tint, width=4)
    d.polygon([(224, 132), (246, 146), (224, 160), (202, 146)], fill=tint)
    return ticket.resize((224, 96), Image.Resampling.LANCZOS)


def _bench():
    frame = k.mat("FloralPine", "#577466", .55, grain="wood")
    edge = k.mat("FloralBead", "#314d45", .55, grain="wood")
    sign = k.mat("FloralApron", "#254639", .52, grain="wood", image=_sign())
    brass = k.mat("FloralTack", "#c49250", .36, .82)
    wood = [k.mat("FloralElm"+str(i), colour, .58, grain="wood")
            for i, colour in enumerate(("#ae7850", "#ba845a", "#ad754b", "#c79366"))]
    parts = []
    # The painted rails meet the inside of each leg. Projecting end grain
    # and oak pins mark the two sets of through mortises.
    for side in (-1, 1):
        for end in (-1, 1):
            x, y = 43*side, 17*end
            parts.append(k.box("Pegged leg", (x, y, 25.2), (6, 6, 50.4), frame, .3, 2, profile=.5))
            for z in (11, 44):
                parts.append(k.box("Through tenon", (46*side, y, z), (.8, 2, 4), wood[0], .12))
                peg = k.cylinder("Oak peg", (x, end*20, z), .76, .66, wood[3], 10, .06)
                peg.rotation_euler.x = pi*.5
                parts.append(peg)
        for z, h in ((44, 12.8), (11, 5)):
            parts.append(k.box("Apron", (0, 17*side, z), (80, 4, h), frame, .11))
            parts.append(k.box("Side rail", (43*side, 0, z), (4, 28, h), frame, .11))
        parts.append(k.box("Shelf cleat", (side*38, 0, 11.7), (5, 30.4, 3.6), edge, .12))
    for i in range(3):
        parts.append(k.box("Lower shelf", (0, (i-1)*11, 14.7), (79.8, 10.75, 2.4), wood[i], .08))
    for i in range(4):
        parts.append(k.box("Elm plank", (0, (i-1.5)*11.3, 52.2),
                           (100, 11.1, 3.6), wood[i], .14, 2, profile=.5))
    parts.append(k.box("Carved frame", (0, -19.84, 43), (68, 1.8, 14.8), edge, .3, 2, profile=.5))
    plaque = k.box("Flower sign", (0, -20.84, 43), (62, .38, 13.56), edge, .08)
    plaque.data.materials.append(sign)
    uv = plaque.data.uv_layers.new(name="Print")
    face = max(plaque.data.polygons, key=lambda face: -face.normal.y*face.area)
    face.material_index = 1
    for i in face.loop_indices:
        p = plaque.data.vertices[plaque.data.loops[i].vertex_index].co
        uv.data[i].uv = (float(p.x > 0), float(p.z > 0))
    parts.append(plaque)
    for x in (-32, 32):
        for z in (38.3, 47.7):
            pin = k.cylinder("Brass tack", (x, -20.71, z), .45, .36, brass, 8, .1)
            pin.rotation_euler.x = pi*.5
            parts.append(pin)
    return parts


def _loft(name, rings, paint, bands=(), *, paired=False):
    """Solid cross-sections, with the first ring's outward cap facing backwards."""
    n, count = len(rings[0]), len(rings)
    faces = []
    for row in range(count-1):
        for j in range(n):
            a, b = row*n+j, row*n+(j+1) % n
            # Give both sides of a thin, cupped surface the same diagonal.
            # Otherwise a twisted quad can pierce the opposing face on export.
            if not paired:
                faces.append((a, b, b+n, a+n))
            elif j < n//2:
                faces.extend(((a, b, b+n), (a, b+n, a+n)))
            else:
                faces.extend(((b, b+n, a+n), (b, a+n, a)))
    faces.extend((tuple(reversed(range(n))), tuple(range(n*(count-1), n*count))))
    ob = k.mesh(name, [p for ring in rings for p in ring], faces, paint, smooth=True)
    stride = 2*n if paired else n
    for material, rows in bands:
        slot = len(ob.data.materials)
        ob.data.materials.append(material)
        for row in rows:
            for j in range(stride):
                ob.data.polygons[stride*row+j].material_index = slot
    for cap in ob.data.polygons[-2:]:
        cap.use_smooth = False
    return ob


def _circle(side_count, radius, height):
    return [(radius*sin(tau*i/side_count), -radius*cos(tau*i/side_count), height)
            for i in range(side_count)]


def _pail(tulips):
    if tulips:
        body = k.mat("FloralTeal", "#245b63", .26, .14)
        rim = k.mat("FloralCream", "#e4d8b8", .32, .16)
        stamp = k.mat("FloralTulipTicket", "#ffefce", .62, image=_ticket("Tulips", "#7a223c"))
        width, height = 1., 1.
    else:
        body = k.mat("FloralZinc", "#a7b5b6", .51, .74, grain="skin")
        rim = k.mat("FloralSeam", "#73868e", .37, .74)
        stamp = k.mat("FloralDaffodilTicket", "#ffefce", .62, image=_ticket("Daffodils", "#204e49"))
        width, height = .93, 1.09
    wire = k.mat("FloralWire", "#89908f", .34, .81)
    grip = k.mat("FloralBeech", "#ad6b41", .45, grain="wood")
    water = k.mat("FloralWater", "#354e47", .14)
    # Spun foot, tapered outer and inner walls and a folded top lip.
    profile = [(10.1, 0), (10.4, .27), (10.4, 1.12), (10, 1.4),
               (10.42, 4.9), (11.02, 9.9), (12.15, 19.35),
               (12.41, 19.56), (12.44, 19.91), (12.24, 20.1),
               (12.92, 25.8), (13.42, 26.06), (13.42, 26.7), (13.1, 27),
               (12.69, 27), (12.5, 26.72), (12.54, 25.8), (9.5, .55)]
    shell = _loft("Rolled pail", [_circle(36, r*width, z*height) for r, z in profile], body,
                  [(rim, (0, 1, 2, 6, 7, 8, 10, 11, 12, 13, 14, 15))])
    # Print directly on the conical surface. Six of its faces form the label.
    mesh = shell.data
    mesh.materials.append(stamp)
    uv = mesh.uv_layers.new(name="Print")
    for panel in range(6):
        face = mesh.polygons[36*4 + (panel-3) % 36]
        face.material_index = 2
        for j, li in enumerate(face.loop_indices):
            uv.data[li].uv = ((panel+int(j in (1, 2)))/6, float(j >= 2))
    parts = [shell, k.cylinder("Water", (0, 0, 18.4*height), 11.74*width, .2, water, 36)]
    for s in (-1, 1):
        rivet = k.cylinder("Bail rivet", (s*13.53*width, 0, 23*height),
                           .97, 2.8*width, wire, 10, .14)
        rivet.rotation_euler.y = pi*.5
        parts.append(rivet)
    # Drop the bail over the front. The grip is turned on the straight section.
    arc = []
    for s in (-1, 1):
        angles = range(7) if s < 0 else reversed(range(7))
        for i in angles:
            a = radians(12*i)
            arc.append((s*14.5*width*cos(a), -14.5*width*sin(a), 23*height-6.6*sin(a)))
    parts.append(k.tube("Wire bail", arc, .22, wire))
    handle = _loft("Beech grip", [_circle(10, r, x) for x, r in (
        (-3.8, .68), (-3.6, .91), (-2.9, .91), (-2.76, .8), (2.76, .8),
        (2.9, .91), (3.6, .91), (3.8, .68))], grip)
    handle.rotation_euler.y = pi*.5
    handle.location = (0, arc[6][1], arc[6][2])
    parts.append(handle)
    return parts


def _frame(axis):
    # Form a local basis from the tangent at the top of each curved stem.
    across = Vector((0., 0., 1.)).cross(axis).normalized()
    return across, axis.cross(across)


def _blade(name, path, widths, span, paint, curve):
    """A solid tapered leaf or petal with a shallow longitudinal crease."""
    rings = []
    for i, (p, w) in enumerate(zip(path, widths, strict=True)):
        travel = (path[min(i+1, len(path)-1)] - path[max(0, i-1)]).normalized()
        normal = travel.cross(span).normalized()
        sideways = normal.cross(travel)
        section = ((-1, -1), (0, -1), (1, -1), (1, 1), (0, 1), (-1, 1))
        rings.append([p+u*w*sideways+(v*.032-curve*w*(1-abs(u)))*normal for u, v in section])
    blade = _loft(name, rings, paint)
    for i, poly in enumerate(blade.data.polygons):
        if i % 6 in (2, 5):
            poly.use_smooth = False
    return blade


def _tulip(base, axis, phase, size, colour, heart):
    u, v = _frame(axis)
    dark, mid, tip = colour
    pieces = [k.tube("Pistil", (base, base+axis*(3.4*size)), .17, heart)]
    # Two whorls of three cupped petals. A closed outer and inner arc gives
    # each petal its own thickness and catches the light inside the cup.
    for i in range(6):
        angle = phase + i*pi/3
        scale = size*(1 if i % 2 else .84)
        length = size*(1+.075*sin(angle*5)+.032*cos(i*2))
        flare = .4*sin(3*phase)+.21*cos(i+phase)
        rings = []
        for z, radius, spread in ((0, .19, 34), (.85, 1.76, 56), (2.5, 2.47, 58),
                                  (4.6, 2.37, 51), (5.65, 2.12+flare*.56, 36),
                                  (6.2, 1.87+flare, 6)):
            row = []
            for s in (1, -1):
                for j in (-3*s, -s, s, 3*s):
                    a = angle+radians(spread)*j/3
                    r = scale*radius+s*.036
                    lift = z*length-.15*(j/3)**2*sin(pi*z/6.2)
                    row.append(base+r*(cos(a)*u+sin(a)*v)+lift*axis)
            rings.append(row)
        petal = _loft("Tulip petal", rings, mid, [(dark, (0,)), (tip, (4,))], paired=True)
        for j, poly in enumerate(petal.data.polygons):
            if (j//2) % 8 in (3, 7):
                poly.use_smooth = False
        pieces.append(petal)
    return pieces


def _daffodil(base, axis, phase, size, colour, heart):
    u, v = _frame(axis)
    cream, gold, orange = colour
    parts = [k.tube("Anther", (base, base+axis*(1.72*size)), .19, heart)]
    for i in range(6):
        theta = phase+i*pi/3
        ray = cos(theta)*u+sin(theta)*v
        span = axis.cross(ray)
        length = size*(1+.07*cos(phase*3+i))
        # Keep the outer three tepals slightly behind the inner three.
        path = [base+length*(ray*r+axis*(h-r*(i % 2)*.11))
                for r, h in ((0, .04), (1.4, .34), (2.72, .52), (3.66, .32), (4.2, -.09))]
        widths = (.1, .69*size, 1.29*size, .95*size, .11)
        parts.append(_blade("Daffodil petal", path, widths, span, cream, .18))
    rings = []
    for z, r, ripple in ((-.04, .48, 0), (.86, 1., .04), (2.25, 1.3, .12),
                         (3.03, 1.9, .2), (3.12, 1.81, .2), (2.23, 1.14, .12),
                         (.92, .89, .04), (.28, .45, 0)):
        ring = []
        for j in range(12):
            a = tau*j/12+phase
            fold = ripple*(1 if j % 2 else -1)
            ring.append(base+size*((r+fold)*(cos(a)*u+sin(a)*v)+(z-fold)*axis))
        rings.append(ring)
    parts.append(_loft("Fluted trumpet", rings, gold, [(orange, (2, 3, 4, 6))]))
    return parts


# x, y, height at the base of the bloom, bearing and tilt in degrees, size
# and cultivar. The taller stems sit back from the shop window.
TULIPS = (
    (-12, -6, 42, -140, 37, .96, 0), (-7, -11, 46, -107, 26, 1., 2),
    (1, -12, 41, -87, 39, 1.12, 1), (9, -10, 44, -53, 24, .93, 0),
    (13, -2, 47, -12, 31, 1.1, 2), (11, 6, 43.5, 24, 33, 1., 0),
    (4, 12, 48, 88, 18, .93, 1), (-6, 11, 46, 124, 28, 1., 2),
    (-12.5, 4, 50, 159, 39, .97, 1), (-3, -4, 51, -132, 26, 1.07, 0),
    (5, -2, 49, -61, 22, .97, 1), (2, 6, 53, 26, 20, 1.04, 0),
    (-6, 4, 52, 161, 14, .97, 2), (1, 0, 55, -89, 6, 1.04, 1),
)
DAFFODILS = (
    (-11.5, -6, 49, -133, 63, .94, 1), (-6, -11, 43, -115, 51, 1., 0),
    (2, -12, 48, -82, 76, 1.13, 0), (10, -8, 44, -48, 58, 1.05, 1),
    (12.8, .6, 53, -23, 63, 1.07, 0), (10, 8, 47, 27, 51, .97, 0),
    (3, 12, 52, 98, 58, 1., 1), (-6, 10, 47, 122, 67, 1., 0),
    (-12.5, 3, 54, 193, 49, 1.04, 0), (-4.3, -4, 56, -107, 65, 1.1, 1),
    (5, -3, 53, -63, 66, 1., 0), (3, 5, 59, -44, 33, 1., 1),
    (-6, 4, 59, -135, 29, .93, 0), (.3, .8, 46, 66, 29, .95, 0),
)

# Turn individual leaves through the gaps between neighbouring flowers.
# Index is the cut stem in the arrangement, then left and right offsets in degrees.
TULIP_TURNS = {0: (0, -16), 1: (40, 0), 4: (16, 0), 5: (16, 0), 11: (8, 0),
               12: (48, 0), 13: (32, -8)}
DAFFODIL_TURNS = {0: (0, 32), 2: (0, 8), 3: (8, 0), 4: (8, 0), 7: (0, 8),
                  8: (0, 16), 9: (-8, 0), 11: (16, -8), 13: (-48, 0)}


def _bouquet(tulips):
    def mat(label, shade):
        return k.mat("Floral"+label, shade, .56, grain="fine")

    stem = mat("Stem", "#739744")
    green = (mat("Sage", "#619165"), mat("Leaf", "#3d7145"), mat("New", "#87ac57"))
    heart = mat("Pollen", "#ffe47c")
    if tulips:
        colours = ((mat("Ruby", "#a12041"), mat("Red", "#df2144"), mat("Scarlet", "#ff535d")),
                   (mat("Rose", "#ca365e"), mat("Pink", "#f57389"), mat("Blush", "#ffa9ac")),
                   (mat("Coral", "#e54532"), mat("Apricot", "#ff7547"), mat("Peach", "#ffa761")))
    else:
        gold = mat("Gold", "#ffb41a")
        colours = ((mat("Lemon", "#ffda30"), gold, mat("Amber", "#ed7218")),
                   (mat("Ivory", "#fff3cd"), mat("Butter", "#ffda48"), gold))

    parts = _pail(tulips)
    for i, (x, y, z, bearing, tilt, scale, cultivar) in enumerate(TULIPS if tulips else DAFFODILS):
        phase = i*2.4+.27
        a, b = radians(bearing), radians(tilt)
        axis = Vector((cos(a)*sin(b), sin(a)*sin(b), cos(b)))
        base = Vector((x, y, z))
        # The cut end is submerged. The last section bends to carry the head.
        path = [Vector((x*.37, y*.37, 17)), Vector((x*.52, y*.52, 26)),
                Vector((x*.71+cos(phase), y*.71+sin(phase), z*.72)),
                base-axis*2.86, base+axis*.32]
        parts.append(k.tube("Stem", path, .31 if tulips else .27, stem, 5))
        head = _tulip if tulips else _daffodil
        parts.extend(head(base, axis, phase, scale, colours[cultivar], heart))
        turns = (TULIP_TURNS if tulips else DAFFODIL_TURNS).get(i, (0, 0))
        for sign, turn in zip((-1, 1), turns):
            angle = a+sign*(.68+.38*sin(phase))+radians(turn)
            ray = Vector((cos(angle), sin(angle), 0))
            up = Vector((0., 0., 1.))
            attachment = path[1].lerp(path[2], .1 if sign < 0 else .31)
            length = (z-attachment.z)*(.76+.15*cos(phase+sign))
            if sign < 0:
                trim = {3: .89, 4: .89} if tulips else {11: .73, 13: .89}
                length *= trim.get(i, 1.)
            breadth = (2.08 if tulips else .85)*(1+.2*sin(phase-sign))
            spread = 8.6+2.75*sin(phase+sign)
            blade = [attachment+up*(h*length)+ray*(r*spread) for h, r in (
                (0, 0), (.27, .13), (.63, .3), (.87, .53), (.99, .84), (.97, 1))]
            widths = [.12, breadth*.61, breadth, breadth*.73, breadth*.36, .045]
            parts.append(_blade("Lance leaf", blade, widths, up.cross(ray), green[(i+sign) % 3], .29))
    # Keep the silhouette centred on its placement pivot despite the asymmetric stems.
    for axis in (0, 1):
        values = [v.co[axis] for ob in parts if ob.name.startswith(("Lance leaf", "Stem",
                  "Tulip petal", "Daffodil petal", "Fluted trumpet")) for v in ob.data.vertices]
        for ob in parts:
            ob.location[axis] -= (min(values)+max(values))*.5
    return parts


def build():
    return {"FloristBench": _bench(), "TulipBucket": _bouquet(True),
            "DaffodilBucket": _bouquet(False)}
