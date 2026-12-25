"""Ski actions for the project’s public Classic Coil rig. Centimetres, Z up.

Art faces -Y and the character's left is +X, exactly as in skin.py. Hands
describe the wrist, not the pole tip. No root motion, bone scaling, morph
tracks, controller input, inventory writes or replacement locomotion clips.
"""
from pathlib import Path
import re
import sys

from math import cos, sin, pi, tau, radians
from mathutils import Vector as V

HERE = Path(__file__).resolve().parent
sys.path.insert(0, str(HERE.parent))
from motion import Pose, pose as original_pose, rot, smooth
from skin import sides, digits

NATIVE = HERE.parents[2] / "Source/ElasticBandManV2/SkiMotion"


def rows(name, macro):
    for line in (NATIVE/name).read_text(encoding="utf-8").splitlines():
        if not line.strip() or line.lstrip().startswith("//"):
            continue
        match = re.fullmatch(macro + r"\(([^)]+)\)", line.strip())
        if not match:
            raise ValueError(line)
        yield tuple(x.strip() for x in match[1].split(","))


CLIPS = {name: (int(n), bool(int(loop))) for name, n, loop in rows("SkiClips.inl", "COIL_SKI_CLIP")}
MARK = {name: int(frame) for name, frame in rows("Fitting.inl", "COIL_SKI_MARK")}
ANKLE = 15.5  # from the snow plane to the fitted ankle joint
HALF_WIDTH = 5.4  # proposed edge pivot, measured value can be set at fitting


def mix(a, b, t):
    return a + (b-a)*t


def window(t, a, b):
    return smooth((t-a)/(b-a))


def pulse(t, a, crest, b):
    return window(t, a, crest)*(1.-window(t, crest, b))


def track(frame, keys):
    """Monotone, ease to rest at each named contact. Supports tuples."""
    if frame <= keys[0][0]:
        return keys[0][1:]
    for left, right in zip(keys, keys[1:]):
        if frame <= right[0]:
            a = window(frame, left[0], right[0])
            return tuple(mix(u, v, a) for u, v in zip(left[1:], right[1:]))
    return keys[-1][1:]


def torso(arm, xyz, fold, bank=0., counter=0., head=0., pelvic=0., hip_yaw=0.):
    p = Pose(arm)
    p.put("root")
    p.put("pelvis", V(xyz), rot(fold*.11, pelvic, hip_yaw))
    # Flexion spreads up the spine. Angulation keeps the gaze further downhill
    # than the hips. Avoid rolling the head with the edged skis.
    for name, k in (("spine_01", .40), ("spine_02", .75), ("spine_03", 1.)):
        p.put(name, rotation=rot(fold*k, mix(pelvic, bank, k), mix(hip_yaw, counter, k)))
    p.put("neck_01", rotation=rot(.60*fold+.35*head, .54*bank, counter*.77))
    p.put("head", rotation=rot(.21*fold+head, .23*bank, counter*.54))
    return p


def arm_to(p, sign, suffix, wrist, grip=.87, curl=-34., flare=5., yaw=0.,
           reach=1.06, elbow_y=.90, lift=0.):
    """Use the asymmetric rest lengths, with the elbows clear of the torso."""
    p.put("clavicle"+suffix, rotation=rot(lift, -sign*flare*.52, yaw*.48))
    palm = rot(curl, -sign*flare, yaw)
    p.solve("upperarm"+suffix, "lowerarm"+suffix, "hand"+suffix, wrist,
            (sign*.88, elbow_y, -.65), palm, reach)
    for digit in digits:
        thumb = digit == "thumb"
        for k in range(1, 4):
            bend = grip*(10. if thumb else 17.)*k
            # Existing coiled thumb opposes the fingers on the shaft.
            p.put(f"{digit}_0{k}"+suffix,
                  rotation=palm @ rot(-bend, 0, sign*bend*.72 if thumb else 0))


def boot(p, sign, suffix, point, rotation, knee=0., extend=1.025):
    p.solve("thigh"+suffix, "calf"+suffix, "foot"+suffix, point,
            (sign*.11+knee, -1., -.07), rotation, extend)
    # The rigid boot keeps the ball and foot aligned, including touchdown.
    p.put("ball"+suffix, rotation=rotation)


def blade(p, sign, suffix, x, y, yaw=0., edge=0., tip=0., rise=0., knee=0.):
    # Positive yaw turns to the left. Roll about the long edge rather than
    # driving the downhill edge through the snow. Tip angles are positive up.
    q = rot(z=yaw) @ rot(y=edge) @ rot(x=-tip)
    z = rise + HALF_WIDTH*abs(sin(radians(edge)))
    ankle = V((x, y, z)) + q @ V((0, 0, ANKLE))
    boot(p, sign, suffix, ankle, q, knee)


