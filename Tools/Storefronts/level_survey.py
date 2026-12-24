"""Read-only live actor and support measurements for a prepared Unreal shop copy."""
import math

from fit import Body, box, simple
from geometry import require
from high_street import TAG, COLLISION
from native_assets import xyz
from surfaces import Tri, covered


def transform(actor):
    rot = actor.get_actor_rotation()
    return (*xyz(actor.get_actor_location()), float(rot.pitch), float(rot.yaw), float(rot.roll),
            *xyz(actor.get_actor_scale3d()))


def category(cls, tag_text, label):
    """Do not mistake light influence radii, landscape bounds or the sky for fixtures."""
    if cls in {"SkyLight", "PointLight", "RectLight", "DirectionalLight", "SpotLight"}:
        return "light"
    if (cls in {"WorldSettings", "LevelScriptActor", "ExponentialHeightFog", "VolumetricCloud",
                "SkyAtmosphere", "AtmosphericFog", "PlayerStart", "DefaultPhysicsVolume",
                "PostProcessVolume", "NavMeshBoundsVolume", "ReflectionCapture",
                "BoxReflectionCapture", "SphereReflectionCapture", "Landscape", "LandscapeStreamingProxy",
                "NavigationDataChunkActor", "RecastNavMesh", "SkyLightActor", "InstancedFoliageActor"}
            or cls.startswith("BP_Sky_Sphere")):
        return "ignore"
    if any(k in simple(tag_text+" "+label+" "+cls)
           for k in ("interact", "teleport", "vendor", "vending", "shutter", "switch", "television",
                     "pedestrian", "cashier", "customer", "pawn", "npc", "trigger", "quest",
                     "openinghours", "fireextinguisher", "ladder", "spawnpoint", "pickupmarker")):
        return "protected"
    return "solid"


def measure(u, actor):
    label, key = actor.get_actor_label(), actor.get_name()
    center, ext = actor.get_actor_bounds(False)
    tags = tuple(str(x) for x in actor.get_editor_property("tags"))
    kind = category(actor.get_class().get_name(), " ".join(tags), label)
    comp = actor.get_component_by_class(u.StaticMeshComponent)
    mesh = comp.get_editor_property("static_mesh") if comp else None
    rotation = comp.get_world_rotation() if comp else actor.get_actor_rotation()
    upright = max(abs(rotation.pitch), abs(rotation.roll)) < .01
    if comp:
        upright = upright and min(xyz(comp.get_world_scale())) > 0.
        # A combined multi-component actor's bounds cannot prove deck geometry.
        if actor.get_class().get_name() != "StaticMeshActor":
            upright = False
    if TAG in tags or COLLISION in tags:
        require(comp and mesh, "Original shop mesh missing "+label)
        profile = str(comp.get_collision_profile_name())
        expected = "NoCollision" if TAG in tags else "BlockAll"
        require(profile == expected, "Changed original shop collision "+label)
    return Body(key, label, xyz(center), xyz(ext), tags, mesh.get_path_name() if mesh else "",
                float(rotation.yaw), upright, kind)


def world_triangles(u, actor, body):
    """Read only single-component static meshes. Failure leaves the shelf untouched."""
    require(body.axial and body.mesh, "Unsupported component or rotation")
    comp = actor.get_component_by_class(u.StaticMeshComponent)
    mesh = comp.get_editor_property("static_mesh")
    require(mesh.get_path_name() == body.mesh, "Fixture changed during survey")
    require(mesh.get_num_triangles(0) <= 75000, "Review high complexity fixture separately")
    loc, scale = xyz(comp.get_world_location()), xyz(comp.get_world_scale())
    theta = math.radians(body.yaw)
    c, s = math.cos(theta), math.sin(theta)
    out = []
    for i in range(mesh.get_num_sections(0)):
        vertices, indices, *_ = u.ProceduralMeshLibrary.get_section_from_static_mesh(mesh, 0, i)
        require(len(indices) % 3 == 0 and len(indices) > 0 and min(indices) >= 0
                and max(indices) < len(vertices), "Invalid mesh section")
        points = []
        for pt in vertices:
            x, y, z = (v*w for v, w in zip(xyz(pt), scale))
            points.append((loc[0]+c*x-s*y, loc[1]+s*x+c*y, loc[2]+z))
        for j in range(0, len(indices), 3):
            out.append(Tri.make(tuple(points[indices[k]] for k in range(j, j+3))))
    require(len(out) == mesh.get_num_triangles(0), "Incomplete collision survey")
    return out


