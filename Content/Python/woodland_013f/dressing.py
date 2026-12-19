"""Deterministic dressing for the original Woodland gameplay layout, in cm."""
from dataclasses import dataclass, replace
import math
import random

VERSION = 1
REQUIRED_MESHES = ("Pine", "Fir", "Stump", "BankRock", "CoppiceMound")
FAB_STATIC = ("EuropeanAsh", "RiverBoulder")
SURFACES = {
    "grass": "ForestFloor", "gravel": "DirtPath", "wood": "WeatheredTimber",
    "brick": "RedBrick", "buff_brick": "BuffBrick", "slate": "RoofSlates",
    "water": "River", "asphalt": "Road", "kerb": "Concrete",
}
# Candidate light values, not calibrated. Keep lighting settings in the new level only.
LIGHT = {"sun_lux": 18000.0, "sun_pitch": -36.0, "sun_yaw": -32.0,
         "low_ev": 10.0, "high_ev": 14.0, "bias": -0.65, "fog": 0.011}
MAX_DRESSING = 180


@dataclass(frozen=True)
class Decoration:
    key: str
    mesh: str
    position: tuple
    size: tuple
    yaw: float
    group: str
    clearance: float


def segment_distance(point, a, b):
    dx, dy = b[0]-a[0], b[1]-a[1]
    d2 = dx*dx+dy*dy
    t = (max(0.0, min(1.0, ((point[0]-a[0])*dx+(point[1]-a[1])*dy)/d2))
         if d2 else 0.0)
    return math.hypot(point[0]-a[0]-t*dx, point[1]-a[1]-t*dy)


def clear_of_gameplay(layout, point, clearance):
    x,y = point[:2]
    x0,y0,x1,y1 = layout["bounds_xy_cm"]
    rl,_,rr,_ = layout["river"]["bounds_xy_cm"]
    if not (x0+clearance < x < x1-clearance and y0+clearance < y < y1-clearance):
        return False
    if rl-clearance < x < rr+clearance:
        return False
    # Preserve the full authored town footprint and the combat clearing.
    if x+clearance >= 16450 or (x+clearance > 11900 and y+clearance > 3300):
        return False
    nodes = layout["nodes"]
    for edge in layout["edges"]:
        if segment_distance(point,nodes[edge["from"]],nodes[edge["to"]]) < edge["width_cm"]/2+clearance+110:
            return False
    for station in layout["stations"].values():
        a,b,c,d = station["footprint_xy_cm"]
        if a-clearance-110 < x < c+clearance+110 and b-clearance-110 < y < d+clearance+110:
            return False
        if segment_distance(point,nodes[station["node"]],station["use_cm"]) < clearance+190:
            return False
    for resource in layout["resources"]:
        if segment_distance(point,nodes[resource["node"]],resource["ground_cm"]) < clearance+170:
            return False
    return True


def make_dressing(layout):
    rng = random.Random(130601)
    result = []
    for i,(x,y,length,width,height,yaw) in enumerate((
            (2500,-4340,2200,1400,175,24), (5050,4190,1740,990,155,-18),
            (9950,4240,1990,1180,150,30))):
        r=math.hypot(length,width)/2
        if not clear_of_gameplay(layout,(x,y),r):
            raise ValueError("Coppice knoll no longer clears the physical layout")
        result.append(Decoration(f"landform.{i}","CoppiceMound",(x,y,-18),
                                 (length,width,height),yaw % 360,"landform",r))
    hills=tuple(result)

    def populate(group, lo, hi, count, meshes, max_gap=None):
        points = []
        for _ in range(12000):
            if len(points) == count:
                break
            x, y = rng.uniform(lo,hi), rng.uniform(-5650,5650)
            index = len(points)
            mesh = meshes[index % len(meshes)]
            if mesh in ("Pine","Fir"):
                h = rng.uniform(620,1150)
                dimensions, clearance, sink = (h*.43,h*.42,h), h*.32, -10
                gap = 430
            elif mesh == "Stump":
                w = rng.uniform(65,155)
                dimensions, clearance, sink = (w,w*.85,w*.52), w*.68, -14
                gap = 165
            else:
                w = rng.uniform(110,470)
                dimensions, clearance, sink = (w,w*.57,w*.34), w*.60, -29
                gap = 175
            if (not clear_of_gameplay(layout,(x,y),clearance)
                    or any(math.hypot(x-px,y-py) < gap for px,py in points)):
                continue
            if any(math.dist((x,y),hill.position[:2]) < hill.clearance+clearance for hill in hills):
                continue
            if max_gap is not None and min(abs(x-7000),abs(x-8200)) > max_gap:
                continue
            points.append((x,y))
            result.append(Decoration(f"{group}.{index:02d}",mesh,(x,y,sink),dimensions,
                                     rng.uniform(0,360),group,clearance))
        if len(points) != count:
            raise ValueError(f"Could not place full {group} dressing away from gameplay")

    populate("west_canopy",-1550,6550,35,("Pine","Fir","Fir"))
    populate("east_canopy",8600,15800,19,("Fir","Pine","Fir"))
    populate("west_understory",-1550,6500,28,("Stump","BankRock","BankRock"))
    populate("east_understory",8600,15800,17,("BankRock","Stump"))
    populate("west_riverbank",5750,6960,12,("BankRock",),850)
    populate("east_riverbank",8250,9500,12,("BankRock",),850)
    if len(result) > MAX_DRESSING:
        raise ValueError("Dressing exceeded budget")
    return tuple(result)

def sample_dressing(layout):
    """Small first playtest pass using two staged, already-owned static meshes."""
    output = []
    for prop in make_dressing(layout):
        slot = int(prop.key.split(".")[-1])
        if prop.mesh in ("Pine", "Fir") and slot % 2 == 0:
            output.append(replace(prop, mesh="EuropeanAsh"))
        elif prop.mesh == "BankRock" and prop.group.endswith("riverbank") and slot % 2 == 0:
            output.append(replace(prop, mesh="RiverBoulder"))
        elif prop.mesh == "BankRock" and prop.group.endswith("understory") and slot % 5 == 1:
            output.append(replace(prop, mesh="RiverBoulder"))
    return tuple(output)
