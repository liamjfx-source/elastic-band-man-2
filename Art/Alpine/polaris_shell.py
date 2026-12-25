"""High Ridge Bhe 4/6 saloon body, glazing and sliding leaves for Blender.

Metres in the common railhead frame. +X faces the uphill cab. Operator
photography informs the primary colours, profile and pane arrangement.
Stations, fittings and construction details are estimates for this visual
model. No reference images, operator marks or external meshes are embedded.
"""
from math import cos, pi, sin, tau

import bmesh
import bpy


START, JOIN = .32, 14.67
LOW_EDGE, HIGH_EDGE = 3.98, 5.72
INSIDE = 1.229
SKIN = 1.282
# Endpoints of the real apertures in the art model, sill and sliding joint.
GLAZING = (
    (.54, 1.999, 1.644, 2.327),
    (2.141, 3.65, 1.490, 2.542),
    (6.03, 7.181, 1.490, 2.542),
    (7.529, 9.105, 1.722, 2.327),
    (9.252, 10.828, 1.722, 2.327),
    (10.975, 12.551, 1.722, 2.327),
    (12.698, 14.274, 1.722, 2.327),
)
PALETTE = {
    # sRGB, roughness, metalness.
    "Vermilion": ("CF4919", .285, .14),
    "Reveal": ("6C2917", .40, .12),
    "Obsidian": ("151C22", .189, .21),
    "Aluminium": ("D8DDDC", .27, .44),
    "Bumper": ("616969", .41, .59),
    "Machined": ("A1ADB0", .26, .75),
    "Anodised": ("293239", .32, .60),
    "Enamel": ("EEF0E9", .24, .16),
    "Rubber": ("10151A", .58, .02),
    "Fold": ("272F32", .48, .11),
    "Recess": ("080D12", .76, .02),
    "Glass": ("CBDFE5", .044, .0),
    "Slider": ("A2C4D2", .067, .0),
    "Lining": ("E4E0D4", .49, .04),
    "Floor": ("4A555B", .68, .02),
    "Aisle": ("343F44", .61, .06),
    "Gold": ("EFAA31", .31, .17),
    "Lime": ("89BA49", .24, .11),
    "Lamp": ("FFF2D8", .28, .01),
}


def _materials():
    def channel(v):
        t = v/255
        return t/12.92 if t <= .04045 else ((t+.055)/1.055)**2.4

    result = {}
    for key, (code, rough, metal) in PALETTE.items():
        name = "P.shell."+key
        m = bpy.data.materials.get(name)
        if m is None:
            m = bpy.data.materials.new(name)
            m.diffuse_color = (*[channel(v) for v in bytes.fromhex(code)], 1.)
            m.roughness, m.metallic = rough, metal
            m.use_nodes = True
            shader = m.node_tree.nodes.get("Principled BSDF").inputs
            shader["Base Color"].default_value = m.diffuse_color
            shader["Roughness"].default_value = rough
            shader["Metallic"].default_value = metal
            if key in ("Glass", "Slider"):
                shader["IOR"].default_value = 1.48
                shader["Transmission Weight"].default_value = .986
            elif key == "Lamp":
                shader["Emission Color"].default_value = m.diffuse_color
                shader["Emission Strength"].default_value = 2.4
        result[key] = m
    return result


def _outline(rect, offset=0., steps=6):
    """CCW in XZ, with independent lower and upper corner radii."""
    a, b, lo, hi, rb, rt = rect
    points = []
    for i, (u, z, r) in enumerate(((a+rb, lo+rb, rb), (b-rb, lo+rb, rb),
                                    (b-rt, hi-rt, rt), (a+rt, hi-rt, rt))):
        if r+offset == 0:
            points.append((u, z))
        else:
            for j in range(steps+1):
                angle = pi+(i+j/steps)*pi*.5
                points.append((u+(r+offset)*cos(angle), z+(r+offset)*sin(angle)))
    return points


def _expanded(rect, offset):
    a, b, lo, hi, rb, rt = rect
    return a-offset, b+offset, lo-offset, hi+offset, rb+offset, rt+offset


