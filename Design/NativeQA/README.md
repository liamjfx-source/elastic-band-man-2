# V2-019A · Win64 QA for an existing EB2 world

This candidate implements the Windows build and evidence workflow in Game Plan chapters 03, 10, 11 and 13. Baseline source is PR #13, `a2d925da8b33662b528b8771c3397b3530a1fad9`. The private expanded levels, hero, launcher and machine are separate dependencies. No current Windows level has been inspected or verified by this source change.

## Select a build

1. Confirm the current Windows handoff, exclusive Unreal access and an intact rollback copy. Keep the previous launcher and build. Do not close another person's session.
2. Use the project for the selected candidate, including its actual source, generated packages, external actors, plugins, licensed packs and original hero. Supply the current map path from Unreal. For example, a file at `Content/Maps/Region/Level.umap` has package name `/Game/Maps/Region/Level`. Do not infer a path from a shortcut name. The tool rejects filesystem paths, URLs, file extensions and object suffixes.
3. Verify the game and Editor targets use UE 5.9 build settings. The public Game target now matches the Editor target at V8. An external `-ProjectFile` selects **its own** sources and targets. If that project still uses V5, review and port the target fix to a new development branch before packaging. No code is overlaid onto the latest native source.
4. Choose a short, local, access-controlled scratch folder with space for a complete staged copy, compiler products, cook and package. Create the folder first. Avoid cloud sync, junctions, reparse points and special shell characters. Each run gets a unique child. Use the current machine's authorized asset storage only.
5. In the checkout containing this script, run the [PowerShell commands in the root guide](../../README.md#test-or-package-an-existing-private-map). The `-CheckOnly` form reads files without writing to the project or launching Unreal. Pause if the selected map or hashes disagree with the handoff.

### Available runs

Using the same `$qa` parameters, run one command at a time.

| Command | Requested evidence |
| --- | --- |
| `.\Build-Unreal.ps1 @qa -CheckOnly -Package` | UE 5.9 metadata, required tools, package headers and SHA-256 values for the map and three character files |
| `.\Build-Unreal.ps1 @qa` | Isolated Editor compile, load of the selected level and type/skeleton checks for the existing mesh, walk and run |
| `.\Build-Unreal.ps1 @qa -RunTests` | Above plus the native EBM test report |
| `.\Build-Unreal.ps1 @qa -RunTests -Playtest` | Above plus a rendered, ordinary standalone player view from the Editor executable |
| `.\Build-Unreal.ps1 @qa -RunTests -Package -Playtest` | Isolated checks, cooked Win64 Development package, then a rendered launch of its default map |

Only the no-map source compile runs in the supplied checkout. Reserve that command for a clean working copy. The selected-map pipeline checks for active Unreal, EB2 and Live Coding processes before each native invocation and refuses to take over. It serializes its own runs in the current user session. It never stops another process.

## What the isolated build does

- Copies the selected project's `.uproject`, `Source`, `Config`, `Content`, `Build`, `Plugins`, `Platforms`, `Shaders` and `Resources` if present. The project-level save directory, old packages, binaries, intermediates and raw master folders stay behind. Project plugins are copied with their installed dependencies. Resolve external plugin or custom directory dependencies on the authorized machine first.
- Sets the selected level as `GameDefaultMap` and the explicit cook map only in the copy. Retains rendering, game mode and character cooking configuration. Projects that load additional levels dynamically need explicit cook coverage and separate travel tests. Review platform overrides and plugin dependencies before promotion.
- Uses the installed UE 5.9 Python Script Plugin and Editor Scripting Utilities on an offscreen rendered Editor. The checker loads the requested package, rejects redirected worlds or assets and verifies matching non-null skeletons. It does not generate, import or save a level. The rig's appearance, animation quality, texture assignment, map mode and route still need visual and gameplay review.
- With `-RunTests`, requires successful results for the four baseline combat, inventory, progression and recovery tests, plus every other returned test. Missing results fail the run even when Unreal exits with code zero.
- With `-Package`, uses Unreal Automation Tool's staged archive directly. A fresh launcher and non-empty PAK are required. A streamed SHA-256 manifest covers the archive, avoiding a fixed-name ZIP and its size limit.
- With `-Playtest`, launches a 1600 × 900 window and waits for normal exit. Packaged launch intentionally passes no map argument so the actual startup choice must agree with the selected level. The final log must identify that world and contain no explicit Woodland binding failure or fatal error. A matching log is evidence of loading only.

## Player review

Use a disposable save profile, ordinary controls and the original blue, red and yellow hero. Keep the test build private. In a Development console, use `Shot` for native screenshots, `stat unit` for game, draw and GPU timings and `stat fps` for frame rate. Capture an uncut player-view route and record resolution, device, renderer settings and representative frame times. No measurements are generated by the wrapper.

1. Start at camp. Check idle, walking, running, charge, release, landing, camera collision, zoom and orbit. Ensure ground clicks leave the hero in place.
2. Gather logs and three scrap, process a log into two timber, craft and equip the axe. Confirm tool effects, six skill values and the inventory before and after each step.
3. Fight, trigger a special, verify XP on hits, collect loot, heal and secure it at the shop. Check retreat, enemy reset, hospital recovery, retained XP and secured possessions.
4. Save using the candidate's in-game controls. Exit normally. Relaunch the **same** isolated executable and profile to test reload. A new script run creates another copy. Verify wallet, inventory, skill XP, equipment, health and secured loot. Keep this second launch's evidence separate.
5. Recheck the actual roof and shop entrance, nearby crossings, current atlas, building lighting and daylight transitions. Log unsupported features as failures or pending. A scripted fixture or repositioned screenshot cannot stand in for the continuous route.

For a second **packaged** launch, set `$run` to the exact private directory printed by the first invocation and use the same user-directory arguments. Confirm the initial save appeared in that private profile before repeating. Run only on the released host with no competing session.

```powershell
$run = 'D:\EB2QA\YOUR_RUN_ID'
$result = Get-Content -LiteralPath "$run\receipt.json" -Raw | ConvertFrom-Json
& (Join-Path "$run\Win64" $result.launcher) '-SaveToUserDir' "-UserDir=$run\Profile" "-abslog=$run\reload.log"
```

## Receipts and handoff

The script prints each private run directory. `receipt.json` records the selected map, engine version, package hashes, completed evidence fields, last phase and UTC times. A failed stage leaves an incomplete receipt. `inputs.sha256` identifies the exact staged inputs after the two temporary configuration edits. `world.json` identifies the rig and level. If requested, retain `Tests/index.json`, `package.sha256`, `Win64/`, `player.log`, native logs and captures privately. Compare the package manifest against the archived files before distributing an approved build. The player may create additional files during testing.

Record the selected Windows source revision, local differences, sanitized package and manifest hashes, authorized private receipt identifier, tested map, limitations and rollback commit on the review branch and live register. Inspect every disclosure first. Never commit raw receipts containing personal paths, private package lists or licensed content. [Dependency record](dependencies.json) lists the known inputs and explicitly unresolved fields. A completed receipt keeps gameplay unverified until independent native evidence is reviewed.

For rollback, leave the new run unpromoted and return to the previous verified shortcut. No map, config, old archive or shortcut needs restoring. Fix failed prerequisites on a new candidate and repeat with a fresh run directory.

## Portable verification

On a POSIX machine with Python 3 and PowerShell 7 on PATH, run

```sh
python3 -B Tests/test_build_native.py -v
```

The suite executes the actual PowerShell orchestration against disposable stand-ins and checks a mocked Editor API. The six Python asset checks also run without PowerShell. All native process tests skip when the required POSIX harness is unavailable. Native Unreal, Win64 batch quoting and packaging still require a Windows run.
