"""Regression checks for the source layout and rejection of unsafe geometry."""
import copy
from pathlib import Path
import unittest
from validate_layout import LayoutError, read, unique_json, validate
import json


class WoodlandTests(unittest.TestCase):
    def setUp(self):
        self.layout = copy.deepcopy(read(Path(__file__).with_name("starter_layout.json")))

    def test_layout(self):
        result = validate(self.layout)
        self.assertEqual((result["nodes"], result["resources"], result["stations"]), (14, 3, 4))
        self.assertLess(result["tutorial_walk_m"], 140)

    def test_duplicate_json_key(self):
        with self.assertRaisesRegex(LayoutError, "duplicate JSON key"):
            json.loads('{"same":1,"same":2}', object_pairs_hook=unique_json)

    def test_duplicate_edge(self):
        self.layout["edges"].append(self.layout["edges"][0])
        with self.assertRaisesRegex(LayoutError, "duplicate edge"):
            validate(self.layout)

    def test_wrong_units(self):
        self.layout["coordinate_system"]["units"] = "m"
        with self.assertRaisesRegex(LayoutError, "unsupported"):
            validate(self.layout)

    def test_narrow_path(self):
        self.layout["edges"][0]["width_cm"] = 220
        with self.assertRaisesRegex(LayoutError, "narrow"):
            validate(self.layout)

    def test_climb_not_required(self):
        self.layout["nodes"]["bridge_west"][2] = 180
        with self.assertRaisesRegex(LayoutError, "grade too steep"):
            validate(self.layout)

    def test_bridge_clearance(self):
        self.layout["river"]["minimum_clearance_cm"] = 300
        with self.assertRaisesRegex(LayoutError, "clearance"):
            validate(self.layout)

    def test_bridge_bearing(self):
        self.layout["river"]["end_bearing_cm"] = 135
        with self.assertRaisesRegex(LayoutError, "bearing"):
            validate(self.layout)

    def test_no_hidden_ford(self):
        self.layout["edges"].append({"from":"west_bank","to":"east_bank","kind":"trail","risk":"safe","width_cm":320})
        with self.assertRaisesRegex(LayoutError, "intersects river"):
            validate(self.layout)

    def test_no_missing_ramp(self):
        self.layout["edges"].pop(3)
        with self.assertRaisesRegex(LayoutError, "missing approach"):
            validate(self.layout)

    def test_station_collision(self):
        self.layout["stations"]["workbench"]["footprint_xy_cm"] = [11300,1390,11600,1690]
        with self.assertRaisesRegex(LayoutError, "blocks trail"):
            validate(self.layout)

    def test_resource_not_in_path(self):
        self.layout["resources"][0]["ground_cm"] = [1620, 0, 0]
        with self.assertRaisesRegex(LayoutError, "invalid resource"):
            validate(self.layout)

    def test_encounter_does_not_spill_into_safe_route(self):
        self.layout["encounter"]["separation_radius_cm"] = 3950
        self.layout["bounds_xy_cm"][3] = 9000
        self.layout["river"]["bounds_xy_cm"][3] = 9000
        with self.assertRaisesRegex(LayoutError, "overlaps a safe route"):
            validate(self.layout)

    def test_clinic_not_gated_behind_combat(self):
        self.layout["edges"][10]["risk"] = "optional_combat"
        with self.assertRaisesRegex(LayoutError, "unreachable station clinic"):
            validate(self.layout)

    def test_tutorial_order(self):
        order = self.layout["tutorial_route"]
        order[3], order[4] = order[4], order[3]
        with self.assertRaisesRegex(LayoutError, "tutorial route"):
            validate(self.layout)


if __name__ == "__main__":
    unittest.main()
