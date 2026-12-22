"""Portable motion checks. Does not require Unreal or the private mesh."""
import math
from pathlib import Path
import random
import sys
import unittest

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Content" / "Python"))

from ebm_motion.choreography import FRAMES, LOOPS, PEAK_REACH, bake_tracks, sample, shape_at
from ebm_motion.pose import (SIDES, UP, Rig, Transform, add, compose, distance, dot, hierarchy,
                             inverse, length, mul, norm, quat, rotate, sub)


def mannequin(spines=5, scale=1, yaw=0, axes=7, forearm=27, thigh=42, twists=True):
    """Synthetic mannequin with arbitrary local bone axes and a facing of +Y."""
    points = {"pelvis": (0, 0, thigh + 49), "neck_01": (0, 0, thigh + 111)}
    for i in range(1, spines+1):
        points[f"spine_{i:02d}"] = (0, 0, thigh + 49 + i*49/spines)
    parents = hierarchy(spines)
    aux = {}
    for side, s in SIDES:
        points.update({
            "clavicle_"+side: (-s*5, 0, thigh+103),
            "upperarm_"+side: (-s*20, 0, thigh+102),
            "lowerarm_"+side: (-s*45, 1, thigh+86),
            "hand_"+side: (-s*(45+forearm*0.8), 4, thigh+86-forearm*0.6),
            "thigh_"+side: (-s*10, 0, thigh+49),
            "calf_"+side: (-s*10, 2, 49),
            "foot_"+side: (-s*10, 0, 9),
        })
        if twists:
            for bone, tip in (("upperarm", "lowerarm"), ("lowerarm", "hand")):
                name = bone+"_twist_01_"+side
                parent = bone+"_"+side
                points[name] = mul(add(points[parent], points[tip+"_"+side]), 0.5)
                aux[name] = parents[name] = parent
    rng = random.Random(axes)
    rest = {None: Transform()}
    local = {}
    for bone, parent in parents.items():
        rotation = quat(norm(tuple(rng.uniform(-1, 1) for _ in range(3))), rng.uniform(-180, 180))
        rest[bone] = Transform(points[bone], rotation)
        base = rest[parent]
        local[bone] = Transform(base.offset_to_local(sub(points[bone], base.p)),
                                compose(inverse(base.q), rotation))
    return Rig(local, Transform((0, 0, 0), quat(UP, yaw), scale), aux)


def span(world, side):
    return distance(world["upperarm_"+side].p, world["hand_"+side].p)


