# Born to Escape · private UE 5.9 runbook

This is a separate **Win64 Development** candidate. Run only when the native owner has a free machine. The main game does not discover this chapter. The isolated workflow creates a new project, one map and a separate game mode. There are no edits to a host project, launchers or player saves. Nothing in this runbook merges, cooks, publishes or promotes the candidate.

First gate — **watch or skip the news, free the cuff, disable the workshop camera, quit and cold resume in the workshop**. Use [the route guide](Controls.md) for the exact gestures and later gates. A cloud rehearsal cannot substitute for this gate.

## Inputs and isolation

Use a new short local path with no junctions or project ancestors. Leave every existing project, build and profile in place. Run one operation at a time under the machine's normal physical-memory and system-commit safeguards. On a guard stop, preserve that attempt and its logs. Do not lower a threshold or run a second copy alongside an active game.

1. Use the handoff's source ZIP with its separately recorded SHA-256, Git commit and tree. It contains just the standalone source directory and two unchanged headers from the pinned repository. A direct isolated checkout at the exact commit also works if it has LF endings, including those headers. Do not use a floating branch tip. Do not compile the project in the source packet.
2. Put the four original Library exports, under their exact names, in a private reference folder. [Intake.v1.json](../Assets/Intake.v1.json) pins the latest corrected PDF, paired ZIP, opening specification and recorded news. Keep the paired ZIP zipped. This folder never becomes game content.
3. Use the existing approved detached **31-file** hero export. Its root must contain the relative `Content\Characters\ClassicCoil\...` paths from Intake. No project file, manifests, unrelated finishes, maps or saves under this root. Copy only those authorised **original** packages to that detached export if needed. No migration, rename, resave or substitute. The six town-specific material overlays are not needed. The chapter uses the original single `M_Classic` slot. The installed ACLPlugin supplies the two compression assets pinned in [Native.v1.json](../Assets/Native.v1.json).
4. Keep **BornToEscape-Media02.zip** intact. Size 26,579,898 bytes. SHA-256 `231c3c3560b8e8e71e9ea7d097e5d7bf1e4baca74a8612cec5aee2e187feec3c`. It contains 54 original maps, 42 effects or ambience tracks, Arthur's invitation and the technician's recording. The owner recording stays separate. Never put these private inputs, audio, logs, generated packages or the donor into a pull request.
5. Use the existing Windows UE 5.9 toolchain and its PythonScriptPlugin, EditorScriptingUtilities, SequencerScripting, ACLPlugin and ProceduralMeshComponent. Use an external standard Python 3.12 for preparation and checks. No Python add-ons or network downloads are needed. Use the editor's own Python only for authoring and the audit.

## Prepare a fresh recipient

These PowerShell examples assume a neutral `D:\BTE-QA` directory, a pre-existing private Inputs folder, and space-free paths under that root. Replace the example root, engine path and the three marked values with the ones from the handoff. Keep `$Packet`, `$New` and `$Logs` separate. Never paste receipt hashes from untrusted files inside the ZIP.