class _Batch:
    """Separate rigid assemblies with material slots and baked reflections."""

    def __init__(self, name, end=1, side=1):
        self.name, self.end, self.side = name, end, side
        self.points, self.faces, self.colours, self.smooth = [], [], [], []

    def _face(self, ids, colour, smooth=False):
        self.faces.append(ids if self.end*self.side == 1 else ids[::-1])
        self.colours.append(colour)
        self.smooth.append(smooth)

    def _rows(self, rows, colours, *, wrap=False, smooth=(), caps=None):
        n, first = len(rows[0]), len(self.points)
        for row in rows:
            if len(row) != n:
                raise ValueError("Saloon cross sections must have equal station counts")
            self.points.extend((self.end*x, self.side*y, z) for x, y, z in row)
        for i in range(len(rows) if wrap else len(rows)-1):
            a = first+i*n
            b = first+((i+1) % len(rows))*n
            for j in range(n):
                k = (j+1) % n
                paint = colours(i, j) if callable(colours) else colours
                self._face((a+j, a+k, b+k, b+j), paint,
                           smooth(i, j) if callable(smooth) else j in smooth)
        if not wrap:
            a, b = caps if caps else (colours, colours)
            self._face(tuple(reversed(range(first, first+n))), a)
            self._face(tuple(range(len(self.points)-n, len(self.points))), b)

    def run(self, x0, x1, section, colour, *, smooth=()):
        rows = [[(x, y, z) for y, z in section] for x in (x0, x1)]
        self._rows(rows, colour, smooth=smooth)

    def block(self, x0, x1, y0, y1, z0, z1, colour):
        self.run(x0, x1, [(y0, z0), (y1, z0), (y1, z1), (y0, z1)], colour)

    def plate(self, rect, y0, y1, colour, steps=6):
        ring = _outline(rect, steps=steps)
        rows = [[(x, y, z) for x, z in ring] for y in (y1, y0)]
        self._rows(rows, colour)

    def rim(self, profile, colour, steps=6):
        """Wrap a closed cross section around an actual through-opening."""
        rows = [[(x, y, z) for x, z in _outline(rect, steps=steps)] for rect, y in profile]
        self._rows(rows, colour, wrap=True)

    def trim(self, rect, profile, colour, steps=6):
        self.rim([(_expanded(rect, amount), y) for amount, y in profile], colour, steps)

    def button(self, x, z, y0, y1, radius, colour, n=12):
        rows = [[(x+radius*cos(j*tau/n), y, z+radius*sin(j*tau/n))
                 for j in range(n)] for y in (y1, y0)]
        self._rows(rows, colour, smooth=range(n))

    def link(self, materials):
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.points, [], self.faces)
        keys = {key: j for j, key in enumerate(dict.fromkeys(self.colours))}
        for key in keys:
            mesh.materials.append(materials[key])
        mesh.polygons.foreach_set("material_index", [keys[k] for k in self.colours])
        mesh.polygons.foreach_set("use_smooth", self.smooth)
        mesh.update()
        obj = bpy.data.objects.new(self.name, mesh)
        bpy.context.collection.objects.link(obj)
        return obj


def _roof(body):
    # The two transverse quarters share all 13 sample points with the cab.
    arc = [(1.025+.300*cos(i*pi/24), 3.12+.380*sin(i*pi/24)) for i in range(13)]
    section = [(-y, z) for y, z in reversed(arc)]+arc
    body.run(START, JOIN, section, "Vermilion",
             smooth=[i for i in range(25) if i != 12])
    body.block(START, JOIN, -INSIDE, INSIDE, 3.050, 3.120, "Lining")
    for s in (-1, 1):
        y = .484*s
        body.block(.395, 14.588, y-.052, y+.052, 3.034, 3.050, "Anodised")
        for i in range(8):
            x = .435+1.764*i
            body.block(x, x+1.690, y-.039, y+.039, 3.028, 3.034, "Lamp")


