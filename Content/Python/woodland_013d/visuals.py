"""Deterministic V2-013D scenery in centimetres. No Unreal dependency."""
from dataclasses import asdict, dataclass
from hashlib import sha256
import json
import math
import random

from woodland_013c.geometry import Anchor, geometry

MESHES = {
    "cube": "/Engine/BasicShapes/Cube.Cube",
    "cone": "/Engine/BasicShapes/Cone.Cone",
    "sphere": "/Engine/BasicShapes/Sphere.Sphere",
    "cylinder": "/Engine/BasicShapes/Cylinder.Cylinder",
}
# Values are sRGB swatches; the Editor converts to linear for its material graph.
PALETTE = {
    "grass": ("46523b", .94), "gravel": ("877560", .93),
    "asphalt": ("44494c", .88), "kerb": ("9c9c92", .91),
    "water": ("425e60", .36), "silt": ("4a4940", .93),
    "wood": ("704b32", .83), "bark": ("554538", .92),
    "pine": ("354e40", .94), "leaf": ("5e7045", .96),
    "young_leaf": ("6b794d", .96), "canvas": ("838866", .91),
    "brick": ("854c40", .90), "buff_brick": ("997254", .90),
    "slate": ("454a55", .82), "cream": ("c8bca6", .80),
    "green": ("35534c", .70), "red": ("8d5549", .74),
    "window": ("5c828b", .28), "metal": ("69706e", .60),
    "blue": ("355675", .73), "ivory": ("d5d7c9", .80),
}
BASE_FINISH = {
    "terrain": "grass", "riverbed": "silt", "water_placeholder": "water",
    "trail": "gravel", "pavement": "kerb", "junction": "gravel",
    "ramp": "wood", "deck": "wood", "bridge_guard": "wood",
    "station_footprint": "gravel", "approach": "gravel",
}
# Private imports are intentionally not automatic. These are proposed import
# targets only; keep Engine geometry until a separate rights-checked integration.
IMPORT_TARGETS = {
    "oak": "/Game/ArtApproved/Woodland/SM_Oak",
    "pine": "/Game/ArtApproved/Woodland/SM_Pine",
    "tent": "/Game/ArtApproved/Woodland/SM_CanvasTent",
    "brick_texture": "/Game/ArtApproved/Woodland/T_WeatheredBrick_BaseColor",
    "wood_texture": "/Game/ArtApproved/Woodland/T_SawnTimber_BaseColor",
}
BUDGET = {"mesh_placements": 190, "scenery_boxes": 120, "vegetation_meshes": 44,
          "signs": 8, "shadowed_lights": 1, "materials": 24}


@dataclass(frozen=True)
class Prop:
    key: str
    group: str
    pos: tuple
    size: tuple
    finish: str
    mesh: str = "cube"
    yaw: float = 0
    roll: float = 0
    block: bool = False


@dataclass(frozen=True)
class Sign:
    key: str
    text: str
    pos: tuple
    yaw: float
    font_cm: int


@dataclass(frozen=True)
class VisualPlan:
    base: object
    props: tuple
    signs: tuple
    digest: str

    @property
    def path(self):
        return "/Game/Generated/WoodlandVisuals/Visual_" + self.digest[:20]


def _segment_distance(point, a, b):
    dx, dy = b[0] - a[0], b[1] - a[1]
    t = max(0, min(1, ((point[0]-a[0])*dx + (point[1]-a[1])*dy)/(dx*dx+dy*dy)))
    return math.hypot(point[0]-a[0]-dx*t, point[1]-a[1]-dy*t)


