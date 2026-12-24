"""Mocked Editor checks for the V2-026A graph and write boundaries."""
import hashlib
import importlib.util
import json
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace as Obj
import unittest
from unittest.mock import Mock, patch

ROOT = Path(__file__).resolve().parents[1]
SCRIPT = ROOT / "Design/Environment/create_diffusers.py"
SPEC = importlib.util.spec_from_file_location("diffusers", SCRIPT)
D = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(D)


class Material:
    def __init__(self, path):
        self.path = path
        self.params = {}

    def get_path_name(self):
        return self.path


class Instance(Material):
    pass


class Diffusers(unittest.TestCase):
    def setUp(self):
        directory = tempfile.TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.project = Path(directory.name)
        self.content = self.project / "Content"
        self.output = self.content / D.PACKAGE.removeprefix("/Game/")
        self.receipt = self.project / "Saved" / D.RECEIPT
        self.nodes = []
        self.channels = {}
        self.assets = Mock()
        self.tools = Mock()
        self.api = Mock()
        self.loading = Mock()
        self.ue = ue = Mock()
        ue.SystemLibrary.get_engine_version.return_value = "5.9.0-123456"
        ue.load_class.return_value = object()
        ue.get_editor_subsystem.side_effect = [self.assets, Obj(get_game_world=lambda: None)]
        ue.AssetRegistryHelpers.get_asset_registry.return_value.is_loading_assets.return_value = False
        ue.EditorLoadingAndSavingUtils = self.loading
        self.loading.get_dirty_content_packages.return_value = []
        self.loading.get_dirty_map_packages.return_value = []
        ue.Paths.convert_relative_path_to_full.side_effect = str
        ue.Paths.project_content_dir.return_value = self.content
        ue.Paths.project_saved_dir.return_value = self.project / "Saved"
        ue.AssetToolsHelpers.get_asset_tools.return_value = self.tools
        ue.MaterialEditingLibrary = self.api
        ue.Material = Material
        ue.MaterialInstanceConstant = Instance
        ue.Name = str
        ue.LinearColor = lambda r, g, b, a: Obj(r=r, g=g, b=b, a=a)
        self.tools.create_asset.side_effect = self.make
        self.assets.does_asset_exist.return_value = False
        self.assets.save_loaded_asset.side_effect = self.save

        def node(parent, kind, x, y):
            result = Obj(kind=kind, wires={})
            result.set_editor_property = lambda k, v: setattr(result, k, v)
            self.nodes.append(result)
            return result

        def wire(source, _, target, name):
            self.assertNotIn(name, target.wires)
            target.wires[name] = source
            return True

        def output(source, _, channel):
            self.channels[channel] = source
            return True

        def put(child, name, value):
            child.params[name] = value
            return True

        def get(child, name):
            if name in child.params:
                return child.params[name]
            return next(n.default_value for n in self.nodes if getattr(n, "parameter_name", None) == name)

        self.api.create_material_expression.side_effect = node
        self.api.connect_material_expressions.side_effect = wire
        self.api.connect_material_property.side_effect = output
        self.api.get_scalar_parameter_names.side_effect = lambda _: [
            n.parameter_name for n in self.nodes if n.kind is ue.MaterialExpressionScalarParameter]
        self.api.get_vector_parameter_names.side_effect = lambda _: [
            n.parameter_name for n in self.nodes if n.kind is ue.MaterialExpressionVectorParameter]
        self.api.set_material_instance_scalar_parameter_value.side_effect = put
        self.api.set_material_instance_vector_parameter_value.side_effect = put
        self.api.get_material_instance_scalar_parameter_value.side_effect = get
        self.api.get_material_instance_vector_parameter_value.side_effect = get

    def make(self, name, directory, cls, factory, *, overwrite_existing):
        self.assertFalse(overwrite_existing)
        self.assertEqual(directory, D.PACKAGE)
        return cls(f"{directory}/{name}.{name}")

    def save(self, asset, *, only_if_is_dirty):
        self.assertFalse(only_if_is_dirty)
        self.output.mkdir(parents=True, exist_ok=True)
        (self.output / (asset.path.rsplit(".", 1)[1] + ".uasset")).write_bytes(asset.path.encode())
        return True

    def refused(self, reason):
        with self.assertRaisesRegex(RuntimeError, reason):
            D.create(self.ue)
        self.tools.create_asset.assert_not_called()
        self.assets.save_loaded_asset.assert_not_called()

    def test_engine_version_guard(self):
        self.ue.SystemLibrary.get_engine_version.return_value = "5.8.2"
        self.refused("5.9")

    def test_game_world_guard(self):
        self.ue.get_editor_subsystem.side_effect = [self.assets, Obj(get_game_world=lambda: object())]
        self.refused("outside Play")

    def test_v2_guard(self):
        self.ue.load_class.return_value = None
        self.refused("V2 copy")

    def test_registry_guard(self):
        self.ue.AssetRegistryHelpers.get_asset_registry.return_value.is_loading_assets.return_value = True
        self.refused("scanning")

    def test_dirty_guard(self):
        self.loading.get_dirty_map_packages.return_value = [object()]
        self.refused("pending edits")

    def test_conflicting_last_package_is_checked_before_create(self):
        self.assets.does_asset_exist.side_effect = [False, False, False, True]
        self.refused("Existing asset")

    def test_orphaned_sidecar_guard(self):
        self.output.mkdir(parents=True)
        (self.output / (D.MASTER + ".uexp")).write_bytes(b"keep")
        self.refused("Existing asset")

    def test_receipt_is_never_replaced(self):
        self.receipt.parent.mkdir(parents=True)
        self.receipt.write_bytes(b"original")
        self.refused("Existing receipt")
        self.assertEqual(self.receipt.read_bytes(), b"original")

    def test_graph_failure_never_saves(self):
        self.api.connect_material_expressions.side_effect = lambda *_: False
        with self.assertRaisesRegex(RuntimeError, "wire"):
            D.create(self.ue)
        self.assets.save_loaded_asset.assert_not_called()
        self.assertFalse(self.receipt.exists())

    def test_missing_night_parameter_never_saves(self):
        self.api.get_scalar_parameter_names.side_effect = lambda _: [D.OUTPUT]
        with self.assertRaisesRegex(RuntimeError, "parameter readback"):
            D.create(self.ue)
        self.assets.save_loaded_asset.assert_not_called()

    def test_tint_readback_mismatch_never_saves(self):
        self.api.get_material_instance_vector_parameter_value.side_effect = lambda *_: Obj(r=0, g=0, b=0)
        with self.assertRaisesRegex(RuntimeError, "Incorrect material"):
            D.create(self.ue)
        self.assets.save_loaded_asset.assert_not_called()

    def test_failed_save_leaves_no_receipt(self):
        self.assets.save_loaded_asset.side_effect = lambda *a, **k: False
        with self.assertRaisesRegex(RuntimeError, "Save failed"):
            D.create(self.ue)
        self.assertFalse(self.receipt.exists())

    def test_lamp_graph_and_receipt(self):
        result = D.create(self.ue)
        self.assertEqual(len(self.channels), 3)
        emission = self.channels[self.ue.MaterialProperty.MP_EMISSIVE_COLOR]
        level = emission.wires["A"].wires["A"]
        self.assertEqual(level.wires["A"].parameter_name, "EBM_Night")
        self.assertEqual(level.wires["A"].default_value, 0.0)
        self.assertEqual(level.wires["B"].parameter_name, D.OUTPUT)
        self.assertEqual(emission.wires["A"].wires["B"].parameter_name, D.TINT)
        self.assertIs(emission.wires["B"].kind, self.ue.MaterialExpressionOneMinus)
        self.assertEqual(self.tools.create_asset.call_count, 4)
        self.assertEqual(self.assets.save_loaded_asset.call_count, 4)
        self.assertEqual(self.api.set_material_instance_parent.call_count, 3)
        self.assertEqual(json.loads(self.receipt.read_text(encoding="utf-8")), result)
        self.assertEqual(result["engine"], "5.9.0")
        manifest = json.loads(SCRIPT.with_name("manifest.json").read_text(encoding="utf-8"))
        contract = manifest["optional_materials"]
        self.assertEqual(contract["packages"], result["packages"])
        self.assertEqual(contract["receipt"], "Saved/" + D.RECEIPT)
        self.assertEqual(contract["generator"], SCRIPT.relative_to(ROOT).as_posix())
        source = SCRIPT.read_text(encoding="utf-8").encode()
        self.assertEqual(hashlib.sha256(source).hexdigest(), contract["generator_sha256_lf"])
        self.assertEqual(hashlib.sha256(SCRIPT.read_bytes()).hexdigest(), result["generator_sha256"])
        self.assertEqual(len(result["content_files"]), 4)
        self.assertNotIn(str(self.project), json.dumps(result))
        for entry in result["content_files"]:
            data = (self.content / entry["relative_path"]).read_bytes()
            self.assertEqual(entry["bytes"], len(data))
            self.assertEqual(entry["sha256"], hashlib.sha256(data).hexdigest())


