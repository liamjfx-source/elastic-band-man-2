"""POLARIS Bhe 4/6 running gear for Blender. Metres, X along the rails, railhead Z=0.

The Gornergrat Railway factsheet gives a 34.6 m unit, 1 m gauge, two powered
two-axle bogies with four driving cogs, one running bogie with two axles and
one additional brake cog, and automatic coupling. The axle stations, spring
and gearbox layouts, wheel profile, brake pinion location and coupling details
below are visual estimates for the model, not manufacturer drawings. The rack
dimensions are a shared track interface. No rail or source image is embedded.
"""
from math import cos, pi, sin, tau


PITCH = .120
TEETH = 16
PITCH_RADIUS = PITCH*TEETH/tau
AXLE_Z = PITCH_RADIUS + .0475
STATIONS = (("DriveA", 13.15), ("DriveB", -13.15), ("Jacobs", 0.))

# Hex sRGB, roughness, metallic. Common to the entire train undercarriage.
FINISHES = {
    "frame": ("394149", .52, .48),
    "case": ("56616a", .45, .56),
    "metal": ("8f979b", .37, .76),
    "turned": ("c2c9ca", .24, .88),
    "rubber": ("24262a", .76, .02),
    "black": ("151a20", .54, .24),
    "bronze": ("ac7d45", .38, .76),
    "amber": ("eea124", .43, .16),
    "red": ("aa372c", .45, .24),
}


def _materials(bpy):
    def linear(value):
        x = value/255.
        return x/12.92 if x <= .04045 else ((x+.055)/1.055)**2.4

    result = {}
    for key, (hex_rgb, rough, metal) in FINISHES.items():
        name = "P.ch."+key
        mat = bpy.data.materials.get(name)
        if mat is None:
            mat = bpy.data.materials.new(name)
            mat.use_nodes = True
            mat.diffuse_color = [linear(v) for v in bytes.fromhex(hex_rgb)] + [1.]
            mat.roughness, mat.metallic = rough, metal
            shader = mat.node_tree.nodes.get("Principled BSDF")
            shader.inputs["Base Color"].default_value = mat.diffuse_color
            shader.inputs["Roughness"].default_value = rough
            shader.inputs["Metallic"].default_value = metal
        result[key] = mat
    return result