~~~powershell
$ErrorActionPreference = 'Stop'
$QA = 'D:\BTE-QA'
$UE = 'C:\Program Files\Epic Games\UE_5.9'
$SourceZip = "$QA\Inputs\BornToEscape-Source-AH.zip"
$SourceHash = 'REPLACE_WITH_HANDOFF_ZIP_SHA256'
$Revision = 'REPLACE_WITH_HANDOFF_COMMIT'
$Tree = 'REPLACE_WITH_HANDOFF_GIT_TREE'
$Packet = "$QA\Source01"
$New = "$QA\R01"
$Logs = "$QA\Logs01"
$Ref = "$QA\Inputs\References"
$Hero = "$QA\Inputs\Hero"
$Media = "$QA\Inputs\BornToEscape-Media02.zip"
$Project = "$New\BornToEscape.uproject"
$Build = "$UE\Engine\Build\BatchFiles\Build.bat"
$Cmd = "$UE\Engine\Binaries\Win64\UnrealEditor-Cmd.exe"
if ($QA -match '\s') { throw 'Use a short space-free QA path for these examples' }
foreach ($dest in @($New,$Packet,$Logs)) {
    if (Test-Path -LiteralPath $dest) { throw "Keep existing attempt $dest" }
}
if ((Get-FileHash -LiteralPath $SourceZip -Algorithm SHA256).Hash -ne $SourceHash) { throw 'Different source' }
if ((Get-FileHash -LiteralPath $Media -Algorithm SHA256).Hash -ne '231c3c3560b8e8e71e9ea7d097e5d7bf1e4baca74a8612cec5aee2e187feec3c') { throw 'Different media' }
New-Item -ItemType Directory -Path $Logs | Out-Null
Expand-Archive -LiteralPath $SourceZip -DestinationPath $Packet
$Code = "$Packet\Chapters\BornToEscape"
Set-Location -LiteralPath $Code
py -3.12 -B -S Tools\packet.py --commit $Revision --tree $Tree
if ($LASTEXITCODE -ne 0) { throw 'Source packet' }
py -3.12 -B -S Tools\stage.py --library $Ref --hero-export $Hero --out $New
if ($LASTEXITCODE -ne 0) { throw 'Staging' }
py -3.12 -B -S "$New\Tools\prepare.py" --archive $Media
if ($LASTEXITCODE -ne 0) { throw 'Private preparation' }
~~~

For a direct Git checkout verify `git rev-parse HEAD` and `git rev-parse 'HEAD^{tree}'` instead of extracting or calling packet.py. Then run the two preparation commands from the standalone chapter directory. Keep git, generated data and the recipient separate. Any mismatch is a hold. Never repin or normalise an input to bypass the gate.

Expected `PrivateIntake\stage.json` has 145 file records. The 109 public files plus [their manifest](../Assets/Recipient.v1.json) account for 110. The remainder are two unmodified shared headers, 31 private hero packages, one original WAV and one generated reporter caption file. `PrivateIntake\ready.json` covers the 105 prepared files including all three performances, their timing and speech envelopes. No private reference art enters the runtime.

## Build and author once

Use the same versions for both targets. The module uses C++20 with unity and PCH disabled. Use the native owner's serial guard wrapper for each invocation. Preserve process exits and logs. If a source adaptation is needed keep the stopped tree and send the first concrete compiler diagnostic or exception back to the chapter owner. Bind any approved change to a new revision and prepare a fresh recipient. Do not patch the donor or suppress an audit.

~~~powershell
foreach ($target in @('BornToEscapeEditor','BornToEscape')) {
    & $Build $target Win64 Development "-Project=$Project" -WaitMutex -MaxParallelActions=1 -NoHotReloadFromIDE
    if ($LASTEXITCODE -ne 0) { throw "Build failed $target" }
}
function Invoke-BornAuthorPass([string]$Phase,[string]$Result,[string]$Marker) {
    $logFile = "$Logs\$Phase.log"
    $receipt = "$New\PrivateIntake\$Result.json"
    if ((Test-Path -LiteralPath $logFile) -or (Test-Path -LiteralPath $receipt)) { throw 'Keep the prior attempt' }
    $opts = @($Project,"-ExecutePythonScript=$New\Tools\$Phase.py",'-unattended','-NoSplash',
              '-NoSound','-NoP4','-NullRHI',"-AbsLog=$logFile")
    $job = Start-Process -FilePath $Cmd -ArgumentList $opts -WorkingDirectory $New -Wait -PassThru
    if ($job.ExitCode -ne 0 -or !(Test-Path -LiteralPath $receipt) -or
        !(Select-String -LiteralPath $logFile -SimpleMatch $Marker -Quiet)) { throw "Incomplete $Phase" }
}
Invoke-BornAuthorPass 'author' 'author' 'BTE author pass.'
Invoke-BornAuthorPass 'audit' 'cold' 'BTE COLD AUDIT complete.'
py -3.12 -B -S "$Code\Tools\attest.py" --recipient $New
if ($LASTEXITCODE -ne 0) { throw 'File or report mismatch' }
~~~

Use **two separate full editor processes** with ExecutePythonScript. The second process opens the saved map cold. Neither authoring nor the audit requires a rendered game. Review both logs for editor errors in addition to checking the markers. The external Python command reads back the actual recipient against the trusted source directory. Record its summary and the hashes of the four JSON receipts. Keep the receipts private.

