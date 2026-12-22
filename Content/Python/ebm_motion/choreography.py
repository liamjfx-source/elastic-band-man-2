"""Elastic Band Man's timing, silhouette and contact poses at 30 fps."""
from dataclasses import dataclass, replace, fields
import math

from .pose import SIDES, Pose, add, align, compose, dot, mul, sub


FPS = 30
# Number of time intervals. Each sequence includes the final endpoint as a key.
FRAMES = {"Idle": 90, "Jump": 18, "Land": 12, "Hang": 45,
          "BandPing": 15, "Mantle": 24, "Stretch": 38}
LOOPS = {"Idle", "Hang"}
PEAK_REACH = 1.87


@dataclass(frozen=True)
class Shape:
    # Pelvis drop, pitch, yaw, spine length, lateral weight shift.
    body: tuple = (0.025, 2, 0, 1, 0)
    # Angle from down through forward, lateral opening, wrist radius / arm length.
    left: tuple = (8, 14, 0.95)
    right: tuple = (8, 14, 0.95)
    # Vertical and forward shifts from the foot plant, as fractions of leg length.
    left_foot: tuple = (0, 0)
    right_foot: tuple = (0, 0)
    # Ledge hold weight, forward offset, vertical offset in arm lengths.
    ledge: tuple = (0, 0.45, 0.98)


REST = Shape()
GRIP = Shape((0.04, -5, 0, 1.04, 0), (157, 2, 1), (157, 2, 1),
             (0.09, -0.07), (0.16, -0.14), (1, 0.45, 0.98))
AIR = Shape((0.02, 8, -7, 1.03, 0), (117, 24, 0.91), (-27, 16, 0.89),
            (0.17, -0.15), (0.37, 0.17))
KEYS = {
    "Stretch": {
        0: REST,
        8: Shape((0.24, 19, -12, 0.90, -0.04), (22, 22, 0.76), (-36, 16, 0.82)),
        13: Shape((0.12, 12, -19, 1.01, -0.02), (69, 27, 0.89), (48, 18, 0.97)),
        18: Shape((0.019, 21, -16, 1.16, 0.015), (103, 17, 1.35),
                  (111, 6, REST.right[2] * PEAK_REACH)),
        22: Shape((0.04, 13, -9, 1.07, 0.025), (86, 19, 1.05), (95, 10, 1.28)),
        27: Shape((0.10, -5, 9, 0.91, -0.03), (5, 18, 0.86), (-19, 21, 0.88)),
        32: Shape((0.035, 5, -4, 1.035, 0.012), (17, 12, 0.97), (22, 11, 0.96)),
        38: REST,
    },
    "Jump": {
        0: REST,
        3: Shape((0.055, 12, 0, 0.95, 0), (-25, 18, 0.92), (-31, 17, 0.93)),
        8: Shape((0.01, -6, -6, 1.105, 0), (153, 17, 1.10), (110, 32, 0.94),
                 (0.08, -0.13), (0.22, 0.09)),
        13: Shape((0.01, 5, -9, 1.065, 0), (136, 18, 1), (20, 25, 0.91),
                  (0.14, -0.16), (0.42, 0.14)),
        18: AIR,
    },
    "Land": {
        0: Shape((0.025, 8, -5, 1.03, 0), (72, 27, 0.94), (-19, 22, 0.94)),
        3: Shape((0.30, 26, 0, 0.88, 0.015), (35, 45, 0.90), (27, 43, 0.90)),
        8: Shape((0.012, -4, 1, 1.06, -0.008), (-7, 21, 0.96), (-10, 22, 0.96)),
        12: REST,
    },
    "BandPing": {
        0: REST,
        2: Shape((0.067, 8, 24, 0.97, -0.04), (79, 5, 0.97), (7, 30, 0.60)),
        5: Shape((0.044, 15, -24, 1.08, 0.04), (81, 16, 0.85), (93, 1, 1.55)),
        7: Shape((0.05, -2, -10, 0.96, 0.02), (77, 17, 0.87), (82, 7, 0.91)),
        10: Shape((0.05, 3, 7, 1.02, -0.02), (30, 23, 0.91), (37, 25, 0.78)),
        15: REST,
    },
    "Mantle": {
        0: GRIP,
        # The capsule supplies translation. Pull the lip down through the pose.
        6: Shape((0.13, 11, -3, 0.95, -0.02), (118, 9, 0.85), (118, 9, 0.85),
                 (0.37, 0.08), (0.21, -0.14), (1, 0.65, 0.38)),
        11: Shape((0.21, 26, -10, 0.96, -0.08), (61, 13, 0.78), (61, 13, 0.78),
                  (0.55, 0.24), (0.18, -0.20), (1, 0.82, -0.58)),
        16: Shape((0.25, 27, 9, 0.97, -0.07), (14, 23, 0.89), (35, 13, 0.87),
                  (0.17, 0.14), (0.28, -0.24), (0, 0.88, -0.95)),
        21: Shape((0.09, 12, 7, 1.04, 0.01), (-13, 30, 0.94), (31, 19, 0.91)),
        24: REST,
    },
}


