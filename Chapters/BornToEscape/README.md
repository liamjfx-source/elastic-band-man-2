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

The first command checks the references and prints timed captions. The second constructs a new standalone recipient in an existing neutral parent outside this repository. An existing recipient, changed inputs or linked paths stop intake. The unchanged EB2 stretch planning header is copied into the recipient from the pinned checkout. Relative package paths for private dependencies remain unchanged in the recipient only. Game art and the camera belong in `/Game/BornToEscape/`.

## Portable timeline

```sh
mkdir -p PortableBuild
g++ -std=c++20 -Wall -Wextra -Werror -ISource/BornToEscape Tests/Timeline.cpp -o PortableBuild/Timeline
PortableBuild/Timeline > PortableBuild/Broadcast.json
cmp Assets/Broadcast.v1.json PortableBuild/Broadcast.json
```

No existing campaign entry point changes. Rollback is to leave this optional recipient unopened and select the unchanged existing build. Never copy its Saved directory to another game. No deployment or promotion.

## First interaction regression

From this directory, after creating PortableBuild as above, use GCC or Clang with C++20.

~~~sh
g++ -std=c++20 -Wall -Wextra -Werror -ISource/BornToEscape Source/BornToEscape/Core/*.cpp Tests/First.cpp Tests/FirstBoundary.cpp -o PortableBuild/First
PortableBuild/First
~~~
