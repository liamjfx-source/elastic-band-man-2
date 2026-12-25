"""Visible roof fittings for the High Ridge POLARIS Bhe 4/6 art model.

Run in Blender. Metres, +X towards cab A, railhead Z=0. Objects are created
in the current collection without changing the scene, selection or units.

The operator's POLARIS factsheet confirms three pairs of collectors, active
ventilation and the overall 3.695 m height. The 3091 photo informs the
silhouette and finishes. Stations, linkage lengths, insulator and fan details,
hatch pattern, 3.50 m roof plane and 4.80 m wires are visual estimates for this
model. This is an illustration of two poses, not an engineering drawing.
"""
from math import cos, sin, sqrt, tau

import bpy
from mathutils import Vector


DECK = 3.50
STOWED = 3.695
RAISED = 4.80
WIRES = (-.42, .42)
# X under the contact strips, direction of the folded elbow.
STATIONS = ((12.55, -1), (2.75, 1), (-12.55, 1))
ARM_LENGTH = .88
PALETTE = {
    # sRGB, roughness, metalness
    "orange": ("CF4919", .245, .22),
    "edge": ("AB3916", .44, .13),
    "shell": ("49545A", .39, .55),
    "frame": ("293239", .36, .55),
    "alloy": ("94A1A5", .31, .75),
    "zinc": ("B8C1C2", .27, .78),
    "rubber": ("161C21", .66, .03),
    "carbon": ("0D1519", .50, .12),
    "jade": ("158451", .23, .04),
    "glaze": ("34B781", .21, .03),
    "copper": ("C4773D", .31, .80),
    "brass": ("D9AB58", .35, .65),
}


def _materials():
    def linear(byte):
        v = byte/255
        return v/12.92 if v <= .04045 else ((v+.055)/1.055)**2.4

    paints = {}
    for key, (colour, roughness, metal) in PALETTE.items():
        name = "P.roof."+key
        paint = bpy.data.materials.get(name)
        if paint is None:
            paint = bpy.data.materials.new(name)
            paint.diffuse_color = [linear(v) for v in bytes.fromhex(colour)]+[1.]
            paint.metallic, paint.roughness = metal, roughness
            paint.use_nodes = True
            shader = paint.node_tree.nodes.get("Principled BSDF")
            shader.inputs["Base Color"].default_value = paint.diffuse_color
            shader.inputs["Metallic"].default_value = metal
            shader.inputs["Roughness"].default_value = roughness
        paints[key] = paint
    return paints