def carry(arm, name, t):
    # Keep the existing gait/leg contacts. Only the upper limbs are replaced.
    original = {"Carry": "Idle", "CarryWalk": "Walk", "CarryRun": "Run"}[name]
    p = original_pose(arm, original, t)
    stride = {"Carry": 0., "CarryWalk": 1., "CarryRun": 1.35}[name]
    c = cos(tau*t)
    x, y, z = p.world["pelvis"].translation
    for s, suffix in sides:
        if s > 0:
            # Paired boards at the left side, tips raised. Keep the load
            # outboard as the opposite leg swings through on a running stride.
            wrist = (40+x*.6+stride, -8+stride*4*c, z+9+stride*2*sin(tau*t))
            arm_to(p, s, suffix, wrist, .95, -21, 6, -5)
        else:
            wrist = (-39+x*.55, -24-stride*9*c, z+15+stride*3*c)
            arm_to(p, s, suffix, wrist, .96, -44, 6, 6)
    return p


def snow(arm, name, t):
    """Looping poses share one contact frame and one normalised motion clock."""
    w = tau*t
    breath = sin(w)
    # Stance height, hips behind ankles, torso angle, hand spread/reach/height.
    bases = {
        "Ready": (78., 2., 8., 39., 27., 94.),
        "Glide": (70., 5., 24., 42., 39., 86.),
        "Tuck": (57., 12., 56., 24., 52., 85.),
        "PolePush": (73., 4., 17., 38., 35., 93.),
        "Carve": (60., 6., 30., 48., 37., 83.),
        "Plough": (67., 8., 23., 46., 33., 87.),
        "Check": (59., 10., 27., 51., 32., 86.),
        "Powder": (65., 8., 23., 53., 38., 91.),
    }
    turn = 1 if name.endswith("Left") else -1 if name.endswith("Right") else 0
    style = name.removesuffix("Left").removesuffix("Right")
    z, back, fold, spread, forward, height = bases[style]
    z += .8*breath
    fold += 1.3*sin(w+.45)
    sway, roll, counter, pelvic, hip_yaw = 0., 0., 0., 0., 0.
    if turn:
        # Pelvis leads into the turn. Torso counterbalances over the loaded,
        # longer outside leg. The head stays close to the fall line.
        hard = style == "Check"
        sway = turn*((13. if hard else 18.)+1.55*breath)
        roll = -turn*(12. if hard else 9.)
        counter = -turn*(24. if hard else 14.)
        pelvic = turn*(10. if hard else 13.)
        hip_yaw = turn*(12. if hard else 3.)
        z -= 1.7*sin(w+.4)
    elif style == "PolePush":
        # Both baskets plant just ahead, hips pass the grips, hands recover.
        z, back, fold, forward, height = track(t, (
            (0., 75., 3., 13., 39., 99.),
            (.13, 73., 3., 19., 42., 94.),
            (.33, 66., 5., 35., 16., 82.),
            (.55, 68., 6., 27., -16., 76.),
            (.75, 74., 4., 14., -6., 85.),
            (1., 75., 3., 13., 39., 99.)))
    elif style == "Powder":
        # Asymmetric compressions with a slower upper body, following terrain.
        z -= 4.9*sin(2*w+.5) + 1.1*breath
        sway = 4.8*breath
        roll = -4*sin(w-.2)
        counter = -6*breath
        fold += 3*sin(2*w-.4)
    elif style == "Plough":
        back += 2*cos(w)
        z -= 1.3*cos(w)
    p = torso(arm, (sway, back, z), fold, roll, counter, -2., pelvic, hip_yaw)
    for s, suffix in sides:
        x, y = 15.*s, 0.
        yaw = edge = knee = 0.
        hx, hy, hz = s*spread+sway, -forward, height+1.5*breath
        grip, curl, flare = .89, -41., 8.
        if turn:
            inside = s*turn
            # The inside ski comes slightly ahead. Both boards remain parallel.
            y = -inside*(7. if hard else 5.)
            yaw = turn*(24. if hard else 0.)
            if hard:
                # Project spacing perpendicular to the skidding blades.
                x, y = (s*18.*cos(radians(yaw))-y*sin(radians(yaw)),
                        s*18.*sin(radians(yaw))+y*cos(radians(yaw)))
            edge = turn*((29. if hard else 25.)+2.5*breath)
            knee = turn*(.48 if hard else .55)
            hx = sway*.62+s*(spread+inside*2.)
            hy += inside*10.-3.
            hz += -inside*9.+2.*cos(w+.4*s)
            flare = 11.
        elif style == "Plough":
            # At 165 cm nominal length, the spread preserves separate tips.
            x = s*25.
            yaw, edge, knee = -s*10.5, -s*12., -s*.26
        elif style == "Tuck":
            hx, hy, hz = s*19., -56.-s*1.8, 82.+1.3*breath
            curl, flare = -68., 3.
        elif style == "Powder":
            x, y = s*13.5, -s*(2.5+3*breath)
            knee = .15*breath
            hy += 8.*s*cos(w)
            hz += 5.*s*breath+2.*sin(2*w)
            flare = 14.
        elif style == "PolePush":
            curl = -42.+23.*pulse(t, .16, .54, .94)
            hy += 1.2*s*sin(w)
        blade(p, s, suffix, x, y, yaw, edge, knee=knee)
        arm_to(p, s, suffix, (hx, hy, hz), grip, curl, flare, counter*.57)
    return p


