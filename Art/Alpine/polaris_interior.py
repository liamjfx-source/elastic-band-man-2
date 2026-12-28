"""High Ridge POLARIS Bhe 4/6 passenger fittings for Blender, metres.

The operator specifies 104 seats, two wheelchair places, low-floor entrances,
multi-purpose storage and two power outlets per four-seat compartment. The
distribution, geometry and upholstery below are original visual estimates.
The openings and floor levels come from the companion carbody. No floor,
ceiling, door, glazing or reference imagery is included here.

The fittings illustrate an unoccupied saloon. Clearances are checks against
the art model only. No vehicle accessibility certification or electrical
functionality is implied.
"""
from math import cos, pi, sin, tau

import bpy
from mathutils import Vector


MAIN = .82
LOW = .58
FIRST = 7.34
PITCH = 1.421
SEATS = (.544, .989)
FINISHES = {
    # Base colour (sRGB), roughness, metalness.
    "graphite": ("27343C", .47, .23),
    "rubber": ("151E23", .68, .01),
    "alloy": ("A9B9BE", .28, .74),
    "silver": ("DDE6E5", .245, .70),
    "shell": ("D9D3C6", .39, .04),
    "cloth": ("22445A", .84, 0.),
    "weave": ("396879", .79, 0.),
    "leather": ("A73320", .47, .02),
    "piping": ("E4773B", .40, .03),
    "amber": ("F6A823", .34, .13),
    "oak": ("BA8151", .48, .06),
    "azure": ("1266A9", .40, .09),
    "ivory": ("F9F5E6", .37, .06),
    "case": ("257C74", .35, .13),
    "lamp": ("FFEDCA", .32, 0.),
}


def _materials():
    def srgb(v):
        t = v/255
        return t/12.92 if t <= .04045 else ((t+.055)/1.055)**2.4

    paints = {}
    for key, (code, rough, metal) in FINISHES.items():
        name = "P.interior."+key
        paint = bpy.data.materials.get(name)
        if paint is None:
            paint = bpy.data.materials.new(name)
            paint.diffuse_color = [srgb(v) for v in bytes.fromhex(code)]+[1.]
            paint.roughness, paint.metallic = rough, metal
            paint.use_nodes = True
            shader = paint.node_tree.nodes.get("Principled BSDF").inputs
            shader["Base Color"].default_value = paint.diffuse_color
            shader["Roughness"].default_value = rough
            shader["Metallic"].default_value = metal
            if key in ("cloth", "weave"):
                shader["Sheen Weight"].default_value = .23
            elif key == "lamp":
                shader["Emission Color"].default_value = paint.diffuse_color
                shader["Emission Strength"].default_value = 1.6
        paints[key] = paint
    return paints


class _Group:
    """A mesh per service zone. Local X can face either end, +Y to window."""

    def __init__(self, half, side, label):
        self.half, self.side = half, side
        section = "A" if half > 0 else "B"
        window = "port" if side > 0 else "starboard"
        self.label = f"Interior{section} / {label} {window}"
        self.vertices, self.faces, self.paints, self.smooth = [], [], [], []
        self.count = 0
        self.station()

    def station(self, x=0., facing=1):
        self.origin = self.half*x
        self.direction = self.half*facing

    def _face(self, ids, paint, smooth=False):
        self.faces.append(ids if self.direction == self.side else ids[::-1])
        self.paints.append(paint)
        self.smooth.append(smooth)

    def _loft(self, rows, colours, smooth=False):
        n = len(rows[0])
        for j, row in enumerate(rows):
            start = len(self.vertices)
            self.vertices.extend((self.origin+self.direction*x, self.side*y, z)
                                 for x, y, z in row)
            if j:
                for k in range(n):
                    a, b = start+k, start+(k+1) % n
                    self._face((a-n, b-n, b, a), colours[j], smooth)
            else:
                self._face(tuple(reversed(range(start, start+n))), colours[0])
        self._face(tuple(range(start, start+n)), colours[-1])

    def shaped(self, y, profile, soft=False):
        """Horizontal sections of a tapered/reclining upholstered part."""
        rings = []
        for z, x, length, width, cut, _ in profile:
            a, b = length*.5, width*.5
            if cut:
                if not 0 < cut < min(a, b):
                    raise ValueError("Incorrect seat corner")
                outline = [(-a+cut, -b), (a-cut, -b), (a, -b+cut), (a, b-cut),
                           (a-cut, b), (-a+cut, b), (-a, b-cut), (-a, -b+cut)]
            else:
                outline = [(-a, -b), (a, -b), (a, b), (-a, b)]
            rings.append([(x+u, y+v, z) for u, v in outline])
        self._loft(rings, [row[-1] for row in profile], soft)

    def plate(self, x, y, z, length, width, height, paint, cut=0.):
        self.shaped(y, [(v, x, length, width, cut, paint) for v in (z, z+height)])

    def bar(self, a, b, radius, paint, sides=8):
        a, b = Vector(a), Vector(b)
        axis = (b-a).normalized()
        u = axis.orthogonal().normalized()
        v = axis.cross(u)
        shape = [(u*cos(i*tau/sides)+v*sin(i*tau/sides))*radius for i in range(sides)]
        self._loft([[p+w for w in shape] for p in (a, b)], [paint, paint], True)

    def link(self, paints):
        mesh = bpy.data.meshes.new(self.label)
        mesh.from_pydata(self.vertices, [], self.faces)
        indices = {k: i for i, k in enumerate(dict.fromkeys(self.paints))}
        for k in indices:
            mesh.materials.append(paints[k])
        mesh.polygons.foreach_set("material_index", [indices[k] for k in self.paints])
        mesh.polygons.foreach_set("use_smooth", self.smooth)
        mesh.update()
        obj = bpy.data.objects.new(self.label, mesh)
        bpy.context.collection.objects.link(obj)
        obj["seat_count"] = self.count
        obj["wheelchair_places"] = int("Wheelchair" in self.label)
        return obj


