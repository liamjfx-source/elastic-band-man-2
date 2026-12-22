"""Offline, synthetic V2 files only. Does not require Unreal or a user checkout."""
import hashlib
import json
import os
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch

sys.path.insert(0, str(Path(__file__).resolve().parents[1] / "Tools" / "Reconcile"))
import inventory as inv


class Reconcile(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.addCleanup(self.temp.cleanup)
        self.work = Path(self.temp.name)
        self.reference = self.work / "reference"
        self.project = self.work / "project"
        self.output = self.work / "out"
        self.reference.mkdir()
        self.project.mkdir()
        for name, data in (
                (inv.DESCRIPTOR, b'{"Modules":[{"Name":"ElasticBandManV2"}]}'),
                ("Source/Hero.cpp", b"// before\n"), ("Source/Actions.h", b"// header\n")):
            self.write(name, data)
            p = self.reference / name
            p.parent.mkdir(exist_ok=True)
            p.write_bytes(data)
        self.git("init", "-q")
        self.git("config", "core.autocrlf", "false")
        self.git("add", ".")
        self.git("-c", "user.email=test@example.invalid", "-c", "user.name=Fixture",
                 "-c", "commit.gpgsign=false", "commit", "-qm", "Test baseline")
        self.base = self.git("rev-parse", "HEAD").strip()

    def git(self, *args):
        return subprocess.check_output(["git", "-C", str(self.reference), *args], text=True)

    def write(self, name, data):
        path = self.project / name
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_bytes(data)
        return path

    def scan(self, **options):
        return inv.audit(self.project, self.reference, self.output, self.base, **options)

    def test_tree_and_private_snapshot(self):
        (self.reference / "Source/Hero.cpp").write_bytes(b"// after\n")
        self.write("Source/Hero.cpp", b"// after\n")
        self.write("Source/Actions.h", b"// header\r\n")
        self.write("Content/Python/Generate.py", b"# recipe\n")
        self.write("NewLauncher.ps1", b"# local test\n")
        self.write("Plugins/Vendor/Source/Code.cpp", b"// vendor\n")
        self.write("Content/Characters/EBM/Original.uasset", b"original")
        self.write("Content/__ExternalActors__/Block/A.uasset", b"world")
        self.write("Config/DefaultEngine.ini", b"restricted\n")
        self.write("Content/Maps/Freight.umap", b"the-map")
        self.write(inv.RECEIPT, b'{"maps":[{"Map":"/Game/Maps/Freight.Freight"}]}')
        before = {p: p.read_bytes() for p in self.project.rglob("*") if p.is_file()}
        r = self.scan(snapshot_source=True, level="/Game/Maps/Freight")
        self.assertEqual(before, {p: p.read_bytes() for p in self.project.rglob("*") if p.is_file()})
        self.assertEqual(r["counts"], {"modified": 1, "same": 1, "added": 8, "line-endings": 1})
        self.assertEqual(r["selected_map_sha256"], hashlib.sha256(b"the-map").hexdigest())
        self.assertEqual(r["receipt_maps_on_disk"], ["/Game/Maps/Freight"])
        paths = {p.relative_to(self.output).as_posix() for p in self.output.rglob("*") if p.is_file()}
        self.assertEqual(paths, {"inventory.private.json", "review/Source/Hero.cpp",
                                 "review/Content/Python/Generate.py", "review/NewLauncher.ps1"})
        self.assertEqual((self.output / "review/Source/Hero.cpp").read_bytes(), b"// after\n")
        self.assertEqual(json.loads((self.output / "inventory.private.json").read_text()), r)
        self.assertNotIn(str(self.work), json.dumps(r))
        self.assertNotIn("the-map", json.dumps(r))
        self.assertEqual(self.git("diff", "--name-only").strip(), "Source/Hero.cpp")

    def test_ignore_logs_cache_and_absent_files(self):
        for name in ("Saved/Logs/Hero.log", "Binaries/game", "Plugins/A/Intermediate/o",
                     "Plugins/A/Saved/private", "DerivedDataCache/temp", ".git/config"):
            self.write(name, b"secret")
        (self.project / "Source/Hero.cpp").unlink()
        self.write("Source/Other.h", b"// review")
        r = self.scan()
        self.assertEqual(r["missing_from_copy"], ["Source/Hero.cpp"])
        self.assertEqual(r["counts"], {"same": 2, "added": 1})
        self.assertIsNone(r["selected_map"])
        self.assertFalse((self.output / "review").exists())

    def test_no_secret_or_binary_text_in_review_copy(self):
        for i, val in enumerate([b"secret='sensitive'", b"api_KEY: 'private'",
                                 b"C:\\Users\\someone\\project", b"https://drive.google.com/file",
                                 b"// binary\0data", b"\x80", b"// /home/user/doc",
                                 b"// github_pat_fakefixture0000000000", b"// token?signature=x"]):
            self.write("Source/T%d.h" % i, val)
        r = self.scan(snapshot_source=True)
        self.assertFalse((self.output / "review").exists())
        self.assertNotIn("sensitive", json.dumps(r))

    def test_no_clobber_or_nested_output(self):
        for target in (self.project / "Saved" / "New", self.reference / "New", self.work):
            self.output = target
            with self.assertRaises(inv.Refused):
                self.scan()
        self.output = self.work / "out"
        self.scan()
        with self.assertRaises(inv.Refused):
            self.scan()

    def test_receipt_is_not_map_proof(self):
        for raw in (None, b"{}", b'{"map":"/Game/Wrong"}', b"{malformed", b""):
            if raw is not None:
                self.write(inv.RECEIPT, raw)
            with self.assertRaises(ValueError):
                self.scan(level="/Game/Wrong")
        self.write("Content/Actual.umap", b"actual")
        self.write(inv.RECEIPT, b'{"map":"/Game/Wrong"}')
        with self.assertRaises(inv.Refused):
            self.scan(level="/Game/Actual")
        with self.assertRaises(inv.Refused):
            self.scan(level="/Game/../Actual")

    def test_receipt_explicit_map_hash(self):
        data = b"saved-map"
        self.write("Content/Original.umap", data)
        for value in ("0" * 64, "incomplete"):
            self.write(inv.RECEIPT, json.dumps({"Map": "/Game/Original", "Map_SHA256": value}).encode())
            with self.assertRaises(inv.Refused):
                self.scan(level="/Game/Original")
        self.write(inv.RECEIPT, json.dumps({"Map": "/Game/Original",
                                             "Map_SHA256": hashlib.sha256(data).hexdigest()}).encode())
        self.assertTrue(self.scan(level="/Game/Original")["receipt_pin_verified"])

    def test_lfs_pointer_and_missing_bytes(self):
        for data in (b"version https://git-lfs.github.com/spec/v1\n", b""):
            self.write("Content/Unresolved.uasset", data)
            with self.assertRaises(inv.Refused):
                self.scan()

    def test_invalid_revision_or_project(self):
        old = self.base
        self.base = "HEAD"
        with self.assertRaises(inv.Refused):
            self.scan()
        self.base = old
        self.write(inv.DESCRIPTOR, b'{"Modules":[]}')
        with self.assertRaises(inv.Refused):
            self.scan()

    def test_refuse_reparse_point(self):
        try:
            os.symlink(self.reference / inv.DESCRIPTOR, self.project / "link")
        except OSError as exc:
            self.skipTest(str(exc))
        with self.assertRaises(inv.Refused):
            self.scan()

    def test_project_in_motion(self):
        original = inv.enumerate_project

        def visit(root):
            files = original(root)
            if not (root / "New.ps1").exists():
                self.write("New.ps1", b"change")
            return files

        with patch.object(inv, "enumerate_project", side_effect=visit):
            with self.assertRaises(inv.Refused):
                self.scan()
        self.assertFalse((self.output / "inventory.private.json").exists())


if __name__ == "__main__":
    unittest.main()
