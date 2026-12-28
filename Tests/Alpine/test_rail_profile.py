"""Independent route checks. Run python3 Tests/Alpine/test_rail_profile.py."""
from collections import Counter
from hashlib import sha256
import json
import math
from pathlib import Path
import sys
import unittest

import numpy as np


ROOT = Path(__file__).resolve().parents[2]
DATA = ROOT / "Art" / "Alpine" / "Data"
sys.path.insert(0, str(ROOT / "Tools" / "Alpine"))
import landscape


def _distance(v):
    return np.linalg.norm(v, axis=1)


def _dot(a, b):
    return (a*b).sum(axis=1)


def _terrain_cm(raw, x, y):
    # Independent integer barycentric interpolation. Coordinates enter in
    # centimetres with 1 mm resolution, cell pitch is 5000 millimetres.
    (i, a), (j, b) = [divmod(round(v*10) + 10080000, 5000) for v in (x, y)]
    middle = int(raw[j+int(b > a), i+int(a >= b)])
    total = (int(raw[j, i])*(5000-max(a, b)) + middle*abs(a-b)
             + int(raw[j+1, i+1])*min(a, b))
    return round((total-32768*5000)*920/(128*5000))


def _nearest(samples, path):
    a, d = path[:-1], np.diff(path, axis=0)
    denom = _dot(d, d)
    for point in samples:
        t = np.clip(_dot(point-a, d)/denom, 0., 1.)
        yield _distance(point-a-d*t[:, None]).min()


def _min_radius(points):
    chords = np.diff(points, axis=0)
    headings = np.unwrap(np.arctan2(chords[:, 1], chords[:, 0]))
    turns = abs(np.diff(headings))
    across = _distance(points[2:]-points[:-2])
    return 1./max(2*np.sin(turns)/across)


