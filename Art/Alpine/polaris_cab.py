"""Original paired Bhe 4/6 driving cabs. X along the rails, Z up, metres.

The join at 14.67 m and the rail datum are shared with the passenger shell.
All geometry is built in the active collection without importing any artwork.
"""
from math import ceil, cos, pi, sin, sqrt, tau

import bmesh
import bpy
from mathutils import Vector


JOIN = 14.67
SHOULDER = 16.25
TANGENT = .89
CORNER = 1.68
END = CORNER+SHOULDER-JOIN


def _rgb(code):
    def linear(v):
        t = v/255
        return t/12.92 if t <= .04045 else ((t+.055)/1.055)**2.4
    return (*[linear(c) for c in bytes.fromhex(code.lstrip("#"))], 1.)


def _paint(name, colour, roughness, metallic=0., *, glass=0., emission=0.):
    key = "P.cab."+name
    if key in bpy.data.materials:
        return bpy.data.materials[key]
    m = bpy.data.materials.new(key)
    m.diffuse_color = _rgb(colour)
    m.roughness = roughness
    m.metallic = metallic
    m.use_nodes = True
    p = m.node_tree.nodes.get("Principled BSDF").inputs
    p["Base Color"].default_value = m.diffuse_color
    p["Roughness"].default_value = roughness
    p["Metallic"].default_value = metallic
    if glass:
        p["IOR"].default_value = 1.49
        p["Transmission Weight"].default_value = glass
    if emission:
        p["Emission Color"].default_value = m.diffuse_color
        p["Emission Strength"].default_value = emission
    return m


def _palette():
    return {
        "orange": _paint("Vermilion", "#CF4919", .285, .14),
        "black": _paint("Obsidian", "#151C22", .189, .21),
        "silver": _paint("Aluminium", "#D8DDDC", .27, .44),
        "metal": _paint("Bumper", "#616969", .41, .59),
        "alloy": _paint("Machined", "#9da6ab", .25, .75),
        "rubber": _paint("Weather seal", "#10151a", .58),
        "graphite": _paint("Shoe", "#23292d", .29, .42),
        "frame": _paint("Anodised", "#293239", .32, .60),
        "shadow": _paint("Recess", "#080d12", .77),
        "interior": _paint("Cab interior", "#39444a", .67),
        "tint": _paint("Thermal film", "#7599aa", .086, glass=.98),
        "glass": _paint("Laminated screen", "#a6c1cb", .059, glass=.985),
        "screen": _paint("Console LCD", "#254757", .29, emission=.35),
        "lit": _paint("Instrument", "#79cdbb", .3, emission=1.1),
        "lens": _paint("Polycarbonate", "#cce4ec", .10, glass=.84),
        "white": _paint("Daylight", "#fff7df", .18, emission=3.2),
        "red": _paint("Tail lens", "#921b19", .18, .12),
        "number": _paint("Fleet number", "#d9e1e3", .34),
    }


def _blend(a, b, x):
    t = max(0., min(1., (x-a)/(b-a)))
    return t*t*(3-2*t)


def _skin(s, z, d=0., *, inset=True):
    """Developed distance around the cab, positive towards the driver's pane.

    Straight centre, elliptical quarter returns and a slight rake above the
    collision beam. The cab side sheet is recessed under the roof to accept
    the external window runners without increasing vehicle width.
    """
    pos = abs(s)
    side = -1 if s < 0 else 1
    front = 16.83-.058*(z-1.)
    if pos <= TANGENT:
        return (front+d, s, z)
    if inset:
        d -= .034*_blend(1.29, 1.68, pos)-.0286*_blend(END-.23, END, pos)
    if pos >= CORNER:
        return (SHOULDER-pos+CORNER, side*(1.325+d), z)
    t = (pos-TANGENT)*pi/(2*(CORNER-TANGENT))
    x = SHOULDER+(front-SHOULDER+d)*cos(t)
    return (x, side*(TANGENT+(.435+d)*sin(t)), z)


