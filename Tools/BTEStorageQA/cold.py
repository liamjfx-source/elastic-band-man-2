"""Run only the freshly built portable trial in self-created temporary journals."""
from pathlib import Path
import stat
import subprocess
import tempfile

from intake import detached, ordinary_path, require
from journal import HOME, HOME_AT, compare, project

# Cut name -> generation that should remain visible, even with a flushed .part.
CUTS = {"craft": 2, "place-action": 2, "place-staged": 2, "place-published": 3,
        "place": 3, "place-frame": 3, "place-held": 3, "stow": 4, "move-preview": 4,
        "move-staged": 4, "move": 5, "retrieve": 6}
EVENTS = {2: "craft", 3: "place", 4: "stow", 5: "move", 6: "retrieve"}


def verify_page(data, generation, lit):
    page = project(data)
    require(page.schema == 3 and page.generation == generation, "wrong file or generation")
    require(HOME.unpack_from(data, HOME_AT)[8] == int(lit), "campfire changed")
    require(page.camp == (0, 1, 3, 5, 13, 13, 13)[generation], "kit or chest mismatch")
    expected = (4, 0, 0, 3) if generation == 1 else (
        (0, 1, 3, 3) if generation in (4, 5) else (1, 0, 3, 3))
    require(page.contents == expected, "unexpected contents or cost")
    if generation >= 3:
        pose = ((16.75, .5, 0.), 1) if generation < 5 else ((17., 0., 0.), 2)
        require(page.transform == pose, "wrong committed position or rotation")


def inspect(folder, point, lit):
    generation = CUTS[point]
    expected = {"First.bte", "Next.bte", "Owner"}
    pending = point.endswith("-staged")
    if pending:
        expected.add("pending.part")
    root, info = ordinary_path(folder / "FreshJournal")
    require(stat.S_ISDIR(info.st_mode) and {p.name for p in root.iterdir()} == expected,
            "unexpected set of journal files")
    _, lock = ordinary_path(root / "Owner")
    require(stat.S_ISREG(lock.st_mode) and lock.st_nlink == 1 and lock.st_size == 0,
            "missing or damaged owner marker")
    pages = [detached(root / name, 4096) for name in ("First.bte", "Next.bte")]
    newest = (generation - 1) % 2
    for i, data in enumerate(pages):
        verify_page(data, generation - int(i != newest), lit)
    require(compare(*pages)[2] == EVENTS[generation], "unexpected storage change")
    if pending:
        part = detached(root / "pending.part", 4096)
        verify_page(part, generation + 1, lit)
        require(compare(pages[newest], part)[2] == EVENTS[generation + 1], "wrong pending action")
        pages.append(part)
    return pages


def case(exe, folder, route, lit, point):
    fire = "lit" if lit else "out"
    stop = subprocess.run([exe, "write", point, route, fire], cwd=folder, timeout=60,
                          stdout=subprocess.DEVNULL)
    require(stop.returncode == 73, "writer did not reach the planned interruption")
    original = inspect(folder, point, lit)
    for _ in range(2):
        subprocess.run([exe, "read", str(CUTS[point]), "resume", fire],
                       cwd=folder, timeout=60, check=True)
        require(inspect(folder, point, lit) == original, "resume changed a journal file")


def trials(exe, directory):
    root, _ = ordinary_path(directory)
    require(root.name.startswith("bte-crate-"), "fresh probe directory required")
    count = 0
    for route in ("roof", "canal"):
        for lit in (False, True):
            for point in CUTS:
                with tempfile.TemporaryDirectory(prefix="cold-", dir=root) as tmp:
                    try:
                        case(exe, Path(tmp), route, lit, point)
                    except (ValueError, OSError, subprocess.SubprocessError):
                        print(f"Interrupted trial failed at {point}, route={route}, fire={lit}", flush=True)
                        raise
                count += 1
    print(f"Portable journals passed {count} controlled exits and {count * 2} fresh-process reads.")
