"""Consume format_contract's ten synthetic records over a pipe."""
import sys

from intake import require
from journal import compare, project


def check(stream):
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


if __name__ == "__main__":
    try:
        check(sys.stdin)
    except ValueError:
        raise SystemExit("HOLD - codec projection did not match the test sequence")