| Check | Required result |
|---|---|
| Package set | 125 authored packages and 31 unchanged character packages. All 156 roots accounted for. No other game references. Two exact installed ACL dependencies. |
| Character | Original mesh and material, 47 bones, right finger chains, six original morphs, 15 matching clips. No facial additions. |
| Art and audio | 54 textures with the correct sizes, compression and colour spaces, 23 materials, 45 sound waves with the right lengths and loop flags. |
| Cinema | One `BTE_Director` CineCameraActor, one bound lens, one cut track, one sequence, a linear HDR target. Seven driven channels each contain 468 keys. 4,500 display ticks at 100 Hz. |
| Map | `/Game/BornToEscape/Maps/FollowTheLights`. The saved map holds the director. **Rooms are constructed at runtime.** An empty editor view does not establish a gameplay failure. |

The report attests only to receipt consistency and files. It does not measure native graphics. Material compilation and the dynamic monitor feed must be checked with actual graphics.

## Observe native play

After the audit passes, run a standalone client with sound and D3D12. Use `-game` with the independent project and exact map. PIE prefixes, network play and the parent project's identity are intentionally rejected. Do not add `-NullRHI` or `-NoSound`. A non-shipping `-BTEObserve` adds event and journal observations only. It does not steer the character, unlock rooms, remove penalties or create test rewards.

~~~powershell
function Start-BornObservation([string]$Take) {
    if ($Take -notmatch '^[A-Za-z0-9-]+$') { throw 'Invalid take' }
    $logFile = "$Logs\$Take.log"
    if (Test-Path -LiteralPath $logFile) { throw 'Choose a new take' }
    $opts = @($Project,'/Game/BornToEscape/Maps/FollowTheLights','-game','-windowed',
              '-ResX=1280','-ResY=720','-d3d12','-NoSplash','-NoP4','-BTEObserve',"-AbsLog=$logFile")
    $job = Start-Process -FilePath $Cmd -ArgumentList $opts -WorkingDirectory $New -Wait -PassThru
    if ($job.ExitCode -ne 0) { throw 'Incomplete native session' }
}
Start-BornObservation 'first'
~~~

First launch should go directly to the news. Later use **New** for a fresh journey or **Play** on the intended chapter slot. The picker shows room and time. Do not advance to the next room on an observation resume. Use Pause → Exit and confirm. Wait for process exit before launching a new one.

Check `BTE COIL 47 bones 15 clips`, `BTE Sound 45 assets`, `BTE MOUNT` and a new-slot `BTE SAVED` followed in the next process by `BTE READ`. Treat `BTE HOLD`, `BTE SAVE HOLD`, missing media, material failures, ensures or fallback assets as an incomplete session. Use one unique log for each actual play and cold read.

~~~powershell
# After the first camera shutdown and exit, select that same chapter on the next launch.
Start-BornObservation 'first-resume'
py -3.12 -B -S "$Code\Tools\receipt.py" --run "$Logs\first.log" --resume "$Logs\first-resume.log" --goal first --film full
if ($LASTEXITCODE -ne 0) { throw 'Workshop evidence incomplete' }
~~~

Collect these additional runs independently. Use the actions in [Controls.md](Controls.md) and pass the corresponding filenames. Stop after the specified marker. The observer intentionally checks particular routes so a different valid playthrough may require a separate take. It compares slot, sequence, room, milestone and a checksum of the complete canonical record.

| Run and resume log names | Required route | Additional receipt.py flags |
|---|---|---|
| `skip`, `skip-resume` | New, Skip after the film appears, direct workshop, lens down, quit in workshop | `--goal first --film skip` |
| `roof`, `roof-resume`, `roof-resume2` | New, watch the full film, complete all 14 exercises in one visit, every lab test including laser switch and trolley, both arms, skyline, final lens, wave, invitation, boat, sleep, extension and shelter | `--goal roof --film full --training --upgraded` and two `--resume` arguments |
| `canal`, `canal-resume` | New, Skip, go directly to the workshop, complete all labs and both arms, take the lower route, close and reopen the shop shutter, finish the bridge, boat and first night | `--goal canal --film skip` |

