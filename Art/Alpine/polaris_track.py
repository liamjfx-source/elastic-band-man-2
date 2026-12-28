"""Level metre-gauge display track for the POLARIS art model, in metres.

The railhead is Z = 0 and the running direction is X. The double Abt rack
fits the pinions in polaris_chassis.py. Track forms and sleeper fastenings
are visual estimates. This straight fixture is separate from the vehicle
and is not a surveyed route, an engineering drawing or a physics system.
"""
from math import ceil, cos, floor, isfinite, sin, tau
from random import Random

import bpy


PITCH = .120
SLEEPER_PITCH = .600
WIRE_CONTACT = 4.80
SHOULDER = 1.13
TOE = 1.48
BALLAST_TOP = -.208
BALLAST_BASE = -.410

# sRGB, roughness, metalness
PALETTE = {
    "running surface": ("BDC1C1", .247, .9),
    "gauge face": ("8B8781", .365, .79),
    "oxidised web": ("79523D", .648, .42),
    "casting": ("534A43", .614, .50),
    "rolled steel": ("6A5648", .516, .63),
    "rack": ("493E37", .505, .69),
    "rack wear": ("A59D8D", .34, .81),
    "fastener": ("887968", .54, .6),
    "concrete": ("807D70", .88, 0.),
    "weathered tie": ("77766D", .90, 0.),
    "ballast": ("605E5B", .92, 0.),
    "gneiss": ("74726E", .92, 0.),
    "schist": ("545459", .89, 0.),
    "granite": ("908D86", .91, 0.),
    "feldspar": ("B5A99A", .91, 0.),
    "copper": ("84553C", .38, .81),
}


def _colour(code):
    def linear(v):
        x = v/255.
        return x/12.92 if x <= .04045 else ((x+.055)/1.055)**2.4
    return (*[linear(byte) for byte in bytes.fromhex(code)], 1.)


def _grit(mat, shader, ballast):
    """Metric surface detail for Cycles. Physical aggregate remains on export."""
    nodes, links = mat.node_tree.nodes, mat.node_tree.links

    def node(kind, x, y):
        result = nodes.new(kind)
        result.location = (x, y)
        return result

    space = node("ShaderNodeTexCoord", -1850, 0).outputs["Object"]
    noise = node("ShaderNodeTexNoise", -910, -200)
    noise.inputs["Scale"].default_value = 198.
    noise.inputs["Detail"].default_value = 3.
    links.new(space, noise.inputs["Vector"])
    bump = node("ShaderNodeBump", -180, -260)
    bump.inputs["Strength"].default_value = .65 if ballast else .45
    bump.inputs["Distance"].default_value = .003 if ballast else .001
    links.new(noise.outputs["Fac"], bump.inputs["Height"])
    stain = node("ShaderNodeTexNoise", -1640, -370)
    links.new(space, stain.inputs["Vector"])
    stain.inputs["Scale"].default_value = 72. if ballast else 9.
    stain.inputs["Detail"].default_value = 4.
    stain.inputs["Roughness"].default_value = .65
    wear = node("ShaderNodeValToRGB", -1270, -370)
    wear.color_ramp.elements[0].position = .31
    wear.color_ramp.elements[0].color = (.07, .058, .044, 1.)
    wear.color_ramp.elements[1].position = .65
    links.new(stain.outputs["Fac"], wear.inputs["Fac"])
    grain = node("ShaderNodeMixRGB", -80, 490)
    grain.blend_type = "MULTIPLY"
    grain.inputs[0].default_value = .86 if ballast else .65
    grain.inputs[1].default_value = mat.diffuse_color
    links.new(wear.outputs["Color"], grain.inputs[2])
    links.new(grain.outputs["Color"], shader.inputs["Base Color"])
    if ballast:
        # Distort the fracture lines before sampling. The gravel must read
        # as broken stone at platform height, including between the clips.
        jitter = node("ShaderNodeTexNoise", -1640, 400)
        jitter.inputs["Scale"].default_value = 37.
        jitter.inputs["Detail"].default_value = 3.5
        links.new(space, jitter.inputs["Vector"])
        scale = node("ShaderNodeVectorMath", -1400, 400)
        scale.operation = "SCALE"
        scale.inputs["Scale"].default_value = .019
        links.new(jitter.outputs["Color"], scale.inputs[0])
        offset = node("ShaderNodeVectorMath", -1160, 400)
        offset.operation = "ADD"
        links.new(space, offset.inputs[0])
        links.new(scale.outputs[0], offset.inputs[1])
        chips = node("ShaderNodeTexVoronoi", -910, 380)
        cracks = node("ShaderNodeTexVoronoi", -910, 80)
        cracks.feature = "DISTANCE_TO_EDGE"
        for tex in (chips, cracks):
            links.new(offset.outputs[0], tex.inputs["Vector"])
            tex.inputs["Scale"].default_value = 30.
        colours = node("ShaderNodeValToRGB", -650, 390)
        palette = colours.color_ramp.elements
        palette[0].position, palette[0].color = .05, _colour("303237")
        palette[1].position, palette[1].color = .95, _colour("B4AFA7")
        palette.new(.38).color = _colour("535256")
        palette.new(.69).color = _colour("7B7771")
        links.new(chips.outputs["Color"], colours.inputs["Fac"])
        edges = node("ShaderNodeValToRGB", -650, 110)
        edges.color_ramp.elements[0].color = (.19, .19, .19, 1.)
        edges.color_ramp.elements[1].position = .097
        links.new(cracks.outputs["Distance"], edges.inputs["Fac"])
        tint = node("ShaderNodeMixRGB", -295, 370)
        tint.blend_type = "MULTIPLY"
        tint.inputs[0].default_value = .93
        links.new(colours.outputs["Color"], tint.inputs[1])
        links.new(edges.outputs["Color"], tint.inputs[2])
        links.new(tint.outputs["Color"], grain.inputs[1])
        relief = node("ShaderNodeBump", -395, -95)
        relief.inputs["Strength"].default_value = .78
        relief.inputs["Distance"].default_value = .007
        links.new(edges.outputs["Color"], relief.inputs["Height"])
        links.new(relief.outputs["Normal"], bump.inputs["Normal"])
    links.new(bump.outputs["Normal"], shader.inputs["Normal"])


