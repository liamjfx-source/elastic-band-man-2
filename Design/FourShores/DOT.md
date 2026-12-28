# V2-FS01 • Windows integration

Use exactly one fresh, isolated project pair on an idle Windows machine. This source has no dependency on an existing game, its private content, maps, editor state or user profile. Do not open a live project for this job. Do not run alongside a playtest or another native job. Leave all existing worlds, shortcuts, engine installations and saves where they are.

## Inputs and identity

- Use this draft's pinned source with Windows x64 Python 3.10 or later. No Python packages are needed. The supplied geometry snapshot was authored on CPython 3.12.14. Use the preassembled private source kit when byte-for-byte geometry intake is required. Platform math, text checkout and gzip versions can change the digest of a local rebuild. Keep a fresh source ticket for such a rebuild.
- Use Unreal Engine 5.9 with its Python Script, Editor Scripting Utilities and Geometry Scripting plugins for authoring. Use the 5.9 C++ toolchain for the separate walk copy only. No purchased content, map downloads or third-party shaders are needed.
- Content root is `/Game/FourShores`. The only map is `/Game/FourShores/Maps/FS01`. Authoring starts in the engine Entry map. The guarded copy switches the game map in the fresh project. The two project IDs differ.
- The repository source, generated inputs and optional walk stay under separate paths. Use short, new, physical paths outside any project. Do not overlay an existing extraction, use directory junctions or point the script at another game.

## 1 • Prepare once

From the pinned source checkout, the following is sufficient for a fresh build. Replace the example drive and UE root as needed. The parent directory must exist. Use a short path with no spaces for the project.

```powershell
py -3 -B Tools\FourShores\prepare.py D:\FS01Author
```

Alternatively, extract the supplied private kit to an unused directory. Its `FS01Author` directory is already prepared. Skip the preparation command and set the variable below to its actual location. Compare the archive hash with the private handoff before use. Do not open the authoring project interactively.

```powershell
$Author = 'D:\FS01Author'
$Walk = 'D:\FS01Walk'
$UE = 'D:\UE_5.9\Engine'
$Editor = Join-Path $UE 'Binaries\Win64\UnrealEditor-Cmd.exe'
$Runner = Join-Path $Author 'Kit\Bake\run.py'
Get-FileHash -Algorithm SHA256 (Join-Path $Author 'FS01.json')
Get-FileHash -Algorithm SHA256 (Join-Path $Author 'Input\World.json')
```

The preassembled hashes are in MANIFEST.json. The ticket covers the project descriptor, both configs, world table, guide and all staged scripts and walk source. Each FS01 buffer has its own expected length and SHA-256 in the world table.

## 2 • Author with the independent resource monitor present

Retain the native owner's independent host reserve. One editor commandlet at a time. Use a new monitor log for this project alone. The inner guard requires more than 4096 MiB available physical and 6144 MiB available commit at entry. Stop at or below 1280 MiB physical or 2048 MiB commit, at or above 6144 MiB peak working set or 6656 MiB private bytes, or at 360 seconds per process. The interval is 200 ms. Only the child started through that process handle can be stopped by this guard. Do not lower the reserve, disable the gate or close a user's game.

```powershell
py -3 -B $Runner --editor $Editor --until palette
if ($LASTEXITCODE -ne 0) { throw 'Stop at palette' }
py -3 -B $Runner --editor $Editor --until mesh_000
if ($LASTEXITCODE -ne 0) { throw 'Stop at the first mesh batch' }
py -3 -B $Runner --editor $Editor --until cold
if ($LASTEXITCODE -ne 0) { throw 'Hold the candidate' }
```

The last command resumes proven tasks and runs through the remaining mesh batches, map assembly and a separate cold reopen. A mesh process receives at most 28 meshes and 64000 faces. The map step must still hold all essential geography. The batch size is a staging bound, it cannot prove a host memory limit. There is one level with a persistent base. Only non-blocking street furniture, trim and similar detail are loaded on demand. No claim of full district streaming or mobile readiness follows from that design.

A successful step has an editor JSON receipt, coordinator stats, a counter CSV and an OK record under Records. Completed inputs and previous outputs are rehashed. If a process starts and fails, preserve the logs and project. Use a fresh extraction for another attempt after resolving the cause. An unstarted task can be resumed when headroom is available. Never discard an attempt marker to force a retry.