def blend(first, second, t):
    return tuple(x + (y-x)*t for x, y in zip(first, second))


def shape_at(clip, frame):
    if clip not in FRAMES or not 0 <= frame <= FRAMES[clip]:
        raise ValueError(f"Invalid clip or frame {clip} {frame}")
    if clip in LOOPS:
        # An exact start and end key also prevents accumulating drift in a long hold.
        t = math.tau * (frame % FRAMES[clip]) / FRAMES[clip]
        breath = math.sin(t)
        sway = math.sin(2*t)
        if clip == "Idle":
            return Shape((0.025 - 0.007*breath, 2 + 1.8*breath, 2.3*sway,
                          1 + 0.019*breath, 0.015*breath),
                         (8 + 4*breath, 14 + 2*sway, 0.95 - 0.01*breath),
                         (8 - 3*breath, 14 - 2*sway, 0.95 + 0.01*breath))
        return Shape((0.04 + 0.022*sway, -5 + 3*breath, 2*breath,
                      1.04 + 0.013*sway, 0.04*breath),
                     GRIP.left, GRIP.right, (0.09 + 0.025*sway, -0.07 + 0.06*breath),
                     (0.16 - 0.03*sway, -0.14 - 0.07*breath), GRIP.ledge)
    keys = KEYS[clip]
    if frame in keys:
        return keys[frame]
    lower = max(k for k in keys if k < frame)
    upper = min(k for k in keys if k > frame)
    t = (frame-lower) / (upper-lower)
    t = t*t*(3-2*t)
    return Shape(*(blend(getattr(keys[lower], attr.name), getattr(keys[upper], attr.name), t)
                   for attr in fields(Shape)))


def grip_rotations(rig):
    # Keep the natural forearm roll while bending the wrist over the lip.
    pose = Pose(rig)
    pose.torso(*GRIP.body)
    rotations = {}
    for side, sign in SIDES:
        anchor = add(rig.rest["upperarm_"+side].p,
                     mul(rig.direction(GRIP.ledge[1], 0, GRIP.ledge[2]), rig.arms[side]))
        pose.arm(side, sign, *GRIP.left, grip=anchor)
        hand = pose.component["hand_"+side]
        forearm = sub(hand.p, pose.component["lowerarm_"+side].p)
        rotations[side] = compose(align(forearm, rig.direction(1, 0, 0.35)), hand.q)
    return rotations


def sample(rig, clip, frame, grips=None):
    shape = shape_at(clip, frame)
    pose = Pose(rig)
    if grips is None and clip in ("Hang", "Mantle"):
        grips = grip_rotations(rig)
    pose.torso(*shape.body)
    for side, sign in SIDES:
        left = side == "l"
        pose.leg(side, sign, *(shape.left_foot if left else shape.right_foot))
        arm = shape.left if left else shape.right
        weight, forward, up = shape.ledge
        goal = None
        if weight > 0.0:
            anchor = add(rig.rest["upperarm_"+side].p,
                         mul(rig.direction(forward, 0, up), rig.arms[side]))
            if weight < 1.0:
                pose.arm(side, sign, *arm)
                goal = blend(pose.component["hand_"+side].p, anchor, weight)
            else:
                goal = anchor
        pose.arm(side, sign, *arm, grip=goal)
        if grips and (clip == "Hang" or frame < 9):
            t = 0.0 if clip == "Hang" else min(frame/9, 1)
            pose.orient_grip(side, grips[side], 1 - t*t*(3 - 2*t))
    return pose.tracks


def bake_tracks(rig, clip):
    """Return sample-major local keys with rotations in a continuous hemisphere."""
    frames = []
    grips = grip_rotations(rig) if clip in ("Hang", "Mantle") else None
    for i in range(FRAMES[clip] + 1):
        pose = sample(rig, clip, i, grips)
        if frames:
            for name, local in pose.items():
                if dot(local.q, frames[-1][name].q) < 0:
                    pose[name] = replace(local, q=mul(local.q, -1.0))
        frames.append(pose)
    return frames
