"""Read-only projection of the LocalV2 island fields. No player or writer API."""
from dataclasses import dataclass
import math
import struct
import zlib

from intake import require

# The chapter's archive::Format::walk uses little-endian scalars without padding.
# 16 rooms, 18 mechanisms, 4 cameras, 23 story flags and one Collector record.
HEADER = struct.Struct("<4sIQQ3d")
HOME_AT = HEADER.size + 16*2 + 17 + 18*40 + 4*21 + 23 + 85
HOME = struct.Struct("<10B4I7d")
ISLAND = 14
SIZES = {2: HOME_AT + HOME.size + 4, 3: HOME_AT + HOME.size + 7 + 4}


@dataclass(frozen=True)
class Page:
    schema: int
    generation: int
    revision: int
    crc: str
    camp: int
    timber: int
    stash: int
    harvest: int
    used: int
    position: tuple
    quarter_turns: int
    spawn: tuple

    @property
    def marker(self):
        if self.camp & 16 and self.stash:
            return 3 if self.camp & 64 else 2
        return 0

    @property
    def contents(self):
        return self.timber, self.stash, self.used, self.harvest

    @property
    def transform(self):
        return self.position, self.quarter_turns


def project(data):
    require(len(data) >= HEADER.size, "truncated header")
    magic, schema, generation, revision, *spawn = HEADER.unpack_from(data)
    require(magic == b"BTE1" and schema in SIZES, "unsupported journal, preserve both pages")
    require(len(data) == SIZES[schema], "incomplete or unexpected page length")
    crc = struct.unpack_from("<I", data, len(data)-4)[0]
    require(zlib.crc32(data[:-4]) == crc, "journal checksum mismatch")
    require(0 < generation < 2**63 and 0 < revision < 2**63, "invalid generation or revision")
    require(data[HEADER.size + 32] == ISLAND, "expected a Home Cove page")
    fields = HOME.unpack_from(data, HOME_AT)
    flags = fields[:10]
    roof = data[-5] if schema == 3 else 0
    require(max(*flags, roof) <= 1, "invalid home flag")
    owned, tools, plan, packed, chest, stored, rested, _, _, expanded = flags
    timber, stash, harvest, used = fields[10:14]
    x, y, z, rx, ry, rz, angle = fields[14:]
    require(all(math.isfinite(v) for v in [*spawn, *fields[14:]]), "nonfinite home value")
    require(not (packed and chest) and (not (packed or chest) or owned and tools and plan)
            and (not (stored or expanded) or chest) and (not stash or stored)
            and (not rested or stored) and (not roof or expanded and rested)
            and (owned or not (tools or harvest or flags[8])) and (not plan or tools),
            "inconsistent ownership, kit or chest")
    require(harvest <= 255 and timber + stash <= 16
            and used == 3 * (packed + chest + expanded) + 4 * roof
            and used + timber + stash == 2 * harvest.bit_count(), "inventory does not balance")
    require(abs(angle) <= math.tau and abs(math.remainder(angle, math.pi/2)) <= 1e-8,
            "unexpected chest rotation")
    if chest:
        require(12.02 < x < (30.66 if expanded else 23.1)
                and (-7.14 if expanded else -5.12) < y < (9 if expanded else 5.71)
                and z == 0 and x % .25 == y % .25 == 0, "chest is off the plot or grid")
    else:
        require((x, y, z, angle) == (0, 0, 0, 0), "uncommitted preview leaked into page")
    tent = (17.4, -2.05, 0)
    require(math.dist(spawn, tent if rested else (.36, 0, 0)) < .001
            and (math.dist((rx, ry, rz), tent) < .001 if rested else (rx, ry, rz) == (0, 0, 0)),
            "unexpected return point")
    camp = owned | packed << 1 | chest << 2 | stored << 3 | rested << 4 | expanded << 5 | roof << 6
    return Page(schema, generation, revision, f"{crc:08X}", camp, timber, stash, harvest,
                used, (x, y, z), round(angle/(math.pi/2)) % 4, tuple(spawn))


def compare(first, second):
    """Classify only the storage delta. Never pick a slot to repair or load."""
    a, b = sorted((project(first), project(second)), key=lambda p: p.generation)
    require(b.generation == a.generation + 1, "pages are not adjacent generations")
    require(a.schema == b.schema and b.revision >= a.revision, "schema change or revision regression")
    same_pose = a.transform == b.transform
    same_stock = a.contents == b.contents
    same_piles = a.harvest == b.harvest
    if a.camp == b.camp and same_pose and same_stock and a.spawn == b.spawn:
        event = "unchanged"
    elif (a.camp, b.camp) == (1, 3):
        require(same_piles and a.timber - b.timber == 3 and b.used - a.used == 3,
                "craft must debit three timber once")
        event = "craft"
    elif (a.camp, b.camp) == (3, 5):
        require(same_stock, "placement changed stock")
        event = "place"
    elif a.camp & 4 and a.camp == b.camp and not same_pose:
        require(same_stock, "move changed stock")
        event = "move"
    elif (a.camp & 4 and b.camp == a.camp | 8 and same_pose and same_piles
          and a.used == b.used and abs(a.stash - b.stash) == 1):
        event = "stow" if b.stash > a.stash else "retrieve"
    else:
        event = "other"
    require(event == "unchanged" or b.revision > a.revision, "changed storage without a new revision")
    return a, b, event
