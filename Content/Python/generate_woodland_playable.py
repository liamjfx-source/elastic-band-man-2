"""Unreal Editor entry point for the separate native Woodland candidate."""
from pathlib import Path
import sys

SCRIPTS = Path(__file__).resolve().parent
if str(SCRIPTS) not in sys.path:
    sys.path.insert(0, str(SCRIPTS))

from generate_woodland_013d import generate

if __name__ == "__main__":
    generate(gameplay=True)
