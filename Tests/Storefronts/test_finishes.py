"""Offline checks for projected shop materials. These do not compile shaders."""
from dataclasses import replace
import json
import math
from pathlib import Path
import sys
import tempfile
from types import SimpleNamespace as NS
import unittest
from unittest.mock import Mock, patch

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "Tools" / "Storefronts"))
from finishes import BRICK, FLOOR, ORIGINAL, PINS, coordinates, selected, validate
from fit import along, discover
from geometry import read_groups
from native_assets import FRESH, ORIGINAL as BASE
from rehearsal import mock_survey, old_terrace
from scene_plan import compile_scene
from ue_finishes import build_graph
import ue_stage as stage


class Node:
    def __init__(self, kind):
        self.kind = kind
        self.properties = {}
        self.inputs = {}

    def get_editor_property(self, name):
        return self.properties[name]

    def set_editor_property(self, name, value):
        self.properties[name] = value


class Material:
    """Minimal node recorder for finding wiring, channel and scale errors."""
    MaterialProperty = NS(MP_BASE_COLOR="RGB", MP_NORMAL="Normal", MP_ROUGHNESS="Roughness",
                          MP_METALLIC="Metallic", MP_AMBIENT_OCCLUSION="AO")
    MaterialSamplerType = NS(SAMPLERTYPE_NORMAL="normal", SAMPLERTYPE_COLOR="base",
                             SAMPLERTYPE_MASKS="arm")
    LinearColor = staticmethod(lambda *rgba: rgba)

    def __init__(self):
        self.MaterialEditingLibrary = self
        self.mat = Node("Material")
        self.compiled = False

    def __getattr__(self, name):
        if not name.startswith("MaterialExpression"):
            raise AttributeError(name)
        return name[len("MaterialExpression"):]

    def create_material_expression(self, mat, kind, x, y):
        return Node(kind)

    def connect_material_expressions(self, src, channel, dst, pin):
        if pin in dst.inputs:
            raise ValueError(pin)
        dst.inputs[pin] = (src, channel)
        return True

    def connect_material_property(self, src, channel, slot):
        return self.connect_material_expressions(src, channel, self.mat, slot)

    def recompile_material(self, mat):
        self.compiled = True

    def evaluate(self, node, position, face, sample):
        def value(key=""):
            return self.evaluate(node.inputs[key][0], position, face, sample)

        def vec(v):
            return v if isinstance(v, tuple) else (v,)*3

        k = node.kind
        spec = node.properties
        if k == "WorldPosition":
            return position
        if k == "VertexNormalWS":
            return face
        if k == "VertexInterpolator":
            return value()
        if k == "Abs":
            return tuple(abs(z) for z in value())
        if k == "Constant":
            return spec["r"]
        if k == "Constant3Vector":
            return spec["constant"][:3]
        if k == "ComponentMask":
            return value()["rgb".index(next(c for c in "rgba" if spec[c]))]
        if k == "DotProduct":
            return sum(a*b for a, b in zip(value("A"), value("B")))
        if k == "LinearInterpolate":
            f = value("Alpha")
            return tuple((1-f)*a+f*b for a, b in zip(value("A"), value("B")))
        if k == "AppendVector":
            return value("A"), value("B")
        if k == "Multiply":
            return tuple(a*b for a, b in zip(vec(value("A")), vec(value("B"))))
        if k == "Add":
            return tuple(a+b for a, b in zip(value("A"), value("B")))
        if k == "TextureSample":
            return sample
        if k == "Normalize":
            v = value()
            return tuple(a/math.hypot(*v) for a in v)
        raise ValueError(k)


