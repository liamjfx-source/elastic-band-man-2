"""Exercise the sealed runner with dummy files. No game or compiler is launched."""
import contextlib
import io
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

from intake import Hold, ROOT
import probe
from test_storage import fake


class Probe(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.scratch = Path(temp.name)
        self.out = self.scratch / "detached"
        self.out.mkdir()
        self.source = ROOT + probe.SOURCE
        self.core = self.source + "Core/"
        self.pair = {"First.bte": fake(42, 3), "Next.bte": fake()}
        self.mock = {
            self.core + "BTEArchive.cpp": b"codec",
            self.core + "BTEArchive.h": b"archive header",
            self.core + "BTEWorld.h": b"world header",
            self.core + "BTEWorld.cpp": b"world",
            self.source + "Stage/BTEMount.cpp": b"stage",
            ROOT + "Tests/Finish.h": b"test header",
            **{name: b"borrowed" for name in probe.BORROWED},
        }
        self.exclude = {
            ROOT + "Tests/Main.cpp": b"not our test",
            ROOT + "Tools/packet.py": b"unwanted script",
            ROOT + "Config/DefaultEngine.ini": b"discard",
            ROOT + "Assets/Receipt.json": b"discard",
            self.source + "BTEGame.cpp": b"native",
            self.source + "Private/BTEGame.cpp": b"native",
            self.source + "Core/README.md": b"docs",
            "Source/ElasticBandManV2/Other.h": b"unrequested",
        }

    def test_no_compiler_or_scratch_on_wrong_source(self):
        packet = self.out / "packet.zip"
        packet.write_bytes(b"wrong")
        with patch("probe.shutil.which") as compiler, patch("probe.tempfile.TemporaryDirectory") as stage:
            with self.assertRaises(Hold):
                probe.run(packet, packet)
            compiler.assert_not_called()
            stage.assert_not_called()

    def test_selections(self):
        for pair_only in (False, True):
            with self.subTest(pair_only=pair_only):
                folder = self.scratch / str(pair_only)
                probe.materialize(self.mock | self.exclude, folder, pair_only)
                included = {p.relative_to(folder).as_posix() for p in folder.rglob("*") if p.is_file()}
                wanted = set(self.mock)
                if pair_only:
                    wanted -= {ROOT + "Tests/Finish.h", self.source + "Stage/BTEMount.cpp",
                               self.core + "BTEWorld.cpp"}
                self.assertEqual(included, wanted)
                for name in included:
                    self.assertEqual((folder / name).read_bytes(), self.mock[name])

    def test_missing_inputs_rejected(self):
        for i, name in enumerate((self.core + "BTEArchive.cpp", ROOT + "Tests/Finish.h",
                                  self.source + "Stage/BTEMount.cpp")):
            mock = self.mock.copy()
            mock.pop(name)
            with self.assertRaises(Hold):
                probe.materialize(mock, self.scratch / str(i), False)

    def test_invalid_pair_rejected_before_compile(self):
        with patch("probe.verify", return_value=self.mock), patch("probe.build") as build:
            (self.out / "First.bte").write_bytes(fake())
            (self.out / "Next.bte").write_bytes(fake(45))
            with self.assertRaises(Hold):
                probe.run(None, None, copies=self.out)
            build.assert_not_called()

    def test_pair_pipe_and_cleanup(self):
        for name, data in self.pair.items():
            (self.out / name).write_bytes(data)
        with (patch("probe.verify", return_value=self.mock) as verify,
              patch("probe.shutil.which", return_value="c++"),
              patch("probe.tempfile.gettempdir", return_value=str(self.scratch)),
              patch("probe.subprocess.run") as launch,
              contextlib.redirect_stdout(io.StringIO())):
            probe.run("packet", "guide", True, self.out)
            verify.assert_called_once_with("packet", "guide")
            compile_step, run_step = launch.call_args_list
            args = [str(arg) for arg in compile_step.args[0]]
            self.assertIn("-fsanitize=address,undefined", args)
            self.assertEqual([Path(arg).name for arg in args if arg.endswith(".cpp")],
                             ["BTEArchive.cpp", "check_pair.cpp"])
            self.assertEqual(compile_step.kwargs["cwd"], run_step.kwargs["cwd"])
            self.assertFalse(run_step.kwargs["cwd"].exists())
            self.assertEqual(run_step.kwargs["input"], b"".join(
                data.hex().encode("ascii") + b"\n" for data in self.pair.values()))
            for name, data in self.pair.items():
                self.assertEqual((self.out / name).read_bytes(), data)
                self.assertNotIn(name, " ".join(args))

    def test_compiler_failure_cleans_scratch(self):
        with (patch("probe.verify", return_value=self.mock), patch("probe.shutil.which", return_value="cl.exe"),
              patch("probe.tempfile.gettempdir", return_value=str(self.scratch)),
              patch("probe.subprocess.run", side_effect=subprocess.CalledProcessError(1, "cl.exe")) as launch,
              contextlib.redirect_stdout(io.StringIO()), self.assertRaises(subprocess.CalledProcessError)):
            probe.run("packet", "guide")
        launch.assert_called_once()
        self.assertIn("/std:c++20", launch.call_args.args[0])
        self.assertNotIn("check_pair.cpp", [Path(arg).name for arg in launch.call_args.args[0]])
        self.assertFalse(launch.call_args.kwargs["cwd"].exists())

    def test_no_staging_in_save_folder(self):
        blocked = self.scratch / "Saved"
        blocked.mkdir()
        with (patch("probe.verify", return_value=self.mock), patch("probe.shutil.which", return_value="c++"),
              patch("probe.tempfile.gettempdir", return_value=str(blocked)),
              patch("probe.subprocess.run") as launch, contextlib.redirect_stdout(io.StringIO()),
              self.assertRaises(Hold)):
            probe.run("packet", "guide")
        launch.assert_not_called()
        self.assertEqual(list(blocked.iterdir()), [])
