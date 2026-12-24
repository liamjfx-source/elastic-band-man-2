"""Contact, occlusion and GLB tests for the native shop adapter."""
from dataclasses import replace
from pathlib import Path
import struct
import sys
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import Mock

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts"))
from fit import Body, CUBE, discover, project
from geometry import read_groups
from level_survey import Survey, category, ceiling, floor_points, world_triangles
from native_assets import FRESH, ORIGINAL, prepare, validate_glb
from shopfront import measured
from surfaces import SurfaceDB
from test_fit import deck
from rehearsal import old_terrace


def permit(wall, pane):
    return True


class SurveyTests(unittest.TestCase):
    def test_reveals_keep_solid_perimeter_and_clear_glass(self):
        for yaw in (0, 90, 180, 270):
            survey = old_terrace(170000., -28002., 145., yaw)
            room = discover(survey)[0][0]
            windows = measured(room, survey, permit)
            self.assertEqual(len(windows), 2)
            by_id = {b.key: b for b in survey}
            for window in windows:
                slab = by_id[window.wall]
                glass = by_id[window.pane]
                self.assertTrue(slab.cube)
                self.assertEqual(len(window.pieces), 4)
                for i, p in enumerate(window.pieces):
                    self.assertFalse(any(p.overlaps(b) for b in window.pieces[:i]))
                    self.assertTrue(slab.contains_xy(p, -.01))
                    self.assertTrue(p.bottom >= slab.bottom and p.top <= slab.top)
                    side, _ = project(p.center, glass.center, yaw)
                    self.assertTrue((abs(side)-p.size(yaw)[0]/2 >= 164.49) or
                                    p.top <= glass.bottom+.51 or p.bottom >= glass.top-.51)

    def test_existing_window_is_not_recut(self):
        survey = old_terrace()
        room = discover(survey)[0][0]
        self.assertEqual(measured(room, survey, lambda wall, pane: "left" in pane.key), [])
        for change in (dict(mesh="/Game/Glass"), dict(tags=()), dict(extent=(165, 2, 66.5))):
            bodies = [replace(b, **change) if b.key == "shop.pane_right" else b for b in survey]
            self.assertEqual(measured(room, bodies, permit), [])

    def test_canopy_does_not_float_in_an_unverified_ceiling(self):
        panel = Body("c", "Flat ceiling", (10., 25., 335.), (170., 155., 5.), mesh=CUBE)
        db = SurfaceDB(lambda b: [], [], None)
        site = (15., 30., 0.)
        self.assertEqual(ceiling([panel], site, db), (330., "c"))
        for b in (replace(panel, upright=False), replace(panel, yaw=7.),
                  replace(panel, kind="ignore"), replace(panel, label="A hanging sign"),
                  replace(panel, extent=(5., 5., 5.)), replace(panel, mesh="/Game/Untested")):
            self.assertIsNone(ceiling([b], site, db))
        custom = replace(panel, mesh="/Game/Fixture")
        downward = [replace(t, pts=tuple(reversed(t.pts)), up=False)
                    for t in deck(10, 25, 330, 340, 310)]
        self.assertEqual(ceiling([custom], site, SurfaceDB(lambda b: downward, [], None)), (330., "c"))
        self.assertIsNone(ceiling([custom], site, SurfaceDB(lambda b: downward[1:], [], None)))

    def test_shopper_and_lighting_bounds(self):
        self.assertEqual(category("SpotLight", "", "Post"), "light")
        self.assertEqual(category("StaticMeshActor", "", "Shutter"), "protected")
        self.assertEqual(category("StaticMeshActor", "EBM_INTERACT", "fixture"), "protected")
        self.assertEqual(category("StaticMeshActor", "", "table"), "solid")
        self.assertEqual(category("SkyAtmosphere", "", "sky"), "ignore")

    def test_four_corners_and_centre(self):
        survey = Survey(None, None, [])
        floor = Body("floor", "Trading floor", (10., 25., 45.), (150., 100., 5.), mesh=CUBE)
        area = Body("stock", "Shelf", (10., 24., 100.), (65., 20., 50.))
        points = list(floor_points(area))
        self.assertEqual(len(set(points)), 5)
        survey.trace = Mock(return_value=(50., "floor"))
        self.assertTrue(survey.floor(floor, area))
        self.assertEqual(survey.trace.call_count, 5)
        for hit in (None, (50., "ground"), (51.5, "floor")):
            survey.cache.clear()
            survey.trace = Mock(side_effect=[(50., "floor")]*4+[hit])
            self.assertFalse(survey.floor(floor, area))

    def test_real_world_section_transform(self):
        def vec(x, y, z):
            return NS(x=x, y=y, z=z)
        actor, u = Mock(), Mock()
        comp = actor.get_component_by_class.return_value
        comp.get_world_location.return_value = vec(15, 22, 45)
        comp.get_world_scale.return_value = vec(2., 1., .5)
        mesh = comp.get_editor_property.return_value
        mesh.get_num_sections.return_value = 1
        mesh.get_num_triangles.return_value = 1
        mesh.get_path_name.return_value = "/Game/Fixture"
        section = u.ProceduralMeshLibrary.get_section_from_static_mesh
        section.return_value = ([vec(0, 0, 10), vec(0, 14, 10), vec(17, 0, 10)],
                                [0, 1, 2], [], [], [])
        ob = Body("desk", "Shelf", (0., 0., 10.), (20., 20., 10.), mesh="/Game/Fixture", yaw=90.)
        tri = world_triangles(u, actor, ob)[0]
        self.assertTrue(tri.up)
        self.assertAlmostEqual(tri.lo[0], 1.)
        self.assertAlmostEqual(tri.hi[1], 56.)
        self.assertAlmostEqual(tri.lo[2], 50.)
        mesh.get_num_triangles.return_value = 4
        with self.assertRaises(ValueError):
            world_triangles(u, actor, ob)


class TransferTests(unittest.TestCase):
    def test_glb_receipts_and_modified_exports(self):
        stock, _ = read_groups(ORIGINAL+FRESH)
        with tempfile.TemporaryDirectory() as root:
            dest = Path(root, "Ready")
            receipt = prepare(dest, stock, stock)
            self.assertEqual(set(receipt), {n for n, ob in stock.items() if ob.family in FRESH})
            self.assertEqual(len(receipt), 33)
            self.assertEqual(sum(entry["triangles"] for entry in receipt.values()), 217152)
            with self.assertRaises(ValueError):
                prepare(dest, stock, stock)
            file = dest/"ShopPendant.glb"
            content = file.read_bytes()
            offset = struct.unpack_from("<I", content, 12)[0] + 28
            for i in (0, offset+4, -130):
                altered = bytearray(content)
                altered[i] ^= 1
                file.write_bytes(altered)
                with self.assertRaises(ValueError):
                    validate_glb(file, stock["ShopPendant"])


if __name__ == "__main__":
    unittest.main()
