"""Consume format_contract's synthetic records and exercise the independent pair checker."""
import argparse
from pathlib import Path
import subprocess
import sys
import tempfile
import zlib

import cold
from intake import ordinary_path, require
from journal import compare, project


def check_reader(reader, buffers):
    def trial(pages, generation=None):
        raw = "".join(p + "\n" for p in pages).encode("ascii")
        result = subprocess.run([reader], input=raw, capture_output=True, timeout=20)
        if generation is not None:
            expect = f"Both records round-trip. Journal selects generation {generation}"
            require(result.returncode == 0 and result.stdout.decode("ascii").strip() == expect
                    and not result.stderr, "reader did not return the newest canonical record")
        else:
            require(result.returncode == 1 and not result.stdout and result.stderr.startswith(b"HOLD - "),
                    "reader did not decline an invalid pair")

    lines = [b.hex() for b in buffers]
    for i, (old, new) in enumerate(zip(lines, lines[1:])):
        trial([old, new], 42 + i)
        trial([new, old], 42 + i)
    a, b, c = lines[:3]
    # A v3 page with a resealed CRC but an impossible story. This tests what
    # the limited storage projection deliberately cannot prove on its own.
    body = bytearray(buffers[1][:-4])
    body[89:93] = b"\0" * 4  # no visited rooms
    broken = bytes(body) + zlib.crc32(body).to_bytes(4, "little")
    require(compare(buffers[0], broken)[2] == "craft", "synthetic projection drifted")
    rejects = [[a], [a, a], [a, c], [a, b, c], [a, b[:-2]], [a, "0"], [a, "z0"],
               [a, ""], [a, "01"*4097], [a, b[:-2] + f"{buffers[1][-1] ^ 1:02x}"],
               [a, broken.hex()]]
    for pages in rejects:
        trial(pages)
    print(f"Pair reader: {2*(len(lines)-1)} valid orders and {len(rejects)} rejection cases agree.")


def check_journal(exe):
    points = ("craft", "place-staged", "place-published", "place", "stow", "move-staged", "move", "retrieve")
    scratch, _ = ordinary_path(tempfile.gettempdir())
    with tempfile.TemporaryDirectory(prefix="bte-crate-", dir=scratch) as root:
        for lit in (False, True):
            for point in points:
                with tempfile.TemporaryDirectory(prefix="cold-", dir=root) as folder:
                    cold.case(exe, Path(folder), "synthetic", lit, point)
    print(f"Writer and Journal agree in {2 * len(points)} synthetic exits and {4 * len(points)} fresh reads.")


def check(stream, reader=None):
    records = []
    for line in stream:
        label, payload = line.split()
        records.append((label, bytes.fromhex(payload)))
    expected = "start craft place stow unchanged move retrieve stow other other".split()
    require([key for key, _ in records] == expected, "missing or out-of-order codec samples")
    for previous, current in zip(records, records[1:]):
        require(compare(previous[1], current[1])[2] == current[0], "storage transition mismatch")
    first, moved, roof = (project(records[n][1]) for n in (2, 5, 9))
    require(first.transform == ((16.75, .5, 0), 1) and moved.transform == ((17.25, .25, 0), 2)
            and moved.stash == roof.stash == 1 and roof.marker == 3 and roof.camp == 125,
            "placement, contents or roof mismatch")
    print("Codec projection: 10 synthetic pages and 9 storage comparisons agree.")
    if reader:
        check_reader(reader, [data for _, data in records])


if __name__ == "__main__":
    cli = argparse.ArgumentParser(description=__doc__)
    cli.add_argument("--reader", type=Path, help="local executable built from tests/check_pair.cpp")
    cli.add_argument("--journal", type=Path, help="local executable built from tests/journal_contract.cpp")
    args = cli.parse_args()
    try:
        check(sys.stdin, args.reader.resolve() if args.reader else None)
        if args.journal:
            check_journal(args.journal.resolve())
    except (ValueError, OSError, subprocess.SubprocessError):
        raise SystemExit("HOLD - codec projection did not match the test sequence")
