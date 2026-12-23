"""Check whole footprints against shelf triangles, including one-piece fittings."""
from dataclasses import dataclass
from math import isfinite

from geometry import require


@dataclass(frozen=True)
class Tri:
    pts: tuple
    up: bool
    lo: tuple
    hi: tuple

    @classmethod
    def make(cls, vertices, upward=None):
        a, b, c = vertices
        require(all(isfinite(n) for v in vertices for n in v), "Non-finite fixture geometry")
        area = (b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0])
        low, high = tuple(map(min, zip(*vertices))), tuple(map(max, zip(*vertices)))
        # With UE positions, clockwise from above is the expected front face.
        upper = area < 0 if upward is None else upward
        return cls(vertices, bool(upper and high[2]-low[2] < .025 and abs(area) > .001), low, high)

def clip(points, distance):
    """Clip a convex polygon against a closed half-space."""
    if not points:
        return []
    out = []
    prev = points[-1]
    a = distance(prev)
    for pt in points:
        b = distance(pt)
        if (a < 0) != (b < 0):
            f = a/(a-b)
            out.append(tuple(u + (v-u)*f for u, v in zip(prev, pt)))
        if b >= 0:
            out.append(pt)
        prev, a = pt, b
    return out


def rectangle(tri, area, border=0.):
    points = tri.pts
    for i in (0, 1):
        delta = area.extent[i] + border
        points = clip(points, lambda p: p[i]-area.center[i]+delta)
        points = clip(points, lambda p: area.center[i]+delta-p[i])
    return points


def cross(a, b, c):
    return (b[0]-a[0])*(c[1]-a[1]) - (b[1]-a[1])*(c[0]-a[0])


def signed_area(points):
    return sum(cross(points[0], points[i-1], points[i])
               for i in range(2, len(points)))*.5


def intersection(first, second):
    sign = 1. if signed_area(second) > 0 else -1.
    for i, pt in enumerate(second):
        first = clip(first, lambda p: sign*cross(second[i-1], pt, p))
        if not first:
            return 0.
    return abs(signed_area(first))


def covered(triangles, area):
    """Reject protrusions and cavities before dressing a combined mesh."""
    deck, total = [], 0.
    for t in triangles:
        if any((t.lo[i] > area.center[i]+area.extent[i]+.5
                or t.hi[i] < area.center[i]-area.extent[i]-.5) for i in range(2)):
            continue
        if t.hi[2] > area.bottom+.05 and t.lo[2] < area.top+.5:
            intrusion = clip(rectangle(t, area, .5), lambda p: p[2]-area.bottom-.05)
            if clip(intrusion, lambda p: area.top+.5-p[2]):
                return False
        if t.up and max(abs(z-area.bottom) for z in (t.lo[2], t.hi[2])) < .03:
            polygon = rectangle(t, area)
            size = abs(signed_area(polygon))
            if size < 1e-7:
                continue
            # Doubled faces must never cancel out a hole elsewhere in the
            # footprint. Ignore shared edges, reject overlapping planes.
            for other, prev in deck:
                if all(t.lo[i] < other.hi[i] and other.lo[i] < t.hi[i] for i in (0, 1)):
                    if intersection(polygon, prev) > 1e-5:
                        return False
            deck.append((t, polygon))
            total += size
    return bool(deck) and abs(total - 4*area.extent[0]*area.extent[1]) < .001


class SurfaceDB:
    """Adapters provide the actual component triangles and optional native trace."""
    def __init__(self, read, floor_keys, floor_check):
        self.read = read
        self.floors = set(floor_keys)
        self.floor_check = floor_check
        self.cache = {}
        self.skipped = {}

    def load(self, body):
        if body.key not in self.cache:
            try:
                data = self.read(body)
            except (RuntimeError, AttributeError, ValueError, IndexError, TypeError) as error:
                self.skipped[body.key] = type(error).__name__
                data = []
            self.cache[body.key] = data
        return self.cache[body.key]

    def heights(self, body):
        if body.cube:
            return (body.top,)
        return sorted({round(t.hi[2], 3) for t in self.load(body) if t.up}, reverse=True)

    def supports(self, body, area):
        if not body.axial or not body.contains_xy(area, 0):
            return False
        if body.cube:
            if abs(area.bottom-body.top) > .02:
                return False
        elif not covered(self.load(body), area):
            return False
        return body.key not in self.floors or self.floor_check(body, area)
