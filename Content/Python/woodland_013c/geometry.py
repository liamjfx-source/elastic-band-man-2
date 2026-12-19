"""Portable geometry for the isolated Woodland blockout, in Unreal centimetres."""

from dataclasses import asdict, dataclass
from hashlib import sha256
import json
import math
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
LAYOUT_DIR = ROOT / "Design" / "Woodland"
GENERATOR_VERSION = 1
MAP_ROOT = "/Game/Generated/Woodland"
GEN_TAG = "EBM_WOODLAND_013C"
BLOCK = "BlockAll"
NONE = "NoCollision"
MARKER_PREFIX = "EBM_ID="
FINGERPRINT_PREFIX = "EBM_LAYOUT="
ROLE_PREFIX = "EBM_ROLE="


@dataclass(frozen=True)
class Anchor:
    """Rigid level transform; no scale, pitch or roll."""
    xyz: tuple = (0.0, 0.0, 0.0)
    yaw: float = 0.0

    def __post_init__(self):
        if (not isinstance(self.xyz, (list, tuple)) or len(self.xyz) != 3
                or not all(type(v) in (int, float) and math.isfinite(v) and abs(v) <= 1e7
                           for v in (*self.xyz, self.yaw))):
            raise ValueError("Invalid anchor translation or yaw")
        object.__setattr__(self, "xyz", tuple(float(x) or 0.0 for x in self.xyz))
        object.__setattr__(self, "yaw", float(self.yaw) % 360.0)

    def position(self, p):
        a = math.radians(self.yaw)
        c, s = math.cos(a), math.sin(a)
        return (self.xyz[0] + c * p[0] - s * p[1],
                self.xyz[1] + s * p[0] + c * p[1], self.xyz[2] + p[2])


@dataclass(frozen=True)
class Placement:
    key: str
    role: str
    location: tuple
    pitch: float = 0.0
    yaw: float = 0.0
    size: tuple = ()
    collision: str = NONE
    tags: tuple = ()

    def actor_tags(self, fingerprint):
        return [GEN_TAG, MARKER_PREFIX + self.key, ROLE_PREFIX + self.role,
                FINGERPRINT_PREFIX + fingerprint, *self.tags]