class _Assembly:
    """Consolidate closed parts at a shared mechanical pivot without scene operators."""

    def __init__(self):
        self.vertices, self.faces, self.slots, self.smooth = [], [], [], []

    def _face(self, indices, slot, smooth=False):
        self.faces.append(indices)
        self.slots.append(slot)
        self.smooth.append(smooth)

    def _loft(self, rings, slots, *, closed=False, smooth=False, caps=None, open_ends=False):
        # Each section winds counterclockwise looking back along the extrusion.
        n, start = len(rings[0]), len(self.vertices)
        self.vertices.extend(p for ring in rings for p in ring)
        for i in range(len(rings) if closed else len(rings)-1):
            a, b = start+i*n, start+((i+1) % len(rings))*n
            for j in range(n):
                k = (j+1) % n
                self._face((a+j, a+k, b+k, b+j), slots[i], smooth)
        if not (closed or open_ends):
            last = start+n*(len(rings)-1)
            self._face(tuple(reversed(range(start, start+n))), caps[0] if caps else slots[0])
            self._face(tuple(range(last, last+n)), caps[1] if caps else slots[-1])

    def turn(self, centre, axis, profile, n=16, *, hand=1, annular=False):
        """Lathe profile tuples give axial offset, radius and incoming finish."""
        x, y, z = centre
        circle = [(cos(tau*j/n), sin(tau*j/n)) for j in range(n)]
        rings = []
        for offset, r, _ in profile:
            d = hand*offset
            if axis == "x":
                ring = [(x+d, y+r*u, z+hand*r*v) for u, v in circle]
            elif axis == "y":
                ring = [(x+r*u, y+d, z-hand*r*v) for u, v in circle]
            elif axis == "z":
                ring = [(x+r*u, y+hand*r*v, z+d) for u, v in circle]
            else:
                raise ValueError(axis)
            rings.append(ring)
        paints = [p[2] for p in profile]
        self._loft(rings, paints[1:]+paints[:1], closed=annular, smooth=True,
                   caps=(paints[0], paints[-1]))

    def cylinder(self, centre, axis, radius, length, mat, n=12):
        self.turn(centre, axis, [(-length*.5, radius, mat), (length*.5, radius, mat)], n)

    def tube(self, points, radius, mat, n=6):
        from mathutils import Vector
        path = [Vector(p) for p in points]
        section = [(radius*cos(tau*j/n), radius*sin(tau*j/n)) for j in range(n)]
        rings = []
        side = None
        for i, p in enumerate(path):
            tangent = (path[min(i+1, len(path)-1)]-path[max(i-1, 0)]).normalized()
            if side is None or abs(tangent.dot(side)) > .995:
                side = Vector((0, 0, 1) if abs(tangent.z) < .94 else (0, 1, 0))
            up = tangent.cross(side).normalized()
            side = up.cross(tangent)
            rings.append([tuple(p+u*side+v*up) for u, v in section])
        self._loft(rings, [mat]*(len(path)-1), smooth=True)

    def plate(self, xz, y, width, mat):
        # A shaped steel cheek or gusset extruded across the track.
        if sum(a*d-b*c for (a, b), (c, d) in zip(xz, xz[1:]+xz[:1])) < 0.:
            xz = xz[::-1]
        self._loft([[(x, y+t*width, z) for x, z in xz] for t in (.5, -.5)], [mat])

    def box(self, centre, size, mat, bevel=0.):
        x, y, z = centre
        a, b, c = (v*.5 for v in size)
        if not bevel:
            self.plate([(x-a, z-c), (x+a, z-c), (x+a, z+c), (x-a, z+c)], y, 2*b, mat)
            return
        d = min(bevel, .82*min(a, b, c))
        rings = []
        for offset, cut in ((b, d*.68), (b-d, 0.), (-b+d, 0.), (-b, d*.68)):
            u, v, r = a-cut, c-cut, d-cut
            rings.append([(x+dx, y+offset, z+dz) for dx, dz in (
                (-u+r, -v), (u-r, -v), (u, -v+r), (u, v-r),
                (u-r, v), (-u+r, v), (-u, v-r), (-u, -v+r))])
        self._loft(rings, [mat]*3)

    def emit(self, bpy, paints, name, world, reference=(0., 0., 0.), hand=1):
        # A 180 degree rotation, never a negative object scale, turns end B.
        ox, oy, oz = reference
        verts = [(hand*(x-ox), hand*(y-oy), z-oz) for x, y, z in self.vertices]
        mesh = bpy.data.meshes.new(name)
        mesh.from_pydata(verts, [], self.faces)
        slots = {key: i for i, key in enumerate(dict.fromkeys(self.slots))}
        for key in slots:
            mesh.materials.append(paints[key])
        mesh.polygons.foreach_set("material_index", [slots[key] for key in self.slots])
        mesh.polygons.foreach_set("use_smooth", self.smooth)
        mesh.set_sharp_from_angle(angle=.83)
        mesh.update()
        ob = bpy.data.objects.new(name, mesh)
        ob.location = world
        bpy.context.collection.objects.link(ob)
        return ob


def _wheel(a, side):
    # Inner flange clears the 500 mm gauge face by 3 mm at rail level.
    # Across each complete 60 mm head the running surface is exactly Z=0.
    r = AXLE_Z
    a.turn((0, 0, 0), "y", [
        (.441, .075, "frame"), (.441, .139, "case"), (.461, .157, "case"),
        (.474, .259, "frame"), (.448, .319, "case"),
        (.449, r+.014, "metal"), (.461, r+.027, "turned"),
        (.481, r+.027, "turned"), (.490, r+.021, "turned"),
        (.497, r, "turned"), (.574, r, "turned"), (.587, r-.009, "turned"),
        (.587, .311, "metal"), (.575, .297, "case"), (.545, .284, "frame"),
        (.529, .167, "frame"), (.559, .139, "case"), (.609, .129, "metal"),
        (.609, .075, "frame"),
    ], 36, hand=side, annular=True)
    # Annular brake disc with two swept steel faces and a dark ventilation groove.
    a.turn((0, 0, 0), "y", [
        (.300, .075, "frame"), (.300, .153, "case"),
        (.317, .173, "case"), (.317, .263, "metal"),
        (.331, .263, "turned"), (.334, .253, "frame"),
        (.344, .253, "frame"), (.347, .263, "turned"),
        (.361, .263, "turned"), (.361, .173, "metal"),
        (.379, .144, "case"), (.379, .075, "frame"),
    ], 24, hand=side, annular=True)
    for j in range(6):
        angle = tau*j/6
        a.cylinder((.118*cos(angle), side*.298, .118*sin(angle)), "y", .011, .012, "metal", 6)


