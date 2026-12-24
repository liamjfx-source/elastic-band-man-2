"""Build one auditable store-only proposal from the loaded editor survey."""
from dataclasses import asdict, dataclass
from hashlib import sha256
import json
import math

from displays import BAY_BASES
from departments import departments
from fit import along, discover, envelopes, plan
from geometry import require
from finishes import selected
from high_street import PROBES, dress_terrace, focus, furniture, recognise
from level_survey import ceiling
from shopfront import measured
from surfaces import SurfaceDB
from wall_display import accents
from trade_trim import ends, line_walls, surrounds

FLOOR_ASSETS = {"LarchDresser", "RiverDresser", "BistroTable", "BistroChair", "FloristBench",
                "OrchardStep", "BakeCounter", "CafeCounter", "Checkout", "MarketRack",
                "PineCubby", "MarketBoard", "BakeBoard", "MorningStand", "WindowFern",
                "CafeFicus", "BreadPlinth", "HarvestPlinth", "ColdCabinet"}

# Only the planter body is solid. The bounding box of a low trailing fern
# includes leaves well outside its rim, even below the top of the pot.
POT_RIMS = {"WindowFern": (29.2, 22.), "CafeFicus": (42.4, 36.)}


def collision_box(item, stock):
    """Return a centre and a local size for one floor-supported fixture."""
    name, pos, yaw = item["asset"], item["pos"], item["yaw"]
    require(item["solid"] and name in FLOOR_ASSETS and abs(yaw/90-round(yaw/90)) < 1e-5,
            "No simple collision recipe for "+name)
    geometry = stock[name]
    w, d, h = geometry.size
    if name in BAY_BASES:
        # Include the cabinet above this plinth without blocking the goods.
        h += stock[BAY_BASES[name]].size[2]
    if name in POT_RIMS:
        w, h = POT_RIMS[name]
        d = w
        bottom = [v for v in geometry.vertices if v[2] <= .01]
        require(len(bottom) >= 8, "Planter base missing "+name)
        x, y = ((max(a)+min(a))/2. for a in tuple(zip(*bottom))[:2])
        # Unreal local X points to the customer's left.
        pos = along(pos, yaw, -x, y)
    return (*pos[:2], pos[2]+h*.5), (w, d, h)


def canonical(data):
    """Deterministic comparisons across save/reload, ignoring sub-micron noise."""
    if isinstance(data, float):
        return round(data, 4) or 0.
    if isinstance(data, dict):
        return {k: canonical(v) for k, v in sorted(data.items())}
    if isinstance(data, (list, tuple)):
        return [canonical(x) for x in data]
    return data


def signature(data):
    return sha256(json.dumps(canonical(data), sort_keys=True, allow_nan=False,
                             separators=(",", ":")).encode()).hexdigest()


@dataclass
class Proposal:
    mode: str
    placements: list
    lights: list
    panes: list
    original: dict
    probes: list
    issues: list
    deck_errors: dict
    finishes: dict

    def additions(self):
        for row in self.placements:
            for i, (label, asset, pos, yaw) in enumerate(row.actors()):
                yield dict(label=label, room=row.room, asset=asset, pos=pos, yaw=yaw,
                           support=row.support, solid=(i == 0 and asset in FLOOR_ASSETS))

    def payload(self):
        return canonical(asdict(self))