def _seat(g, y):
    # Separate back shell, recessed woven front, leather head pad and a
    # waterfall cushion with contrast welt. Inclination follows the back pan.
    g.shaped(y, [(1.148, .112, .090, .415, .017, "graphite"),
                 (1.255, .113, .094, .438, .022, "shell"),
                 (1.840, .053, .074, .417, .021, "shell"),
                 (1.969, .045, .054, .365, .015, "shell")])
    g.shaped(y, [(1.258, .187, .076, .383, .031, "cloth"),
                 (1.408, .180, .088, .413, .039, "cloth"),
                 (1.660, .149, .080, .403, .030, "cloth"),
                 (1.681, .147, .080, .403, .030, "weave"),
                 (1.805, .134, .074, .390, .030, "cloth"),
                 (1.841, .125, .080, .368, .028, "weave")], True)
    g.shaped(y, [(1.841, .116, .077, .350, .026, "leather"),
                 (1.875, .112, .104, .391, .039, "leather"),
                 (1.884, .111, .104, .391, .039, "piping"),
                 (2.014, .091, .118, .374, .042, "leather"),
                 (2.044, .088, .083, .316, .032, "leather")], True)
    g.shaped(y, [(1.148, .331, .390, .410, .034, "graphite"),
                 (1.189, .346, .432, .434, .045, "graphite"),
                 (1.198, .346, .432, .434, .045, "piping"),
                 (1.247, .345, .430, .435, .048, "cloth"),
                 (1.277, .328, .377, .401, .041, "weave")], True)
    g.count += 1


def _double(g, x, facing):
    g.station(x, facing)
    # Cantilever frame and floor plinth carry a pair of seats.
    g.plate(.245, .818, MAIN, .282, .339, .019, "rubber", .034)
    g.shaped(.818, [(.839, .248, .202, .251, .022, "graphite"),
                    (1.040, .196, .112, .142, .018, "alloy"),
                    (1.095, .236, .181, .224, .020, "graphite")])
    g.plate(.246, .740, 1.095, .281, .955, .053, "graphite", .012)
    for y in SEATS:
        _seat(g, y)
    # Aisle pass-through hand grip and a folding armrest on an alloy hinge.
    g.plate(.186, .291, 1.148, .043, .029, .283, "alloy")
    g.plate(.329, .291, 1.431, .345, .046, .043, "graphite", .014)
    g.plate(.329, .291, 1.474, .331, .045, .012, "rubber", .013)
    g.bar((.186, .262, 1.448), (.186, .269, 1.448), .015, "silver")
    g.bar((.055, .351, 1.771), (.055, .290, 1.771), .015, "amber")
    g.bar((.055, .290, 1.771), (.042, .290, 1.934), .015, "amber")
    g.bar((.042, .290, 1.934), (.042, .385, 1.934), .015, "amber")


def _table(g, x):
    """A side shelf and paired power outlets between facing doubles."""
    g.station(x)
    g.plate(0., 1.168, MAIN, .191, .101, .022, "graphite", .009)
    g.plate(0., 1.171, .842, .130, .061, .606, "alloy")
    g.plate(0., 1.116, 1.305, .181, .049, .097, "graphite", .011)
    for dx in (-.043, .043):
        g.bar((dx, 1.092, 1.354), (dx, 1.085, 1.354), .032, "silver", 10)
        g.bar((dx, 1.085, 1.354), (dx, 1.082, 1.354), .024, "rubber", 10)
    g.plate(0., 1.035, 1.448, .323, .364, .023, "graphite", .039)
    g.plate(0., 1.035, 1.471, .319, .360, .013, "oak", .037)