# Hip height, hip setback, flexion, ankle lift, tip-up degrees, hand spread,
# hand reach, wrist height and head pitch. The same endpoints meet across clips.
CRUISE = (70., 5., 24., 0., 0., 42., 39., 86., -2.)
LOAD = (53., 12., 43., 0., 0., 46., 17., 74., -5.)
FLIGHT = (73., 4., 22., 11., 7., 57., 35., 103., -3.)
EXTEND = (77., 2., 17., 0., 0., 51., 37., 95., 3.)


def jump(arm, name, t):
    if name == "Air":
        wave = sin(tau*t)
        q = sin(tau*t)**2
        data = tuple(x+d*q for x, d in zip(FLIGHT, (-4, 2, 4, 4, 1, 3, 3, -3, 1)))
    else:
        wave = 0.
        shapes = {
            "Load": ((0., *CRUISE), (1., *LOAD)),
            "Takeoff": ((0., *LOAD), (.56, 81., 0., 11., 1., 2., 51., 29., 107., -6.), (1., *FLIGHT)),
            "Reach": ((0., *FLIGHT), (1., *EXTEND)),
            "Land": ((0., *EXTEND), (.23, 50., 15., 48., 0., 0., 54., 43., 67., 4.),
                     (.46, 57., 12., 37., 0., 0., 49., 43., 76., 7.),
                     (.78, 72., 4., 21., 0., 0., 44., 39., 91., -3.), (1., *CRUISE)),
        }
        data = track(t, shapes[name])
    high, back, fold, lift, tip, width, front, hand, nod = data
    p = torso(arm, (1.25*wave, back, high), fold, -1.8*wave, -3*wave, nod)
    for s, suffix in sides:
        blade(p, s, suffix, 15.*s, -2.5*s*wave, tip=tip+1.4*s*wave, rise=lift+1.3*s*wave)
        arm_to(p, s, suffix, (s*width, -front+s*wave*4, hand+s*5*wave),
               .93, -40, 10.)
    return p