class FinishTests(unittest.TestCase):
    def test_receipts_and_untrusted_path(self):
        files = validate()
        self.assertEqual(set(files), {BRICK, FLOOR})
        from PIL import Image
        for maps in files.values():
            for path in maps.values():
                with Image.open(path) as im:
                    self.assertEqual(im.size, (2048, 2048))
                    self.assertEqual(im.mode, "RGB")
                    im.verify()
        with tempfile.TemporaryDirectory() as temp:
            bad = Path(temp)/"pins.json"
            for key, value in (("name", "../door.jpg"), ("size", 2), ("sha256", "a"*64)):
                data = json.loads(PINS.read_bytes())
                data[BRICK]["files"]["arm"][key] = value
                bad.write_text(json.dumps(data))
                with self.assertRaises(ValueError):
                    validate(bad)

    def test_faces_uvs_and_handedness(self):
        for pitch in (250., 300.):
            engine = Material()
            build_graph(engine, engine.mat, dict(nor_gl=1, arm=2, Diffuse=3), pitch)
            graph = engine.mat.inputs
            self.assertTrue(engine.compiled)
            self.assertFalse(engine.mat.properties["tangent_space_normal"])
            self.assertEqual([(graph[k][0].properties["texture"], graph[k][1])
                              for k in ("RGB", "AO", "Roughness", "Metallic")],
                             [(3, ""), (2, "R"), (2, "G"), (2, "B")])
            coords = graph["RGB"][0].inputs[""][0]
            for axis in range(3):
                for sign in (-1, 1):
                    face = tuple(sign*int(i == axis) for i in range(3))
                    point = (17523.25, -2401.75, 182.13)
                    actual = engine.evaluate(coords, point, face, None)
                    self.assertLess(math.dist(actual, coordinates(point, face, pitch)), 1e-9)
                    for sample in ((0., 0., 1.), (.6, 0., .8), (0., -.6, .8)):
                        u = 1 if axis == 0 else 0
                        v = 1 if axis == 2 else 2
                        expected = list(face)
                        expected[axis] *= sample[2]
                        expected[u] = sample[0]
                        expected[v] = sample[1] if v == 1 else -sample[1]
                        normal = engine.evaluate(graph["Normal"][0], point, face, sample)
                        self.assertLess(math.dist(normal, expected), 1e-8)

    def test_guarded_cubes_and_all_or_nothing_brick(self):
        for angle in (0, 90, 180, 270):
            bodies = old_terrace(47621., -27055., 17., angle)
            room = discover(bodies)[0][0]
            accept = lambda b, m: m == (ORIGINAL[FLOOR] if b.key == "shop.floor" else ORIGINAL[BRICK])
            self.assertEqual(len(selected(room, bodies, accept)), 7)
            self.assertEqual(selected(room, bodies, lambda b, m: b.key != "shop.rear"),
                             {"shop.floor": FLOOR})
            moved = [replace(b, center=along(b.center, angle, right=1.)) if b.key == "shop.left" else b
                     for b in bodies]
            self.assertEqual(selected(room, moved, accept), {"shop.floor": FLOOR})
            self.assertEqual(selected(room, bodies, lambda *_: False), {})

    def test_surface_slots_are_duplicate_only_and_hidden_walls_are_preserved(self):
        stock, _ = read_groups(BASE+FRESH)
        survey = mock_survey(stock)
        self.assertFalse(compile_scene(survey, stock).finishes)
        plan = compile_scene(survey, stock, allow_windows=True, finishes=True)
        self.assertEqual(len(plan.finishes), 7)
        survey.by_id = {b.key: b for b in survey.bodies}
        script = stage.Stage.__new__(stage.Stage)
        script.u, script.lib = Mock(), Mock()
        script.active, script.target = "Original", "Copy"
        script.treatments, script.added = [], {}

        def actor(key, name):
            obj = Mock()
            obj.get_name.return_value = key
            obj.get_component_by_class.return_value.get_material.return_value.get_name.return_value = name
            return obj

        survey.actors = {k: actor(k, ORIGINAL[v]) for k, v in plan.finishes.items()}
        for window in plan.panes:
            for p in window.pieces:
                script.added["Shop_"+p.key] = actor("Shop_"+p.key, ORIGINAL[BRICK])
        with patch.object(stage, "install", return_value={BRICK: Mock(), FLOOR: Mock()}) as install:
            with self.assertRaises(ValueError):
                script.surface_work(survey, plan)
            install.assert_not_called()
            script.active = script.target
            script.surface_work(survey, plan)
            self.assertEqual(len(script.treatments), 13)
            for window in plan.panes:
                survey.actors[window.wall].get_component_by_class.assert_not_called()


if __name__ == "__main__":
    unittest.main()
