"""Rig-relative, in-place skeletal pose solver. Coordinates use UE's X/Y/Z and XYZW."""
from dataclasses import dataclass, replace
import math


def add(a, b):
    return tuple(x + y for x, y in zip(a, b))


def sub(a, b):
    return tuple(x - y for x, y in zip(a, b))


def mul(v, k):
    return tuple(x * k for x in v)


def dot(a, b):
    return sum(x * y for x, y in zip(a, b))


def cross(a, b):
    x, y, z = a
    i, j, k = b
    return (y*k-z*j, z*i-x*k, x*j-y*i)


def length(v):
    return math.sqrt(dot(v, v))


def norm(v):
    size = length(v)
    if size < 1e-9 or not math.isfinite(size):
        raise ValueError("Degenerate direction or quaternion")
    return mul(v, 1.0 / size)


def distance(a, b):
    return length(sub(a, b))


def quat(axis, degrees):
    half = math.radians(degrees) * 0.5
    return (*mul(norm(axis), math.sin(half)), math.cos(half))


def inverse(q):
    return (-q[0], -q[1], -q[2], q[3])


def rotate(q, v):
    turn = mul(cross(q[:3], v), 2.0)
    return add(add(v, mul(turn, q[3])), cross(q[:3], turn))


def compose(a, b):
    # Quaternion product a*b rotates first by b and then by a.
    v = add(add(mul(a[:3], b[3]), mul(b[:3], a[3])), cross(a[:3], b[:3]))
    return norm((*v, a[3]*b[3] - dot(a[:3], b[:3])))


def align(a, b):
    """Minimal swing from vector a to b. Reject the ambiguous antiparallel case."""
    a, b = norm(a), norm(b)
    if dot(a, b) < -0.99999:
        raise ValueError("Ambiguous bend direction, check rest pose")
    return norm((*cross(a, b), 1.0 + dot(a, b)))


@dataclass(frozen=True)
class Transform:
    p: tuple = (0.0, 0.0, 0.0)
    q: tuple = (0.0, 0.0, 0.0, 1.0)
    s: float = 1.0

    def child(self, local):
        return Transform(add(self.p, rotate(self.q, mul(local.p, self.s))),
                         compose(self.q, local.q), self.s * local.s)

    def offset_to_local(self, v):
        return mul(rotate(inverse(self.q), v), 1.0 / self.s)


SIDES = (("l", -1.0), ("r", 1.0))
UP = (0.0, 0.0, 1.0)


def hierarchy(spine_count):
    """UE mannequin layout. Pelvis parent is supplied as a constant component pose."""
    if spine_count not in (3, 4, 5):
        raise ValueError("Expected three to five consecutive spine joints")
    chain = {"pelvis": None}
    chest = "pelvis"
    for i in range(1, spine_count+1):
        name = f"spine_{i:02d}"
        chain[name] = chest
        chest = name
    chain["neck_01"] = chest
    for side, _ in SIDES:
        chain.update({
            f"clavicle_{side}": chest,
            f"upperarm_{side}": f"clavicle_{side}",
            f"lowerarm_{side}": f"upperarm_{side}",
            f"hand_{side}": f"lowerarm_{side}",
            f"thigh_{side}": "pelvis",
            f"calf_{side}": f"thigh_{side}",
            f"foot_{side}": f"calf_{side}",
        })
    return chain


class Rig:
    """Only animate the known tracks. Leave root motion, fingers and the rig intact."""
    def __init__(self, reference, root=Transform(), twists=None):
        self.reference = reference
        self.root = root
        self.spines = sorted(k for k in reference if k.startswith("spine_"))
        self.parents = hierarchy(len(self.spines))
        self.twists = {}
        pending = dict(twists or {})
        while pending:
            # Resolve both parallel and serial helper bones in parent-first order.
            for name, parent in list(pending.items()):
                if parent in self.parents:
                    anchor = self.twists.get(parent, parent)
                    if (not anchor.startswith(("upperarm_", "lowerarm_")) or name in self.parents
                            or not name.startswith(anchor[:-1] + "twist_") or name[-1] != anchor[-1]):
                        raise ValueError("Unsupported twist chain")
                    self.parents[name] = parent
                    self.twists[name] = anchor
                    del pending[name]
                    break
            else:
                raise ValueError("Cyclic or disconnected twist chain")
        if set(reference) != set(self.parents):
            raise ValueError(f"Unexpected or missing joints {set(reference) ^ set(self.parents)}")
        for t in [*reference.values(), root]:
            if (not all(math.isfinite(x) for x in (*t.p, *t.q, t.s))
                    or t.s <= 0.0 or abs(length(t.q) - 1.0) > 1e-4):
                raise ValueError("Expected finite, positive, uniform reference transforms")
        self.rest = self.world(reference)
        shoulder = sub(self.rest["upperarm_r"].p, self.rest["upperarm_l"].p)
        self.right = norm((shoulder[0], shoulder[1], 0.0))
        self.forward = cross(self.right, UP)
        self.arms = {}
        self.legs = {}
        for side, _ in SIDES:
            self.arms[side] = self.limb_size("upperarm", "lowerarm", "hand", side)
            self.legs[side] = self.limb_size("thigh", "calf", "foot", side)
            if self.rest["upperarm_"+side].p[2] <= self.rest["pelvis"].p[2]:
                raise ValueError("Expected upright mannequin with shoulders above hips")
            leg_drop = self.rest["thigh_"+side].p[2] - self.rest["foot_"+side].p[2]
            if leg_drop < 0.75 * self.legs[side]:
                raise ValueError("Expected standing mannequin with extended legs")
        self.stride = min(self.legs.values())

    def limb_size(self, start, joint, tip, side):
        a, b, c = (self.rest[k+"_"+side].p for k in (start, joint, tip))
        l1, l2 = distance(a, b), distance(b, c)
        if min(l1, l2) < 1e-5 or min(l1, l2) / max(l1, l2) < 0.4:
            raise ValueError(f"Check the lengths of {start} and {joint}")
        return l1 + l2

    def world(self, local):
        out = {None: self.root}
        for bone, parent in self.parents.items():
            out[bone] = out[parent].child(local[bone])
        del out[None]
        return out

    def direction(self, forward=0.0, right=0.0, up=0.0):
        return add(add(mul(self.forward, forward), mul(self.right, right)), mul(UP, up))


