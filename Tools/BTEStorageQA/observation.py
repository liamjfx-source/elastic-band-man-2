"""Extract a small allowlist of UE diagnostics. Never output raw log or XML text."""
from dataclasses import dataclass
import re
import xml.etree.ElementTree as ET

from intake import Hold, detached, digest, require

PAGE = re.compile(r"BTE PAGE (read|write) ([0-9a-fA-F]{32}) ([1-9]\d{0,18}) "
                  r"([0-9]{1,2}) ([0-9A-F]{8}) ([0-3])")
SAVED = re.compile(r"BTE SAVED ([0-9a-fA-F]{32}) generation ([1-9]\d{0,18}) "
                   r"room ([0-9]{1,2}) rev ([1-9]\d{0,18})")
OBS = re.compile(r"BTE OBS (begin|room|camp|hand|stash|timber|failure|awake|lenses|motion) (-?\d{1,6})")
FAULTS = (
    ("save_hold", "BTE SAVE HOLD"),
    ("runtime_hold", "BTE HOLD"),
    ("access_violation", "EXCEPTION_ACCESS_VIOLATION"),
    ("gpu_crash", "GPU crashed"),
    ("device_removed", "DXGI_ERROR_DEVICE_REMOVED"),
    ("device_hung", "DXGI_ERROR_DEVICE_HUNG"),
    ("out_of_memory", "ran out of memory"),
    ("array_bounds", "Array index out of bounds"),
    ("assertion", "Assertion failed:"),
    ("ensure", "Ensure condition failed"),
    ("exception", "Unhandled Exception"),
    ("fatal", "Fatal error:"),
)
# Only fixed identifiers from the chapter and UE. Private paths, identifiers,
# addresses, command lines and arbitrary filenames never leave this process.
SYMBOLS = (
    "ABTEPlayer::PlayerTick", "ABTEPlayer::Frame", "ABTEOverlay::DrawHUD",
    "FBTERecords::Save", "FBTERecords::Resume", "FBTEFlow::Refresh", "FBTEFlow::Poll",
    "ABTEStudio::Present", "ABTEStudio::Illuminate", "ABTECoil::Stage",
    "UBTESound::Update", "FBTEVertexStream::Send", "UProceduralMeshComponent",
    "FProceduralMeshSceneProxy", "bte::World::homeAction", "bte::World::collect",
    "bte::Director::drive", "bte::Director::track", "bte::Director::updatePrompt",
    "bte::ui::Layout::render", "bte::art::islandEffects", "bte::art::cove::crate",
)
FILE_LINE = re.compile(r"\b(BTE(?:Game|Studio|Records|Devices|Overlay|Sound|Coil|Pursuit|"
                       r"World|Framing|Director|Screen|Passages|Shipwright|Archive|Scenery|"
                       r"Contact|Hardware|Performance|Movement)|ProceduralMeshComponent)"
                       r"\.(cpp|h):(\d{1,6})\b")


def read_text(path, limit):
    data = detached(path, limit)
    codec = "utf-16" if data.startswith((b"\xff\xfe", b"\xfe\xff")) else "utf-8-sig"
    try:
        return data.decode(codec), digest(data)
    except UnicodeError:
        raise Hold("unreadable or incomplete text evidence") from None


def diagnostics(text):
    folded = text.casefold()
    faults = [tag for tag, key in FAULTS if key.casefold() in folded]
    frames = []
    for line in text.splitlines():
        symbols = [key for key in SYMBOLS if key in line]
        location = FILE_LINE.search(line)
        if symbols or location:
            frame = {"symbols": symbols, "location": location[0] if location else None}
            if frame not in frames:
                frames.append(frame)
            if len(frames) == 12:
                break
    return faults, frames


def crash_report(path):
    raw, sha = read_text(path, 8*1024*1024)
    require("<!DOCTYPE" not in raw and "<!ENTITY" not in raw, "unexpected XML declarations")
    try:
        root = ET.fromstring(raw)
    except ET.ParseError:
        raise Hold("incomplete CrashContext XML") from None
    runtime = root.find("RuntimeProperties")
    require(runtime is not None, "missing Unreal crash properties")
    error = runtime.findtext("ErrorMessage") or ""
    stack = runtime.findtext("CallStack") or ""
    faults, frames = diagnostics(error + "\n" + stack)
    return {"sha256": sha, "fault_tags": faults, "recognised_frames": frames,
            "association": "supplied separately, confirm build and incident locally"}


