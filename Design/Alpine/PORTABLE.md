# Railway checks on a development computer

These tests drive the C++ train clock, boarding, fare logic, map layout and geometry with the published railway data. The [Windows checklist](NATIVE.md) covers the engine build, actual character movement, rendering and player controls separately.

## Reproduce from Git

Use a fresh checkout with Git LFS, Python 3.11 or newer, a GCC-compatible C++17 compiler, NumPy, Pillow and SciPy. From the repository root in a POSIX shell, choose a new output directory outside the repository. No private project, Epic credentials or Fab downloads are required.

```sh
git lfs pull --include="Art/Alpine/Train/POLARIS-3091.glb"
work=$(mktemp -d)
cache="$work/Passenger"
python3 Tools/Alpine/rail_bed.py "$cache"
python3 Tools/Alpine/trial_surface.py "$cache"
python3 Tools/Alpine/rail_vehicle.py "$cache"
python3 Tools/Alpine/pack_forest.py "$cache"
python3 Tests/Alpine/run_portable.py "$cache" --jobs 2 --receipt "$work/checks.json"
```

The cache contains the terrain fitted to the line, its indexed triangle mesh, the converted POLARIS and a woodland stand. Keep [attribution and source information](SOURCES.md) with derivatives. Check the output after each command. Set `--jobs 1` on a small machine. Use a new name for every receipt. The runner builds each target into a temporary directory, keeps assertions on and checks the file hashes again after all tests.

To investigate a particular area, repeat `--case` with one name per option. The plain infrastructure and service fixtures use artificial tracks. Their survey versions also use the measured stations and gradients.

```sh
python3 Tests/Alpine/run_portable.py "$cache" --case infrastructure_survey --case survey --case transfer
python3 Tests/Alpine/run_portable.py "$cache" --help
```

## Reading the results

Each entry records the C++ source name, SHA-256, inputs, compiler settings and final console line. The checkout field gives Git HEAD when available. Compare the recorded file hashes if the checkout had local edits. Compiled binaries, user names, raw Windows logs and absolute paths are excluded. A nonzero return or missing receipt means the run needs investigation. Partial selections do not count as a full pass.

The ordinary `timetable` case advances the entire return with simulated time steps. Use [the wall-clock procedure](SERVICE.md) to run it in real time. Neither method renders a frame. For the private connection staging checks, use [the transfer tests](CONNECTION.md) with PowerShell 7. For Windows commands use the exact staged copy and its own manifest.

## 24 December 2026

The [33-case record](portable_checks_3f02957.json) identifies source `3f02957c7ab39feafd2d6411adb5a989426fcb3a`. All cases passed on GCC 14.2. The survey structure check examined 33,887 placements, 15,766 sleepers and 75,150 articulated half poses. The three generated files matched an independent new cache byte for byte. The 85 listed source inputs include all headers and inline files in the test include directories. The runner itself was added with this record. Use the listed checkout for the inputs and this revision of the runner for a historical comparison.