def _paint(key):
    name = "P.track."+key
    if name in bpy.data.materials:
        return bpy.data.materials[name]
    colour, rough, metal = PALETTE[key]
    paint = bpy.data.materials.new(name)
    paint.diffuse_color = _colour(colour)
    paint.roughness, paint.metallic = rough, metal
    paint.use_nodes = True
    shader = paint.node_tree.nodes.get("Principled BSDF")
    shader.inputs["Base Color"].default_value = paint.diffuse_color
    shader.inputs["Roughness"].default_value = rough
    shader.inputs["Metallic"].default_value = metal
    if key in ("ballast", "concrete", "weathered tie", "oxidised web"):
        _grit(paint, shader, key == "ballast")
    return paint


class _Batch:
    """One object per fixture assembly, retaining per-face finishes."""

    def __init__(self, name):
        self.name = "Track / "+name
        self.verts, self.faces, self.slots, self.colours = [], [], [], {}

    def face(self, indices, key):
        self.faces.append(indices)
        self.slots.append(self.colours.setdefault(key, len(self.colours)))

    def section(self, x0, x1, profile, material, edges=None):
        """Extrude a counter-clockwise YZ section along the track."""
        start, count = len(self.verts), len(profile)
        self.verts.extend((x, y, z) for x in (x0, x1) for y, z in profile)
        self.face(tuple(reversed(range(start, start+count))), material)
        self.face(tuple(range(start+count, start+2*count)), material)
        for i in range(count):
            a, b = start+i, start+(i+1) % count
            key = edges.get(i, material) if edges else material
            self.face((a, b, b+count, a+count), key)

    def pad(self, x, y, z0, z1, w, d, material):
        self.section(x-w/2, x+w/2, [(y-d/2, z0), (y+d/2, z0),
                                   (y+d/2, z1), (y-d/2, z1)], material)

    def bolt(self, x, y, z0, z1, radius=.017):
        start = len(self.verts)
        circle = [(x+radius*cos(i*tau/6), y+radius*sin(i*tau/6)) for i in range(6)]
        self.verts.extend((u, v, z) for z in (z0, z1) for u, v in circle)
        self.face(tuple(reversed(range(start, start+6))), "casting")
        self.face(tuple(range(start+6, start+12)), "fastener")
        for i in range(6):
            a, b = start+i, start+(i+1) % 6
            self.face((a, b, b+6, a+6), "rolled steel")

    def finish(self):
        mesh = bpy.data.meshes.new(self.name)
        mesh.from_pydata(self.verts, [], self.faces)
        for key in self.colours:
            mesh.materials.append(_paint(key))
        mesh.polygons.foreach_set("material_index", self.slots)
        mesh.update()
        ob = bpy.data.objects.new(self.name, mesh)
        bpy.context.collection.objects.link(ob)
        return ob