def _abt(a, x, side):
    """One of the two staggered plates of an Abt pinion, phased in world X."""
    # The +Y rack has a crest at X=0. The -Y bar leads by half a pitch.
    # At a valley the tooth tip clears Z=.025 by 2.5 mm. The relieved root
    # passes the Z=.070 rack crest. These are model clearances, not gear design.
    datum = 0. if side > 0 else PITCH*.5
    flank = ((.037, -.026), (.033, -.020), (.014, .017), (.011, .020))
    tooth = [(-u, h) for u, h in flank]+list(reversed(flank))
    outline = [(((j+.5)*PITCH+datum-x+u)/PITCH_RADIUS, PITCH_RADIUS+h)
               for j in range(TEETH) for u, h in tooth]
    # Increasing angle winds about -Y. The chamfer stays inside the pitch envelope.
    rings = []
    for y, trim in ((.014, .002), (.012, 0.), (-.012, 0.), (-.014, .002)):
        rings.append([((r-trim)*sin(t), side*.028+y, -(r-trim)*cos(t)) for t, r in outline])
    # Keep the full tooth profile around the working edge. Each coplanar
    # sector only needs one chord on the concealed bore of the plate.
    rim = len(a.vertices)
    a._loft(rings, ["metal", "turned", "metal"], open_ends=True)
    bore = len(a.vertices)
    inner = [[(.086*sin(t), side*.028+y, -.086*cos(t)) for t, _ in outline[::len(tooth)]]
             for y in (-.014, .014)]
    a._loft(inner, ["black"], open_ends=True)
    for j in range(TEETH):
        k = (j+1) % TEETH
        sector = [(j*len(tooth)+i) % len(outline) for i in range(len(tooth)+1)]
        front = [rim+i for i in sector] + [bore+TEETH+k, bore+TEETH+j]
        back = [rim+3*len(outline)+i for i in sector] + [bore+k, bore+j]
        a._face(front[::-1], "case")
        a._face(back, "case")
    a.turn((0, 0, 0), "y", [
        (.041, .086, "frame"), (.041, .197, "frame"), (.054, .197, "frame"),
        (.068, .163, "metal"), (.068, .105, "frame"), (.087, .099, "case"),
        (.087, .086, "frame"),
    ], 20, hand=side, annular=True)
    for j in range(8):
        t = tau*j/8
        a.cylinder((.139*sin(t), side*.071, .139*cos(t)), "y", .013, .013, "metal", 6)


def _pinion(x, end, service):
    a = _Assembly()
    # The driving and braking pinions have a different rolling radius from
    # the wheels. Each pair of plates runs together on a hollow coaxial shaft
    # extending into the transmission or the running bogie's reaction arm.
    reach = .131 if service == "drive" else .181
    a.turn((0, 0, 0), "y", [
        (-.103, .079, "frame"), (-.103, .095, "metal"), (-.098, .101, "metal"),
        (-.091, .101, "frame"), (-.091, .090, "frame"),
        (reach, .090, "case"), (reach, .079, "frame"),
    ], 20, hand=end, annular=True)
    for side in (-1, 1):
        _abt(a, x, side)
    return a


def _wheelset():
    a = _Assembly()
    a.cylinder((0, 0, 0), "y", .0764, 1.734, "frame", 20)
    for side in (-1, 1):
        _wheel(a, side)
    return a


def _coil(a, x, y):
    # Four active turns and a pair of compression seats on a central guide.
    centreline = []
    for j in range(33):
        angle = tau*j/8
        centreline.append((x+.056*cos(angle), y+.056*sin(angle), .443+j*.158/32))
    a.tube(centreline, .013, "case")
    a.cylinder((x, y, .522), "z", .021, .175, "black", 8)
    for z in (.433, .610):
        a.cylinder((x, y, z), "z", .076, .021, "frame", 12)