class _Part:
    """Batch small closed components by maintenance assembly, not by screw."""

    def __init__(self, label, direction, x=0., y=0.):
        self.label, self.direction, self.x, self.y = label, direction, x, y
        self.points, self.faces, self.inks, self.smooth = [], [], [], []

    def _face(self, indices, ink, smooth=False):
        self.faces.append(indices if self.direction > 0 else indices[::-1])
        self.inks.append(ink)
        self.smooth.append(smooth)

    def _loft(self, rows, materials, smooth=False):
        n = len(rows[0])
        for i, row in enumerate(rows):
            first = len(self.points)
            self.points.extend((self.x+self.direction*x, self.y+y, DECK+z) for x, y, z in row)
            if i == 0:
                self._face(tuple(reversed(range(first, first+n))), materials[0])
            else:
                for j in range(n):
                    a, b = first+j, first+(j+1) % n
                    self._face((a-n, b-n, b, a), materials[i], smooth)
        self._face(tuple(range(first, first+n)), materials[-1])

    def plate(self, x, y, z, length, width, height, ink, cut=0.):
        """Rectangular plate centred in plan, with its underside at z."""
        a, b = length/2, width/2
        if cut:
            if not 0 < cut < min(a, b):
                raise ValueError("Invalid roof plate corner")
            path = [(-a+cut, -b), (a-cut, -b), (a, -b+cut), (a, b-cut),
                    (a-cut, b), (-a+cut, b), (-a, b-cut), (-a, -b+cut)]
        else:
            path = [(-a, -b), (a, -b), (a, b), (-a, b)]
        rows = [[(x+u, y+v, h) for u, v in path] for h in (z, z+height)]
        self._loft(rows, [ink, ink])

    def spindle(self, x, y, profile, count=10):
        angles = [tau*i/count for i in range(count)]
        rows = [[(x+r*cos(a), y+r*sin(a), z) for a in angles] for r, z, _ in profile]
        self._loft(rows, [paint for _, _, paint in profile], True)

    def rod(self, start, end, radius, ink, sides=8):
        """Turn the section about the actual endpoints so pins stay on axis."""
        a, b = Vector(start), Vector(end)
        axis = (b-a).normalized()
        ref = Vector((0, 0, 1) if abs(axis.z) < .95 else (1, 0, 0))
        u = axis.cross(ref).normalized()
        v = axis.cross(u)
        section = [(u*cos(tau*i/sides)+v*sin(tau*i/sides))*radius for i in range(sides)]
        self._loft([[centre+w for w in section] for centre in (a, b)], [ink, ink], True)

    def ring(self, x, y, z, r, wire, ink, segments=24):
        """Closed four-sided wire with smoothed highlights for a fan guard."""
        offset = len(self.points)
        for i in range(segments):
            a = tau*i/segments
            for radius, height in ((r+wire, z), (r, z+wire), (r-wire, z), (r, z-wire)):
                self.points.append((self.x+self.direction*(x+radius*cos(a)),
                                    self.y+y+radius*sin(a), DECK+height))
            first, second = offset+4*i, offset+4*((i+1) % segments)
            for j in range(4):
                k = (j+1) % 4
                self._face((first+j, second+j, second+k, first+k), ink, smooth=True)

    def arm(self, start, end, y, width, thickness, ink):
        """Oriented rectangular link between two XZ pivots."""
        a, b = (Vector((u, y, z)) for u, z in (start, end))
        u = Vector((0, width*.5, 0))
        v = (b-a).cross(u).normalized()*thickness*.5
        rows = [[c-u-v, c+u-v, c+u+v, c-u+v] for c in (a, b)]
        self._loft(rows, [ink, ink])

    def object(self, paints):
        mesh = bpy.data.meshes.new(self.label)
        mesh.from_pydata(self.points, [], self.faces)
        keys = {key: i for i, key in enumerate(dict.fromkeys(self.inks))}
        for key in keys:
            mesh.materials.append(paints[key])
        mesh.polygons.foreach_set("material_index", [keys[k] for k in self.inks])
        mesh.polygons.foreach_set("use_smooth", self.smooth)
        mesh.update()
        obj = bpy.data.objects.new(self.label, mesh)
        bpy.context.collection.objects.link(obj)
        return obj


def _insulator(p, x, y):
    p.plate(x, y, 0., .122, .112, .007, "rubber", .015)
    p.spindle(x, y, [(.043, .007, "frame"), (.043, .014, "alloy"),
                     (.026, .016, "jade"), (.043, .020, "jade"),
                     (.041, .024, "glaze"), (.024, .028, "jade"),
                     (.042, .034, "jade"), (.040, .038, "glaze"),
                     (.024, .042, "jade"), (.040, .048, "jade"),
                     (.038, .052, "glaze"), (.022, .056, "jade"),
                     (.026, .059, "copper"), (.026, .065, "alloy")])


def _pivot(p, centre, radius, half_width):
    x, z = centre
    p.rod((x, -half_width, z), (x, half_width, z), radius, "frame", 12)
    for sign in (-1, 1):
        y = sign*half_width
        p.rod((x, y, z), (x, y+sign*.006, z), radius*.83, "alloy")
        p.rod((x, y+sign*.006, z), (x, y+sign*.010, z), radius*.51, "brass", 6)


def _skids(p, z):
    # Articulated crosshead with two separated carbon strips. Downturned
    # horns stay below the contact plane throughout the transport envelope.
    p.plate(0., 0., z-.042, .199, .12, .018, "frame", .014)
    for x in (-.078, .078):
        p.plate(x, 0., z-.024, .041, .504, .012, "alloy", .005)
        p.plate(x, 0., z-.012, .032, .48, .012, "carbon", .003)
        for sign in (-1, 1):
            points = [(x, sign*v, z-h) for v, h in
                      ((.246, .018), (.284, .025), (.323, .045), (.354, .083))]
            for a, b, ink in zip(points, points[1:], ("frame", "frame", "jade")):
                p.rod(a, b, .008, ink, 6)