def _rails(end):
    batch = _Batch("Running rails")
    # A 60 mm head on a 120 mm foot with the inner face at 500 mm. The
    # polished contact flats extend to 0.8 mm from the two gauge corners.
    half = [(.060, -.141), (.060, -.132), (.013, -.118), (.007, -.111),
            (.007, -.050), (.012, -.044), (.028, -.038), (.030, -.033),
            (.030, -.003), (.0292, 0.)]
    profile = half+[(-y, z) for y, z in reversed(half)]
    surfaces = {6: "gauge face", 7: "gauge face", 8: "running surface",
                9: "running surface", 10: "running surface",
                11: "gauge face", 12: "gauge face"}
    for centre in (-.530, .530):
        batch.section(-end, end, [(centre+y, z) for y, z in profile],
                      "oxidised web", surfaces)
    return batch.finish()


def _rack(end):
    batch = _Batch("Abt rack")
    # Generate continuous solid bars, including correctly clipped teeth at
    # either cut. Shared vertices keep long sides free of internal faces.
    limit = ceil(end/PITCH)+1
    for side in (-1, 1):
        phase = .060 if side < 0 else 0.
        stations = [-end, end]
        for i in range(-limit, limit+1):
            for d in (-.042, -.017, .017, .042):
                x = phase+i*PITCH+d
                if -end+1.e-5 < x < end-1.e-5:
                    stations.append(x)
        y = side*.028
        for index, x in enumerate(sorted(stations)):
            offset = abs((x-phase+.060) % PITCH-.060)
            z = .025+.045*max(0., min(1., (.042-offset)/.025))
            base = len(batch.verts)
            batch.verts.extend(((x, y-.011, -.091), (x, y+.011, -.091),
                                (x, y+.011, z), (x, y-.011, z)))
            if not index:
                batch.face(tuple(reversed(range(base, base+4))), "rack")
                continue
            for edge in range(4):
                a, b = base+edge, base+(edge+1) % 4
                key = "rack"
                if edge == 2 and max(z, batch.verts[a-4][2]) > .026:
                    key = "rack wear"
                batch.face((a-4, b-4, b, a), key)
        batch.face(tuple(range(base, base+4)), "rack")
    return batch.finish()


def _sleeper(batch, x, colour):
    # A cast trapezoidal tie with bevelled shoulders and tapered end returns.
    start = len(batch.verts)
    for y, scale in ((.95, .92), (.933, 1.), (-.933, 1.), (-.95, .92)):
        profile = [(-.122, -.292), (.122, -.292), (.108, -.167), (.097, -.157),
                   (-.097, -.157), (-.108, -.167)]
        batch.verts.extend((x+dx*scale, y, -.225+(z+.225)*scale) for dx, z in profile)
    batch.face(tuple(reversed(range(start, start+6))), colour)
    for j in range(3):
        for i in range(6):
            a, b = start+j*6+i, start+j*6+(i+1) % 6
            batch.face((a, b, b+6, a+6), colour)
    batch.face(tuple(range(start+18, start+24)), colour)


def _fixings(batch, x):
    batch.pad(x, 0., -.157, -.141, .177, .254, "rolled steel")
    saddle = [(-.106, -.141), (.106, -.141), (.106, -.125), (.068, -.125),
              (.047, -.091), (-.047, -.091), (-.068, -.125), (-.106, -.125)]
    batch.section(x-.063, x+.063, saddle, "casting")
    for side in (-1, 1):
        batch.bolt(x, side*.087, -.125, -.102)
    for centre in (-.530, .530):
        batch.pad(x, centre, -.157, -.141, .182, .266, "casting")
        for side in (-1, 1):
            # Forged clamp toes hook onto the foot and the heel lands on
            # the pad. Keep the flange path clear inboard of each rail.
            profile = [(.032, -.1236), (.060, -.132), (.102, -.132), (.106, -.141),
                       (.119, -.141), (.118, -.119), (.073, -.114), (.036, -.112)]
            yz = [(centre+side*y, z) for y, z in profile]
            batch.section(x-.031, x+.031, yz if side > 0 else yz[::-1], "rolled steel")
            batch.bolt(x, centre+side*.087, -.121, -.092)