def _primary(a, end, side):
    x, y = end*.9, side*.833
    # The axle is supported outside the wheels, under the two coil seats.
    a.box((x, y, AXLE_Z), (.284, .184, .244), "case", .036)
    a.box((x, y, .402), (.681, .165, .046), "frame", .011)
    for dx in (-.237, .237):
        _coil(a, x+dx, y)
    a.turn((x, 0, AXLE_Z), "y", [
        (.918, .115, "frame"), (.934, .123, "frame"), (.962, .123, "case"),
        (.974, .116, "metal"), (.974, .084, "frame"), (.995, .078, "case"),
        (1.004, .068, "case"),
    ], 16, hand=side)
    for j in range(6):
        angle = tau*j/6+pi/6
        a.cylinder((x+.097*cos(angle), side*.98, AXLE_Z+.097*sin(angle)),
                   "y", .0127, .018, "metal", 6)
    # Speed pickup cable leads around the journal cap to the top rail.
    a.tube([(end*u, side*v, z) for u, v, z in (
        (.9, .994, .374), (.9, 1.015, .374), (.855, 1.021, .402),
        (.776, 1.004, .502), (.766, .976, .589), (.802, .893, .689),
        (.81, .868, .701))], .009, "rubber", 5)
    # A diagonal hydraulic damper beside the trailing link.
    a.plate([(end*xx, zz) for xx, zz in (
        (.206, .454), (.226, .532), (.284, .541), (.675, .428),
        (.697, .397), (.656, .357), (.571, .366))], side*.901, .046, "case")
    a.tube([(end*.222, side*.967, .757), (end*.614, side*.967, .399)],
           .019, "turned", 8)
    a.tube([(end*.392, side*.967, .602), (end*.615, side*.967, .398)],
           .035, "frame", 10)
    for u, h in ((.222, .757), (.614, .399)):
        a.cylinder((end*u, side*.935, h), "y", .047, .157, "frame", 10)
        a.cylinder((end*u, side*1.019, h), "y", .024, .017, "metal", 6)


def _caliper(a, end, side):
    # The annular disc occupies Y=.317–.361. Leave two millimetres either side.
    for y in (.305, .373):
        a.box((end*1.137, side*y, AXLE_Z), (.073, .020, .139), "rubber")
    a.box((end*1.193, side*.339, AXLE_Z), (.047, .136, .178), "case", .01)
    a.box((end*1.293, side*.366, .424), (.176, .071, .112), "frame", .012)
    a.turn((end*1.24, 0., .381), "y", [
        (.139, .057, "case"), (.155, .071, "case"), (.246, .071, "frame"),
        (.26, .064, "case"), (.264, .029, "metal"), (.314, .025, "metal"),
    ], 10, hand=side)
    a.tube([(end*u, side*v, z) for u, v, z in (
        (1.24, .145, .38), (1.24, .096, .38), (1.278, .082, .409),
        (1.347, .095, .484), (1.378, .113, .514))], .0105, "rubber")


def _transmission(a, end):
    # Inboard motor and offset reduction case. The two drive units are opposed.
    a.turn((end*.345, 0., .352), "y", [
        (-.293, .099, "frame"), (-.261, .135, "case"), (-.224, .152, "case"),
        (-.201, .152, "metal"), (.06, .152, "frame"), (.082, .152, "metal"),
        (.11, .145, "frame"), (.145, .109, "case"),
    ], 16, hand=end)
    a.plate([(end*x, z) for x, z in (
        (.232, .299), (.284, .25), (.654, .234), (.834, .183),
        (.973, .202), (1.06, .277), (1.06, .423), (.991, .504),
        (.886, .535), (.736, .487), (.283, .46), (.232, .401))],
        end*.178, .117, "case")
    for x, r in ((.345, .101), (.9, .134)):
        a.cylinder((end*x, end*.24, AXLE_Z), "y", r, .017, "frame", 14)
    a.box((end*.32, -end*.374, .424), (.156, .192, .114), "frame", .017)
    a.tube([(end*u, -end*v, z) for u, v, z in (
        (.317, .368, .46), (.321, .427, .518), (.251, .537, .52),
        (.104, .586, .486))], .024, "rubber")