class RailProfile(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.raw = landscape.verify()
        cls.data = json.loads((DATA / "rail_profile.json").read_bytes())
        cls.guide = json.loads((DATA / "route_guides.json").read_bytes())
        cls.source = json.loads((DATA / "routes_osm.json").read_bytes())
        cls.rack, = [p for p in cls.guide["features"] if p["kind"] == "rack"]
        cls.points = np.asarray(cls.data["points_cm"])/100.
        cls.xy = cls.points[:, :2]
        cls.stops = np.array([row["index"] for row in cls.data["stops"]])
        cls.flags = np.array(cls.data["structures"])
        cls.plan = np.r_[0., _distance(np.diff(cls.xy, axis=0)).cumsum()]
        cls.arc = np.r_[0., _distance(np.diff(cls.points, axis=0)).cumsum()]

    def test_profile_frame_and_original_terrain(self):
        self.assertEqual(self.data["schema"], 1)
        self.assertEqual(self.data["centre_m"], [2624080, 1094420, 2800])
        self.assertEqual(self.data["terrain_sha256"], sha256(self.raw.tobytes()).hexdigest())
        self.assertEqual(self.data["timestamp"], self.source["timestamp"])
        self.assertEqual(self.data["route"], "r12267970")
        self.assertEqual(self.data["ref"], "R48")
        self.assertIn("OpenStreetMap", self.data["source"])
        self.assertIn("swisstopo", self.data["terrain_source"])
        self.assertTrue(np.all(np.isfinite(self.points)))
        self.assertEqual(len(self.flags), len(self.points))
        self.assertEqual([_terrain_cm(self.raw, x, y) for x, y, _ in self.data["points_cm"]],
                         self.data["ground_z_cm"])

    def test_guide_followed_in_both_directions(self):
        path = np.asarray(self.rack["xy_cm"])/100.
        # Sample the long straight ways too. A shortcut can look plausible
        # when evaluated only from the new line to the old vertices.
        dense = [a+(b-a)*j/n for a, b in zip(path, path[1:])
                 for n in (math.ceil(math.dist(a, b)/5.5),) for j in range(n)]
        self.assertLess(max(_nearest(dense+[path[-1]], self.xy)), 3.8)
        # Only the final summit tail extends beyond the surveyed way.
        offsets = list(_nearest(self.xy[:self.stops[-1]+2], path))
        self.assertLess(max(offsets), 3.8)
        self.assertLess(np.median(offsets), .60)
        self.assertLess(np.percentile(offsets, 95), 2.)

    def test_spacing_grade_and_curves(self):
        ds = np.diff(self.plan)
        self.assertGreater(min(ds), 5.2)
        self.assertLess(max(np.diff(self.arc)), 5.8)
        self.assertAlmostEqual(self.arc[-1], self.data["length_m"], places=3)
        self.assertAlmostEqual(self.plan[-1], self.data["horizontal_m"], places=3)
        self.assertGreater(min(self.plan[self.stops[0]], self.plan[-1]-self.plan[self.stops[-1]]), 30)
        grades = np.diff(self.points[:, 2])/ds
        self.assertLessEqual(max(abs(grades)), .20)
        self.assertGreaterEqual(min(grades[self.plan[:-1] > 350]), 0.)
        self.assertAlmostEqual(100*max(grades), self.data["maximum_grade_percent"], places=4)
        self.assertLess(max(abs(np.diff(grades)/(.5*(ds[:-1]+ds[1:])))), .004)
        self.assertGreater(_min_radius(self.xy), 70.)
        self.assertAlmostEqual(_min_radius(self.xy), self.data["minimum_radius_m"], places=3)
        self.assertGreater(_min_radius(np.column_stack([self.plan, self.points[:, 2]])), 255.)
        self.assertGreater(self.arc[self.stops[-1]]-self.arc[self.stops[0]], 9350.)

    def test_boarding_tangents_and_platforms(self):
        self.assertEqual(len(self.stops), 6)
        self.assertTrue(np.all(np.diff(self.stops) > 0))
        for i, mark, guide in zip(self.stops, self.data["stops"], self.guide["rack_stops"], strict=True):
            with self.subTest(station=mark["station"]):
                self.assertEqual(mark["station"], guide["station"])
                self.assertLess(math.dist(self.xy[i], np.array(guide["xy_cm"])/100), .011)
                self.assertAlmostEqual(mark["altitude_m"], self.points[i, 2]+2800., places=3)
                self.assertAlmostEqual(mark["distance_m"], self.arc[i], places=3)
                self.assertTrue(set(self.flags[i-4:i+5]) <= {"surface", "fill"})
                tangent = self.points[i+1]-self.points[i-1]
                tangent /= np.linalg.norm(tangent[:2])
                self.assertLess(abs(tangent[2]*100-mark["grade_percent"]), .01)
                right = np.array([-tangent[1], tangent[0], 0.])
                v = self.points[i-4:i+5]-self.points[i]
                along = v[:, :2] @ tangent[:2]
                self.assertGreater(min(-along[0], along[-1]), 21.)
                self.assertLess(max(abs(v @ right)), .002)
                self.assertLess(max(abs(v[:, 2]-along*tangent[2])), .003)
                # 42 m deck on the uphill right, top 58 cm above railhead.
                for x in np.arange(-21., 21.01, .5):
                    for y in np.linspace(1.65, 6.8, 15):
                        east, south, z = self.points[i]+x*tangent+y*right
                        gap = z+.58-_terrain_cm(self.raw, east*100., south*100.)/100.
                        self.assertGreater(gap, .35)
                        self.assertLess(gap, 6.5)

    def test_structures_and_cut_fill(self):
        ways = {w: tag for w, tag, _ in self.source["lines"]}
        spans = self.data["mapped_spans"]
        self.assertEqual([s["way"] for s in spans], [w for w in self.rack["source_ways"]
                         if "bridge" in ways[w] or "tunnel" in ways[w]])
        self.assertEqual(Counter(s["mapped"] for s in spans), {"bridge":8, "gallery":2, "tunnel":4})
        for span in spans:
            section = self.flags[span["first_index"]:span["last_index"]+1]
            self.assertGreater(len(section), 0)
            if span["mapped"] == "bridge":
                self.assertEqual(set(section), {"bridge"})
            else:
                self.assertTrue(set(section) <= {"gallery", "tunnel"})
        self.assertEqual(set(self.flags), {"surface", "cut", "fill", "bridge", "tunnel", "gallery"})
        gap = np.rint(self.points[:, 2]*1000)-10*np.array(self.data["ground_z_cm"])
        self.assertGreater(min(gap[self.flags == "bridge"]), 700)
        self.assertGreater(max(gap[self.flags == "bridge"]), 50000)
        self.assertLess(max(gap[self.flags == "tunnel"]), -2500)
        self.assertLess(min(gap[self.flags == "tunnel"]), -23000)
        self.assertLess(max(gap[self.flags == "cut"]), 140)
        self.assertGreater(min(gap[self.flags == "fill"]), 950)
        surface = gap[self.flags == "surface"]
        self.assertTrue(np.all((surface >= 140) & (surface <= 950)))
        exposed = gap[np.isin(self.flags, ["surface", "cut", "fill"])]
        self.assertLess(np.median(abs(exposed-420)), 250)

    def test_articulation_and_coupler_envelope(self):
        # Sweep every 10 cm along 3D chainage using the two 13.15 m chords.
        def at(d):
            return np.column_stack([np.interp(d, self.arc, axis) for axis in self.points.T])

        travel = np.arange(self.arc[self.stops[0]], self.arc[self.stops[-1]], .1)
        centre = at(travel)
        segments = np.diff(self.xy, axis=0)
        right = np.column_stack([-segments[:, 1], segments[:, 0]])/_distance(segments)[:, None]
        joints = right[:-1]+right[1:]
        joints = np.vstack([right[0], 2*joints/_dot(joints, joints)[:, None], right[-1]])
        for sign in (-1, 1):
            pivot = travel+sign*13.15
            outer = at(pivot)
            forward = outer-centre
            forward /= _distance(forward)[:, None]
            truck = (at(pivot+.9)-at(pivot-.9))*sign
            a, b = truck[:, :2], forward[:, :2]
            self.assertGreater(min(_dot(a, b)/(_distance(a)*_distance(b))), math.cos(math.radians(7.)))
            sag = at((travel+pivot)*.5)-.5*(centre+outer)
            self.assertLess(max(_distance(sag[:, :2])), .34)
            self.assertLess(max(abs(sag[:, 2])), .095)

            # In the pitched car frame, clip the two outer rack edges to the
            # length of the coupler box. Treat the box as infinitely wide.
            cp = _distance(b)
            up = np.column_stack([-forward[:, 2:3]*b/cp[:, None], cp])
            nearest = np.searchsorted(self.arc, travel+sign*17.175)
            for side in (-.039, .039):
                edge = self.points.copy()
                edge[:, :2] += side*joints
                edge[:, 2] += .070
                heights = np.full(len(travel), -np.inf)
                for j in (-2, -1, 0):
                    start = edge[nearest+j]
                    segment = edge[nearest+j+1]-start
                    dx = _dot(segment, forward)
                    u = _dot(start-centre, forward)
                    t, r = (17.06-u)/dx, (17.29-u)/dx
                    lo, hi = np.maximum(0., np.minimum(t, r)), np.minimum(1., np.maximum(t, r))
                    dz = _dot(segment, up)
                    h = _dot(start-centre, up)+np.maximum(lo*dz, hi*dz)
                    heights = np.maximum(heights, np.where(hi >= lo, h, -np.inf))
                self.assertTrue(np.all(np.isfinite(heights)))
                self.assertGreater(.235-max(heights), .012)

    def test_rebuild(self):
        import rail_profile
        self.assertEqual(self.data, rail_profile.build(self.raw, self.guide, self.source))
        stale = dict(self.guide, rack_stops=self.guide["rack_stops"][::-1])
        with self.assertRaisesRegex(ValueError, "source differ"):
            rail_profile.build(self.raw, stale, self.source)


if __name__ == "__main__":
    unittest.main(verbosity=2)