def plan(layout, validate, anchor=Anchor()):
    physical = geometry(layout, anchor, validate)
    local = geometry(layout, Anchor(), validate)
    pins = {p.key: p.location for p in local.placements if not p.size}
    props, signs = [], []

    def add(key, pos, size, finish, group="architecture", mesh="cube", yaw=0, roll=0,
            block=False):
        props.append(Prop(key, group, anchor.position(pos), size, finish, mesh,
                          (yaw + anchor.yaw) % 360, roll, block))

    def label(key, msg, x, y, z, yaw=90, font=30):
        signs.append(Sign(key, msg, anchor.position((x,y,z)), (yaw+anchor.yaw)%360, font))

    def shell(key, bounds, door, opening, front, height, wall, roof):
        x0,y0,x1,y1 = bounds
        dy, dx, t = y1-y0, x1-x0, 24
        face, rear = (y1-t/2,y0+t/2) if front > 0 else (y0+t/2,y1-t/2)
        floor_top = -1  # bank is -8 cm; do not make an inaccessible threshold.
        z = (height+floor_top)/2
        def part(k, xyz, s, material=wall, block=True):
            add(key+"."+k, xyz, s, material, block=block)
        part("floor", ((x0+x1)/2,(y0+y1)/2,-5),(dx,dy,8),"kerb")
        part("rear", ((x0+x1)/2,rear,z),(dx,t,height))
        for side,x in (("left",x0+t/2),("right",x1-t/2)):
            part(side, (x,(y0+y1)/2,z),(t,dy-2*t,height))
        lo,hi = door-opening/2,door+opening/2
        if not x0+24 < lo < hi < x1-24:
            raise ValueError("Entrance does not fit building")
        for side,a,b in (("front_left",x0,lo),("front_right",hi,x1)):
            part(side, ((a+b)/2,face,z),(b-a,t,height))
        part("lintel", (door,face,(height+245)/2),(opening,t,height-245))
        part("roof",((x0+x1)/2,(y0+y1)/2,height+14),(dx+44,dy+44,28),roof)
        for side,x in (("left", (x0+lo)/2), ("right", (hi+x1)/2)):
            width = min((lo-x0 if side == "left" else x1-hi)-60, 330)
            if width > 55:
                part("sill_"+side,(x,face+front*18,100),(width+34,30,13),"cream",False)
                part("pane_"+side,(x,face+front*14,174),(width,5,134),"window",False)
                part("mullion_"+side,(x,face+front*19,174),(9,5,134),"cream",False)

    def gable(key,x,y,top,dx,dy,rise,material):
        angle = math.degrees(math.atan2(rise,dy/2))
        slope = math.hypot(dy/2,rise)+18
        for side in (-1,1):
            add(f"{key}.{side}",(x,y+side*dy/4,top+rise/2),(dx,slope,18),
                material,roll=side*angle)

    # Canvas A-frame with a porch gap, bedroll and two unobstructed side walls.
    gable("tent.canvas",-60,-820,62,1080,675,230,"canvas")
    add("tent.groundsheet",(-60,-830,-5),(1100,610,8),"green")
    add("tent.bedroll",(295,-920,18),(160,235,36),"cream")
    add("tent.crate",(-465,-988,27),(93,85,55),"wood")
    for x in (-400,300):
        add(f"tent.pole.{x}",(x,-475,90),(10,10,185),"wood")

    shell("mill",(9630,-1810,11470,-505),10200,570,1,365,"wood","metal")
    gable("mill.roof",10550,-1157,393,1885,1350,160,"metal")
    add("mill.outfeed",(11060,-1290,46),(540,95,92),"wood")
    for i in range(5):
        add(f"mill.stack.{i}",(11140,-1590+i*38,34),(32,32,420),"bark",mesh="cylinder",yaw=90,roll=90)
    label("mill","SAWMILL",10200,-473,320,font=40)

    add("bench.top",(10680,1670,92),(418,152,24),"wood",block=True)
    for x in (10505,10855):
        add(f"bench.foot.{x}",(x,1670,40),(33,122,80),"wood",block=True)
    add("bench.vice",(10820,1685,115),(55,65,33),"metal")
    label("bench","PUBLIC WORKBENCH",10710,1700,165,0,22)

    shell("shop",(16990,575,18570,1995),17650,225,-1,365,"brick","slate")
    add("shop.upper",(17780,1285,500),(1580,1420,245),"buff_brick")
    gable("shop.pitched",17780,1285,622,1625,1450,222,"slate")
    add("shop.counter",(18290,1440,48),(206,405,98),"green",block=True)
    for i in range(3):
        add(f"shop.shelf.{i}",(17210,1740,44+i*55),(240,78,23),"wood")
    add("shop.fascia",(17650,535,313),(820,34,80),"green")
    label("shop","OLD TERRACE STORES",17650,512,340,-90,30)

    shell("hospital",(18185,-3885,22815,-645),19200,390,1,470,"buff_brick","slate")
    add("hospital.upper",(20500,-2450,716),(4300,2740,460),"cream")
    for floor in range(3):
        z=605+floor*130
        for x in (18700,19190,20000,20700,21400,22300):
            add(f"hospital.glazing.{floor}.{x}",(x,-1076,z),(254,9,81),"window")
    add("hospital.canopy",(19200,-630,329),(600,135,21),"blue")
    add("hospital.desk",(19800,-1600,50),(200,400,100),"wood",block=True)
    add("hospital.bench",(18520,-1420,32),(255,92,72),"blue")
    label("hospital","TOWN HOSPITAL",19200,-549,415,90,37)
    label("reception","RECEPTION",19798,-1379,151,90,21)

    # Shared eaves and party walls, but varying bay depth, brick and doors.
    for i,(x,w,colour,bay) in enumerate(((19600,910,"brick",85),
                                          (20510,910,"buff_brick",126),
                                          (21420,970,"brick",57))):
        add(f"terrace.{i}.body",(x+w/2,1700,281),(w,1650,570),colour,block=True)
        add(f"terrace.{i}.door",(x+190,868,112),(105,16,228),("green","blue","red")[i])
        add(f"terrace.{i}.bay",(x+w*.65,875-bay/2,114),(330,bay,218),"cream")
        add(f"terrace.{i}.glass",(x+w*.65,869-bay,149),(265,10,111),"window")
        add(f"terrace.{i}.upstairs",(x+w*.62,871,405),(260,13,145),"window")
    gable("terrace.roof",20995,1700,566,2845,1710,245,"slate")
    label("street","OLD TERRACE ROAD",16830,338,184,180,25)

    # Road lies alongside rather than replacing accepted walkable pavement.
    # Break at the crossing to the shop and at the recovery frontage.
    for i,(a,b) in enumerate(((16625,17320),(17985,18800),(19700,22600))):
        add(f"town.road.{i}",((a+b)/2,324,-7),(b-a,165,4),"asphalt",group="street")
        for x in range(a+110,b-99,350):
            add(f"town.mark.{x}",(x,325,-4),(94,9,1),"ivory",group="street")

    add("encounter.notice",(12115,3945,125),(107,15,83),"red",group="prop")
    label("encounter","CAUTION\nCLEARING",12115,3956,156,90,18)
    for i, (x,y) in enumerate(((13200,5440),(14580,5480),(15420,4990))):
        add(f"encounter.stone.{i}",(x,y,60),(255,170,143),"silt",group="prop",mesh="sphere",yaw=23*i)

    # Low-slope route, all marker approaches and every station keep clearance.
    reserve=[(layout["nodes"][e["from"]],layout["nodes"][e["to"]],e["width_cm"]/2)
             for e in layout["edges"]]
    reserve += [(layout["nodes"][s["node"]],s["use_cm"],65)
                for s in layout["stations"].values()]
    reserve += [(layout["nodes"][r["node"]],r["ground_cm"],65)
                for r in layout["resources"]]
    rng=random.Random(1304)
    accepted=[]
    for lo, hi, ymin, ymax, count in ((-1400,6350,-5900,5900,15),
                                       (8600,16000,-5800,5800,7)):
        target=len(accepted)+count
        for _ in range(1500):
            if len(accepted)==target:
                break
            x,y=rng.randrange(lo,hi),rng.randrange(ymin,ymax)
            p=(x,y)
            if any(_segment_distance(p,a,b)<w+370 for a,b,w in reserve):
                continue
            if any(math.dist(p,s[:2])<550 for s in pins.values()) or any(math.dist(p,q)<480 for q in accepted):
                continue
            if any(a-380<x<c+380 and b-380<y<d+380
                   for a,b,c,d in (s["footprint_xy_cm"] for s in layout["stations"].values())):
                continue
            if math.dist(p,pins["encounter.spawn"][:2])<1150:
                continue
            i=len(accepted)
            accepted.append(p)
            h=rng.randrange(565,925)
            pine=i%3==0
            add(f"tree.{i}.trunk",(x,y,h*.27),(45,44,h*.56),"bark","vegetation","cylinder")
            add(f"tree.{i}.crown",(x,y,h*.68),(h*.70,h*.63,h*.72),
                "pine" if pine else ("leaf" if i%2 else "young_leaf"),
                "vegetation","cone" if pine else "sphere",yaw=rng.randrange(360))
        if len(accepted)!=target:
            raise ValueError("Could not fit vegetation within the protected layout")

    if (len(props)>BUDGET["mesh_placements"] or len(signs)>BUDGET["signs"]
        or sum(p.mesh=="cube" for p in props)>BUDGET["scenery_boxes"]
        or sum(p.group=="vegetation" for p in props)>BUDGET["vegetation_meshes"]
        or len(PALETTE)>BUDGET["materials"]):
        raise ValueError("Preview placement budget exceeded")
    if len({p.key for p in (*props,*signs)}) != len(props)+len(signs):
        raise ValueError("Duplicate visual placement")
    # Digest covers model/configuration settings without touching the parent map.
    payload={"schema":1,"physical":physical.fingerprint,"palette":PALETTE,
             "meshes":MESHES,"lighting":LIGHTING,
             "props":[asdict(p) for p in props],"signs":[asdict(s) for s in signs]}
    digest=sha256(json.dumps(payload,sort_keys=True,allow_nan=False).encode()).hexdigest()
    return VisualPlan(physical,tuple(props),tuple(signs),digest)


LIGHTING = {"sun_pitch": -34, "sun_yaw": -38, "sun_lux": 18000,
            "sun_temperature_k": 5600, "sky_intensity": .85}