def _seating(half, side, outer):
    g = _Group(half, side, "Panorama" if outer else "Inner")
    if outer:
        _double(g, 7.294, -1)
        for bay in range(5):
            x = FIRST+bay*PITCH
            _double(g, x+.027, 1)
            _double(g, x+PITCH-.027, -1)
            _table(g, x+PITCH*.5)
    elif half == side:
        _double(g, .526, 1)
    else:
        for x in (1.097, 1.943, 2.789):
            _double(g, x, -1)
    return g


def _entry(half, side):
    """Paired free-standing assist rails on the level vestibule landings."""
    g = _Group(half, side, "Entry")
    for x in (3.845, 5.855):
        for y in (.626, 1.150):
            g.bar((x, y, LOW), (x, y, .601), .057, "graphite", 12)
            g.bar((x, y, .601), (x, y, .639), .036, "alloy", 10)
            g.bar((x, y, .639), (x, y, 2.143), .021, "amber", 10)
            for z in (.957, 1.771, 1.936):
                g.bar((x, y, z), (x, y, z+.031), .023, "graphite")
        for z in (1.503, 2.143):
            g.bar((x, .626, z), (x, 1.150, z), .021, "amber", 10)
            for y in (.626, 1.150):
                g.bar((x, y, z-.030), (x, y, z+.024), .026, "alloy")
    return g


def _wheelchair(half):
    """One unobstructed flat bay on each car, opposite the three doubles."""
    g = _Group(half, half, "Wheelchair")
    for x in (1.422, 2.925):
        g.plate(x, 1.174, MAIN, .116, .090, .020, "graphite", .012)
        g.bar((x, 1.17, .840), (x, 1.17, 1.647), .022, "alloy", 10)
    g.bar((1.422, 1.17, 1.647), (2.925, 1.17, 1.647), .021, "amber", 10)
    for x in (1.422, 2.925):
        g.bar((x, 1.17, 1.618), (x, 1.17, 1.671), .026, "graphite", 10)
    # High-contrast wheelchair pictogram on both sides of the enamel panel.
    g.station(2.188)
    for dx in (-.111, .111):
        g.plate(dx, 1.168, 1.616, .045, .050, .071, "graphite", .007)
    g.plate(0., 1.168, 1.668, .340, .027, .341, "azure", .007)
    for direction in (-1, 1):
        y = 1.168+direction*.0135
        g.bar((-.043, y, 1.949), (-.043, y+direction*.008, 1.949), .024, "ivory", 14)
        for a, b in [((-.048, 1.911), (-.023, 1.808)),
                     ((-.032, 1.869), (.039, 1.869)),
                     ((-.027, 1.808), (.060, 1.808)),
                     ((.060, 1.808), (.106, 1.737)),
                     ((.103, 1.737), (.127, 1.749))]:
            g.bar((a[0], y, a[1]), (b[0], y, b[1]), .010, "ivory", 6)
        arc = [(-.033+.074*cos(a), y, 1.791+.074*sin(a))
               for a in [pi*(.62+i*.095) for i in range(14)]]
        for a, b in zip(arc, arc[1:]):
            g.bar(a, b, .009, "ivory", 6)
    return g


def _case(g, x, length, colour):
    """Ribbed travel case with two webbing straps and a recessed handle."""
    g.station(x)
    g.shaped(.996, [(2.597, 0., length-.052, .273, .041, "rubber"),
                    (2.617, 0., length, .308, .049, colour),
                    (2.681, 0., length, .308, .049, colour),
                    (2.695, 0., length, .308, .049, "graphite"),
                    (2.789, 0., length, .308, .049, colour),
                    (2.813, 0., length-.050, .265, .041, colour)])
    for dx in (-.28*length, .28*length):
        g.plate(dx, .996, 2.613, .029, .315, .205, "rubber", .004)
        g.plate(dx, 1.155, 2.722, .042, .008, .046, "silver")
    for dx in (-.110, -.055, 0., .055, .110):
        g.plate(dx, .996, 2.813, .018, .222, .007, colour, .007)
    for dx in (-.062, .062):
        g.plate(dx, 1.163, 2.675, .017, .026, .036, "alloy")
    g.plate(0., 1.181, 2.683, .142, .014, .024, "graphite")