def _bogie(driven):
    a = _Assembly()
    a.box((0., 0., .508), (.337, 1.695, .134), "frame", .018)
    a.turn((0, 0, 0), "z", [
        (.565, .246, "frame"), (.591, .264, "case"), (.629, .264, "frame"),
        (.65, .214, "metal"), (.762, .196, "frame"), (.788, .29, "case"),
        (.804, .29, "black"),
    ], 20)
    lower = [(.0, .429), (.379, .429), (.581, .617), (1.221, .617),
             (1.318, .458), (1.473, .458)]
    upper = [(1.473, .671), (1.272, .752), (.559, .752), (.374, .584), (0., .584)]
    outline = lower+upper
    outline += [(-x, z) for x, z in reversed(outline[1:-1])]
    for side in (-1, 1):
        a.plate(outline, side*.817, .135, "frame")
        # Secondary air spring at each end of the bolster. The bellows has
        # two rolled rubber convolutions, a steel girdle and a load spreader.
        a.turn((0., side*.782, 0.), "z", [
            (.577, .168, "frame"), (.601, .176, "case"),
            (.611, .161, "rubber"), (.638, .181, "rubber"), (.666, .174, "rubber"),
            (.675, .159, "case"), (.685, .159, "case"), (.697, .174, "rubber"),
            (.731, .181, "rubber"), (.751, .162, "rubber"), (.77, .168, "frame"),
        ], 16)
        a.box((0., side*.782, .786), (.499, .399, .036), "frame", .011)
        for end in (-1, 1):
            _primary(a, end, side)
            _caliper(a, end, side)
            a.box((end*.908, side*.89, .726), (.649, .024, .031), "case")
    for end in (-1, 1):
        a.box((end*1.399, 0., .531), (.142, 1.648, .157), "frame", .024)
        if driven:
            _transmission(a, end)
        else:
            # A separate reaction arm on the running bogie takes the rack brake.
            a.plate([(end*x, z) for x, z in (
                (.077, .485), (.88, .257), (.978, .314),
                (.919, .43), (.085, .565))], end*.202, .062, "case")
            a.cylinder((end*.89, end*.238, AXLE_Z), "y", .081, .031, "metal")
    return a


def _drop(x):
    """The model's low-entry floor runs at .580 between the .820 saloons."""
    return .24*max(0., min(1., (x-3.)/.73, (6.70-x)/.73))


def _cross_drop(x):
    # A horizontal crossmember must clear the low end of the ramp.
    return max(_drop(x-.056), _drop(x+.056))


def _longitudinal(a, y, z, mat, *, size=None, radius=None):
    # A swept beam or pipe follows the exact station breaks in the deck.
    if radius is not None:
        section = [(radius*cos(j*tau/8), radius*sin(j*tau/8)) for j in range(8)]
        start, end = 1.70, 11.44
    else:
        u, v = (d*.5 for d in size)
        r = min(.016, v*.4)
        section = [(-u+r, -v), (u-r, -v), (u, -v+r), (u, v-r),
                   (u-r, v), (-u+r, v), (-u, v-r), (-u, -v+r)]
        start, end = 1.60, 11.54
    rings = [[(x, y+dy, z+dz-_drop(x)) for dy, dz in section]
             for x in (start, 3., 3.73, 5.97, 6.70, end)]
    a._loft(rings, [mat]*5, smooth=radius is not None)


def _reservoir(a, side):
    y, z = side*.513, .245
    a.turn((3.948, y, z), "x", [
        (-.688, .041, "metal"), (-.656, .081, "case"),
        (-.606, .113, "case"), (-.536, .130, "case"),
        (.536, .130, "case"), (.606, .113, "case"),
        (.656, .081, "case"), (.688, .041, "metal"),
    ], 16)
    for x in (3.56, 4.336):
        a.cylinder((x, y, z), "x", .138, .041, "frame", 16)
        top = .653-_cross_drop(x)
        a.box((x, y, (top+.345)*.5), (.085, .245, top-.345), "frame")
    a.cylinder((3.229, y, z), "x", .032, .084, "bronze", 8)
    a.tube([(4.628, y, z), (4.709, y, z), (4.749, side*.571, z),
            (4.749, side*.893, .267), (4.749, side*.951, .319)], .019, "metal", 8)