def _jumper(p, sign):
    """Short terminal box and loop outboard of each collector frame."""
    p.plate(-.327, sign*.131, 0., .175, .129, .014, "rubber", .011)
    p.plate(-.327, sign*.131, .014, .155, .113, .038, "shell", .010)
    p.plate(-.327, sign*.131, .052, .164, .122, .009, "alloy", .009)
    p.spindle(-.315, sign*.131, [(.024, .061, "rubber"), (.024, .070, "rubber"),
                                  (.018, .073, "brass"), (.018, .081, "brass")], 8)
    # The small stub terminates flush with the inside of the cable tray.
    p.rod((-.351, sign*.19, .012), (-.351, sign*.256, .012), .010, "rubber")
    cable = [(-.315, sign*.131, .078), (-.294, sign*.131, .105),
             (-.241, sign*.131, .116), (-.193, sign*.131, .107),
             (-.160, sign*.131, .085)]
    for a, b in zip(cable, cable[1:]):
        p.rod(a, b, .007, "copper", 6)
    p.plate(-.156, sign*.131, .086, .034, .033, .009, "brass", .006)


def _tie(p, start, end, shift, y):
    """Pin the guide rod to a pair of short rocker plates beside a main arm."""
    for x, z in (start, end):
        p.arm((x, z), (x+shift, z), y, .011, .018, "frame")
        p.rod((x+shift, y-.012, z), (x+shift, y+.012, z), .010, "brass")
    p.rod((start[0]+shift, y, start[1]), (end[0]+shift, y, end[1]), .006, "alloy")


def _collector(index, x, direction, y, top):
    half = "A" if x > 0 else "B"
    side = "port" if y > 0 else "starboard"
    p = _Part(f"Roof{half} / Collector {index} {side}", direction, x, y)
    for sign in (-1, 1):
        for u in (-.145, .79):
            _insulator(p, u, sign*.132)
        p.plate(.326, sign*.132, .065, 1.08, .038, .021, "frame", .004)
        p.plate(0., sign*.109, .086, .075, .027, .036, "shell", .006)
        p.plate(.506, sign*.132, .086, .032, .039, .034, "shell", .005)
        p.rod((.011, sign*.126, .107), (.137, sign*.132, .103), .007, "alloy")
        p.rod((.13, sign*.132, .103), (.49, sign*.132, .103), .017, "rubber")
        for j in range(8):
            u = .145+j*.045
            p.rod((u, sign*.132, .103), (u+.011, sign*.132, .103), .019, "alloy", 6)
    for u in (-.145, .79):
        p.plate(u, 0., .065, .037, .226, .021, "shell")
    _jumper(p, 1 if y > 0 else -1)

    # Equal-length arms model the two poses with the same pin separations.
    # Lateral spacing lets the forks straddle the box beam when folded.
    base = (0., .102)
    crown = (0., top-.046)
    rise = (crown[1]-base[1])*.5
    elbow = (sqrt(ARM_LENGTH**2-rise**2), base[1]+rise)
    _pivot(p, base, .020, .12)
    _pivot(p, elbow, .020, .10)
    _pivot(p, crown, .012, .094)
    p.arm(base, elbow, 0., .046, .030, "frame")
    for sign in (-1, 1):
        p.arm(elbow, crown, sign*.053, .019, .020, "shell")
    _tie(p, base, elbow, -.074, -.086)
    _tie(p, elbow, crown, .067, .086)
    p.rod((elbow[0]*.46, -.053, elbow[1]+.54*rise),
          (elbow[0]*.46, .053, elbow[1]+.54*rise), .008, "frame")
    _skids(p, top)
    return p


def _walkway(half, direction, side):
    """Flat shoulder access covers with recessed louvres and a conduit tray."""
    p = _Part(f"Roof{half} / Edge "+("port" if side > 0 else "starboard"), direction)
    y = side*.918
    # Outboard covers stop before the compound curve at each cab corner.
    # The trays sit further inboard so they can run to the nose.
    p.plate(8.35, y, 0., 15.70, .195, .009, "edge")
    for i in range(10):
        x = .5+1.57*(i+.5)
        p.plate(x, y, .009, 1.562, .19, .015, "orange", .009)
        for dx in (-.65, .65):
            p.plate(x+dx, y, .024, .029, .085, .004, "frame", .003)
            p.plate(x+dx, y, .028, .013, .056, .003, "alloy")
        if i in (2, 5, 8):
            p.plate(x, y, .024, 1.15, .134, .007, "rubber", .009)
            for j in range(18):
                p.plate(x+(j-8.5)*.062, y, .031, .041, .121, .008, "shell")
    p.plate(8.445, side*.734, 0., 15.89, .116, .021, "shell")
    for v in (.708, .758):
        p.rod((.51, side*v, .04), (16.38, side*v, .04), .020, "rubber", 8)
    for j in range(19):
        p.plate(.56+j*.876, side*.734, .021, .051, .106, .045, "alloy")
    return p