@dataclass(frozen=True)
class Record:
    line: int
    direction: str
    slot: str
    generation: int
    room: int
    crc: str
    marker: int

    def matches(self, page):
        return (self.generation, self.room, self.crc, self.marker) == (
            page.generation, 14, page.crc, page.marker)


class Log:
    def __init__(self, path):
        raw, self.sha = read_text(path, 128*1024*1024)
        self.pages = []
        self.obs = []
        self.saves = []
        self.faults = {}
        self.frames = []
        slots = set()
        for line_no, raw_line in enumerate(raw.splitlines(), 1):
            line = raw_line.rstrip()
            if "BTE PAGE " in line:
                m = PAGE.search(line)
                require(m and m.end() == len(line), "malformed PAGE line")
                record = Record(line_no, m[1], m[2].upper(), int(m[3]), int(m[4]), m[5], int(m[6]))
                if self.pages:
                    require(record.direction == "write" and
                            record.generation == self.pages[-1].generation + 1, "mixed or missing journal events")
                self.pages.append(record)
                slots.add(record.slot)
            elif "BTE SAVED " in line:
                m = SAVED.search(line)
                require(m and m.end() == len(line), "malformed SAVED line")
                self.saves.append((line_no, int(m[2]), int(m[3]), int(m[4])))
                slots.add(m[1].upper())
            elif "BTE OBS " in line:
                m = OBS.search(line)
                if m and m.end() == len(line):
                    self.obs.append((line_no, m[1], int(m[2])))
            folded = line.casefold()
            for tag, word in FAULTS:
                if word.casefold() in folded:
                    self.faults.setdefault(tag, line_no)
            if self.faults and len(self.frames) < 12 and ("::" in line or ".cpp:" in line or ".h:" in line):
                for frame in diagnostics(line)[1]:
                    if frame not in self.frames:
                        self.frames.append(frame)
        require(len(slots) == 1 and "0"*32 not in slots, "missing or mixed chapter identity")
        self.slot = slots.pop()
        require(len([v for _, tag, v in self.obs if tag == "begin"]) <= 1, "multiple sessions in a log")
        require(all(y[1] == x[1]+1 for x, y in zip(self.saves, self.saves[1:])),
                "nonconsecutive save messages")

    def report(self):
        last = self.pages[-1] if self.pages else None
        return {"sha256": self.sha, "first_line_per_fault": self.faults,
                "recognised_frames": self.frames,
                "last_page": None if not last else {"line": last.line, "direction": last.direction,
                                                    "generation": last.generation, "room": last.room},
                "last_save_line_generation_room_revision": self.saves[-1] if self.saves else None,
                "last_observations_line_key_value": self.obs[-14:]}

    def link(self, page):
        # RecordPage logs the verified write before Witness observes the world.
        # Missing observations after a crash are not evidence of a failed write.
        if self.saves:
            _, gen, room, revision = self.saves[-1]
            if not self.pages or self.pages[-1].generation == gen:
                require((gen, room, revision) == (page.generation, 14, page.revision),
                        "last SAVED message disagrees with copied page")
            else:
                require(self.pages[-1].generation == gen + 1 and self.pages[-1].line > self.saves[-1][0],
                        "inconsistent final write messages")
        if not self.pages:
            return {"match": "generation, room and revision only, no PAGE checksum"}
        record = self.pages[-1]
        require(record.direction == "write" and record.matches(page), "last write does not match copied page")
        require(page.schema == 3, "legacy PAGE checksum can reflect a re-encoding")
        match = {"match": "write generation, room, CRC and marker", "write_line": record.line}
        after = [(n, value) for n, tag, value in self.obs if n > record.line and tag == "camp"]
        match["first_camp_after_write"] = after[0] if after else None
        match["fault_tags_after_write"] = [key for key, n in self.faults.items() if n > record.line]
        return match

    def link_resume(self, previous, page):
        require(self.sha != previous.sha and self.slot == previous.slot, "reused log or different slot")
        require(previous.pages and self.pages and self.pages[0].direction == "read"
                and self.pages[0].matches(page), "different or missing cold read")
        require(not self.faults, "resume log contains a hold or native error")
        before_write = self.pages[1].line if len(self.pages) > 1 else float("inf")
        values = {}
        for n, tag, val in self.obs:
            if n < before_write:
                values.setdefault(tag, val)
        for tag, expected in (("begin", 1), ("room", 14), ("camp", page.camp),
                              ("stash", page.stash), ("timber", page.timber)):
            require(values.get(tag) == expected, "missing or inconsistent resume observations")
        return {"match": "same slot and page, initial room, camp, stash and timber",
                "read_line": self.pages[0].line}