def _floor(body):
    # The floor rides 16 mm above the bogie swivel tops. Along the twin
    # longitudinal bearers its thickness increases to 16.5 mm.
    stations = [(START, .82, .016), (1.59, .82, .016), (1.60, .82, .0165),
                (3., .82, .0165), (3.73, .58, .0165), (5.97, .58, .0165),
                (6.70, .82, .0165), (11.54, .82, .0165), (11.55, .82, .016),
                (JOIN, .82, .016)]
    bands = [(-INSIDE, -.418, "Floor"), (-.418, -.405, "Aluminium"),
             (-.405, .405, "Aisle"), (.405, .418, "Aluminium"), (.418, INSIDE, "Floor")]
    for a, b, paint in bands:
        rows = [[(x, a, z-h), (x, b, z-h), (x, b, z), (x, a, z)] for x, z, h in stations]
        body._rows(rows, paint)


def _lower(wall, a, b):
    # Waist rail and lower apron run into the corresponding livery seams on
    # the two driving ends. The outboard step near the entrance is recessed.
    stations = [a, b] if b != JOIN else [a, 14.424, 14.50, 14.59, JOIN]
    rows = []
    for x in stations:
        u = max(0., (x-14.424)/(JOIN-14.424))
        y = SKIN+(.0376*u*u*(3-2*u))
        section = [(INSIDE, .37), (y-.019, .37), (y-.005, .384),
                   (y, .405), (y, .920), (y+.0018, .920),
                   (y+.0018, 1.340), (y+.0054, 1.340),
                   (y+.0054, 1.460), (INSIDE, 1.460)]
        rows.append([(x, v, z) for v, z in section])
    colours = ("Bumper", "Bumper", "Bumper", "Bumper", "Vermilion",
               "Vermilion", "Aluminium", "Aluminium", "Aluminium", "Lining")
    wall._rows(rows, lambda i, j: colours[j], caps=("Bumper", "Bumper"))


def _jamb(wall, a, b):
    stations = [a, b] if b != JOIN else [a, 14.424, 14.50, 14.59, JOIN]
    rows = []
    for x in stations:
        t = max(0., (x-14.424)/(JOIN-14.424))
        y = SKIN+.0376*t*t*(3-2*t)
        rows.append([(x, INSIDE, 1.46), (x, y, 1.46), (x, y, 2.966), (x, INSIDE, 2.966)])
    wall._rows(rows, lambda i, j: "Lining" if j == 3 else "Obsidian",
               caps=("Obsidian", "Obsidian"))


def _window(wall, station):
    a, b, lo, split = station
    hi, r = 2.855, .081
    opening = (a, b, lo, hi, r, r)
    # Follow the sampled glazing radius with separate solid sills and
    # headers. The window remains clear all the way through the wall.
    lower = _outline(opening)[:14]
    for header in (False, True):
        rows = []
        for x, bottom in lower:
            u, v = (hi-(bottom-lo), 2.966) if header else (1.46, bottom)
            rows.append([(x, INSIDE, u), (x, SKIN, u), (x, SKIN, v), (x, INSIDE, v)])
        wall._rows(rows, lambda i, j: "Lining" if j == 3 else "Obsidian",
                   caps=("Obsidian", "Obsidian"))
    wall.plate((a, b, lo, split-.013, r, 0.), 1.249, 1.263, "Glass")
    wall.plate((a, b, split+.013, hi, 0., r), 1.244, 1.258, "Slider")
    wall.trim(opening, [(-.012, 1.235), (-.012, 1.276), (-.005, 1.286),
                        (.012, 1.286), (.021, 1.282), (.021, 1.235)], "Rubber")
    wall.trim(opening, [(.017, 1.282), (.021, 1.291), (.028, 1.291),
                        (.035, 1.285), (.036, 1.282)], "Anodised")
    wall.trim(opening, [(-.010, 1.235), (.016, 1.235),
                        (.018, INSIDE), (.002, INSIDE)], "Lining")
    wall.block(a+.011, b-.011, 1.244, 1.277, split-.013, split+.013, "Anodised")
    wall.block(a+.012, b-.012, 1.277, 1.283, split-.007, split+.006, "Machined")
    for x in (a+.104, b-.104):
        wall.plate((x-.043, x+.043, split-.013, split+.019, .008, .008),
                   1.283, 1.291, "Rubber", 3)
        wall.block(x-.016, x+.016, INSIDE, 1.244, split-.009, split+.025, "Machined")
        wall.button(x, split+.003, 1.291, 1.292, .006, "Aluminium", 8)
    for x in (a+.205, b-.205):
        wall.plate((x-.064, x+.064, hi-.024, hi-.011, .004, .004),
                   1.258, 1.275, "Anodised", 3)