def _stations(lo, hi, extra=()):
    # Use the same chord endpoints wherever two mouldings meet.
    cuts = [lo, hi]
    for side in (-1, 1):
        cuts.extend(side*(TANGENT+(CORNER-TANGENT)*i/16) for i in range(17))
        cuts.extend(side*(END-.23*i/6) for i in range(7))
    cuts.extend(extra)
    return sorted({round(c, 8) for c in cuts if lo-1.e-9 <= c <= hi+1.e-9})


def _skin_normals(ob, params):
    """Share exact tangents across the sill, jambs and tapered window returns."""
    outward = []
    for s, z, d in params:
        du = Vector(_skin(s+.0005, z, d))-Vector(_skin(s-.0005, z, d))
        dv = Vector(_skin(s, z+.0005, d))-Vector(_skin(s, z-.0005, d))
        outward.append(du.cross(dv).normalized())
    normals = []
    for poly in ob.data.polygons:
        for index in poly.vertices:
            n = outward[index]
            normals.append((n if n.dot(poly.normal) > 0 else -n) if poly.use_smooth
                           else poly.normal)
    ob.data.normals_split_custom_set(normals)
    return ob


def _rounding(u, a, b, r):
    """Rise of a circular corner on the lower edge of a panel."""
    gap = max(0., r-min(u-a, b-u))
    return r-sqrt(max(0., r*r-gap*gap))


def _fillets(a, b, r, steps=6):
    return [p+direction*r*(1-cos(pi*i/(2*steps))) for i in range(steps+1)
            for p, direction in ((a, 1), (b, -1))]


