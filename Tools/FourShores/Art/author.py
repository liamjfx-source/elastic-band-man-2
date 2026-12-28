"""Create the original FS01 Unreal mesh sources. No imports from an existing game."""

from pathlib import Path
import sys
import layout
import relief
import skyline
import undercity
import proms
import coast
import west
import east
import streets
import buildings
import island
import vistas
from surfaces import scene


def emit(output):
    # Everything is authored in a fresh process, making the fixed art seed local.
    for module in (coast, west, east, streets, buildings, island, vistas):
        module.build()
    relief.margin()
    skyline.connect()
    undercity.build()
    proms.build()
    return scene.emit(output, layout)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("author.py NEW_OUTPUT_DIRECTORY")
    emit(Path(sys.argv[1]))