def _entrance(wall):
    wall.block(LOW_EDGE, HIGH_EDGE, INSIDE, 1.322, .37, .509, "Bumper")
    wall.block(LOW_EDGE, HIGH_EDGE, INSIDE, 1.322, .509, .58, "Machined")
    wall.block(LOW_EDGE, HIGH_EDGE, INSIDE, SKIN, 2.928, 2.966, "Obsidian")
    wall.block(3.042, 6.658, SKIN, 1.324, 2.928, 2.958, "Anodised")
    wall.block(3.062, 6.638, 1.324, 1.325, 2.946, 2.953, "Machined")
    for z in (.527, .541, .555):
        wall.block(3.995, 5.705, 1.322, 1.325, z, z+.005, "Rubber")
    for x in (3.961, 5.739):
        wall.block(x-.018, x+.018, SKIN, 1.291, .58, 2.928, "Rubber")
        for z in (.677, 1.393, 2.845):
            wall.button(x, z, 1.291, 1.292, .007, "Machined", 8)
    # Fixed ribbed threshold, with tactile borders just inside the vestibule.
    for y in (1.243, 1.266, 1.289):
        wall.block(4., 5.70, y, y+.009, .58, .581, "Anodised")
    wall.block(4., 5.70, 1.302, 1.321, .58, .581, "Gold")


def _shoulders(wall):
    """Access covers follow the same faceted ellipse as the underlying roof."""
    def yz(u, offset):
        i = int(u)
        a = i*pi/24
        b = a+pi/24
        # Interpolate the chord so a cut between roof vertices sits flush.
        def sample(f):
            return f(a)+(f(b)-f(a))*(u-i)
        return 1.025+(.300+offset)*sample(cos), 3.12+(.38+offset)*sample(sin)

    def strip(x0, x1, lo, hi, base, depth, finish):
        path = [lo]+[i for i in range(2, 7) if lo < i < hi]+[hi]
        section = [yz(t, depth) for t in path]+[yz(t, base) for t in reversed(path)]
        n = len(path)
        wall.run(x0, x1, section, finish, smooth=[*range(n-1), *range(n, 2*n-1)])

    strip(.36, 14.646, 1.30, 6.08, 0., .0015, "Reveal")
    for j in range(8):
        x = .365+1.785*j
        strip(x, x+1.778, 1.4, 5.996, .0015, .004, "Vermilion")
        for dx in (.307, 1.477):
            strip(x+dx-.014, x+dx+.014, 2.44, 3.53, .004, .005, "Reveal")
            strip(x+dx-.005, x+dx+.005, 2.52, 3.43, .005, .0056, "Anodised")