def fitting(arm, t):
    f = t*MARK["Complete"]
    m = MARK
    entry = carry(arm, "Carry", 0.)
    ready = snow(arm, "Ready", 0.)
    if f <= 0.:
        return entry
    if f >= m["Complete"]:
        return ready

    # Move the feet clear first. Lower the boards between the feet, bring
    # boots forward one in each hand, step and latch each side independently.
    x, y, z, fold, twist, gaze = track(f, (
        (0, 0, 0, 78.2, 1, 3, 1.4),
        (m["ParkPoles"], -5, 4, 72, 11, -12, 6),
        (m["ShareLoad"], 3, 8, 64, 26, 11, 9),
        (m["Separate"], 0, 14, 53, 44, 0, 15),
        (m["BoardsDown"], 0, 17, 45, 62, 0, 21),
        (m["ReachBoots"], 0, 7, 63, 13, 0, 9),
        (m["BootsReady"], 0, 15, 50, 54, 0, 18),
        (m["LeftIn"]-5, -9, 8, 62, 33, 9, 17),
        (m["LeftLatch"], -2, 14, 49, 59, 9, 19),
        (m["RightIn"]-5, 7, 8, 62, 33, -9, 17),
        (m["RightLatch"], 2, 14, 49, 59, -9, 19),
        (m["Retrieve"], -5, 6, 71, 16, -14, 7),
        (m["DividePoles"], 0, 3, 75, 10, -5, 1),
        (m["Complete"], 0, 2, 78, 8.57, 0, -2)))
    p = torso(arm, (x, y, z), fold, 0., twist, gaze)
    for s, suffix in sides:
        left = s > 0
        start = entry.world["foot"+suffix].translation
        expand = (2, 12) if left else (12, 22)
        stop = m["LeftIn" if left else "RightIn"]
        move = window(f, *expand)
        step = window(f, stop-12, stop)
        fy = mix(mix(start.y, 4., move), 0., step)
        # Clear the raised cuff before crossing the final half of the step.
        # Stop moving sideways first, then drop the heel over the binding.
        fx = mix(mix(start.x, s*34., move), s*15., window(step, .19, .78))
        lift = 35.*pulse(step, .01, .52, .997)
        fz = mix(start.z, ANKLE, step) + 5*sin(pi*move) + lift
        boot(p, s, suffix, (fx, fy, fz), rot(-7*sin(pi*step)), s*.24*(1.-step), 1.04)

        first = entry.world["hand"+suffix].translation
        final = ready.world["hand"+suffix].translation
        close = m["LeftLatch" if left else "RightLatch"]
        # Wrist coordinates do not include the grip's offset into the palm.
        hx, hy, hz, curl, grip = track(f, (
            (0, *first, -21 if left else -44, .96),
            (m["ParkPoles"], *( (42, -16, 85) if left else (-48, -30, 94) ), -30, .93),
            (m["ShareLoad"], *( (32, -26, 76) if left else (14, -27, 77) ), -28, .95),
            (m["Separate"], s*21, -26, 47, -22, .88),
            (m["BoardsDown"], s*17, -9, 16, -9, .76),
            (m["BoardsDown"]+4, s*26, -8, 29, -4, .30),
            (m["ReachBoots"], s*21, 26, 61, -11, .94),
            (m["ReachBoots"]+7, s*35, -10, 52, -18, .94),
            (m["BootsReady"], s*16, -2, 33, -23, .72),
            (m["LeftIn"]-3, s*32, -22, 57, -35, .33),
            (m["LeftLatch"], s*(17 if left else 34), -10, 28 if left else 46, -16, .55),
            (m["RightIn"]-3, s*31, -20, 56, -35, .33),
            (m["RightLatch"], s*(34 if left else 17), -10, 46 if left else 28, -16, .55),
            (m["Retrieve"], *( (34, -24, 80) if left else (-48, -30, 94) ), -34, .83),
            (m["DividePoles"], *( (4, -39, 94) if left else (-8, -39, 94) ), -41, .94),
            (m["Complete"], *final, -41, .89)))
        curl -= 23*pulse(f, close-3, close, close+3)
        arm_to(p, s, suffix, (hx, hy, hz), grip, curl, 6.,
               -s*8.*pulse(f, 12, 24, 40), 1.14, .58)
    return p


def passenger(arm, name, t):
    """In the seat mesh frame. The host has already confirmed stow and a seat."""
    chair = name.startswith("Chair")
    sitting = name.endswith("Ride")
    leaving = name.endswith("Exit")
    sit = 1. if sitting else 1.-smooth(t) if leaving else smooth(t)
    rock = sin(tau*t) if sitting else 0.
    settle = 0. if sitting else sin(pi*sit)
    # Pelvis datum 80 matches the calibrated Lift rider. Sit back onto the
    # cushion, then settle. Plant the feet before lifting off on exit.
    x = 1.2*rock
    y = mix(-33., 0., sit)
    z = mix(109., 80., sit) - 2.4*settle
    fold = mix(7., 2. if chair else -3., sit)+(25. if leaving else 17.)*settle
    p = torso(arm, (x, y, z), fold+1.7*rock, -rock, 4.*rock, 1.6*rock)
    for s, suffix in sides:
        ankle = 40. if chair else 38.
        foot_y = mix(-34.+s*4., -44.+s, sit)
        swing = (s*2.7*rock if chair else 0.)
        boot(p, s, suffix, (s*12., foot_y+swing, ankle+.23*swing*swing), rot(-4*sit+swing))
        hand = (s*mix(31., 23. if chair else 16., sit),
                mix(-43., -39. if chair else -24., sit)-11.*settle,
                mix(103., 93. if chair else 87., sit)+2.*rock+12.*settle)
        arm_to(p, s, suffix, hand, .22+(.66 if chair else .15)*sit,
               -21.-22.*sit, 4., s*rock*2.)
    return p


def sample(arm, name, t):
    t = min(1., max(0., t))
    if name.startswith("Carry"):
        return carry(arm, name, t)
    if name in ("Fit", "Remove"):
        return fitting(arm, t if name == "Fit" else 1.-t)
    if name.startswith(("Chair", "Cabin")):
        return passenger(arm, name, t)
    if name in ("Load", "Takeoff", "Air", "Reach", "Land"):
        return jump(arm, name, t)
    return snow(arm, name, t)