class ExistingRig(unittest.TestCase):
    def test_current_generator_contract(self):
        # Exercise only the existing generator's light dispatch. No world is opened.
        scripts = ROOT / "Content/Python"
        source = scripts / "generate_woodland_013d.py"
        spec = importlib.util.spec_from_file_location("existing_visuals", source)
        module = importlib.util.module_from_spec(spec)
        ue = Mock()
        ue.Name = str
        sky, sun, ambient = Mock(), Mock(), Mock()
        actors = Mock()
        actors.spawn_actor_from_class.side_effect = [sky, sun, ambient]
        with patch.dict(sys.modules, {"unreal": ue}), patch.object(sys, "path", [str(scripts), *sys.path]):
            spec.loader.exec_module(module)
            module.lighting(actors)
        self.assertEqual(actors.spawn_actor_from_class.call_count, 3)
        for actor, tag in [(sky, "Sky"), (sun, "Sun"), (ambient, "SkyFill")]:
            actor.set_editor_property.assert_called_once_with("tags", [f"EBM_VISUAL=light.{tag}"])
        directional = sun.get_component_by_class.return_value
        fill = ambient.get_component_by_class.return_value
        for component in [directional, fill]:
            component.set_mobility.assert_called_once_with(ue.ComponentMobility.MOVABLE)
        directional.set_editor_property.assert_any_call("atmosphere_sun_light", True)
        directional.set_intensity.assert_called_once_with(18000)
        fill.set_intensity.assert_called_once_with(0.85)
        self.assertEqual(module.LIGHTING["sun_pitch"], -34)


if __name__ == "__main__":
    unittest.main()