## 3 • Require the native evidence

Expected prebuilt input counts are in MANIFEST.json. The cold process checks the on-disk project hard dependency closure, zero pins to the optional nearby set, the material of each optional piece, actor tags and classes, assigned base meshes, triangle counts, pivots, scale, collision enablement, movement tags, marker set and spawn. Expect 477 game packages reachable from the persistent level including the level, 471 base mesh assets and five materials. Only content beneath FourShores should exist. A successful receipt is still subject to physical contact checks. Keep receipts and native logs private.

## 4 • Copy the proven content once and build the visitor

```powershell
py -3 -B (Join-Path $Author 'Kit\Bake\walk.py') $Walk
if ($LASTEXITCODE -ne 0) { throw 'Hold the cold copy' }
$Project = Join-Path $Walk 'FourShores.uproject'
& (Join-Path $UE 'Build\BatchFiles\Build.bat') FourShoresEditor Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Hold the editor target' }
& (Join-Path $UE 'Build\BatchFiles\Build.bat') FourShores Win64 Development "-Project=$Project" -WaitMutex
if ($LASTEXITCODE -ne 0) { throw 'Hold the game target' }
```

The walk copier requires the clean cold chain. It copies only the receipted packages, guide and dedicated module into the new project. It does not copy autosaves or engine cache state. The entry camera belongs to the visitor. Use the outer resource guard for builds and launch. On a clear host, the standalone editor game invocation is as follows.

```powershell
& (Join-Path $UE 'Binaries\Win64\UnrealEditor.exe') $Project /Game/FourShores/Maps/FS01 -game -windowed -ResX=1536 -ResY=1024 -NoSplash -NoSound
```

## 5 • Native review before any promotion

1. Check the game log for the exact map and mode and for material compilation failures, flipped surfaces, stale fallback fonts or missing nearby assets. Inspect the island spawn, gather log, mill door and ferry both ways with a real capsule. Obstruct each landing and verify a refused transfer leaves the actor on the original side. Walk both bridges, local paths, all ramps and the tall spiral.
2. Visit all 60 Bellford counters on the correct floor. Check door posts and pedestrian clearance, the F111 entrance, both mall galleries, hangar-free runway, public terminal and closed future gates. Confirm the four stamps, sample purchases, bag contents on return and an empty fresh session.
3. Check all eight Calderwick entrances, 16 distinct underground decks, the side ramps and lift exits. The guard accepts only a matched lower landing at −3050 cm. Walk down to −3950 cm and return. Check press and laboratory facades against the road and rail strips.
4. Press G then H to compare the airport-edition view against the approved private image. Compare the four shore profiles, Crown Bridge, upper railway, position of the clock, tent, sawmill, wheel, castle, ring and runway. Review skyline colour and glass, especially at night from the ground. Verify the fixed and optional moving views, junctions, wheel clearance and visibility of the same landmarks from the far bank. Keep fast camera views opt-in. Passenger services stay off.
5. Profile a cold launch, dense streets, both mall floors, approach to the spiral, rapid view changes, repeated returns and natural GC. Record process private and working set, commit, free physical, VRAM, frame times, optional mesh requests, pending loads and releases. Confirm at most two outstanding optional handles and 12 resident or pending pieces. A destroyed actor does not prove immediate asset reclamation. Measure the actual post-GC result.
6. Confirm the original playable project, map, saves and shortcuts remain untouched. Hold on any budget breach, bad contact, missing silhouette, compile error, hidden actor or leakage into another project. Native screenshots and approvals are still required. Record the specific input digest, build, result and any transposition. No unattended promotion, merge or deployment is authorised.

## Rollback and future fit

Close only the isolated session. Quarantine its two directories and records. No reverse patch, project reset or restore of an old save is required. The existing playable rollback is unchanged. This branch began at `d9c05423107ecd788f1c29ef9ad9746e66d75e17`. For a future host fit, retain `FS01_Anchor` and its ID, `FS01_Block` floor identity, door and lower-pair coordinates, timing data and geography. Survey actual clearances in a new candidate. Keep the existing game pawn, time, wallet, profile, mission and travel owners. Do not introduce the walk mode into the game, migrate trial credit, or activate any legacy destination using the old map's coordinates.
