"""Fault-injection tests for UE editor calls. The adapter is not Unreal execution."""
from copy import deepcopy
import json
from pathlib import Path
import sys
from tempfile import TemporaryDirectory
from types import SimpleNamespace as NS
import unittest

if __package__:
    from .test_ebm_motion import Transform, mannequin
else:
    from test_ebm_motion import Transform, mannequin
from ebm_motion import generate as gen

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT))
from Design.Character.Motion import check_receipts


def vector(x, y, z):
    return NS(x=x, y=y, z=z)


def quat(x, y, z, w):
    return NS(x=x, y=y, z=z, w=w)


def unreal_transform(t):
    return NS(translation=vector(*t.p), rotation=quat(*t.q), scale3d=vector(t.s, t.s, t.s))


class Package:
    def __init__(self, path=None, **props):
        self.path = path
        self.properties = props
        self.metadata = {}

    def get_path_name(self):
        return self.path + "." + self.path.rsplit("/", 1)[-1]

    def get_editor_property(self, key):
        return self.properties[key]

    def set_editor_property(self, key, value):
        self.properties[key] = value


class Skeleton(Package):
    pass


class Mesh(Package):
    pass


class Sequence(Package):
    pass


class Controller:
    def __init__(self, engine):
        self.engine = engine
        self.open = False
        self.tracks = {}

    def open_bracket(self, title, transact):
        assert not transact and title and not self.open
        self.open = True

    def close_bracket(self, transact):
        assert self.open and not transact
        self.open = False

    def remove_all_bone_tracks(self, transact):
        assert self.open and not transact and not self.tracks

    def set_frame_rate(self, rate, transact):
        assert self.open and not transact
        self.rate = rate

    def set_number_of_frames(self, frames, transact):
        assert self.open and not transact
        self.frames = frames

    def add_bone_curve(self, name, transact):
        assert self.open and not transact and name not in self.tracks
        self.tracks[name] = []
        return True

    def set_bone_track_keys(self, name, p, q, s, transact):
        assert self.open and not transact and len(p) == len(q) == len(s) == self.frames+1
        if name == self.engine.bad_track:
            return False
        self.tracks[name] = [gen.transform(NS(translation=a, rotation=b, scale3d=c))
                             for a, b, c in zip(p, q, s)]
        return True

    def get_frame_rate(self):
        return self.rate

    def get_number_of_frames(self):
        return self.frames

    def get_number_of_keys(self):
        return self.frames+1

    def get_play_length(self):
        return self.frames * self.rate.denominator / self.rate.numerator

    def get_bone_track_names(self):
        return list(self.tracks)


class Editor:
    SkeletalMesh = Mesh
    Skeleton = Skeleton
    AnimSequence = Sequence
    AnimSequenceFactory = Package
    AnimPoseSpaces = NS(LOCAL="local", WORLD="world")
    AnimDataEvalType = NS(RAW="raw", COMPRESSED="compressed")
    AnimPoseEvaluationOptions = NS
    FrameRate = staticmethod(lambda n, d: NS(numerator=n, denominator=d))
    FrameNumber = staticmethod(int)
    Vector = staticmethod(vector)
    Quat = staticmethod(quat)

    def __init__(self, directory):
        self.content = Path(directory).resolve()
        self.rig = mannequin()
        self.mesh = Mesh(gen.INPUTS["Character"])
        self.mesh.get_bone_parent = self.rig.parents.get
        self.skeleton = Skeleton(gen.HERO + "/EBM_Character_Skeleton")
        self.mesh.properties["skeleton"] = self.skeleton
        self.assets = {self.mesh.path: self.mesh, self.skeleton.path: self.skeleton}
        for path in (gen.INPUTS["Walk"], gen.INPUTS["Run"]):
            self.assets[path] = Sequence(path, skeleton=self.skeleton)
        for path in self.assets:
            self.disk(path)
        self.protected = set(self.assets)
        self.created = []
        self.saved = []
        self.dirty = []
        self.bad_track = None
        self.bad_eval = None
        self.bad_save = None
        self.version = "5.9.0-test"
        self.SystemLibrary = NS(get_engine_version=lambda: self.version)
        self.Paths = NS(project_content_dir=lambda: self.content,
                        convert_relative_path_to_full=lambda p: str(p))
        self.EditorAssetLibrary = NS(does_asset_exist=self.assets.__contains__, load_asset=self.assets.get,
                                     save_loaded_asset=self.save,
                                     set_metadata_tag=lambda a, k, v: a.metadata.update({k: v}),
                                     get_metadata_tag=lambda a, k: a.metadata.get(k))
        self.EditorLoadingAndSavingUtils = NS(get_dirty_content_packages=lambda: self.dirty)
        self.AssetToolsHelpers = NS(get_asset_tools=lambda: self)
        self.AnimPoseExtensions = NS(get_reference_pose=lambda s: self.pose(self.rig.reference),
                                     is_valid=lambda p: bool(p), get_bone_names=lambda p: list(p.local),
                                     get_bone_pose=lambda p, n, space: unreal_transform(getattr(p, space)[n]),
                                     get_anim_pose_at_frame=self.evaluate)

    def disk(self, package):
        path = gen.package_base(self.content, package).with_suffix(".uasset")
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(package.encode())
        return path

    def create_asset(self, name, folder, cls, factory, *, overwrite_existing):
        path = folder + "/" + name
        assert not overwrite_existing and path not in self.assets and path in gen.OUTPUTS.values()
        assert factory.properties == {"target_skeleton": self.skeleton, "preview_skeletal_mesh": self.mesh}
        controller = Controller(self)
        self.assets[path] = cls(path, controller=controller, data_model_interface=controller,
                                skeleton=self.skeleton)
        self.created.append(path)
        return self.assets[path]

    def save(self, asset, only_if_is_dirty):
        assert not only_if_is_dirty and asset.path in self.created
        assert len(self.created) == len(gen.OUTPUTS) and asset.path not in self.protected
        if asset.path == self.bad_save:
            return False
        self.disk(asset.path)
        self.saved.append(asset.path)
        return True

    def pose(self, frame):
        return NS(local=frame, world=self.rig.world(frame))

    def evaluate(self, asset, index, options):
        assert options.should_retarget and options.optional_skeletal_mesh == self.mesh
        controller = asset.properties["controller"]
        assert not controller.open
        out = {k: v[index] for k, v in controller.tracks.items()}
        if self.bad_eval == options.evaluation_type and index == 18 and asset.path.endswith("Stretch"):
            # Simulate a retargeting preset suppressing the generated translations.
            out["hand_r"] = self.rig.reference["hand_r"]
        return self.pose(out)


