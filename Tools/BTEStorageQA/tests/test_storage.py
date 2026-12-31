"""Synthetic data only. No profile paths, accounts or real Unreal receipts."""
import contextlib
import io
import json
import math
import os
from pathlib import Path
import struct
import tempfile
import unittest
from unittest.mock import patch
import zipfile
import zlib

import intake
from intake import Hold, digest
from journal import compare, project
from observation import Log, crash_report
from storage import main


def seal(body):
    return bytes(body) + struct.pack("<I", zlib.crc32(body))


def fake(generation=43, stage=5, *, pos=(16.75, .5, 0.), angle=math.pi/2, stash=0,
         timber=1, used=3, harvest=3, revision=None, version=3):
    # Island projection only. The intentionally blank story area cannot be played.
    revision = 59 + generation if revision is None else revision
    spawn = (17.4, -2.05, 0.) if stage & 16 else (.36, 0., 0.)
    body = bytearray(1091 if version == 2 else 1098)
    struct.pack_into("<4sIQQ3d", body, 0, b"BTE1", version, generation, revision, *spawn)
    body[80] = 14
    flags = [stage >> n & 1 for n in range(7)]
    body[1009:1019] = bytes([flags[0], 1, 1, *flags[1:5], 0, 0, flags[5]])
    if not stage & 4:
        pos, angle = (0., 0., 0.), 0.
    respawn = spawn if stage & 16 else (0., 0., 0.)
    struct.pack_into("<4I7d", body, 1019, timber, stash, harvest, used, *pos, *respawn, angle)
    if version == 3:
        body[-1] = flags[6]
    return seal(body)


def change(data, offset, fmt, value):
    raw = bytearray(data[:-4])
    struct.pack_into(fmt, raw, offset, value)
    return seal(raw)


class Pages(unittest.TestCase):
    def test_transitions_in_either_order(self):
        sequence = [fake(41, 1, timber=4, used=0), fake(42, 3), fake(),
                    fake(44, 13, timber=0, stash=1), fake(45, 13, timber=0, stash=1),
                    fake(46, 13, timber=0, stash=1, pos=(17.25, .25, 0.), angle=-math.pi),
                    fake(47, 13, pos=(17.25, .25, 0.), angle=-math.pi)]
        for a, b, event in zip(sequence, sequence[1:], ["craft", "place", "stow", "unchanged", "move", "retrieve"]):
            self.assertEqual(compare(a, b)[2], event)
            self.assertEqual(compare(a, b), compare(b, a))
        self.assertEqual(project(sequence[5]).quarter_turns, 2)
        self.assertEqual(project(sequence[5]).stash, 1)

    def test_legacy_and_upgraded(self):
        self.assertEqual(project(fake(version=2)).schema, 2)
        upgraded = project(fake(stage=125, timber=1, stash=1, used=10, harvest=63))
        self.assertEqual((upgraded.marker, upgraded.spawn), (3, (17.4, -2.05, 0.)))

    def test_every_truncation_and_single_bit_flip(self):
        raw = fake()
        for length in range(len(raw)):
            with self.assertRaises(Hold):
                project(raw[:length])
            for bit in range(8):
                corrupt = bytearray(raw)
                corrupt[length] ^= 1 << bit
                with self.assertRaises(Hold):
                    project(corrupt)

    def test_crc_valid_bad_states(self):
        for offset, fmt, value in [(0, "I", 0), (4, "I", 4), (8, "Q", 0), (16, "Q", 1 << 63),
                                   (24, "d", math.nan), (80, "B", 13), (1009, "B", 0),
                                   (1011, "B", 2), (1012, "B", 1), (1015, "B", 1),
                                   (1019, "I", 2), (1023, "I", 1), (1027, "I", 0x300),
                                   (1031, "I", 4), (1035, "d", 16.76), (1043, "d", math.inf),
                                   (1051, "d", .1), (1059, "d", 1.), (1083, "d", .01), (1097, "B", 1)]:
            with self.subTest(offset=offset), self.assertRaises(Hold):
                project(change(fake(), offset, fmt, value))

    def test_gap_stale_or_mixed(self):
        for second in (fake(), fake(45), fake(44, revision=2), fake(44, version=2),
                       fake(44, pos=(17.25, .25, 0.), revision=102)):
            with self.assertRaises(Hold):
                compare(fake(), second)

    def test_move_or_place_cannot_change_stock(self):
        with self.assertRaises(Hold):
            compare(fake(42, 3), fake(harvest=7, timber=3))
        with self.assertRaises(Hold):
            compare(fake(43, 13, timber=0, stash=1), fake(44, 13, pos=(18., .25, 0.)))


SLOT = "ABCDEF0123456789" * 2


def log_for(page, resume=False):
    p = project(page)
    action = "read" if resume else "write"
    data = f"LogTemp: Display: BTE PAGE {action} {SLOT} {p.generation} 14 {p.crc} {p.marker}\n"
    if resume:
        data += "BTE OBS begin 1\nBTE OBS room 14\n"
    else:
        data += f"BTE SAVED {SLOT} generation {p.generation} room 14 rev {p.revision}\n"
    data += f"BTE OBS camp {p.camp}\nBTE OBS stash {p.stash}\nBTE OBS timber {p.timber}\n"
    return data + ("BTE START resume\n" if resume else "")


