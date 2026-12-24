"""Private-map build contract. PowerShell tests use temporary stand-ins, never Unreal."""

from hashlib import sha256
import importlib.util
import json
import os
from pathlib import Path
import shutil
import subprocess
import tempfile
from types import SimpleNamespace
import unittest
from unittest.mock import Mock

ROOT = Path(__file__).resolve().parents[1]
WORLD = "/Game/Maps/Current/Freight"
TAGS = ("EBM_Character", "EBM_Walk", "EBM_Run")
UE_MAGIC = bytes.fromhex("c1832a9e")
PWSH = shutil.which("pwsh")
SPEC = importlib.util.spec_from_file_location(
    "check_world", ROOT / "Tools" / "NativeQA" / "check_world.py"
)
CHECK = importlib.util.module_from_spec(SPEC)
SPEC.loader.exec_module(CHECK)


def write(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(data if isinstance(data, bytes) else data.encode())
    return path


def digest(path):
    return sha256(path.read_bytes()).hexdigest()


def tree_hashes(root):
    return {str(p.relative_to(root)): digest(p) for p in root.rglob("*") if p.is_file()}


class EditorCheck(unittest.TestCase):
    class Mesh:
        def __init__(self, name, skeleton):
            self.name = name
            self.skeleton = skeleton

        def get_path_name(self):
            return self.name + ".Object"

        def get_editor_property(self, prop):
            if prop == "skeleton":
                return self.skeleton
            raise AssertionError(prop)

    class Clip(Mesh):
        pass

    def setUp(self):
        loader = Mock()
        loader.load_level.return_value = True
        self.world = Mock()
        self.world.get_editor_world.return_value.get_path_name.return_value = WORLD + ".Freight"
        rig = self.Mesh("/Game/Characters/EBM/Skeleton", None)
        self.assets = {CHECK.RIG: self.Mesh(CHECK.RIG, rig)}
        self.assets.update({path: self.Clip(path, rig) for path in CHECK.CLIPS})
        self.ue = SimpleNamespace(
            SkeletalMesh=self.Mesh,
            AnimSequence=self.Clip,
            LevelEditorSubsystem=loader,
            UnrealEditorSubsystem=self.world,
            get_editor_subsystem=lambda klass: klass,
            EditorAssetLibrary=SimpleNamespace(load_asset=self.assets.get),
        )

    def test_no_editor_write_on_matching_rig(self):
        report = CHECK.check_world(self.ue, WORLD)
        self.assertEqual(report["map"], WORLD)
        self.assertEqual(report["clips"], list(CHECK.CLIPS))
        self.assertEqual(len(self.ue.LevelEditorSubsystem.method_calls), 1)
        self.ue.LevelEditorSubsystem.load_level.assert_called_once_with(WORLD)

    def test_broken_map(self):
        self.ue.LevelEditorSubsystem.load_level.return_value = False
        with self.assertRaisesRegex(RuntimeError, "open"):
            CHECK.check_world(self.ue, WORLD)

    def test_redirected_world(self):
        self.world.get_editor_world.return_value.get_path_name.return_value = WORLD + "Old.Old"
        with self.assertRaisesRegex(RuntimeError, "another world"):
            CHECK.check_world(self.ue, WORLD)

    def test_rig_mismatch(self):
        self.assets[CHECK.CLIPS[1]].skeleton = object()
        with self.assertRaisesRegex(RuntimeError, "Different skeleton"):
            CHECK.check_world(self.ue, WORLD)

    def test_no_skeleton(self):
        self.assets[CHECK.RIG].skeleton = None
        with self.assertRaisesRegex(RuntimeError, "no skeleton"):
            CHECK.check_world(self.ue, WORLD)

    def test_redirect_or_missing_asset(self):
        self.assets[CHECK.CLIPS[0]].name += "_old"
        with self.assertRaisesRegex(RuntimeError, "redirected"):
            CHECK.check_world(self.ue, WORLD)
        del self.assets[CHECK.RIG]
        with self.assertRaisesRegex(RuntimeError, "Missing"):
            CHECK.check_world(self.ue, WORLD)


# Deliberately fake every native process boundary. A zero exit is insufficient
# unless the required additional report or artifact was produced in this run.
TOOL = r'''#!/usr/bin/env python3
from pathlib import Path
import json, os, shutil, sys

def option(key):
    return next(a.split("=",1)[1] for a in sys.argv if a.startswith("-"+key+"="))

def save(path, data):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(data if isinstance(data, str) else json.dumps(data))

invoked = Path(sys.argv[0]).name
with open(os.environ["CALLS"],"a") as log:
    log.write(json.dumps([invoked] + sys.argv[1:]) + "\n")
fault = os.environ.get("FAULT")
if invoked == "Build.bat":
    if fault == "compile":
        sys.exit(6)
    if fault == "changed":
        project = Path(option("Project")).parent
        save(project / "Content/Maps/Current/Freight.umap", "modified")
elif any(a.startswith("-ExecutePythonScript=") for a in sys.argv):
    assert Path(option("ExecutePythonScript")).name == "check_world.py"
    assert "-RenderOffscreen" in sys.argv and "-nullrhi" not in sys.argv
    if fault != "no world":
        save(os.environ["EBM_QA_REPORT"],
             {"schema":1, "map":os.environ["EBM_QA_MAP"] + ("Old" if fault == "wrong map" else ""),
              "skeleton":"/Game/Rig.Skeleton"})
elif any(a.startswith("-ReportExportPath=") for a in sys.argv):
    names = ["EBM.Combat.Rules","EBM.V2.Inventory.Transactions","EBM.Progression.Boundaries","EBM.Recovery.Rules"]
    if fault == "missing test":
        names.pop()
    report = {"tests":[{"fullTestPath":n, "state":"Fail" if fault == "test failed" else "Success", "errors":0} for n in names]}
    if fault == "not run":
        report["notRun"] = 1
    if fault != "no results":
        save(Path(option("ReportExportPath")) / "index.json",report)
elif invoked == "RunUAT.bat":
    package = Path(option("archivedirectory")) / "Windows"
    if fault == "cook":
        sys.exit(2)
    save(package / "ElasticBandManV2/Binaries/Win64/ElasticBandManV2.exe", "real binary")
    if fault != "no launcher":
        shutil.copy2(sys.argv[0],package / "ElasticBandManV2.exe")
    if fault != "no pak":
        save(package / "ElasticBandManV2/Content/Paks/game.pak", "pak")
else:
    assert "-nullrhi" not in sys.argv and "-RenderOffscreen" not in sys.argv
    assert "EBM_QA_MAP" not in os.environ and "EBM_QA_REPORT" not in os.environ
    assert "-SaveToUserDir" in sys.argv
    assert Path(option("UserDir")).is_dir()
    assert Path(option("UserDir")).parent == Path(option("abslog")).parent
    level = os.environ["EXPECTED"] + ("2" if fault == "wrong launch" else "")
    line = "LogWorld: Bringing World " + level + ".Freight up for play"
    if fault == "marker failure":
        line += "\nLogTemp: Error: Woodland runtime binding failed: unexpected nodes"
    save(option("abslog"),line)
'''


@unittest.skipUnless(PWSH and os.name == "posix", "requires pwsh and POSIX script stand-ins")
class BuildContract(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="eb2 QA ")
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.engine = self.root / "UE 5.9"
        self.private = self.root / "Private Project"
        self.output = self.root / "Private QA"
        self.output.mkdir()
        self.script = ROOT / "Build-Unreal.ps1"
        self.calls = self.root / "calls"
        self.version = write(self.engine / "Engine/Build/Build.version",
                             json.dumps({"MajorVersion": 5, "MinorVersion": 9, "PatchVersion": 0}))
        for tool in ("Build/BatchFiles/RunUAT.bat", "Build/BatchFiles/Build.bat",
                     "Binaries/Win64/UnrealEditor-Cmd.exe"):
            write(self.engine / "Engine" / tool, TOOL).chmod(0o700)
        self.project = write(self.private / "ElasticBandManV2.uproject", "{}")
        for target in ("ElasticBandManV2", "ElasticBandManV2Editor"):
            rel = "Source/" + target + ".Target.cs"
            write(self.private / rel, (ROOT / rel).read_bytes())
        write(self.private / "Source/Local.cpp", "newer Windows-only source")
        self.current = write(self.private / "Content/Maps/Current/Freight.umap", UE_MAGIC + b"current")
        for tag in TAGS:
            write(self.private / "Content/Characters/EBM" / (tag + ".uasset"), UE_MAGIC + tag.encode())
        for name in ("DefaultEngine.ini", "DefaultGame.ini"):
            write(self.private / "Config" / name, (ROOT / "Config" / name).read_bytes())
        write(self.private / "Saved/SaveGames/my.sav", "real player data")
        write(self.private / "Saved/EBMImport.ok", "old marker")
        write(self.private / "Binaries/Win64/verified.dll", "prior binary")
        write(self.private / "Packaged/verified.zip", "old package")

    def invoke(self, *args, selected=True, fault="", fail=False):
        before = tree_hashes(self.private)
        cmd = [PWSH, "-NoLogo", "-NoProfile", "-NonInteractive", "-File", str(self.script),
               "-EngineRoot", str(self.engine)]
        if selected:
            cmd += ["-ProjectFile", str(self.project), "-Map", WORLD, "-RunRoot", str(self.output)]
        result = subprocess.run(cmd + list(args), text=True, stderr=subprocess.STDOUT, stdout=subprocess.PIPE,
                                timeout=30, env=dict(os.environ, CALLS=str(self.calls), FAULT=fault, EXPECTED=WORLD))
        self.assertEqual(result.returncode != 0, fail, result.stdout)
        self.assertEqual(tree_hashes(self.private), before)
        if fail:
            return result.stdout
        return result

    def history(self):
        return [json.loads(line) for line in self.calls.read_text().splitlines()]

    def test_default_source_compile(self):
        self.invoke(selected=False)
        self.assertEqual(len(self.history()), 1)
        self.assertEqual(self.history()[0][:4], ["Build.bat", "ElasticBandManV2Editor", "Win64", "Development"])

    def test_checks_write_nothing(self):
        self.invoke("-CheckOnly", "-Package", "-RunTests", "-Playtest")
        self.assertFalse(self.calls.exists())
        self.assertFalse(list(self.output.iterdir()))

    def test_bad_engine(self):
        write(self.version, '{"MajorVersion":5,"MinorVersion":8}')
        self.assertIn("requires Unreal", self.invoke(fail=True))
        self.assertFalse(self.calls.exists())

    def test_prevent_legacy_import(self):
        self.assertIn("Provide -Map", self.invoke("-Package", "-AnimationArchive", "any.zip",
                                                  selected=False, fail=True))
        self.assertFalse(self.calls.exists())

    def test_missing_archive_or_wrong_bytes(self):
        bad = write(self.root / "wrong.zip", "other content")
        self.assertIn("SHA-256", self.invoke("-AnimationArchive", str(bad), fail=True))
        self.assertFalse(self.calls.exists())

    def test_map_guard(self):
        for bad in ("/Game/Maps/../Level", "/Game/Test?game=Other", "/Engine/Test", "/Game/Test.umap",
                    "/Game/Test+Other", "/Game/Test /Exec", "/Game/Test\n"):
            with self.subTest(bad=bad):
                self.assertIn("exact Unreal", self.invoke("-Map", bad, "-CheckOnly", selected=False, fail=True))
        self.assertFalse(self.calls.exists())

    def test_wrong_root(self):
        self.output = self.private / "Saved"
        self.assertIn("outside", self.invoke(fail=True))
        self.assertFalse(self.calls.exists())

    @unittest.skipUnless(os.uname().sysname == "Linux" if hasattr(os, "uname") else False, "Linux process names")
    def test_busy_host_is_not_touched(self):
        # Block on our own pipe, never signal an actual editor process.
        builtin = shutil.copy2(shutil.which("cat"), self.root / "UnrealEditor")
        with subprocess.Popen([builtin], stdin=subprocess.PIPE) as probe:
            self.assertIn("Live Coding is active", self.invoke(fail=True))
            self.assertIsNone(probe.poll())
            self.assertFalse(self.calls.exists())
            self.assertFalse(list(self.output.iterdir()))

    def test_reject_links(self):
        (self.private / "Content/Props").symlink_to(self.root, target_is_directory=True)
        self.assertIn("non-linked", self.invoke(fail=True))
        self.assertFalse(self.calls.exists())

    def test_no_lfs_pointer(self):
        write(self.current, "version https://git-lfs.github.com/spec/v1\n")
        self.assertIn("LFS pointer", self.invoke(fail=True))
        self.assertFalse(self.calls.exists())

    def test_no_fallback_hero(self):
        (self.private / "Content/Characters/EBM/EBM_Character.uasset").unlink()
        self.assertIn("Missing file", self.invoke(fail=True))
        self.assertFalse(self.calls.exists())

    def test_isolated_existing_map_and_package(self):
        self.invoke("-RunTests", "-Playtest", "-Package")
        calls = self.history()
        self.assertEqual([call[0] for call in calls],
                         ["Build.bat", "UnrealEditor-Cmd.exe", "UnrealEditor-Cmd.exe",
                          "RunUAT.bat", "ElasticBandManV2.exe"])
        self.assertIn("-map=" + WORLD, calls[3])
        self.assertNotIn(WORLD, calls[-1])
        self.assertNotIn("setup_v2.py", json.dumps(calls))
        run, = self.output.iterdir()
        stage = run / "Game"
        self.assertIn("GameDefaultMap=" + WORLD, (stage / "Config/DefaultEngine.ini").read_text())
        game = (stage / "Config/DefaultGame.ini").read_text()
        self.assertIn('+MapsToCook=(FilePath="' + WORLD + '")', game)
        self.assertIn("DirectoriesToAlwaysCook", game)
        self.assertNotIn("/Game/Maps/Woodland", game)
        self.assertFalse((stage / "Saved").exists())
        self.assertFalse((stage / "Binaries").exists())
        self.assertFalse((stage / "Packaged").exists())
        self.assertEqual((stage / "Source/Local.cpp").read_text(), "newer Windows-only source")
        receipt = json.loads((run / "receipt.json").read_text())
        self.assertEqual(receipt["status"], "requested steps passed")
        self.assertEqual(receipt["gameplay"], "unverified")
        self.assertEqual(receipt["nativeTestsPassed"], 4)
        self.assertEqual(receipt["inputs"]["Content/Maps/Current/Freight.umap"], digest(self.current))
        self.assertEqual(receipt["launcher"], "Windows/ElasticBandManV2.exe")
        for root, name, field in ((stage, "inputs", "input"), (run / "Win64", "package", "package")):
            manifest = run / (name + ".sha256")
            self.assertEqual(digest(manifest), receipt[field + "ManifestSha256"])
            entries = [line.split("  ", 1) for line in manifest.read_text().splitlines()]
            self.assertEqual({rel: value for value, rel in entries}, tree_hashes(root))

    def test_unpacked_player_and_no_reuse(self):
        self.invoke("-Playtest")
        old, = self.output.iterdir()
        previous = tree_hashes(old)
        self.invoke("-Playtest")
        self.assertEqual(len(list(self.output.iterdir())), 2)
        self.assertEqual(tree_hashes(old), previous)
        self.assertIn("-game", self.history()[-1])
        self.assertIn(WORLD, self.history()[-1])

    def test_fail_closed(self):
        groups = {
            "editor build": ["compile"],
            "map and character verification": ["no world", "wrong map"],
            "native tests": ["missing test", "test failed", "not run", "no results"],
            "package": ["changed", "cook", "no launcher", "no pak"],
            "player view": ["wrong launch", "marker failure"],
        }
        for phase, faults in groups.items():
            for fault in faults:
                with self.subTest(fault=fault):
                    before = set(self.output.iterdir())
                    self.invoke("-RunTests", "-Package", "-Playtest", fault=fault, fail=True)
                    current, = set(self.output.iterdir()) - before
                    report = json.loads((current / "receipt.json").read_text())
                    self.assertEqual(report["phase"], phase)
                    self.assertEqual(report["status"], "incomplete")


if __name__ == "__main__":
    unittest.main()