def _joint(batch, x):
    """Opposed fishplates, below the sweep of the two pinion crowns."""
    for side in (-1, 1):
        batch.pad(x, side*.044, -.066, -.008, .250, .010, "rolled steel")
        for dx in (-.089, -.036, .036, .089):
            start = len(batch.verts)
            batch.bolt(x+dx, 0., .049, .062, radius=.012)
            # Turn the hexagonal heads through 90 degrees around X.
            for i in range(start, len(batch.verts)):
                u, v, w = batch.verts[i]
                batch.verts[i] = (u, side*w, -.037-side*v)


def _ties(end):
    ties, anchors = _Batch("Sleepers"), _Batch("Fastenings")
    limit = floor((end-.123)/SLEEPER_PITCH)
    rng = Random(3091)
    for i in range(-limit, limit+1):
        x = SLEEPER_PITCH*i
        _sleeper(ties, x, "weathered tie" if rng.random() < .27 else "concrete")
        _fixings(anchors, x)
        if i % 5 == 0 and abs(x)+.125 <= end:
            _joint(anchors, x)
    return ties.finish(), anchors.finish()


def _ballast(end):
    bed = _Batch("Ballast")
    bed.section(-end, end, [(-TOE, BALLAST_BASE), (TOE, BALLAST_BASE),
                            (SHOULDER, BALLAST_TOP), (-SHOULDER, BALLAST_TOP)], "ballast")
    stones = _Batch("Aggregate")
    # Place angular chips in jittered cells to break up the gravel silhouette.
    # Each chip penetrates the bed and stays out of the sleeper pockets.
    rng = Random(1947)
    pitch = .098
    nx, ny = floor(2*end/pitch), floor(2*TOE/pitch)
    fall = (BALLAST_TOP-BALLAST_BASE)/(TOE-SHOULDER)

    def surface(y):
        return BALLAST_TOP-max(0., abs(y)-SHOULDER)*fall

    for i in range(nx):
        for j in range(ny):
            if rng.random() < .23:
                continue
            x = (i+.5-nx*.5)*pitch+rng.uniform(-.015, .015)
            y = (j+.5-ny*.5)*pitch+rng.uniform(-.015, .015)
            if abs(y) < 1.0 and abs((x+.3) % SLEEPER_PITCH-.3) < .17:
                continue
            z = surface(y)
            radius, start = rng.uniform(.014, .033), len(stones.verts)
            angle = rng.uniform(0., tau)
            for k in range(4):
                a = angle+k*tau/4+rng.uniform(-.29, .29)
                r = radius*rng.uniform(.76, 1.)
                u, v = x+r*cos(a), y+r*sin(a)
                stones.verts.append((u, v, surface(v)-.003))
            stones.verts.append((x+radius*.28, y-radius*.11, z+radius*rng.uniform(.35, .82)))
            stones.verts.append((x, y, max(BALLAST_BASE+.001, z-radius*.48)))
            key = rng.choice(("gneiss", "schist", "granite", "gneiss", "schist", "feldspar"))
            for k in range(4):
                a, b = start+k, start+(k+1) % 4
                stones.face((a, b, start+4), key)
                stones.face((b, a, start+5), key)
    return bed.finish(), stones.finish()


def _wires(end):
    batch = _Batch("Contact wires")
    section = [(-.0018, 0.), (.0018, 0.), (.0048, .0019), (.006, .005),
               (.0058, .0073), (.0037, .008), (.0051, .0096), (.0032, .0116),
               (0., .0123), (-.0032, .0116), (-.0051, .0096), (-.0037, .008),
               (-.0058, .0073), (-.006, .005), (-.0048, .0019)]
    for y in (-.42, .42):
        batch.section(-end, end, [(y+d, WIRE_CONTACT+z) for d, z in section], "copper")
    return batch.finish()


def build(length=40, wires=False):
    """Create a centred tangent display section and optional three-phase contact pair."""
    if not isfinite(length) or length < .6:
        raise ValueError("Track needs at least one 600 mm sleeper pitch")
    end = length*.5
    parts = [_rails(end), _rack(end), *_ties(end), *_ballast(end)]
    if wires:
        parts.append(_wires(end))
    return parts