def _service(wall):
    """Mixed-height skirt hatches preserve the livery across the seam."""
    for x, width, foot, top in ((1.31, .526, .553, .790), (2.631, .648, .523, .989),
                                (6.978, .419, .588, .820), (8.879, 1.193, .442, 1.093),
                                (11.967, .684, .682, 1.112)):
        a, b = x-width*.5, x+width*.5
        rect = (a, b, foot, top, .016, .016)
        wall.trim(rect, [(0., SKIN), (0., 1.288), (.007, 1.288), (.007, SKIN)],
                  "Recess", 3)
        if top > .92:
            wall.plate((a, b, .92, top, 0., .016), SKIN+.0018, 1.288, "Vermilion", 3)
            wall.plate((a, b, foot, .92, .016, 0.), SKIN, 1.288, "Bumper", 3)
        else:
            wall.plate(rect, SKIN, 1.288, "Bumper", 3)
        for u in (a+.092, b-.092):
            wall.button(u, top-.054, 1.288, 1.291, .015, "Aluminium", 10)
            wall.button(u, top-.054, 1.291, 1.292, .007, "Recess", 6)
            wall.block(u-.052, u+.052, 1.288, 1.292, foot-.005, foot+.006, "Machined")
    # Louvres low on the body, clear of the folding steps and running gear.
    for x in (1.978, 7.834, 10.167, 13.278):
        wall.plate((x-.198, x+.198, .447, .545, .014, .014), SKIN, 1.285, "Recess", 3)
        for j in range(4):
            z = .462+.021*j
            wall.run(x-.188, x+.188, [(1.285, z), (1.292, z-.003),
                                       (1.292, z+.004), (1.285, z+.011)], "Bumper")
    wall.block(START, 3.946, 1.263, 1.278, .350, .374, "Anodised")
    wall.block(5.754, 14.654, 1.263, 1.278, .350, .374, "Anodised")


def _type():
    """Outline the fleet data once with Blender's built-in typeface."""
    font = bpy.data.curves.new("Saloon lettering", type="FONT")
    font.body = "30 km/h   3091"
    font.extrude = .012
    font.resolution_u = 3
    temp = bpy.data.objects.new("Saloon lettering", font)
    bpy.context.collection.objects.link(temp)
    bm = bmesh.new()
    try:
        evaluated = temp.evaluated_get(bpy.context.evaluated_depsgraph_get())
        try:
            bm.from_mesh(evaluated.to_mesh())
        finally:
            evaluated.to_mesh_clear()
        bmesh.ops.remove_doubles(bm, verts=list(bm.verts), dist=1.e-6)
        bm.verts.index_update()
        vertices = [v.co.copy() for v in bm.verts]
        faces = [tuple(v.index for v in f.verts) for f in bm.faces]
    finally:
        bm.free()
        bpy.data.objects.remove(temp, do_unlink=True)
        bpy.data.curves.remove(font)
    bounds = [(min(v), max(v)-min(v)) for v in zip(*vertices)]
    (x0, w), (z0, h), (d0, depth) = bounds
    return [(.372*((u-x0)/w-.5), .041*(v-z0)/h,
             .0015*(d-d0)/depth) for u, v, d in vertices], faces


def _legend(wall, outlines):
    vertices, faces = outlines
    base = len(wall.points)
    # Reading direction depends on the observer's side, independent of car.
    wall.points.extend((wall.end*14.104-wall.side*u, wall.side*(SKIN+d), .514+z)
                       for u, z, d in vertices)
    for face in faces:
        wall.faces.append(tuple(base+i for i in face))
        wall.colours.append("Enamel")
        wall.smooth.append(False)


def _side(wall):
    for a, b, sequence in ((START, LOW_EDGE, GLAZING[:2]), (HIGH_EDGE, JOIN, GLAZING[2:])):
        _lower(wall, a, b)
        current = a
        for station in sequence:
            _jamb(wall, current, station[0])
            _window(wall, station)
            current = station[1]
        _jamb(wall, current, b)
    wall.block(START, JOIN, INSIDE, 1.325, 2.966, 3.08, "Aluminium")
    wall.block(START, JOIN, INSIDE, 1.3226, 3.08, 3.12, "Vermilion")
    _entrance(wall)
    _shoulders(wall)
    _service(wall)


