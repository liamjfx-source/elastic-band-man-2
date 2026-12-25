"""Exercise import-preflight rejection, without starting Blender or Unreal."""
import importlib.util
import json
from pathlib import Path
import tempfile
import unittest
import re

ROOT = Path(__file__).resolve().parents[2]
SPEC = importlib.util.spec_from_file_location("ski_import", ROOT / "Tools/ClassicCoil/Ski/import_ski_native.py")
mod = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(mod)


class PreflightTest(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.addCleanup(self.tmp.cleanup)
        self.export = Path(self.tmp.name) / "export"
        self.export.mkdir()
        # Synthetic file content deliberately does not claim FBX validity.
        source = ROOT
        self.source = source
        table = (source / mod.TABLE).read_text(encoding="utf8")
        files = []
        for k, n, loop in re.findall(r"COIL_SKI_CLIP\(\s*(\w+)\s*,\s*(\d+)\s*,\s*([01])\s*\)", table):
            name = "AN_Coil_Ski_" + k + ".fbx"
            f = self.export / name
            f.write_text(name)
            files.append(dict(key=k, file=name, intervals=int(n), samples=int(n)+1,
                              loop=int(loop), sha256=mod.sha(f)))
        lib = self.export / "CoilSkiActions.blend"
        lib.write_text("test fixture")
        self.manifest = dict(format=1, rig="Classic Coil", skeleton=mod.SKELETON,
            directory=mod.DEST, fps=30, unit="centimetre", blender="5.3.0",
            bones=["root"]+[f"fixture{i}" for i in range(46)],
            source_sha256={k:mod.sha(source/k) for k in mod.SOURCES},
            files=files, action_library=dict(file=lib.name, sha256=mod.sha(lib)))
        self.save()

    def save(self):
        (self.export/"ski_actions.json").write_text(json.dumps(self.manifest), encoding="utf8")

    def test_valid_fixture(self):
        self.assertEqual(len(mod.preflight(self.export,self.source)["files"]),26)

    def test_cloud_blender_version_rejected(self):
        self.manifest["blender"]="4.3.2"
        self.save()
        with self.assertRaisesRegex(ValueError,"Blender 5"):
            mod.preflight(self.export,self.source)

    def test_tampered_blob(self):
        (self.export/self.manifest["files"][0]["file"]).write_text("tamper")
        with self.assertRaisesRegex(ValueError,"FBX hash"):
            mod.preflight(self.export,self.source)

    def test_source_hash(self):
        self.manifest["source_sha256"][mod.TABLE]="wrong"
        self.save()
        with self.assertRaisesRegex(ValueError,"source hash"):
            mod.preflight(self.export,self.source)

    def test_duplicate(self):
        self.manifest["files"][1]=self.manifest["files"][0]
        self.save()
        with self.assertRaisesRegex(ValueError,"duplicate"):
            mod.preflight(self.export,self.source)

    def test_wrong_time(self):
        self.manifest["files"][0]["samples"]+=1
        self.save()
        with self.assertRaisesRegex(ValueError,"timing"):
            mod.preflight(self.export,self.source)

    def test_wrong_skeleton(self):
        self.manifest["skeleton"]="/Game/Wrong"
        self.save()
        with self.assertRaisesRegex(ValueError,"wrong rig"):
            mod.preflight(self.export,self.source)


if __name__=="__main__":
    unittest.main()