@dataclass(frozen=True)
class Plan:
    fingerprint: str
    placements: tuple

    @property
    def map_path(self):
        return f"{MAP_ROOT}/Woodland_{self.fingerprint[:20]}"


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def geometry(d, anchor, validator):
    """Use the checked-in schema contract before compiling physical placements."""
    validator(d)
    if d["layout_id"] != "woodland_starter":
        raise ValueError("Unexpected layout ID")
    nodes = d["nodes"]
    if any(not re.fullmatch(r"[a-z0-9_]+", key)
           for key in (*nodes, *d["stations"], *(r["id"] for r in d["resources"]))):
        raise ValueError("Invalid stable actor identifier")
    bridge = set(d["river"]["bridge_edge"])
    if any(p[2] != 0 for key, p in nodes.items() if key not in bridge):
        raise ValueError("Bank geometry only supports at-grade non-deck nodes")
    if any(s["use_cm"][2] != 0 for s in d["stations"].values()):
        raise ValueError("Station markers must stay at bank grade")
    if any(r["ground_cm"][2] != 0 for r in d["resources"]):
        raise ValueError("Resource markers must stay at bank grade")
    if d["stations"]["clinic"]["recovery_spawn_cm"][2] != 0:
        raise ValueError("Recovery marker must stay at bank grade")

    built = []

    def place(key, role, p, pitch=0.0, yaw=0.0, size=(), collision=NONE, tags=()):
        built.append(Placement(key, role, anchor.position(p), pitch, (yaw + anchor.yaw) % 360,
                               tuple(size), collision, tuple(tags)))

    def axis_box(key, role, rect, top, thickness, collision=BLOCK):
        x0, y0, x1, y1 = rect
        place(key, role, ((x0 + x1) / 2, (y0 + y1) / 2, top - thickness / 2),
              size=(x1 - x0, y1 - y0, thickness), collision=collision)

    def beam(key, role, a, b, width, thickness, collision=BLOCK, overhang=0.0):
        # Unreal +pitch raises local +X. Compute the upper-face centre first, then
        # displace inward along rotated local Z: the top, not the pivot, follows the trail.
        dx, dy, dz = (v - u for u, v in zip(a, b))
        horizontal, length = math.hypot(dx, dy), math.dist(a, b)
        if horizontal <= 0:
            raise ValueError(f"Degenerate path {key}")
        normal = (-dx * dz / (length * horizontal), -dy * dz / (length * horizontal),
                  horizontal / length)
        mid = tuple((u + v) / 2 - n * thickness / 2 for u, v, n in zip(a, b, normal))
        place(key, role, mid, math.degrees(math.atan2(dz, horizontal)),
              math.degrees(math.atan2(dy, dx)), (length + 2 * overhang, width, thickness), collision)

    x0, y0, x1, y1 = d["bounds_xy_cm"]
    river = d["river"]
    xl, _, xr, _ = river["bounds_xy_cm"]
    deck_depth = 24.0
    deck_z = nodes[river["bridge_edge"][0]][2]
    if deck_z - deck_depth - river["water_z_cm"] < river["minimum_clearance_cm"]:
        raise ValueError("Bridge underside clearance below layout minimum")
    if river["water_z_cm"] >= -12:
        raise ValueError("River surface must sit below bank approach base")
    axis_box("terrain.west", "terrain", (x0, y0, xl, y1), -8, 350)
    axis_box("terrain.east", "terrain", (xr, y0, x1, y1), -8, 350)
    axis_box("river.bed", "riverbed", (xl, y0, xr, y1), river["bed_z_cm"], 90)
    axis_box("river.water", "water_placeholder", (xl, y0, xr, y1), river["water_z_cm"], 2, NONE)

    # Stage the route as physical surfaces above the bank slabs. Safe and optional
    # branches share the geometry type but keep distinct stable role/risk tags.
    pads = {}
    ordered_edges = sorted(d["edges"], key=lambda e: sorted((e["from"], e["to"])))
    for e in ordered_edges:
        first, second = sorted((e["from"], e["to"]))
        a, b = nodes[first], nodes[second]
        key = first + "." + second
        kind = e["kind"]
        width = e["width_cm"]
        beam("path." + key, kind, a, b, width, deck_depth if kind == "deck" else 24,
             overhang=2.0)
        if kind in ("trail", "pavement"):
            for node in (first, second):
                pads[node] = max(pads.get(node, 0), width)
        elif kind in ("deck", "ramp"):
            horizontal = math.dist(a[:2], b[:2])
            flank = (-(b[1] - a[1]) / horizontal, (b[0] - a[0]) / horizontal)
            # Clear width between guards = width - 24 cm, at least 296 cm in this layout.
            # A continuous solid 110 cm guard is a deliberately simple collision proxy.
            for side, sign in (("left", 1), ("right", -1)):
                shift = ((width / 2 - 6) * sign * flank[0],
                         (width / 2 - 6) * sign * flank[1], 110)
                # Rails stop 100 cm from the ground end; the approach remains wide open.
                s, t = add(a, shift), add(b, shift)
                if kind == "ramp":
                    ratio = 100 / horizontal
                    if first not in bridge:
                        s = tuple(u + (v - u) * ratio for u, v in zip(s, t))
                    if second not in bridge:
                        t = tuple(v + (u - v) * ratio for u, v in zip(s, t))
                beam(f"guard.{key}.{side}", "bridge_guard", s, t, 12, 112, overhang=2.0)
    for key, w in sorted(pads.items()):
        x, y, _ = nodes[key]
        # A width-matched square would exceed the validator's rounded node
        # envelope at its diagonal; the inscribed square stays within it.
        half = w / (2 * math.sqrt(2))
        axis_box("junction." + key, "junction", (x - half, y - half, x + half, y + half), 0, 24)

    def spur(key, a, b):
        beam("approach." + key, "approach", a, b, 100, 16)
        # Marker is reachable without a slab sticking under a station wall.

    for key, s in sorted(d["stations"].items()):
        p = s["use_cm"]
        spur("station." + key, nodes[s["node"]], p)
        place("station." + key, "station_use", p, yaw=s["front_yaw_deg"],
              tags=("EBM_STATION=" + key,))
        xlo, ylo, xhi, yhi = s["footprint_xy_cm"]
        # A low, non-blocking footprint pad reserves the future building, not an interior.
        axis_box(f"footprint.{key}", "station_footprint", (xlo, ylo, xhi, yhi), 1, 5, NONE)

    for r in sorted(d["resources"], key=lambda q: q["id"]):
        p = r["ground_cm"]
        spur("resource." + r["id"], nodes[r["node"]], p)
        place("resource." + r["id"], "resource", p,
              tags=("EBM_RESOURCE=" + r["kind"], "EBM_QUANTITY=" + str(r["quantity"])))

    # These are descriptive anchors, not pickup actors, NPCs or gameplay triggers.
    encounter = d["encounter"]
    place("encounter.spawn", "encounter_spawn", encounter["spawn_cm"])
    place("encounter.warning", "encounter_warning", nodes[encounter["warning_node"]])
    place("encounter.retreat", "encounter_retreat", nodes[encounter["fallback_retreat_node"]])
    place("town.entry", "town_gateway", nodes[d["town_street"]["gateway_node"]])
    clinic = d["stations"]["clinic"]
    place("hospital.recovery", "recovery", clinic["recovery_spawn_cm"],
          yaw=clinic["front_yaw_deg"], tags=("EBM_BUILDING=" + clinic["atlas_building_id"],))
    # Layout points stay at floor height. Only the independent preview PlayerStart
    # is raised for the current prototype-size capsule (90 cm half-height + 6 cm).
    place("player.start", "player_start", add(nodes["tent_start"], (0, 0, 96)),
          yaw=d["coordinate_system"]["initial_yaw_deg"])
    built.sort(key=lambda p: p.key)
    if len({p.key for p in built}) != len(built):
        raise ValueError("Duplicate generated actor ID")
    payload = {"generator": GENERATOR_VERSION, "layout": d, "anchor": asdict(anchor),
               "placements": [asdict(p) for p in built]}
    # Hash the normalised placements, schema and anchor; never overwrite old slices.
    def normalise(value):
        # Sub-micron floating-point drift across Python/platforms is not a map revision.
        if isinstance(value, float):
            return round(value, 7) or 0.0
        if isinstance(value, dict):
            return {k: normalise(v) for k, v in value.items()}
        if isinstance(value, (tuple, list)):
            return [normalise(v) for v in value]
        return value
    canonical = json.dumps(normalise(payload), sort_keys=True, separators=(",", ":"), allow_nan=False)
    return Plan(sha256(canonical.encode("utf-8")).hexdigest(), tuple(built))


def check_actor_inventory(actors, plan):
    """Verify IDs/roles/hash and reject edits/duplicates; no API or engine dependency."""
    expected = {p.key: set(p.actor_tags(plan.fingerprint)) for p in plan.placements}
    seen = set()
    for tags in actors:
        tags = [str(tag) for tag in tags]
        keys = [tag[len(MARKER_PREFIX):] for tag in tags if tag.startswith(MARKER_PREFIX)]
        if len(keys) != 1 or keys[0] not in expected or keys[0] in seen:
            raise ValueError("Unexpected or duplicate generated actor")
        key = keys[0]
        if len(tags) != len(expected[key]) or set(tags) != expected[key]:
            raise ValueError(f"Generated actor tags differ: {key}")
        seen.add(key)
    if seen != set(expected):
        raise ValueError("Generated map is incomplete or has mismatched actors")