class EditorTests(unittest.TestCase):
    def setUp(self):
        directory = TemporaryDirectory()
        self.addCleanup(directory.cleanup)
        self.ue = Editor(directory.name)

    def test_preflight_create_and_reopen(self):
        initial, baked, verified = {}, {}, {}
        gen.execute(self.ue, "preflight", initial)
        self.assertFalse(self.ue.created)
        self.assertFalse(self.ue.saved)
        self.assertEqual(initial["samples"]["Stretch"], 39)
        gen.execute(self.ue, "bake", baked)
        self.assertEqual(set(self.ue.saved), set(gen.OUTPUTS.values()))
        gen.execute(self.ue, "verify", verified)
        self.assertEqual(len(self.ue.saved), 7)
        self.assertEqual(verified["input_packages"], initial["input_packages"])
        self.assertEqual(verified["saved"], baked["saved"])
        self.assertAlmostEqual(verified["evaluated"]["Stretch"]["reach_ratio"], 1.87)
        self.assertEqual(verified["evaluated"]["Stretch"]["mode"], "compressed")
        self.assertEqual(verified["stage"], "complete")
        with self.assertRaisesRegex(RuntimeError, "already exists"):
            gen.execute(self.ue, "bake", {})

    def test_manifest_matches_archive_and_timing(self):
        contract = check_receipts.CONTRACT
        self.assertEqual(contract["archive"], json.loads(
            (ROOT / "Design/release-assets.json").read_text())["animationArchive"])
        self.assertEqual(contract["version"], gen.VERSION)
        self.assertEqual(contract["inputs"], gen.INPUTS)
        self.assertEqual(contract["fps"], gen.FPS)
        self.assertEqual(contract["stretch"]["reach_ratio"], gen.PEAK_REACH)
        self.assertEqual(contract["sequences"], {
            k: {"package": v, "last_frame": gen.FRAMES[k], "loop": k in gen.LOOPS}
            for k, v in gen.OUTPUTS.items()})
        self.assertNotIn(contract["protected_preview"], gen.OUTPUTS.values())

    def test_receipt_validator(self):
        bake = {"started_utc": "20261222T100000000000Z", "status": "passed"}
        verify = {"started_utc": "20261222T100100000000Z", "status": "passed"}
        gen.execute(self.ue, "bake", bake)
        gen.execute(self.ue, "verify", verify)
        check_receipts.compare(bake, verify)
        for field, value in (("status", "incomplete"), ("stage", "package_Land"),
                             ("mode", "bake"), ("started_utc", bake["started_utc"]),
                             ("saved", {}), ("fingerprint", "unverified"), ("source_sha256", {})):
            with self.assertRaises(ValueError):
                check_receipts.compare(bake, {**verify, field: value})
        for key, value in (("samples", 38), ("mode", "raw"), ("reach_ratio", 1.0),
                           ("max_error_in_leg_lengths", float("nan"))):
            changed = deepcopy(verify)
            changed["evaluated"]["Stretch"][key] = value
            with self.assertRaises(ValueError):
                check_receipts.compare(bake, changed)
        changed = deepcopy(verify)
        changed["saved"][gen.OUTPUTS["Hang"]][".uasset"]["sha256"] = "0"*64
        with self.assertRaisesRegex(ValueError, "disagree"):
            check_receipts.compare(bake, changed)

    def test_existing_package_in_last_slot(self):
        path = gen.OUTPUTS["Stretch"]
        self.ue.assets[path] = Sequence(path)
        with self.assertRaisesRegex(RuntimeError, "already exists"):
            gen.execute(self.ue, "bake", {})
        del self.ue.assets[path]
        disk = self.ue.disk(path)
        with self.assertRaisesRegex(RuntimeError, "already exists"):
            gen.execute(self.ue, "bake", {})
        self.assertEqual(disk.read_text(), path)
        self.assertFalse(self.ue.created)

    def test_failed_keys_close_bracket(self):
        self.ue.bad_track = "neck_01"
        with self.assertRaisesRegex(RuntimeError, "Cannot write"):
            gen.execute(self.ue, "bake", {})
        self.assertFalse(self.ue.saved)
        self.assertFalse(self.ue.assets[self.ue.created[0]].properties["controller"].open)

    def test_invalid_engine_asset_or_dirty_skeleton(self):
        with self.assertRaises(ValueError):
            gen.execute(self.ue, "replace", {})
        self.ue.version = "5.8.0"
        with self.assertRaisesRegex(RuntimeError, "UE 5.9"):
            gen.execute(self.ue, "bake", {})
        self.ue.version = "5.9.1"
        self.ue.dirty = [NS(get_name=lambda: self.ue.skeleton.path)]
        with self.assertRaisesRegex(RuntimeError, "dirty"):
            gen.execute(self.ue, "bake", {})
        self.ue.dirty.clear()
        self.ue.assets[gen.INPUTS["Run"]].properties["skeleton"] = Skeleton()
        with self.assertRaisesRegex(RuntimeError, "Skeleton mismatch"):
            gen.execute(self.ue, "bake", {})
        self.assertFalse(self.ue.created)

    def test_reference_refuses_bad_scale_or_wrong_parent(self):
        t = unreal_transform(Transform())
        t.scale3d.z = 1.03
        with self.assertRaisesRegex(ValueError, "scale"):
            gen.transform(t)
        self.ue.mesh.get_bone_parent = lambda n: "root"
        with self.assertRaisesRegex(ValueError, "Unexpected parent"):
            gen.execute(self.ue, "bake", {})
        self.assertFalse(self.ue.created)

    def test_raw_pose_mismatch_saves_nothing(self):
        self.ue.bad_eval = "raw"
        with self.assertRaisesRegex(RuntimeError, "Stretch frame 18"):
            gen.execute(self.ue, "bake", {})
        self.assertFalse(self.ue.saved)

    def test_compressed_pose_and_modified_inputs_fail_verification(self):
        gen.execute(self.ue, "bake", {})
        self.ue.bad_eval = "compressed"
        with self.assertRaisesRegex(RuntimeError, "Stretch frame 18"):
            gen.execute(self.ue, "verify", {})
        self.ue.bad_eval = None
        self.ue.disk(self.ue.skeleton.path).write_bytes(b"new rig")
        with self.assertRaisesRegex(RuntimeError, "Unrecognised inputs"):
            gen.execute(self.ue, "verify", {})
        self.assertEqual(len(self.ue.saved), 7)

    def test_unsaved_or_changing_outputs_cannot_be_verified(self):
        gen.execute(self.ue, "bake", {})
        path = gen.OUTPUTS["BandPing"]
        self.ue.dirty = [NS(get_name=lambda: path)]
        with self.assertRaisesRegex(RuntimeError, "dirty"):
            gen.execute(self.ue, "verify", {})
        self.ue.dirty.clear()

        def mutate_other_package(asset, index, options):
            if asset.path == gen.OUTPUTS["Stretch"] and index == 18:
                self.ue.disk(path).write_bytes(b"edited externally")
            return self.ue.evaluate(asset, index, options)

        self.ue.AnimPoseExtensions.get_anim_pose_at_frame = mutate_other_package
        with self.assertRaisesRegex(RuntimeError, "Output changed"):
            gen.execute(self.ue, "verify", {})

    def test_partial_save_requires_clean_copy(self):
        self.ue.bad_save = gen.OUTPUTS["Land"]
        receipt = {}
        with self.assertRaisesRegex(RuntimeError, "Failed to save"):
            gen.execute(self.ue, "bake", receipt)
        self.assertEqual(list(receipt["saved"]), [gen.OUTPUTS["Idle"], gen.OUTPUTS["Jump"]])
        with self.assertRaisesRegex(RuntimeError, "already exists"):
            gen.execute(self.ue, "bake", {})

    def test_paths_cannot_escape_project(self):
        for name in ("/Game/../EBM", "/Engine/BasicShapes/Cube", "/Game//start", "Saved/EBM"):
            with self.assertRaises(ValueError):
                gen.package_base(self.ue.content, name)


if __name__ == "__main__":
    unittest.main()