~~~powershell
py -3.12 -B -S "$Code\Tools\receipt.py" --run "$Logs\skip.log" --resume "$Logs\skip-resume.log" --goal first --film skip
if ($LASTEXITCODE -ne 0) { throw 'Skipped opening evidence incomplete' }
py -3.12 -B -S "$Code\Tools\receipt.py" --run "$Logs\roof.log" --resume "$Logs\roof-resume.log" --resume "$Logs\roof-resume2.log" --goal roof --film full --training --upgraded
if ($LASTEXITCODE -ne 0) { throw 'Roof and settlement evidence incomplete' }
py -3.12 -B -S "$Code\Tools\receipt.py" --run "$Logs\canal.log" --resume "$Logs\canal-resume.log" --goal canal --film skip
if ($LASTEXITCODE -ne 0) { throw 'Canal and settlement evidence incomplete' }
~~~

### What requires human evidence

* Capture a short continuous section from the glass wave to player control with the actual approved Coil and sound. Check the woven head, black mouth and red lips, absence of eyes, nose or other facial features, trainers, original material, bright silhouette, open palm and the matching wave on the bridge. Check for clipping, floating and incorrect hand targets. Never fix a pose by editing the donor mesh.
* Inspect the news once in real time. The original 45 s performance has 18 captions across 11 camera beats. The signal at 30.15 s, three-line banner at 35 s, monitor beginning at 38.7 s and handover at 45 s must line up. Check the monitor for a live image and the audio for duplication. Review rain, machinery, protest, shadows, reflections, family-friendly intensity, the technician's tape, Arthur's invitation and dawn.
* Capture one held mechanism under repeated load, a miss and a recovery, the camera shutdown, arm and finger work, the giant sling, both escape routes, bridge cables, the welcome, the crossing and the tent after restart. Use physical keyboard and controller. Review the resizable text, hints, reduced motion, tap option and lost-focus behaviour. A real touch-device result and an iPad performance assessment remain separate.
* Record CPU, GPU, frame times including transitions, memory, available physical memory and system commit. Compare the default and lighter modes at the same view, including the bridge crowd and island. Report any sharp transition stalls. No mobile or desktop performance figure follows from the portable mesh counts.

## Recovery and rollback

Only `FPaths::ProjectSavedDir()/BornToEscape/LocalV2/<32 hexadecimal digits>/` belongs to this chapter. `First.bte` and `Next.bte` alternate. Current records are version 3, 1,102 bytes. Version 2 at 1,095 bytes is readable. The zero-length `Writer.lock` marker may remain after exit. The OS lock owns the session. Never remove that marker, replace an existing save, hand-edit a page or import another game's record.

For a separate fault check only, add `-BTETestStopBefore=2` to a new development journey with a fresh log. Wait for generation 1 and then make another checkpoint change. The test hook stops an automatic second write after validating a unique temporary file and before publication. Check the warning and leave explicitly without the new changes. Reopen without the flag. Generation 1 should load. Make another ordinary save and cold resume. Keep the deliberate fault out of all clean receipts. Test loss of focus during drawing, practice return, a second wrist tie and chest relocation in separate throwaway chapters. Confirm the safe positions, one chest, contents and stock.

If any gate fails, keep the detached recipient and its receipts for inspection. Do not restart or edit any active game. Rollback consists of leaving this isolated candidate unused. All existing maps, game data, controls, saves and launchers remain available unchanged.

## Future integration boundary

No main-game flag is enabled. The level uses local metres in the simulation, converted to UE centimetres at the scene boundary. `Core` owns input interpretation, collision, projectiles, restraints, routes and the journal. `Runtime` binds the approved rig, cameras, sound, player and HUD. `Stage` supplies visual geometry, contact poses, lighting cues and scene groups. The visible procedural meshes deliberately have no competing physics body. The simulation's swept collision and supports are authoritative. Only the original targeting and pose headers are shared, copied by hash.

A later host integration needs its own explicit new-adventure opt-in, surveyed world connection, one control and clock owner, and a reviewed handover of the chapter's completion and plot. Neither private town positions nor legacy profiles are inferred here. Do not copy this module over a live character, add the map as a startup override in the parent, import global input settings or splice the chapter journal into a wallet. Existing profiles must continue to bypass the chapter.
