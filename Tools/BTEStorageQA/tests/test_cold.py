"""Only constructed records and mocked children, never an existing journey."""
import contextlib
import io
import math
from pathlib import Path
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import cold
from intake import Hold
from journal import HOME_AT
import probe
from test_storage import fake, seal


def sample(number, lit=False, **overrides):
    attributes = {"stage": (0, 1, 3, 5, 13, 13, 13)[number]}
    if number == 1:
        attributes.update(used=0, timber=4)
    if number in (4, 5):
        attributes.update(timber=0, stash=1)
    if number > 4:
        attributes.update(pos=(17., 0., 0.), angle=math.pi)
    body = bytearray(fake(number, **(attributes | overrides))[:-4])
    body[HOME_AT + 8] = int(lit)
    return seal(body)


class Cold(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory(prefix="bte-crate-")
        self.addCleanup(tmp.cleanup)
        self.folder = Path(tmp.name)

    def install(self, folder, point, lit=False):
        root = folder / "FreshJournal"
        root.mkdir()
        (root / "Owner").touch()
        n = cold.CUTS[point]
        for i in (n - 1, n):
            (root / ("First.bte" if i % 2 else "Next.bte")).write_bytes(sample(i, lit))
        if point.endswith("-staged"):
            (root / "pending.part").write_bytes(sample(n + 1, lit))
        return root

    def test_new_directory_and_two_independent_reads_per_exit(self):
        folders = []
        counts = {"read": 0, "write": 0}

        def run(args, **kwargs):
            path = kwargs["cwd"]
            self.assertEqual(path.parent, self.folder)
            self.assertTrue(path.name.startswith("cold-"))
            action, point, route, light = args[1:]
            counts[action] += 1
            if action == "write":
                self.assertNotIn(path, folders)
                folders.append(path)
                self.assertEqual(list(path.iterdir()), [])
                self.install(path, point, light == "lit")
                return subprocess.CompletedProcess(args, 73)
            self.assertEqual(path, folders[-1])
            self.assertTrue(kwargs["check"])
            self.assertEqual(route, "resume")
            return subprocess.CompletedProcess(args, 0)

        with patch("cold.subprocess.run", side_effect=run), contextlib.redirect_stdout(io.StringIO()):
            cold.trials("mock", self.folder)
        self.assertEqual(counts, {"write": 48, "read": 96})
        self.assertFalse(any(folder.exists() for folder in folders))

    def test_copies_and_staging_are_mutually_exclusive(self):
        with patch("probe.verify") as verify, self.assertRaises(Hold):
            probe.run(None, None, copies=self.folder, cold=True)
        verify.assert_not_called()

    def test_unexpected_termination_is_a_failure(self):
        for code in (0, 1, -11, 72, 74):
            with self.subTest(code=code), patch("cold.subprocess.run") as child:
                child.return_value.returncode = code
                with self.assertRaises(Hold):
                    cold.case("mock", self.folder, "roof", False, "craft")
                child.assert_called_once()

    def test_resume_must_preserve_even_valid_record_bytes(self):
        root = self.install(self.folder, "place")

        def run(args, **kwargs):
            if args[1] == "read":
                (root / "First.bte").write_bytes(sample(3, revision=200))
                return subprocess.CompletedProcess(args, 0)
            return subprocess.CompletedProcess(args, 73)

        with patch("cold.subprocess.run", side_effect=run), self.assertRaisesRegex(Hold, "resume changed"):
            cold.case("mock", self.folder, "roof", False, "place")

    def test_pending_and_committed_are_not_interchangeable(self):
        root = self.install(self.folder, "move-staged")
        pending = root / "pending.part"
        self.assertEqual(len(cold.inspect(self.folder, "move-staged", False)), 3)
        pending.write_bytes(sample(4))
        with self.assertRaises(Hold):
            cold.inspect(self.folder, "move-staged", False)
        pending.unlink()
        with self.assertRaises(Hold):
            cold.inspect(self.folder, "move-staged", False)
        (root / "Next.bte").unlink()
        with self.assertRaises(Hold):
            cold.inspect(self.folder, "stow", False)

    def test_wrong_contents_position_angle_fire_or_physical_slot(self):
        root = self.install(self.folder, "move")
        first, other = root / "First.bte", root / "Next.bte"
        for payload in (sample(5, timber=1, stash=0), sample(5, pos=(17.25, 0., 0.)),
                        sample(5, angle=0.), sample(5, lit=True), sample(5)[:-1]):
            first.write_bytes(payload)
            with self.assertRaises(Hold):
                cold.inspect(self.folder, "move", False)
        first.write_bytes(sample(4))
        other.write_bytes(sample(5))
        with self.assertRaises(Hold):
            cold.inspect(self.folder, "move", False)

    def test_owner_marker_and_unexpected_extra_file(self):
        root = self.install(self.folder, "craft")
        (root / "Owner").write_bytes(b"legacy")
        with self.assertRaises(Hold):
            cold.inspect(self.folder, "craft", False)
        (root / "Owner").write_bytes(b"")
        (root / "unexpected.part").touch()
        with self.assertRaises(Hold):
            cold.inspect(self.folder, "craft", False)

    def test_no_reads_when_scratch_location_is_wrong(self):
        other = self.folder / "unrelated"
        other.mkdir()
        with patch("cold.subprocess.run") as child, self.assertRaises(Hold):
            cold.trials("mock", other)
        child.assert_not_called()