def _door(leaf, direction):
    x = 4.85+direction*.435
    # Rigid plug door. All moving components stay in the outer 32 mm lane.
    opening = (x-.249, x+.249, 1.373, 2.682, .063, .065)
    outside = (x-.421, x+.421, .586, 2.903, .014, .027)
    leaf.rim([(opening, 1.294), (opening, 1.318), (outside, 1.318),
              (_expanded(outside, .004), 1.314), (_expanded(outside, .004), 1.298),
              (outside, 1.294)], "Enamel")
    leaf.plate(opening, 1.300, 1.310, "Glass")
    leaf.trim(opening, [(-.012, 1.295), (-.012, 1.317), (-.004, 1.323),
                        (.019, 1.323), (.026, 1.318), (.026, 1.295)], "Rubber")
    leaf.trim(opening, [(.024, 1.318), (.026, 1.322), (.034, 1.322),
                        (.039, 1.318)], "Machined")
    for sign in (-1, 1):
        u = x+.430*sign
        leaf.block(u-.005, u+.005, 1.297, 1.316, .594, 2.894, "Rubber")
        u = x+.271*sign
        leaf.block(u-.052, u+.052, 1.298, 1.315, 2.907, 2.928, "Anodised")
    leaf.plate((x-.415, x+.415, .611, .704, .008, .008), 1.318, 1.321, "Machined", 3)
    for z in (.627, .65, .673):
        leaf.block(x-.395, x+.395, 1.321, 1.323, z, z+.005, "Anodised")
    u = x-direction*.338
    leaf.button(u, 1.316, 1.318, 1.321, .053, "Anodised", 20)
    leaf.button(u, 1.316, 1.321, 1.323, .046, "Lime", 20)
    leaf.button(u, 1.316, 1.323, 1.324, .031, "Rubber", 16)
    for side in (-1, 1):
        glyph = [(u+side*.005, 1.305), (u+side*.021, 1.316), (u+side*.005, 1.327)]
        if side < 0:
            glyph.reverse()
        leaf._rows([[(a, y, b) for a, b in glyph] for y in (1.325, 1.324)], "Enamel")


def _bellows(g):
    # Rubber convolutions wrap the outside of the clear gangway. The centre
    # floor is borne by the shared bogie at Z=.804.
    g.block(-START, START, -1.024, 1.024, .804, .82, "Aisle")
    folds = [(-.320, 1.245), (-.29, 1.245), (-.282, 1.165)]
    for j in range(7):
        x = -.24+.08*j
        folds.extend([(x-.013, 1.242), (x-.007, 1.250), (x+.007, 1.250),
                      (x+.013, 1.242), (x+.039, 1.165)])
    folds.extend([(.29, 1.245), (.32, 1.245)])
    rows = []
    for x, w in folds:
        crown = 3.293+(w-1.25)
        section = [(-w, .804), (-1.024, .804), (-1.024, 2.762), (-.884, 2.902),
                   (.884, 2.902), (1.024, 2.762), (1.024, .804), (w, .804)]
        for s in (1, -1):
            for j in range(7):
                a = j*pi/12 if s == 1 else (6-j)*pi/12
                section.append((s*(w-.198+.198*cos(a)), crown-.198+.198*sin(a)))
        rows.append([(x, y, z) for y, z in section])
    g._rows(rows, lambda i, j: "Fold" if i % 5 == 4 and j >= 7 else "Rubber",
            caps=("Anodised", "Anodised"))
    for s in (-1, 1):
        y = s*1.205
        g.block(-START, START, y-.031, y+.031, .40, .804, "Rubber")
        for i in range(-3, 4):
            g.block(i*.08-.01, i*.08+.01, y-.04, y+.04, .41, .804, "Fold")


def build():
    """Create the shell in the active collection with the four pairs closed."""
    paints = _materials()
    lettering = _type()
    objects = []
    for label, end in (("A", 1), ("B", -1)):
        body = _Batch(f"Shell{label} / Deck and shoulders", end)
        _floor(body)
        _roof(body)
        objects.append(body.link(paints))
        for side, name in ((-1, "starboard"), (1, "port")):
            wall = _Batch(f"Shell{label} / {name}", end, side)
            _side(wall)
            _legend(wall, lettering)
            objects.append(wall.link(paints))
            for direction in (-1, 1):
                axis = "inboard" if direction < 0 else "outboard"
                leaf = _Batch(f"Door{label} / {name} {axis}", end, side)
                _door(leaf, direction)
                obj = leaf.link(paints)
                obj["slide_m"] = end*direction*.90
                obj["side_y"] = side
                objects.append(obj)
    joint = _Batch("Joint / Concertina")
    _bellows(joint)
    objects.append(joint.link(paints))
    return objects