class MotionTests(unittest.TestCase):
    def setUp(self):
        self.rig = mannequin()

    def test_weights_and_timing(self):
        self.assertEqual(FRAMES["Stretch"] + 1, 39)
        self.assertLess(shape_at("Stretch", 8).body[3], 1)
        self.assertGreater(shape_at("Stretch", 18).body[3], 1)
        self.assertLess(shape_at("Stretch", 27).body[3], 1)
        self.assertEqual(shape_at("Mantle", 0), shape_at("Hang", 0))
        for clip in ("Stretch", "BandPing", "Mantle", "Land"):
            self.assertEqual(sample(self.rig, clip, FRAMES[clip]), sample(self.rig, "Idle", 0))

    def test_wrist_range_and_direction(self):
        for clip, expected, peak in (("Stretch", PEAK_REACH, 18), ("BandPing", 1.55/0.95, 5)):
            worlds = [self.rig.world(pose) for pose in bake_tracks(self.rig, clip)]
            lengths = [span(world, "r") for world in worlds]
            self.assertEqual(lengths.index(max(lengths)), peak)
            self.assertAlmostEqual(lengths[peak] / lengths[0], expected)
            direction = norm(sub(worlds[peak]["hand_r"].p, worlds[peak]["upperarm_r"].p))
            self.assertGreater(dot(direction, self.rig.forward), 0.90)
            if clip == "Stretch":
                self.assertGreater(dot(direction, UP), 0.30)
                self.assertGreater(span(worlds[peak], "l") / span(worlds[0], "l"), 1.4)
            self.assertEqual(worlds[-1], worlds[0])

    def test_plant_and_grip(self):
        for clip in ("Idle", "Stretch", "Land", "BandPing", "Hang"):
            frames = bake_tracks(self.rig, clip)
            for side, _ in SIDES:
                target = ("hand_" if clip == "Hang" else "foot_")+side
                start = self.rig.world(frames[0])[target]
                for frame in frames:
                    joint = self.rig.world(frame)[target]
                    self.assertLess(distance(joint.p, start.p), 1e-8)
                    self.assertAlmostEqual(abs(dot(joint.q, start.q)), 1)
                    if clip != "Hang":
                        self.assertAlmostEqual(abs(dot(joint.q, self.rig.rest[target].q)), 1)

    def test_continuity_and_orientation(self):
        for clip in FRAMES:
            frames = bake_tracks(self.rig, clip)
            self.assertEqual(len(frames), FRAMES[clip]+1)
            if clip in LOOPS:
                self.assertEqual(frames[0], frames[-1])
            for i, frame in enumerate(frames):
                self.assertEqual(set(frame), set(self.rig.parents))
                self.assertNotIn("root", frame)
                for name, t in frame.items():
                    self.assertEqual(t.s, self.rig.reference[name].s)
                    self.assertAlmostEqual(length(t.q), 1)
                    self.assertTrue(all(math.isfinite(x) for x in t.p))
                    if i:
                        # No local joint should turn more than 90 degrees between samples.
                        self.assertGreater(dot(frames[i-1][name].q, t.q), math.cos(math.pi/4),
                                           (clip, i, name))

    def test_different_scales_proportions_yaws_and_joint_axes(self):
        for count, scale, yaw, forearm, thigh in ((3, 0.01, 83, 25, 37), (4, 1.6, 135, 35, 41),
                                                  (5, 100, -37, 21, 51)):
            rig = mannequin(count, scale, yaw, axes=count, forearm=forearm, thigh=thigh)
            for clip in FRAMES:
                for i in range(FRAMES[clip]+1):
                    world = rig.world(sample(rig, clip, i))
                    for side, sign in SIDES:
                        if clip in ("Stretch", "BandPing", "Land", "Idle"):
                            self.assertLess(distance(world["foot_"+side].p,
                                                     rig.rest["foot_"+side].p), 1e-7)
                        if clip == "Stretch" and i == 18:
                            self.assertGreater(span(world, side), 1.34 * rig.arms[side])
                            for parent, child in (("upperarm", "lowerarm"), ("lowerarm", "hand")):
                                midpoint = mul(add(world[parent+"_"+side].p,
                                                   world[child+"_"+side].p), 0.5)
                                self.assertLess(distance(world[parent+"_twist_01_"+side].p,
                                                         midpoint), 1e-7)

    def test_serial_twists_follow_the_stretched_arm(self):
        local = dict(self.rig.reference)
        name = "upperarm_twist_02_r"
        local[name] = Transform((1, 0, 0))
        chain = {name: "upperarm_twist_01_r", **self.rig.twists}
        rig = Rig(local, twists=chain)
        peak = sample(rig, "Stretch", 18)
        self.assertAlmostEqual(length(peak[name].p),
                               length(peak["lowerarm_r"].p) / length(local["lowerarm_r"].p))
        for parent in (name, "upperarm_l", "neck_01"):
            with self.assertRaises(ValueError):
                Rig(local, twists={**chain, name: parent})

    def test_malformed_input(self):
        for frame in (-1, 39, math.nan):
            with self.assertRaises(ValueError):
                sample(self.rig, "Stretch", frame)
        with self.assertRaises(ValueError):
            sample(self.rig, "Unapproved", 0)
        for bone, bad in (("pelvis", Transform(s=-1)), ("calf_r", Transform()),
                          ("spine_01", Transform((0, math.nan, 0))),
                          ("neck_01", Transform(q=(0, 0, 0, 0)))):
            local = dict(self.rig.reference)
            local[bone] = bad
            with self.assertRaises(ValueError):
                Rig(local, twists=self.rig.twists)
        with self.assertRaises(ValueError):
            Rig({k: v for k, v in mannequin(twists=False).reference.items() if k != "hand_r"})


if __name__ == "__main__":
    unittest.main()