def _fan(p, x, y):
    # Dark recess, raised aluminium seat and separate swept impeller vanes.
    p.spindle(x, y, [(.27, .157, "shell"), (.27, .169, "alloy"),
                     (.256, .183, "shell"), (.246, .183, "alloy"),
                     (.246, .171, "rubber"), (.241, .171, "carbon")], 24)
    for i in range(7):
        a = i*tau/7
        outline = [(.041, 0.), (.135, -.02), (.214, .088), (.222, .22),
                   (.202, .389), (.141, .23), (.041, .26)]
        rows = [[(x+radius*cos(a+d), y+radius*sin(a+d), z) for radius, d in outline]
                for z in (.171, .176)]
        p._loft(rows, ["frame", "frame"])
    p.spindle(x, y, [(.05, .171, "rubber"), (.05, .183, "shell"),
                     (.039, .188, "alloy"), (.033, .191, "frame")], 16)
    for i in range(8):
        a = i*tau/8
        p.rod((x+.041*cos(a), y+.041*sin(a), .183),
              (x+.251*cos(a), y+.251*sin(a), .183), .004, "shell", 6)
    for radius in (.095, .16, .222):
        p.ring(x, y, .187, radius, .0036, "alloy")


def _ventilation(half, direction):
    p = _Part(f"Roof{half} / Cab ventilation", direction)
    p.plate(15.69, 0., 0., 1.38, 1.24, .013, "rubber", .025)
    p.plate(15.69, 0., .013, 1.376, 1.29, .132, "frame", .026)
    p.plate(15.69, 0., .145, 1.39, 1.28, .012, "shell", .024)
    p.plate(16.381, 0., .042, .006, 1.031, .068, "rubber")
    for i in range(4):
        p.plate(16.387, 0., .048+i*.016, .006, .997, .006, "shell")
    # The three bright catches on the forward edge read above the destination
    # board at platform height. Fold the plates around the lid's overhang.
    for y in (-.548, 0., .548):
        p.plate(16.383, y, .118, .010, .072, .027, "alloy")
        p.plate(16.3865, y, .145, .003, .072, .012, "alloy")
        p.plate(16.343, y, .157, .090, .072, .006, "alloy", .006)
        p.plate(16.389, y, .127, .002, .042, .009, "frame")
    p.plate(15.35, 0., .157, .562, 1.18, .005, "rubber", .024)
    for i in range(12):
        p.plate(15.35+(i-5.5)*.045, 0., .162, .029, 1.143, .012, "shell")
    for sign in (-1, 1):
        _fan(p, 16., sign*.298)
        for i in range(8):
            p.plate(15.63+(i-3.5)*.139, sign*.648, .057, .113, .006, .051, "rubber")
        for u in (15.12, 16.23):
            p.plate(u, sign*.648, .105, .078, .008, .043, "alloy", .003)
    return p


def _service(half, direction):
    """Keep all service hatches on the flat top, clear of the glass and ends."""
    p = _Part(f"Roof{half} / Service covers", direction)
    for x, length in ((1.25, 1.26), (5.4, 2.26), (9.86, 1.93), (14.06, 1.35)):
        p.plate(x, 0., 0., length, 1.18, .005, "edge", .043)
        p.plate(x, 0., .005, length-.014, 1.166, .015, "orange", .04)
        for sign in (-1, 1):
            for side in (-1, 1):
                u, v = x+side*(length*.5-.149), sign*.536
                p.plate(u, v, .020, .119, .042, .004, "rubber", .008)
                p.plate(u, v, .024, .092, .026, .006, "alloy", .006)
            p.plate(x+sign*.048, 0., .020, .029, .932, .008, "orange", .011)
    return p


def build(raised=False):
    """Return the fittings in railhead coordinates, already assigned to A/B."""
    paints = _materials()
    top = (RAISED if raised else STOWED)-DECK
    parts = [_collector(j, x, direction, y, top)
             for j, (x, direction) in enumerate(STATIONS, 1) for y in WIRES]
    for half, direction in (("A", 1), ("B", -1)):
        parts.extend(_walkway(half, direction, s) for s in (-1, 1))
        parts.append(_ventilation(half, direction))
        parts.append(_service(half, direction))
    return [part.object(paints) for part in parts]