def _cabinet(a, x, length, doors):
    # Service doors face the outboard side on both sides of the longitudinal spine.
    a.box((x, 0, .493), (length, 1.68, .285), "frame", .029)
    width = (length-.08)/doors
    for side in (-1, 1):
        for j in range(doors):
            u = x+(j-(doors-1)*.5)*width
            a.box((u, side*.843, .493), (width-.014, .026, .232), "black")
            a.box((u, side*.856, .493), (width-.036, .031, .215), "case", .01)
            for pos in (u-width*.34, u+width*.34):
                a.box((pos, side*.874, .544), (.054, .024, .084), "frame")
                a.cylinder((pos, side*.89, .562), "y", .013, .013, "metal", 6)
            a.box((u, side*.875, .412), (.117, .013, .024), "metal")
    for j in (-1, 1):
        a.box((x+j*length*.28, 0., .347), (.065, 1.546, .026), "black")


def _cradle(a):
    # Forward draft gear and the two crash beams stop before the cut-out in
    # the nose. Nothing above Z=.59 projects beyond X=16.28 in either direction.
    a.box((15.499, 0, .697), (1.496, .53, .21), "frame", .02)
    a.box((16.076, 0, .562), (.39, 1.252, .348), "frame", .019)
    for s in (-1, 1):
        a.box((15.366, s*.772, .621), (1.221, .234, .335), "frame", .027)
        a.box((15.36, s*.484, .635), (.736, .432, .139), "frame")
        a.tube([(15.318, s*.791, .536), (16.086, s*.451, .471)], .091, "case", 10)
        a.box((15.654, s*.472, .417), (.552, .126, .214), "case", .016)
        a.cylinder((15.815, s*.55, .407), "y", .049, .094, "metal", 8)
    a.box((16.091, 0., .34), (.337, .511, .205), "black", .028)
    a.cylinder((16.137, 0., .283), "z", .134, .149, "case", 16)


def _underframe():
    a = _Assembly()
    # Side bearers and transverse beams, with 12 cm nominal swept clearances
    # at the outer corners of the adjacent bogie frames on straight track.
    for s in (-1, 1):
        _longitudinal(a, s*.864, .711, "frame", size=(.174, .185))
        _longitudinal(a, s*.864, .634, "case", size=(.204, .034))
        _longitudinal(a, s*.951, .556, "black", radius=.024)
        _longitudinal(a, s*.966, .694, "rubber", radius=.017)
        for x in (1.729, 3.476, 5.287, 7.614, 9.698, 11.391):
            a.box((x, s*.953, .615-_drop(x)), (.053, .077, .197), "case")
            a.cylinder((x, s*.993, .61-_drop(x)), "y", .014, .023, "metal", 6)
    for x in (1.716, 2.67, 3.56, 4.336, 5.04, 6.373, 7.59, 8.78, 10.071, 11.409):
        a.box((x, 0., .71-_cross_drop(x)), (.112, 1.608, .179), "frame")
    _longitudinal(a, 0., .708, "frame", size=(.343, .169))
    _cabinet(a, 2.457, 1.41, 2)
    _cabinet(a, 7.601, 1.687, 2)
    _cabinet(a, 10.117, 2.296, 3)
    a.box((5.684, 0., .260), (1.56, 1.524, .274), "frame", .035)
    for x in (5.075, 6.293):
        a.box((x, 0., .124), (.064, 1.387, .042), "case")
    for s in (-1, 1):
        _reservoir(a, s)
        # A bank of separate aluminium fins catches raking light under the skirt.
        a.box((5.684, s*.766, .260), (1.34, .095, .206), "black")
        for j in range(16):
            a.box((5.09+.079*j, s*.849, .260), (.031, .09, .177), "case")
        for z in (.202, .311):
            a.tube([(6.431, s*.514, z), (6.57, s*.514, z+.02), (6.635, s*.428, z+.085),
                    (6.635, s*.27, z+.151), (6.764, s*.127, z+.20)], .031, "rubber")
        a.box((8.703, s*.581, .519), (.286, .28, .235), "case", .032)
        a.cylinder((8.703, s*.728, .53), "y", .091, .089, "black", 12)
        a.cylinder((8.703, s*.771, .53), "y", .071, .031, "metal", 12)
    _cradle(a)
    return a