class _Cab:
    def __init__(self):
        self.paints = _palette()
        self.parts = []

    def mesh(self, name, verts, faces, colour, *, smooth=(), bevel=0.):
        key = "CabA / "+name
        data = bpy.data.meshes.new(key)
        data.from_pydata(verts, [], faces)
        data.materials.append(self.paints[colour])
        for index in smooth:
            data.polygons[index].use_smooth = True
        if bevel:
            bm = bmesh.new()
            bm.from_mesh(data)
            bmesh.ops.bevel(bm, geom=list(bm.edges), offset=bevel, segments=3,
                            profile=.5, clamp_overlap=True, affect="EDGES")
            bm.to_mesh(data)
            bm.free()
        data.update()
        ob = bpy.data.objects.new(key, data)
        bpy.context.collection.objects.link(ob)
        self.parts.append(ob)
        return ob

    def block(self, name, centre, size, colour, bevel=.004):
        x, y, z = centre
        a, b, c = [v/2 for v in size]
        corners = ((-a, -b), (a, -b), (a, b), (-a, b))
        verts = [(x+i, y+j, z+k) for k in (-c, c) for i, j in corners]
        faces = [(3, 2, 1, 0), (4, 5, 6, 7)]
        faces.extend((i, (i+1) % 4, (i+1) % 4+4, i+4) for i in range(4))
        return self.mesh(name, verts, faces, colour, bevel=bevel)

    def tube(self, name, points, radius, colour, count=10):
        path = [Vector(pt) for pt in points]
        verts, faces = [], []
        radial = None
        for i, centre in enumerate(path):
            axis = (path[min(i+1, len(path)-1)]-path[max(0, i-1)]).normalized()
            if radial is None:
                radial = axis.orthogonal().normalized()
            other = axis.cross(radial).normalized()
            radial = other.cross(axis).normalized()
            for j in range(count):
                a = tau*j/count
                verts.append(centre+radius*(radial*cos(a)+other*sin(a)))
                if i:
                    p = (i-1)*count+j
                    q = (i-1)*count+(j+1) % count
                    faces.append((p, q, q+count, p+count))
        n = len(faces)
        faces.extend((tuple(reversed(range(count))), tuple(range(len(verts)-count, len(verts)))))
        return self.mesh(name, verts, faces, colour, smooth=range(n))

    def plate(self, name, points, delta, colour, bevel=0.):
        """Extrude a planar outline in its local outward direction."""
        pts = [Vector(pt) for pt in points]
        d = Vector(delta)
        if (pts[1]-pts[0]).cross(pts[2]-pts[1]).dot(d) < 0:
            pts.reverse()
        count = len(pts)
        faces = [tuple(reversed(range(count))), tuple(range(count, 2*count))]
        faces.extend((i, (i+1) % count, (i+1) % count+count, i+count)
                     for i in range(count))
        return self.mesh(name, pts+[p+d for p in pts], faces, colour, bevel=bevel)

    def band(self, name, limits, bottom, top, colour, inner=-.061, outer=0., extra=()):
        """A watertight skin between two height functions, including returns."""
        params, faces, smooth = [], [], []
        for s in _stations(*limits, extra):
            lo = bottom(s) if callable(bottom) else bottom
            hi = top(s) if callable(top) else top
            if hi <= lo:
                raise ValueError("Empty cross-section at "+name)
            params.extend((s, z, d) for z, d in
                          ((lo, inner), (lo, outer), (hi, outer), (hi, inner)))
        verts = [_skin(*point) for point in params]
        for offset in range(0, len(verts)-4, 4):
            for j in range(4):
                a, b = offset+j, offset+(j+1) % 4
                if j in (1, 3):
                    smooth.append(len(faces))
                faces.append((a, a+4, b+4, b))
        faces.extend([(0, 1, 2, 3), tuple(reversed(range(len(verts)-4, len(verts))))])
        return _skin_normals(self.mesh(name, verts, faces, colour, smooth=smooth), params)

    def plaque(self, name, rect, depth, colour):
        a, b, lo, hi, r = rect
        return self.band(name, (a, b), lambda s: lo+_rounding(s, a, b, r),
                         lambda s: hi-_rounding(s, a, b, r), colour, *depth, _fillets(a, b, r))

    def surround(self, name, rect, profile, colour):
        """Sweep the cross section around a rounded aperture, mitres included.

        The cross section runs from inner/back to inner/front to outer/front
        and returns around the rear of the moulding.
        """
        a, b, lo, hi, r = rect
        verts, faces, smooth = [], [], []
        for w, d in profile:
            radius = r+w
            ring = []
            for j, (x, z) in enumerate(((a+r, lo+r), (b-r, lo+r), (b-r, hi-r), (a+r, hi-r))):
                for i in range(7):
                    angle = pi+(j+i/6)*pi*.5
                    ring.append((x+radius*cos(angle), z+radius*sin(angle)))
                if j in (0, 2):
                    steps = max(1, ceil((b-a-2*r)/.038)) if a < CORNER and b > TANGENT else 1
                    ring.extend((x+(1 if not j else -1)*(b-a-2*r)*i/steps,
                                 lo-w if not j else hi+w) for i in range(1, steps))
            verts.extend(_skin(u, v, d) for u, v in ring)
        n = len(ring)
        for j in range(len(profile)):
            start, end = j*n, (j+1) % len(profile)*n
            for i in range(n):
                k = (i+1) % n
                if profile[j][0] != profile[(j+1) % len(profile)][0]:
                    smooth.append(len(faces))
                faces.append((start+i, end+i, end+k, start+k))
        return self.mesh(name, verts, faces, colour, smooth=smooth)

    def glazing(self, name, rect):
        a, b, lo, hi, r = rect
        corners = _fillets(a, b, r)
        self.band(name+" sill", (a, b), .92, lambda s: lo+_rounding(s, a, b, r),
                  "black", extra=corners)
        self.band(name+" header", (a, b), lambda s: hi-_rounding(s, a, b, r),
                  3.12, "black", extra=corners)
        self.plaque(name+" tint", rect, (-.039, -.036), "tint")
        self.plaque(name+" glass", rect, (-.031, -.013), "glass")
        self.surround(name+" glazing bead", rect,
                      ((-.011, -.048), (-.011, -.004), (.003, .009),
                       (.020, .009), (.033, .002), (.033, -.048)), "rubber")
        self.surround(name+" retainer", rect,
                      ((.032, 0.), (.033, .008), (.042, .010), (.047, 0.)), "frame")

    def roof(self):
        # The transverse shoulder is exactly a 300 x 380 mm quarter ellipse.
        # Its end continues around the nose, keeping the same curve in plan.
        guide = _stations(-END, END)
        verts, faces, smooth = [], [], []
        n = len(guide)
        for j in range(13):
            a = pi*j/24
            d = -.300*(1-cos(a))
            verts.extend(_skin(s, 3.12, d, inset=False)[:2]+(3.12+.380*sin(a),)
                         for s in guide)
            if j:
                for i in range(n):
                    p, q = (j-1)*n+i, (j-1)*n+(i+1) % n
                    if i != n-1:
                        smooth.append(len(faces))
                    faces.append((p, q, q+n, p+n))
        faces.extend((tuple(reversed(range(n))), tuple(range(12*n, 13*n))))
        self.mesh("Compound roof shoulder", verts, faces, "orange", smooth=smooth)

    def stripe(self):
        # The silver frame returns vertically between the narrow end door
        # and wide windscreen. Both horizontal branches run into the body.
        guide = []
        for s in reversed(_stations(-.16, END, [1.78, 2.0, 2.22, 2.44, 2.66, 2.88])):
            base = _waist(s)
            guide.append(((s, base), (s, base+.12)))
        for j in range(1, 13):
            a = -pi*.5-j*pi/24
            guide.append(tuple((-.16+r*cos(a), 1.31+r*sin(a)) for r in (.27, .15)))
        for j in range(13):
            a = pi-j*pi/24
            guide.append(tuple((-.16+r*cos(a), 2.81+r*sin(a)) for r in (.27, .156)))
        guide.extend(((s, 3.08), (s, 2.966)) for s in _stations(-.16, END)[1:])
        params = []
        for outer, inner in guide:
            params.extend((*pt, d) for d, pt in
                          ((0., outer), (.0054, outer), (.0054, inner), (0., inner)))
        verts = [_skin(*point) for point in params]
        faces, smooth = [], []
        for i in range(0, len(verts)-4, 4):
            for j in range(4):
                a, b = i+j, i+(j+1) % 4
                if j in (1, 3):
                    smooth.append(len(faces))
                faces.append((a, b, b+4, a+4))
        faces.extend(((3, 2, 1, 0), tuple(range(len(verts)-4, len(verts)))))
        _skin_normals(self.mesh("Driver screen silver return", verts, faces, "silver",
                                smooth=smooth), params)

    def shell(self):
        self.roof()
        self.band("Vermilion apron", (-END, END), .92,
                  lambda s: _waist(s)+.003, "orange", 0., .0018,
                  [side*i/5 for side in (-1, 1) for i in range(9, 16)])
        self.band("Offside silver rail", (-END, -1.38), _waist, lambda s: _waist(s)+.12,
                  "silver", 0., .0054, [-i/5 for i in range(9, 16)])
        windows = [
            ("Offside", (-3.02, -1.85, 1.86, 2.856, .070)),
            ("End doorway", (-1.003, -.559, 1.817, 2.751, .063)),
            ("Windscreen", (-.225, 1.197, 1.872, 2.865, .081)),
            ("Driver side", (1.85, 3.02, 1.86, 2.856, .070)),
        ]
        last = -END
        for name, rect in windows:
            self.band("Window pillar", (last, rect[0]), .92, 3.12, "black")
            self.glazing(name, rect)
            last = rect[1]
        self.band("Driver jamb", (last, END), .92, 3.12, "black")
        self.stripe()
        self.band("Offside silver crown", (-END, -1.38), 2.966, 3.08, "silver", 0., .0054)
        self.band("Upper enamel", (-END, END), 3.08, 3.12, "orange", 0., .003)
        self.block("Cab partition", (JOIN+.025, 0., 2.02), (.05, 2.518, 2.2), "interior", .002)
        self.block("Cab floor", (15.49, 0., .93), (1.64, 2.504, .24), "shadow", .006)
        for sign in (-1, 1):
            self.block("Carbody joint", (JOIN+.005, sign*1.317, 1.745),
                       (.01, .016, 2.75), "rubber", .0018)

    def bumper(self):
        # Fold the metal apron around the lamp cheeks. Each station supplies
        # the longitudinal position of both the top lip and the lower return.
        guide = [(16.99, 0., 16.945, .766), (16.99, .672, 16.945, .766),
                 (16.99, .717, 16.945, .751), (16.99, .752, 16.945, .705),
                 (16.986, .831, 16.898, .557), (16.963, .892, 16.845, .537),
                 (16.916, .945, 16.790, .526), (16.548, 1.254, 16.422, .526),
                 (16.450, 1.288, 16.345, .492), (16.362, 1.291, 16.251, .419),
                 (16.255, 1.291, 16.161, .376), (16.12, 1.291, 16.037, .37),
                 (15.89, 1.291, 15.89, .37), (14.90, 1.291, 14.90, .37),
                 (JOIN, 1.3196, JOIN, .37)]
        stations = [(x, -y, bx, h) for x, y, bx, h in reversed(guide[1:])]+guide
        verts, faces = [], []
        for i, (x, y, bx, h) in enumerate(stations):
            before, after = stations[max(0, i-1)], stations[min(i+1, len(stations)-1)]
            normal = Vector((after[1]-before[1], before[0]-after[0], 0.)).normalized()
            if abs(y) < 1.:
                # Mitre the thick inner lip so it cannot fold over itself
                # around the narrow outside radius by the headlamps.
                normal = Vector((1., (.5 if y > 0 else -.5)*_blend(.74, 1., abs(y)),
                                 0.)).normalized()
            if i in (0, len(stations)-1):
                normal = Vector((0., -1 if y < 0 else 1., 0.))
            t = .115+.093*(1-_blend(.94, 1.3, abs(y)))
            base, lip = Vector((bx, y, h)), Vector((x, y, .92))
            for f, d in ((0., t), (0., .019), (.025, .005), (.064, 0.),
                         (.933, 0.), (.978, .004), (1., .018), (1., t)):
                verts.append(base.lerp(lip, f)-normal*d)
            if i:
                for j in range(8):
                    a, b = (i-1)*8+j, (i-1)*8+(j+1) % 8
                    faces.append((a, a+8, b+8, b))
        faces.extend((tuple(range(8)), tuple(reversed(range(len(verts)-8, len(verts))))))
        self.mesh("Folded collision beam", verts, faces, "metal",
                  smooth=[j for j in range(len(faces)-2) if 1 <= j % 8 <= 5])
        self.plate("Beam backing", [(x, y, .81) for x, y in (
            (16.124, -1.179), (16.51, -1.179), (16.799, -.885), (16.799, .885),
            (16.51, 1.179), (16.124, 1.179))], (0., 0., .24), "shadow", .012)
        for s in (-1, 1):
            self.plate("Lower buffer shoe", [(x, s*y, .198) for x, y in (
                (16.305, .755), (16.90, .755), (16.87, .88), (16.777, .967),
                (16.428, 1.25), (16.32, 1.207))], (0., 0., .34), "graphite", .055)
            self.plate("Buffer carrier", [(x, s*y, .475) for x, y in (
                (16.344, .794), (16.832, .804), (16.756, .947), (16.4, 1.202),
                (16.346, 1.168))], (0., 0., .158), "rubber", .021)
            self.lower_lamp(s)

    def lower_lamp(self, side):
        # The recessed housing follows the slanted, chamfered corner plate.
        u = Vector((-.368, .309*side, 0.))
        v = Vector((.126, 0., .394))
        n = side*u.cross(v).normalized()
        def point(a, b, depth):
            return Vector((16.79, .945*side, .526))+u*a+v*b+n*depth
        for name, d, x, y, key in (("Lamp lip", -.002, .077, .139, "alloy"),
                                   ("Lamp socket", .010, .103, .177, "rubber"),
                                   ("Lamp well", .022, .141, .217, "shadow")):
            rim = [point(a, b, d) for a, b in ((x, y), (1-x, y), (1-x, 1-y), (x, 1-y))]
            self.plate(name, rim, n*.012, key, .005)
        for a, r, shade in ((.343, .063, "white"), (.654, .046, "red")):
            self.tube("Projector bezel", [point(a, .5, d) for d in (.033, .051)], r, "alloy", 16)
            self.tube("Lamp reflector", [point(a, .5, d) for d in (.051, .056)], r*.83, shade, 16)
            self.tube("Clear lens", [point(a, .5, d) for d in (.056, .062)], r*.86, "lens", 16)

    def destination(self):
        # A projecting brow continues the compound curve above the two panes.
        section = [(16.483, 3.083), (16.772, 3.083), (16.754, 3.419),
                   (16.678, 3.431), (16.51, 3.427), (16.42, 3.32)]
        self.plate("Destination brow", [(x, -.724, z) for x, z in section],
                   (0., 1.448, 0.), "orange", .036)
        self.block("Display housing", (16.768, 0., 3.261), (.042, 1.367, .29), "rubber", .018)
        self.block("Destination panel", (16.791, 0., 3.226), (.01, 1.272, .15), "shadow", .004)
        self.block("Top signal", (16.794, 0., 3.341), (.013, 1.272, .032), "white", .005)
        self.block("Display glazing", (16.804, 0., 3.251), (.008, 1.314, .25), "lens", .003)

    def end_door(self):
        self.plaque("End door lower enamel", (-1.09, -.49, 1.034, 1.699, .026),
                    (.0018, .009), "orange")
        self.surround("Door seam", (-1.084, -.486, 1.034, 2.826, .044),
                      ((0., 0.), (0., .012), (.019, .012), (.019, 0.)), "rubber")
        self.plaque("Kick plate", (-1.063, -.508, 1.052, 1.086, .007), (.009, .013), "silver")
        self.tube("End door latch", [_skin(-.63, 2.016, .014), _skin(-.63, 2.016, .051),
                                    _skin(-.761, 2.016, .051)], .012, "frame")
        self.tube("Latch barrel", [_skin(-.63, 2.016, d) for d in (-.013, .024)], .022, "alloy")
        for h in (1.23, 1.56, 2.62):
            self.tube("Passage hinge", [_skin(-1.086, h+dz, .016) for dz in (-.057, .057)],
                      .014, "metal")
        self.plaque("Door key", (-.566, -.536, 1.512, 1.598, .007), (0., .011), "frame")
        self.tube("Key cylinder", [_skin(-.551, 1.562, d) for d in (.009, .017)], .010, "alloy")

    def wiper(self):
        self.tube("Wiper hub", [_skin(.46, 1.694, d) for d in (0., .068)], .052, "rubber", 16)
        for offset in (-.038, .038):
            self.tube("Pantograph arm", [_skin(s+offset, z, .059) for s, z in (
                (.46, 1.694), (.53, 1.765), (.935, 2.331))], .015, "frame")
        self.tube("Wiper blade", [_skin(s, z, .043) for s, z in
                                  ((.601, 1.929), (.936, 2.33), (1.145, 2.638))], .018, "rubber")
        self.tube("Wiper knuckle", [_skin(s, 2.331, .056) for s in (.885, .985)], .021, "frame")
        self.tube("Sweep pin", [_skin(.46, 1.694, d) for d in (.066, .076)], .024, "metal")
        self.tube("Screen guard", [_skin(s, z, d) for s, z, d in (
            (-.122, 1.71, .004), (-.122, 1.758, .059), (-.182, 1.846, .078),
            (-.189, 1.878, .078), (-.162, 1.907, .078), (.886, 1.907, .078),
            (.936, 1.894, .078), (.985, 1.755, .061), (.985, 1.708, .003))], .015, "frame")

    def side_access(self, side):
        """Fixed quarter light, split sliding sash and recessed access leaf."""
        def panel(name, a, b, z0, z1, radius, depths, key):
            self.plaque(name, (*sorted((a*side, b*side)), z0, z1, radius), depths, key)

        def rim(name, a, b, z0, z1, radius, profile, key):
            self.surround(name, (*sorted((a*side, b*side)), z0, z1, radius), profile, key)

        def stud(name, s, z, d, length, radius, key):
            self.tube(name, [_skin(s*side, z, offset) for offset in (d, d+length)], radius, key)

        rim("Driving compartment access", 2.182, 3.103, .485, 2.931, .038,
            ((0., .001), (0., .009), (.012, .009), (.012, .001)), "rubber")
        panel("Sash post", 2.134, 2.205, 1.818, 2.905, .016, (-.051, .011), "black")
        panel("Opening light transom", 2.205, 3.042, 2.338, 2.404, .012,
              (-.042, .012), "frame")
        rim("Sliding sash", 2.262, 2.94, 2.443, 2.788, .025,
            ((0., -.009), (0., .012), (.013, .018), (.034, .018), (.04, .006),
             (.04, -.009)), "frame")
        rim("Sash guide", 2.27, 2.933, 2.45, 2.782, .017,
            ((0., .011), (0., .018), (.006, .018), (.006, .011)), "alloy")
        panel("Window catch", 2.525, 2.686, 2.362, 2.392, .007, (.011, .023), "alloy")
        # Recessed handle with separate lock, heel strip and fasteners.
        panel("Handle recess", 2.688, 2.961, 1.55, 1.764, .035, (0., .008), "rubber")
        panel("Handle flange", 2.71, 2.936, 1.571, 1.747, .019, (.008, .012), "metal")
        panel("Grip pocket", 2.731, 2.918, 1.591, 1.722, .015, (.012, .015), "shadow")
        self.tube("Folding grip", [_skin(s*side, z, d) for s, z, d in (
            (2.75, 1.674, .014), (2.772, 1.69, .024), (2.886, 1.69, .024),
            (2.902, 1.674, .014))], .009, "alloy")
        stud("Cylinder collar", 2.995, 1.649, 0., .013, .028, "frame")
        stud("Door cylinder", 2.995, 1.649, .013, .007, .019, "alloy")
        panel("Lock slot", 2.992, 2.998, 1.639, 1.659, .001, (.020, .021), "shadow")
        panel("Access sill", 2.225, 3.043, .45, .487, .006, (.0, .016), "alloy")
        for s in (2.241, 3.02):
            stud("Sill fastener", s, .469, .016, .005, .008, "frame")

    def light_stack(self, side):
        """Vertical daytime strip and individual optics at the corner return."""
        def panel(name, a, b, z0, z1, radius, depths, key):
            self.plaque(name, (*sorted((a*side, b*side)), z0, z1, radius), depths, key)

        panel("Corner lamp", 1.272, 1.537, 1.215, 1.634, .029, (0., .019), "black")
        panel("Lamp gasket", 1.31, 1.508, 1.239, 1.605, .017, (.019, .024), "rubber")
        panel("Daylight guide", 1.335, 1.373, 1.268, 1.574, .007, (.022, .031), "white")
        panel("Optic tray", 1.382, 1.471, 1.268, 1.574, .01, (.024, .029), "alloy")
        for i in range(6):
            z = 1.298+i*.049
            s = 1.422*side
            self.tube("Lamp cup", [_skin(s, z, d) for d in (.028, .034)], .022, "frame")
            self.tube("Emitter", [_skin(s, z, d) for d in (.034, .037)], .013,
                      "red" if i == 0 else "white")
        panel("Light stack cover", 1.317, 1.494, 1.25, 1.592, .013, (.038, .043), "lens")
        # Thin screen handrails stand clear of the glass and turn back into
        # their feet. The two returns are separate from the wiper linkage.
        self.tube("Front handrail", [_skin(s*side, h, d) for s, h, d in (
            (1.30, 1.784, .001), (1.316, 1.784, .036), (1.348, 1.803, .057),
            (1.365, 1.843, .060), (1.365, 2.716, .060), (1.348, 2.756, .057),
            (1.316, 2.775, .036), (1.30, 2.775, .001))], .0135, "frame")

    def controls(self):
        """The seat and desk are set to the right of the end passage."""
        self.tube("Driver pedestal", [(15.49, .465, z) for z in (1.047, 1.507)],
                  .089, "frame", 12)
        self.block("Seat cushion", (15.49, .465, 1.53), (.49, .512, .107), "interior", .048)
        self.block("Back rest", (15.269, .465, 1.84), (.12, .528, .658), "graphite", .056)
        self.block("Headrest", (15.26, .465, 2.228), (.15, .353, .173), "interior", .056)
        for y in (.179, .751):
            self.block("Arm rest", (15.464, y, 1.803), (.424, .058, .069), "frame", .025)

        section = [(16.254, 1.046), (16.567, 1.046), (16.567, 1.819),
                   (16.322, 1.819), (16.208, 1.746), (15.988, 1.746),
                   (15.988, 1.654), (16.254, 1.563)]
        self.plate("Driving desk", [(x, -.207, z) for x, z in section],
                   (0., 1.274, 0.), "interior", .017)
        for centre in (0., .421, .842):
            corners = [(16.202, centre-.173, 1.742), (16.202, centre+.173, 1.742),
                       (16.327, centre+.173, 1.821), (16.327, centre-.173, 1.821)]
            self.plate("Instrument mount", corners, (-.012, 0., .018), "frame", .005)
            face = [(16.199, centre-.159, 1.764), (16.199, centre+.159, 1.764),
                    (16.299, centre+.159, 1.827), (16.299, centre-.159, 1.827)]
            self.plate("Instrument LCD", face, (-.003, 0., .005), "screen")
        for i in range(5):
            self.block("Status indicator", (16.099, .352+.035*i, 1.748),
                       (.029, .023, .008), "lit", .002)
        for y in (-.036, .923):
            self.tube("Controller", [(16.08, y, 1.74), (16.11, y, 1.838)], .011, "alloy")
            self.block("Controller knob", (16.11, y, 1.836), (.058, .106, .044), "rubber", .021)

    def number(self):
        """Plain fleet numerals, set in Blender's bundled outline type."""
        font = bpy.data.curves.new("CabA / Index outlines", type="FONT")
        font.body = "3091"
        font.align_x = "CENTER"
        font.align_y = "CENTER"
        font.resolution_u = 4
        font.extrude = .01
        tmp = bpy.data.objects.new("CabA / Index outlines", font)
        bpy.context.collection.objects.link(tmp)
        try:
            evaluated = tmp.evaluated_get(bpy.context.evaluated_depsgraph_get())
            data = bpy.data.meshes.new_from_object(evaluated)
        finally:
            bpy.data.objects.remove(tmp, do_unlink=True)
            bpy.data.curves.remove(font)
        x, y, _ = zip(*(v.co for v in data.vertices))
        for v in data.vertices:
            s = .858+.245*(v.co.x-min(x))/(max(x)-min(x))
            z = 1.562+.088*(v.co.y-min(y))/(max(y)-min(y))
            # Project the relief along X. An offset along the changing shell
            # normal would shear the tiny inward corners of the numerals.
            px, py, _ = _skin(s, z)
            v.co = (px+.38*v.co.z, py, z)
        bm = bmesh.new()
        bm.from_mesh(data)
        bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=.000001)
        bm.to_mesh(data)
        bm.free()
        data.name = "CabA / Fleet 3091"
        data.materials.append(self.paints["number"])
        data.update()
        ob = bpy.data.objects.new(data.name, data)
        bpy.context.collection.objects.link(ob)
        self.parts.append(ob)

    def pair(self):
        """Batch by finish, retaining the drawn normals on both cab returns."""
        groups = {}
        for ob in self.parts:
            mesh = ob.data
            paint = mesh.materials[0]
            points, faces, smooth, normals = groups.setdefault(paint, ([], [], [], []))
            offset = len(points)
            points.extend(v.co[:] for v in mesh.vertices)
            faces.extend(tuple(i+offset for i in p.vertices) for p in mesh.polygons)
            smooth.extend(p.use_smooth for p in mesh.polygons)
            normals.extend(n.vector[:] for n in mesh.corner_normals)
            bpy.data.objects.remove(ob, do_unlink=True)
            bpy.data.meshes.remove(mesh)
        out = []
        for prefix, side in (("CabA / ", 1), ("CabB / ", -1)):
            for paint, (points, faces, smooth, normals) in groups.items():
                key = prefix+paint.name.removeprefix("P.cab.")
                mesh = bpy.data.meshes.new(key)
                mesh.from_pydata([(x*side, y*side, z) for x, y, z in points], [], faces)
                mesh.materials.append(paint)
                mesh.polygons.foreach_set("use_smooth", smooth)
                mesh.update()
                mesh.normals_split_custom_set([(x*side, y*side, z) for x, y, z in normals])
                ob = bpy.data.objects.new(key, mesh)
                bpy.context.collection.objects.link(ob)
                out.append(ob)
        return out


def _waist(s):
    return 1.04+.30*_blend(1.08, END, abs(s))


def build():
    cab = _Cab()
    cab.shell()
    cab.bumper()
    cab.destination()
    cab.end_door()
    cab.wiper()
    cab.controls()
    for side in (-1, 1):
        cab.side_access(side)
        cab.light_stack(side)
    cab.number()
    return cab.pair()