def _duffel(g, x, colour):
    """Soft weekend bag, contrasting end piping and two carry handles."""
    g.station(x)
    g.shaped(.996, [(2.597, 0., .532, .241, .067, "rubber"),
                    (2.624, 0., .599, .304, .081, colour),
                    (2.713, 0., .632, .311, .090, colour),
                    (2.770, 0., .610, .274, .083, colour),
                    (2.815, 0., .564, .174, .072, colour),
                    (2.831, 0., .530, .060, .024, "graphite")], True)
    for sign in (-1, 1):
        y = .996+sign*.153
        for dx in (-.136, .136):
            g.plate(dx, y, 2.647, .034, .015, .088, "graphite", .006)
            g.plate(dx, y, 2.719, .040, .018, .017, "alloy", .006)
            g.bar((dx, y, 2.733), (dx*.66, y-sign*.043, 2.879), .010, "rubber")
        g.bar((-.091, y-sign*.043, 2.879), (.091, y-sign*.043, 2.879), .013, "graphite")


def _skis(g, x, finish):
    """Two shaped, bound skis on foam sleepers with raised tips and tails."""
    g.station(x)
    # Station, half width, bottom rise and enamel of the topsheet.
    profile = [(-.862, .042, .041, finish), (-.843, .058, .023, finish),
               (-.781, .061, .005, finish), (-.697, .060, 0., "ivory"),
               (-.656, .059, 0., finish), (-.601, .058, 0., "ivory"),
               (-.476, .055, 0., finish), (-.319, .049, .004, finish),
               (.016, .043, .009, "graphite"), (.382, .050, .003, finish),
               (.532, .057, 0., finish), (.658, .064, 0., "ivory"),
               (.726, .066, .006, finish), (.790, .065, .021, "ivory"),
               (.844, .049, .054, finish), (.869, .019, .085, finish)]
    for dx in (-.525, .574):
        g.plate(dx, .997, 2.597, .074, .327, .047, "graphite", .008)
        g.plate(dx, .997, 2.663, .035, .327, .013, "rubber")
        for edge in (.839, 1.155):
            g.plate(dx, edge, 2.641, .035, .013, .023, "rubber")
        g.plate(dx, 1.161, 2.656, .043, .011, .023, "alloy")
    for y in (.917, 1.077):
        rows = []
        for t, r, rise, _ in profile:
            z = 2.644+rise
            rows.append([(t, y-r, z), (t, y+r, z), (t, y+r, z+.019), (t, y-r, z+.019)])
        g._loft(rows, [station[-1] for station in profile])
        # Toe and heel pieces ride the arch, clear of the binding opposite.
        for sign in (-1, 1):
            anchor = .184*sign
            g.plate(anchor, y, 2.667, .141, .072, .016, "graphite", .013)
            g.plate(anchor, y, 2.683, .114, .067, .025, "alloy", .017)
            g.plate(anchor+.028*sign, y, 2.708, .058, .071, .036, "rubber", .014)
            g.plate(anchor+.023*sign, y, 2.744, .059, .065, .009, finish, .011)


def _rack(half, side):
    """Open luggage shelves, bracketed clear of the panoramic windows."""
    g = _Group(half, side, "Luggage")
    for j in range(6):
        x = FIRST+j*PITCH
        g.plate(x, 1.185, MAIN, .052, .072, .024, "graphite", .008)
        g.plate(x, 1.185, .844, .034, .040, 1.691, "alloy")
        g.plate(x, 1.006, 2.535, .050, .416, .033, "silver", .011)
        g.bar((x, 1.185, 2.338), (x, .934, 2.549), .015, "alloy")
    midpoint = FIRST+2.5*PITCH
    run = 5*PITCH+.049
    for y in (.846, .922, 1.007, 1.092, 1.166):
        g.plate(midpoint, y, 2.568, run, .061, .029, "alloy", .009)
    for y in (.802, 1.211):
        g.plate(midpoint, y, 2.568, run, .024, .083, "graphite")
        g.plate(midpoint, y, 2.651, run, .025, .017, "oak")
    # Warm-white luggage-strip lenses seated between the metal brackets.
    for i in range(5):
        g.plate(FIRST+(i+.5)*PITCH, .837, 2.554, PITCH-.105, .034, .014, "lamp")
    offset = (.285 if side == half else -.196) + (.087 if half < 0 else 0.)
    _case(g, 8.35+offset, .526, "case" if side == half else "leather")
    _duffel(g, 11.47-offset, "oak" if side > 0 else "leather")
    _case(g, 13.73+offset, .579, "azure" if side == half else "case")
    if side == half:
        _skis(g, 9.891, "piping" if half == 1 else "amber")
    return g


def build():
    """Create both saloons in the active collection in railhead coordinates."""
    paints = _materials()
    groups = []
    for half in (1, -1):
        for side in (-1, 1):
            groups.extend((_seating(half, side, True), _seating(half, side, False),
                           _entry(half, side), _rack(half, side)))
        groups.append(_wheelchair(half))
    return [g.link(paints) for g in groups]