def _curve(a, controls, radius, mat, steps=12):
    # A hanging service loop with smooth tangents at both ferrules.
    points = []
    for j in range(steps+1):
        t = j/steps
        u = 1.-t
        points.append(tuple(u**3*p+3*u*u*t*q+3*u*t*t*r+t**3*s
                            for p, q, r, s in zip(*controls)))
    a.tube(points, radius, mat, 8)


def _head(a):
    # Cast head with radiused corners and a raised rim around the mating face.
    rings, slots = [], []
    for x, width, height, r, mat in (
            (16.905, .13, .089, .023, "frame"),
            (16.986, .189, .108, .025, "frame"),
            (17.119, .201, .117, .023, "case"),
            (17.154, .218, .124, .024, "frame"),
            (17.208, .218, .124, .024, "frame"),
            (17.215, .226, .13, .019, "metal"),
            (17.268, .226, .13, .019, "case"),
            (17.276, .219, .123, .016, "metal"),
            (17.276, .192, .099, .012, "metal"),
            (17.269, .185, .093, .012, "frame"),
            (17.210, .126, .066, .011, "case"),
            (17.172, .089, .048, .010, "frame"),
            (17.149, .078, .044, .010, "black")):
        ring = []
        for j, (sy, sz) in enumerate(((1, 1), (-1, 1), (-1, -1), (1, -1))):
            for i in range(4):
                angle = (j+i/3)*pi/2
                ring.append((x, (width-r)*sy+r*cos(angle),
                             .336+(height-r)*sz+r*sin(angle)))
        rings.append(ring)
        slots.append(mat)
    a._loft(rings, slots[1:], caps=("frame", "black"))
    # In the reference the coupling face is a deep cast funnel with an
    # offset tongue. Its oval eye projects just beyond the rectangular lip.
    rings = []
    for x, w, h in ((17.131, .057, .026), (17.215, .068, .029),
                    (17.269, .071, .029), (17.292, .062, .026),
                    (17.300, .057, .022), (17.300, .048, .014),
                    (17.290, .042, .012), (17.254, .034, .011)):
        rings.append([(x, -.099+w*cos(tau*j/16), .336+h*sin(tau*j/16)) for j in range(16)])
    a._loft(rings, ["frame", "case", "frame", "case", "metal", "frame", "black"],
            smooth=True, caps=("frame", "black"))
    a.box((17.212, -.262, .336), (.109, .103, .255), "frame", .009)
    a.cylinder((17.197, -.301, .336), "y", .047, .033, "case", 12)
    a.cylinder((17.156, .041, .341), "x", .009, .025, "turned", 8)
    for side in (-1, 1):
        # Side cheeks and two small amber datum tabs visible below the bumper.
        a.box((17.061, side*.204, .349), (.161, .051, .126), "frame", .012)
        a.box((17.104, side*.204, .456), (.157, .133, .03), "black", .008)
        a.box((17.185, side*.22, .456), (.009, .091, .019), "amber")
    # Air connector below the head, face seal and valve insert.
    a.box((17.091, 0., .223), (.159, .128, .084), "case", .014)
    a.turn((0., 0., .191), "x", [
        (17.074, .036, "frame"), (17.174, .037, "case"),
        (17.195, .044, "metal"), (17.223, .044, "frame"),
        (17.228, .038, "rubber"), (17.228, .024, "rubber"),
        (17.209, .019, "black"),
    ], 14)
    # Round cover of the electrical train line, with hinge pins at both ends.
    a.turn((17.091, 0., .522), "y", [
        (-.218, .051, "frame"), (-.203, .061, "frame"), (-.19, .061, "case"),
        (-.182, .064, "metal"), (.182, .064, "frame"), (.19, .061, "metal"),
        (.203, .061, "case"), (.218, .051, "frame"),
    ], 20)
    for side in (-1, 1):
        a.turn((17.091, 0., .522), "y", [
            (.215, .036, "metal"), (.235, .036, "case"), (.237, .027, "turned"),
            (.252, .026, "bronze"),
        ], 12, hand=side)
        a.box((17.073, side*.223, .481), (.078, .024, .094), "frame", .008)
        for y in (.128, .174):
            a.cylinder((17.05, side*y, .46), "x", .008, .189, "turned", 8)