class Pose:
    """Author in component space, preserving each bone's own local rest orientation."""
    def __init__(self, rig):
        self.rig = rig
        self.tracks = dict(rig.reference)
        self.component = {None: rig.root}

    def place(self, bone, *, stretch=1.0, offset=None, turn=None, orientation=None):
        base = self.rig.reference[bone]
        parent = self.component[self.rig.parents[bone]]
        p = mul(base.p, stretch)
        if offset is not None:
            p = add(p, parent.offset_to_local(offset))
        q = base.q
        if turn is not None:
            orientation = compose(turn, compose(parent.q, base.q))
        if orientation is not None:
            q = compose(inverse(parent.q), orientation)
        self.tracks[bone] = Transform(p, q, base.s)
        self.component[bone] = parent.child(self.tracks[bone])

    def torso(self, crouch, lean, twist, torso, sway):
        r = self.rig
        self.place("pelvis", offset=mul(r.direction(0, sway, -crouch), r.stride))
        # Distribute the bend and extension along the actual spine chain.
        n = len(r.spines)
        pitch = quat(r.right, lean / n)
        yaw = quat(UP, twist / n)
        for spine in r.spines:
            self.place(spine, stretch=torso, turn=compose(yaw, pitch))
        self.place("neck_01", turn=compose(quat(UP, -0.55*twist), quat(r.right, -0.7*lean)))

    def limb(self, names, goal, pole, stretch, plant=False):
        """Two-bone analytic IK with a pole and a controllable segment length.

        Keying child translations stretches the skinned span. Non-uniform joint
        scaling would propagate into the wrist and fingers. No root track is used.
        """
        a, b, c = names
        r = self.rig
        base = self.component[r.parents[a]].child(r.reference[a])
        l1 = length(r.reference[b].p) * base.s * stretch
        l2 = length(r.reference[c].p) * base.s * r.reference[b].s * stretch
        d = distance(goal, base.p)
        if d < abs(l1 - l2) + 1e-8 or d > l1 + l2 + 1e-7:
            raise ValueError(f"Goal outside bend range for {a}")
        direction = norm(sub(goal, base.p))
        bend = norm(sub(pole, mul(direction, dot(pole, direction))))
        x = (l1*l1 - l2*l2 + d*d) / (2*d)
        radius = math.sqrt(max(0.0, l1*l1 - x*x))
        elbow = add(mul(direction, x), mul(bend, radius))
        self.place(a, turn=align(rotate(base.q, r.reference[b].p), elbow))
        joint = self.component[a].child(replace(r.reference[b], p=mul(r.reference[b].p, stretch)))
        self.place(b, stretch=stretch, turn=align(rotate(joint.q, r.reference[c].p), sub(goal, joint.p)))
        self.place(c, stretch=stretch, orientation=r.rest[c].q if plant else None)
        # Auxiliary twist joints must travel with the stretched span too.
        for name, parent in r.twists.items():
            if parent in (a, b):
                self.place(name, stretch=stretch)

    def leg(self, side, sign, lift, reach):
        r = self.rig
        tip = r.rest["foot_"+side].p
        goal = add(tip, mul(r.direction(reach, 0, lift), r.legs[side]))
        self.limb(("thigh_"+side, "calf_"+side, "foot_"+side), goal,
                  r.direction(1, sign*0.12), 1.0, plant=True)

    def arm(self, side, sign, swing, spread, reach, grip=None):
        r = self.rig
        # The shoulders follow a rising upper arm, while the head counter-rotates.
        elevation = max(0.0, min(1.0, (swing - 55.0) / 105.0))
        self.place("clavicle_"+side,
                   turn=compose(quat(UP, -sign*max(0, reach-1)*15),
                                quat(r.forward, sign*elevation*18)))
        angle, opening = math.radians(swing), math.radians(spread)
        wrist = r.direction(math.sin(angle)*math.cos(opening), sign*math.sin(opening),
                            -math.cos(angle)*math.cos(opening))
        pole = r.direction(-math.cos(angle), sign*0.65, -math.sin(angle))
        shoulder = self.component["clavicle_"+side].child(r.reference["upperarm_"+side]).p
        span = r.arms[side]
        goal = grip if grip is not None else add(shoulder, mul(wrist, span*reach))
        # Leave a tiny bend even at maximum reach to avoid straight-arm flips.
        stretch = max(1.0, distance(goal, shoulder) / (0.992 * span))
        if stretch > 1.9:
            raise ValueError("Excessive arm extension")
        self.limb(("upperarm_"+side, "lowerarm_"+side, "hand_"+side), goal, pole, stretch)

    def orient_grip(self, side, target, weight):
        """Keep a wrist still in component space during a hold, then release it."""
        bone = "hand_" + side
        current = self.component[bone]
        if dot(current.q, target) < 0:
            target = mul(target, -1)
        q = norm(add(mul(current.q, 1-weight), mul(target, weight)))
        self.component[bone] = replace(current, q=q)
        parent = self.component[self.rig.parents[bone]]
        self.tracks[bone] = replace(self.tracks[bone], q=compose(inverse(parent.q), q))
