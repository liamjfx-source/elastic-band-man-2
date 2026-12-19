"""Regression checks for the source layout and rejection of unsafe geometry."""
import copy
from pathlib import Path
import unittest
from validate_layout import LayoutError, read, unique_json, validate
import json


class WoodlandTests(unittest.TestCase):
    def setUp(self):
        self.layout = copy.deepcopy(read(Path(__file__).with_name("starter_layout.json")))

    def edge(self, a, b):
        return next(e for e in self.layout["edges"]
                    if {e["from"], e["to"]} == {a, b})

    def resource(self, name):
        return next(r for r in self.layout["resources"] if r["id"] == name)

    def test_layout(self):
        result = validate(self.layout)
        self.assertEqual((result["nodes"], result["edges"], result["resources"], result["stations"]),
                         (17, 17, 6, 5))
        self.assertLess(result["tutorial_walk_m"], 185)
        self.assertEqual(result["safe_starter_scrap"], 3)
        self.assertEqual(result["hospital_atlas_id"], "F111")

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
        self.edge("shop_front", "clinic_front")["risk"] = "optional_combat"
        with self.assertRaisesRegex(LayoutError, "unreachable station clinic"):
            validate(self.layout)

    def test_only_two_scrap_fails(self):
        self.layout["resources"].remove(self.resource("scrap_c"))
        with self.assertRaisesRegex(LayoutError, "three safe scrap"):
            validate(self.layout)

    def test_duplicate_scrap_id_fails(self):
        self.resource("scrap_b")["id"] = "scrap_a"
        with self.assertRaisesRegex(LayoutError, "invalid resource scrap_a"):
            validate(self.layout)

    def test_stacked_scrap_fails(self):
        self.resource("scrap_b")["ground_cm"] = self.resource("scrap_a")["ground_cm"][:]
        with self.assertRaisesRegex(LayoutError, "markers too close"):
            validate(self.layout)

    def test_scrap_behind_encounter_fails(self):
        item = self.resource("scrap_a")
        item["node"] = "encounter_clearing"
        item["ground_cm"] = [14000, 4800, 0]
        with self.assertRaisesRegex(LayoutError, "invalid resource scrap_a"):
            validate(self.layout)

    def test_scrap_stays_on_approachable_ground(self):
        self.resource("scrap_a")["ground_cm"][2] = 100
        with self.assertRaisesRegex(LayoutError, "blocked resource approach"):
            validate(self.layout)

    def test_fake_stacked_quantity_fails(self):
        self.resource("scrap_a")["quantity"] = 3
        with self.assertRaisesRegex(LayoutError, "single-pickup quantity"):
            validate(self.layout)

    def test_safe_mill_bypass_around_scrap_pullout_fails(self):
        self.layout["edges"].append({"from": "east_bank", "to": "mill_yard",
                                     "width_cm": 320, "kind": "trail", "risk": "safe"})
        with self.assertRaisesRegex(LayoutError, "bypasses the safe mill route"):
            validate(self.layout)

    def test_hospital_id_stays_linked_to_city_atlas(self):
        self.layout["stations"]["clinic"]["atlas_building_id"] = "F000"
        with self.assertRaisesRegex(LayoutError, "wrong hospital"):
            validate(self.layout)

    def test_no_town_shortcut_before_gateway(self):
        self.layout["edges"].append({"from": "civic_junction", "to": "shop_front",
                                     "width_cm": 320, "kind": "trail", "risk": "safe"})
        with self.assertRaisesRegex(LayoutError, "before the town gateway"):
            validate(self.layout)

    def test_first_street_has_continuous_pavement(self):
        self.edge("shop_front", "clinic_front")["kind"] = "trail"
        with self.assertRaisesRegex(LayoutError, "continuous safe pavement"):
            validate(self.layout)

    def test_hospital_spawn_inside_footprint_fails(self):
        self.layout["stations"]["clinic"]["recovery_spawn_cm"] = [19200, -750, 0]
        with self.assertRaisesRegex(LayoutError, "invalid hospital recovery approach"):
            validate(self.layout)

    def test_unusable_station_frontage_fails(self):
        self.layout["stations"]["shop"]["front_yaw_deg"] = 90
        with self.assertRaisesRegex(LayoutError, "faces away"):
            validate(self.layout)

    def test_recovery_footprint_must_stay_inside_town(self):
        self.layout["town_street"]["bounds_xy_cm"][1] = -3800
        with self.assertRaisesRegex(LayoutError, "town footprint outside"):
            validate(self.layout)

    def test_nested_recipe_mismatch_rejected(self):
        self.layout["first_craft"]["axe_requires"]["scrap"] = 2
        with self.assertRaisesRegex(LayoutError, "craft contract mismatch"):
            validate(self.layout)

    def test_safety_budget_cannot_be_nulled(self):
        self.layout["limits"]["minimum_marker_clearance_cm"] = 1
        with self.assertRaisesRegex(LayoutError, "safety minimum weakened"):
            validate(self.layout)

    def test_tutorial_order(self):
        order = self.layout["tutorial_route"]
        order[3], order[4] = order[4], order[3]
        with self.assertRaisesRegex(LayoutError, "tutorial route"):
            validate(self.layout)


if __name__ == "__main__":
    unittest.main()