def ceiling(near, site, surfaces):
    """Find a locally continuous downward-facing patch for the canopy."""
    x, y, floor = site
    options = []
    for b in near:
        if not (b.axial and b.mesh and b.kind == "solid" and
                255 < b.bottom-floor < 465 and
                any(s in simple(b.label) for s in ("ceiling", "roof", "soffit", "upperfloor",
                                                     "underside", "firstfloor", "floorabove"))):
            continue
        cap = box("Canopy", (x, y, b.bottom), 0, 17., 17., .1)
        if not b.contains_xy(cap, 1.):
            continue
        if b.cube:
            options.append((b.bottom, b.key))
        else:
            # Turn the local surface upside down and run the same clipped contact
            # proof as the shelves. Limit levels to the canopy's footprint.
            tris = [Tri.make(tuple((a, -d, -h) for a, d, h in t.pts)) for t in surfaces.load(b)
                    if t.lo[0] <= x+10 and t.hi[0] >= x-10 and t.lo[1] <= y+10 and t.hi[1] >= y-10]
            levels = {round(t.hi[2], 3) for t in tris if t.up}
            for level in sorted(levels, reverse=True):
                if covered(tris, box("Canopy", (x, -y, level+4), 0, 17., 17., 8.)):
                    options.append((-level, b.key))
                    break
    return min(options) if options else None


def floor_points(area):
    x, y, _ = area.center
    yield x, y, area.bottom
    for a in (-1, 1):
        for b in (-1, 1):
            yield (x+a*(area.extent[0]-min(1., area.extent[0]/4)),
                   y+b*(area.extent[1]-min(1., area.extent[1]/4)), area.bottom)


class Survey:
    def __init__(self, u, world, actors):
        self.u, self.world = u, world
        self.actors = {a.get_name(): a for a in actors}
        require(len(self.actors) == len(actors), "Ambiguous actor identity")
        self.bodies = [measure(u, a) for a in actors]
        self.by_id = {b.key: b for b in self.bodies}
        self.cache = {}

    def mesh(self, body):
        return world_triangles(self.u, self.actors[body.key], body)

    def trace(self, x, y, z):
        u = self.u
        hit = u.SystemLibrary.line_trace_single_by_profile(self.world, u.Vector(x, y, z+20.),
                    u.Vector(x, y, z-20.), u.Name("Pawn"), False, [], u.DrawDebugTrace.NONE, True)
        if not hit:
            return None
        t = hit.to_tuple()
        if t[0] and not t[1] and t[7].z > .95 and t[9]:
            return (t[5].z, t[9].get_name())
        return None

    def floor(self, body, area):
        for point in floor_points(area):
            if point not in self.cache:
                self.cache[point] = self.trace(*point)
            hit = self.cache[point]
            if not hit or hit[1] != body.key or abs(hit[0]-point[2]) > .6:
                return False
        return True

    def clear(self, point):
        u = self.u
        x, y, z = point
        hit = u.SystemLibrary.capsule_trace_single_by_profile(
            self.world, u.Vector(x, y, z+98), u.Vector(x, y, z+98.5), 38., 90.,
            u.Name("Pawn"), False, [], u.DrawDebugTrace.NONE, True)
        return not hit

    def window_eligible(self, wall, pane):
        # Do not touch blended glass, authored structures, interactive actors or
        # manually changed finishes on a more recent private level.
        for ob, name in [(pane, "M_window"), (wall, "M_brick")]:
            if ob.kind != "solid" or not any(t.startswith("EBM_VISUAL_VERSION=") for t in ob.tags):
                return False
            actor = self.actors[ob.key]
            comp = actor.get_component_by_class(self.u.StaticMeshComponent)
            if not comp or not comp.get_editor_property("visible") or actor.get_editor_property("hidden"):
                return False
            mat = comp.get_material(0)
            if not mat or mat.get_name() != name or not isinstance(mat, self.u.Material):
                return False
            if mat.get_editor_property("blend_mode") != self.u.BlendMode.BLEND_OPAQUE:
                return False
        return True