def _train_lines(a, side):
    # Strain reliefs and couplings at both ends of a slack air hose.
    y = .493*side
    a.turn((0, y, .469), "x", [
        (16.241, .049, "frame"), (16.309, .049, "frame"),
        (16.322, .039, "metal"), (16.351, .039, "bronze"),
        (16.363, .032, "metal"), (16.407, .032, "rubber"),
    ], 12)
    a.turn((17.029, 0., .334), "y", [
        (.221, .041, "case"), (.257, .041, "metal"),
        (.278, .036, "bronze"), (.32, .034, "rubber"),
    ], 12, hand=side)
    _curve(a, [(16.395, y, .469), (16.756, .54*side, .469),
               (17.029, .647*side, .032), (17.029, .308*side, .334)], .024, "rubber", 16)
    # Separate electrical sheath rides above the air hose.
    _curve(a, [(16.256, .308*side, .528), (16.47, .336*side, .527),
               (16.801, .51*side, .495), (16.945, .157*side, .518)], .017, "black")
    a.turn((0., .157*side, .518), "x", [
        (16.924, .024, "frame"), (16.956, .031, "metal"),
        (17.02, .031, "rubber"), (17.054, .024, "frame"),
    ], 10)
    a.cylinder((16.34, side*.322, .29), "x", .059, .198, "frame", 12)
    a.tube([(16.25, side*.322, .29), (16.453, side*.322, .29),
            (16.914, side*.128, .298)], .021, "metal", 8)
    a.tube([(16.448, side*.322, .29), (16.735, side*.204, .295)], .036, "case", 10)
    # Locking lever with an insulated handle, tucked within the nose opening.
    if side > 0:
        a.tube([(16.963, .153, .372), (16.946, .256, .392),
                (16.912, .303, .43), (16.876, .357, .491)], .013, "metal", 8)
        a.tube([(16.876, .357, .491), (16.846, .40, .539)], .023, "red", 10)


def _coupler():
    a = _Assembly()
    a.turn((0., 0., .356), "x", [
        (16.204, .119, "frame"), (16.321, .124, "frame"),
        (16.349, .114, "metal"), (16.362, .10, "case"),
        (16.771, .088, "frame"), (16.826, .088, "turned"),
        (16.832, .117, "metal"), (16.892, .117, "frame"),
        (16.936, .104, "case"),
    ], 18)
    boot = []
    for j in range(8):
        x = 16.372+.05*j
        boot.extend(((x, .105, "rubber"), (x+.012, .127, "black"),
                     (x+.025, .127, "rubber"), (x+.04, .105, "rubber")))
    a.turn((0., 0., .356), "x", boot, 16)
    _head(a)
    for s in (-1, 1):
        _train_lines(a, s)
    return a


def build():
    """Link 18 meshes. For travel d along +X, roll wheels and pinions by
    d / rolling_radius_m and d / pitch_radius_m radians respectively about Y.
    """
    import bpy
    paints = _materials(bpy)
    parts = []
    for prefix, centre in STATIONS:
        driven = prefix != "Jacobs"
        frame = _bogie(driven)
        parts.append(frame.emit(bpy, paints, prefix+" / Bolster and running gear",
                                (centre, 0., .804), (0., 0., .804)))
        for number, dx in enumerate((-.9, .9), 1):
            x = centre+dx
            service = "drive" if driven else ("brake" if number == 1 else "")
            axle = x, 0., AXLE_Z
            obj = _wheelset().emit(bpy, paints, f"{prefix} / Wheelset {number}", axle)
            obj["rolling_radius_m"] = AXLE_Z
            parts.append(obj)
            if service:
                gear = _pinion(x, 1 if dx > 0 else -1, service)
                obj = gear.emit(bpy, paints, f"{prefix} / Abt {service} {number}", axle)
                obj["rack_service"] = service
                obj["pitch_radius_m"] = PITCH_RADIUS
                parts.append(obj)
    frame, coupler = _underframe(), _coupler()
    for prefix, side in (("UnderA", 1), ("UnderB", -1)):
        parts.append(frame.emit(bpy, paints, prefix+" / Bearers and equipment",
                                (side*6.57, 0., .804), (6.57, 0., .804), side))
        parts.append(coupler.emit(bpy, paints, prefix+" / Automatic coupler",
                                  (side*16.137, 0., .356), (16.137, 0., .356), side))
    return parts