class Evidence(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.page = fake()
        self.first = self.root / "First.bte"
        self.first.write_bytes(self.page)
        self.next = self.root / "Next.bte"
        self.next.write_bytes(fake(42, 3))
        self.log = self.root / "run.log"
        self.log.write_text(log_for(self.page), encoding="utf-8-sig")
        self.resume = self.root / "cold.log"
        self.resume.write_text(log_for(self.page, True), encoding="utf-16")
        self.args = ["--copies", str(self.root), "--log", str(self.log)]
        self.cold = self.args + ["--resume", str(self.resume)]

    def report(self, args, exit_code=0):
        stream = io.StringIO()
        with contextlib.redirect_stdout(stream):
            self.assertEqual(main(args), exit_code)
        text = stream.getvalue()
        for secret in (SLOT, str(self.root), "PrivateName", "PersonalValue"):
            self.assertNotIn(secret, text)
        return json.loads(text)

    def test_cold_link_and_read_only(self):
        def snapshot():
            return {p.name: (p.read_bytes(), p.stat().st_mtime_ns) for p in self.root.iterdir()}
        before = snapshot()
        out = self.report(self.cold + ["--event", "place", "--expect", "43"])
        self.assertEqual(out["write"]["first_camp_after_write"], [3, 5])
        self.assertEqual(out["cold_comparison"]["read_line"], 1)
        self.assertEqual(out["cold_comparison"]["start_line"], 7)
        self.assertEqual(snapshot(), before)

    def test_crash_between_save_and_observation(self):
        self.log.write_text(log_for(self.page).split("BTE OBS camp")[0] +
                            "Fatal error: Unhandled Exception: EXCEPTION_ACCESS_VIOLATION\n"
                            "ABTEPlayer::Frame() [D:/PrivateName/BTEGame.cpp:173]\n", encoding="utf-8")
        out = self.report(self.args)
        self.assertIsNone(out["write"]["first_camp_after_write"])
        self.assertIn("access_violation", out["write"]["fault_tags_after_write"])
        self.assertEqual(out["log"]["recognised_frames"][0]["location"], "BTEGame.cpp:173")

    def test_crash_with_only_native_frames(self):
        self.log.write_text("Fatal error: PrivateName\nABTEStudio::Present() [D:/PrivateName/BTEStudio.cpp:233]\n",
                            encoding="utf-8")
        self.assertFalse(self.report(["--log", str(self.log)])["log"]["has_slot_receipt"])
        self.assertIn("no slot receipt", self.report(self.args, 2)["holds"][0])

    def test_timeline_with_repeated_fault_and_frame_rollover(self):
        page, saved, camp, *_ = log_for(self.page).splitlines()
        self.log.write_text("Ensure condition failed: PrivateName\n"
                            f"[2026.12.31-23.59.59:990][999]{page}\n"
                            f"[2026.12.31-23.59.59:993][999]{saved}\n"
                            f"[2027.01.01-00.00.00:008][  0]{camp}\n"
                            "[2027.01.01-00.00.00:011][  0]Ensure condition failed: PersonalValue\n",
                            encoding="utf-8")
        out = self.report(self.args)
        self.assertEqual(out["write"]["fault_tags_after_write"], ["ensure"])
        sequence = out["write"]["log_order"]
        self.assertEqual([p["tag"] for p in sequence], ["page", "saved", "camp", "first_fault"])
        self.assertEqual([p["ms_from_page"] for p in sequence], [0, 3, 18, 21])
        self.assertEqual([p["ue_frame_label"] for p in sequence], [999, 999, 0, 0])

    def test_incomplete_last_write_vs_interior_gap(self):
        prev = log_for(fake(42, 3))
        last = log_for(self.page)
        first_line = last.splitlines()[0] + "\n"
        self.log.write_text(prev + first_line + "Fatal error:\n", encoding="utf-8")
        out = self.report(self.args)
        self.assertEqual([p["tag"] for p in out["write"]["log_order"]], ["page", "first_fault"])
        for raw in (prev.splitlines()[0] + "\n" + last, prev + last.replace("generation 43", "generation 44"),
                    prev + last.replace("room 14", "room 12"), prev + last.replace("rev 102", "rev 12"),
                    last.replace("camp 5", "camp 3"), last.replace("camp 5", "camp 5 extra"),
                    "\n".join(reversed(last.splitlines()))):
            self.log.write_text(raw, encoding="utf-8")
            self.assertTrue(self.report(self.args, 2)["holds"])

    def test_without_observer(self):
        self.log.write_text(f"BTE SAVED {SLOT} generation 43 room 14 rev 102\n", encoding="utf-8")
        self.assertIn("no PAGE", self.report(self.args)["write"]["match"])
        self.assertTrue(self.report(self.cold, 2)["holds"])

    def test_bad_resume(self):
        cold = log_for(self.page, True)
        for raw in (cold.replace(SLOT, "1"*32), cold.replace(" 43 ", " 44 "),
                    cold.replace(project(self.page).crc, "00000000"), cold.replace("read", "write"),
                    cold.replace("stash 0", "stash 1"), cold.replace("camp 5", "camp 3"),
                    cold.replace("begin 1", "begin 0"), cold.replace("timber 1", "timber 0"),
                    cold + "BTE SAVE HOLD\n", cold + "Fatal error:\n", log_for(self.page)):
            self.resume.write_text(raw, encoding="utf-8")
            self.assertTrue(self.report(self.cold, 2)["holds"])

    def test_pre_read_or_stale_resume_markers(self):
        cold = log_for(self.page, True)
        page, begin, room, camp, stash, timber, start = cold.splitlines(True)
        for raw in (begin + page + room + camp + stash + timber + start, cold + start,
                    cold.replace(start, ""), cold.replace(start, "BTE START new film\n"),
                    cold.replace(camp, camp + camp), cold.replace(camp, camp + "BTE OBS camp 3\n"),
                    cold.replace(begin, ""), cold.replace(begin, "BTE OBS hand 1\n" + begin),
                    cold.replace(stash, ""), cold.replace(timber, start).replace(start + start, start + timber),
                    cold.replace(start, log_for(fake(44)) + start)):
            self.resume.write_text(raw, encoding="utf-8")
            self.assertTrue(self.report(self.cold, 2)["holds"])

    def test_wrong_generation_or_delta(self):
        self.report(self.args + ["--expect", "44"], 2)
        self.report(self.args + ["--event", "move"], 2)
        self.next.write_bytes(fake(41, 3))
        self.assertIn("log", self.report(self.args, 2))

    def test_unusable_logs(self):
        start = log_for(self.page)
        for raw in ("", start + start, start + "BTE PAGE write malformed\n",
                    start + f"BTE SAVED {'9'*32} generation 43 room 14 rev 102\n",
                    start.replace(" 43 ", " 99 "), start.replace("write", "read"),
                    start + f"BTE SAVED {SLOT} generation 43 room 14 rev 80\n"):
            self.log.write_text(raw, encoding="utf-8")
            self.assertTrue(self.report(self.args, 2)["holds"])

    def test_no_links_or_live_paths(self):
        blocked = self.root / "LocalV2"
        blocked.mkdir()
        (blocked / "run.log").write_bytes(self.log.read_bytes())
        with self.assertRaises(Hold):
            Log(blocked / "run.log")
        try:
            (self.root / "indirect").symlink_to(self.root, target_is_directory=True)
        except OSError:
            self.skipTest("symlink privileges unavailable")
        with self.assertRaises(Hold):
            Log(self.root / "indirect" / "run.log")
        os.link(self.log, self.root / "linked")
        with self.assertRaises(Hold):
            Log(self.log)

    def test_xml_never_echoes_private_values(self):
        xml = self.root / "CrashContext.runtime-xml"
        xml.write_text("<FGenericCrashContext><RuntimeProperties><UserName>PrivateName</UserName>"
                       "<ErrorMessage>Assertion failed: PersonalValue</ErrorMessage>"
                       "<CallStack>ABTEStudio::Present() [C:/PrivateName/BTEStudio.cpp:88]</CallStack>"
                       "</RuntimeProperties></FGenericCrashContext>", encoding="utf-8")
        context = self.report(["--crash", str(xml)])["context"]
        self.assertEqual(context["fault_tags"], ["assertion"])
        self.assertEqual(context["recognised_frames"][0]["symbols"], ["ABTEStudio::Present"])
        for raw in ("<!DOCTYPE a><a/>", "<a>", "<root/>"):
            xml.write_text(raw, encoding="utf-8")
            with self.assertRaises(Hold):
                crash_report(xml)

    def test_wrong_zip_rejected_before_open(self):
        with patch("intake.zipfile.ZipFile", side_effect=AssertionError("unverified archive opened")):
            with self.assertRaises(Hold):
                intake.verify(self.log, self.resume)

    def test_synthetic_pinned_packet(self):
        # Temporary, test-only identity. Production has no override for any pin.
        path = intake.ROOT + "Assets/Recipient.v1.json"
        packet, guide = self.root / "mock.zip", self.root / "mock.md"
        guide.write_bytes(b"guide")
        meta = json.dumps({"format": 1, "base": intake.BASE, "commit": intake.REVISION,
                           "tree": intake.TREE, "members": {path: [2, digest(b"{}")]}}).encode()
        with zipfile.ZipFile(packet, "x") as out:
            out.writestr(intake.META, meta)
            out.writestr(path, b"{}")
        with patch.multiple(intake, PACKET=(packet.stat().st_size, digest(packet.read_bytes())),
                            GUIDE=(5, digest(b"guide")), STAMP=digest(meta), RECIPIENT=digest(b"{}")):
            self.assertEqual(intake.verify(packet, guide), {path: b"{}"})
            with patch("intake.TREE", "0"*40), self.assertRaises(Hold):
                intake.verify(packet, guide)
            guide.write_bytes(b"wrong")
            with self.assertRaises(Hold):
                intake.verify(packet, guide)
