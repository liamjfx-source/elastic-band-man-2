# Born to Escape

V2-BTE01 is an opt-in, independent Unreal 5.9 game project for chapter one. It starts from repository commit `d9c05423107ecd788f1c29ef9ad9746e66d75e17` on `ai/astra/eb2-born-to-escape`. Only this directory belongs to the branch. No existing project loads the module, maps or save data. Run neither authoring scripts nor build commands against an existing Unreal worktree.

## Development status

See [the live checklist](Docs/Status.md). During development, only the steps marked tested have execution evidence. The first slice is the broadcast, first reach, cuff release and practical ball launcher.

## Private inputs

Use an isolated checkout and Python 3.11+. Each input has an exact byte count and SHA-256 in [the intake manifest](Assets/Intake.v1.json). Store all four reference files under a private Library export directory. The two artwork files and assignment never enter the staged game. Only the user's recorded reporter and derived captions are required by the packaged runtime. The approved 47-bone Classic Coil is mandatory. Never replace it with a proxy or add facial features. Use a detached read-only export preserving the 31 listed Content paths from the approved donor. Exclude all other packages, saved data and maps.

Run from this directory.

```sh
python Tools/stage.py --library PRIVATE_REFERENCES
python Tools/stage.py --library PRIVATE_REFERENCES --hero-export DETACHED_EXPORT --out NEW_RECIPIENT
```

The first command checks the references and prints timed captions. The second constructs a new standalone recipient in an existing neutral parent outside this repository. An existing recipient, changed inputs or linked paths stop intake. The unchanged EB2 stretch planning and pose headers are copied into the recipient from the pinned checkout. Relative package paths for private dependencies remain unchanged in the recipient only. Game art and the camera belong in `/Game/BornToEscape/`.

## Portable timeline

```sh
mkdir -p PortableBuild
g++ -std=c++20 -Wall -Wextra -Werror -ISource/BornToEscape Tests/Timeline.cpp -o PortableBuild/Timeline
PortableBuild/Timeline > PortableBuild/Broadcast.json
cmp Assets/Broadcast.v1.json PortableBuild/Broadcast.json
```

No existing campaign entry point changes. Rollback is to leave this optional recipient unopened and select the unchanged existing build. Never copy its Saved directory to another game. No deployment or promotion.

## Portable campaign regressions

From this directory, after creating PortableBuild as above, use GCC or Clang with C++20.

~~~sh
make -s -j4 check
~~~

## Instrument room and materials

The same indexed stage geometry is available without an editor. This inspection exports the tracked state of actual interactions. It intentionally omits the private hero, broadcast video feed and Unreal post-processing. It cannot certify in-game image quality.

~~~sh
make -s -j4 inspect
python Tools/inspect_scene.py
python Tools/prepare.py --media-only PortableBuild/Generated
~~~

Use Python 3.12.14, NumPy 2.3.5 and Pillow 13.0.0 for the matching original media cache. The optional offscreen inspection also uses moderngl 5.13.0, glcontext 3.0.0 and EGL. Compare the generated media to Assets/Surfaces.v1.json and Assets/Foley.v1.json. The locally generated cache contains 54 material maps and 42 nonmusical effects or ambience files. To use this cache, pass `--voices EXTRACTED_DIRECTORY` as well. Use a preverified detached cache for any host with different floating-point or PNG output. It contains no character artwork or owner recording.

To inspect indirect light instead, put the cache's Surface01 directory under PortableBuild alongside the two .mesh files and run Blender 4.3.2 in a *new* empty background process, for example with `blender --background --factory-startup --python-exit-code 1 --python Tools/material_study.py -- bench station 960 64`. This is optional and the resulting file carries the renderer name. The source art and these review shots have separate purposes.

After private staging, extract the separately supplied `BornToEscape-Media01.zip` (25,253,560 bytes, SHA-256 `aa6a7e845e090524ae78ae8866a014bf97a191b7679e027448bdf1808641469e`) into a new private folder. It contains the 96 generated files plus `Arthur-Invitation-v1.wav` pinned in `Assets/Dialogue.v1.json`. Keep this and the original recording private. Run `python Tools/prepare.py --cache EXTRACTED_DIRECTORY` in the detached recipient. This verifies all source pins and the generated files, stages a 50 Hz speech envelope and copies the unaltered voice for a correctly named SoundWave import. The UE 5.9 Tools/author.py recipe builds the materials, media, empty test map and keyed camera once in the new project. Do not point an editor at this source checkout. Native integration instructions follow after the runtime is complete.

## Optional underground practice

After freeing the cuff, stand on the marked lift to the left and use its control. Every station is optional. The rising lift and Pause return leave the escape kit untouched. A save or recovery outside a lesson always resumes at a safe story checkpoint. A separate practice board records 14 demonstrations, never currency or XP. Wood, scrap, the practice stool and target status cannot become campaign rewards. These actions are introduced again on the route.

The Training suite enters and leaves using the same actions as a player. The full route tests include continuous runs and a separate run with reloads. Recovery creates a fresh two-slot journal under PortableBuild and launches two fresh readers. No installed game or profile is required for these tests.