def compile_scene(survey, stock, mobile=False, allow_windows=False, finishes=False):
    bodies = survey.bodies
    inherited = recognise(bodies, stock)
    rooms, rejected = discover(bodies)
    # Only explicit names and pre-existing verified tags. Do not infer new
    # premises from a similar shop name or a single street sign.
    rooms = [r for r in rooms if r.name in {"OldTerrace", "CornerMarket", "SouthLink"}]
    surfaces = SurfaceDB(survey.mesh, {r.floor.key for r in inherited+rooms}, survey.floor)
    rows, lights, notes, panes, original = [], [], [], [], {}
    treatments = {}
    points = [point for group in PROBES.values() for point in group]
    for room in inherited+rooms:
        nearby = [b for b in bodies if b.kind not in ("light", "ignore") and
                  b.overlaps(room.floor, 160., vertical=-520.)]
        area_probes = []
        if room in inherited:
            original.update(room.previous)
            planned, messages = furniture(room, nearby, stock, surfaces, mobile)
            notes.extend(messages)
            target = next(iter(room.fixtures.values()))
        else:
            # Prove the route before approving any window treatment.
            depth = room.floor.size(room.yaw)[1]
            area_probes = [along(room.doorway, room.yaw, back=distance)
                           for distance in (40., depth*.22, depth*.46, depth*.7)]
            if not all(survey.clear(p) for p in area_probes):
                notes.append((room.name, "Route", "Existing entrance or centre route blocked"))
                continue
            windows = measured(room, nearby, survey.window_eligible) if allow_windows else []
            planned, messages = plan([room], nearby, stock, surfaces, mobile,
                                     windows={w.pane for w in windows})
            notes.extend(messages)
            if not planned:
                notes.append((room.name, "Retained", "No verified display position"))
                continue
            panes.extend(windows)
            if room.name == "OldTerrace":
                trim = dress_terrace(room, nearby, stock, surfaces)
                for row in trim:
                    area = envelopes(row.preset, stock, row.pos, row.yaw)
                    if not any(area.overlaps(envelopes(p.preset, stock, p.pos, p.yaw), 1.)
                               for p in planned if p.support == room.floor.key):
                        planned.append(row)
            target = next((f for f in room.fixtures
                           if "counter" in f.label.lower() and f.top-room.floor.top < 130), None)
            if not target:
                base = next((p for p in planned if p.support == room.floor.key
                             and p.preset not in {"TerraceRackFrame", "TerraceCounterFront"}), None)
                if base:
                    target = envelopes(base.preset, stock, base.pos, base.yaw)
        if target:
            # Never put a pendant through the envelope of a new shelf or sign.
            more = [envelopes(p.preset, stock, p.pos, p.yaw) for p in planned]
            pendant, pool = focus(room.name, target, room.floor, room.yaw, nearby+more, stock,
                                  lambda point: ceiling(nearby, point, surfaces), mobile)
            if pendant:
                planned.append(pendant)
            else:
                notes.append((room.name, "Pendant", "No unobstructed ceiling mount at safe height"))
            if pool:
                lights.append(pool)
        extra, issues = accents(room, nearby, stock, surfaces, planned, mobile)
        planned.extend(extra)
        notes.extend(issues)
        if room.name == "OldTerrace":
            if finishes:
                matches = selected(room, nearby, survey.original_finish)
                treatments.update(matches)
                if len(matches) != 7:
                    notes.append((room.name, "Surfaces", "Preserve unverified or changed material sets"))
            planned.extend(ends(room, nearby, stock, surfaces, planned))
            planned.extend(surrounds(room, nearby, stock, surfaces, planned, windows))
            aisles, extra_points, messages = departments(
                room, nearby, stock, surfaces, planned, survey.clear, mobile)
            planned.extend(aisles)
            area_probes.extend(extra_points)
            notes.extend(messages)
        planned.extend(line_walls(room, nearby, stock, surfaces, planned, mobile))
        if room in inherited and not any(p.preset != "ShopPendant" for p in planned):
            notes.append((room.name, "NoFit", "All furniture blocked, retain previous layout"))
        points.extend(area_probes)
        rows.extend(planned)

    for name, message in rejected.items():
        if name in {"OldTerrace", "CornerMarket", "SouthLink"}:
            notes.append((name, "Skipped", message))
    proposal = Proposal("reduced" if mobile else "desktop", rows, lights, panes,
                        original, points, notes, surfaces.skipped, treatments)
    labels = [item["label"] for item in proposal.additions()]
    require(len(set(labels)) == len(labels) and not set(labels).intersection(b.label for b in bodies),
            "Ambiguous or repeated shop addition")
    require(len(lights) <= (0 if mobile else 5), "Too many shop lights")
    require(all(math.isfinite(v) for p in rows for v in p.pos), "Invalid placement")
    return proposal
