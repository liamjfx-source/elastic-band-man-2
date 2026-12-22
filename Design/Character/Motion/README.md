# V2-012B · Elastic motion for the original hero

This source candidate targets UE 5.9 and Game Plan chapters 03, 10, 11 and 13. It authors seven editable, in-place animation sequences on the existing Elastic Band Man skeleton. It leaves walk, run, the private stretch prototype, the million-triangle master, maps, runtime bindings, capsule and camera alone. It requires no level. **Native baking, appearance, gameplay integration and hardware performance remain unverified.**

The public [manifest](manifest.json) records the required assets, protected preview and output names. Keep generated packages, imported content and full receipts in the authorised private project. The private package hashes can only be recorded on the machine that owns those files.

## What gets keyed

The solver reads the reference transforms and derives a forward axis from shoulder width and world up. Pelvis weight shift and spinal bend drive the torso. A two-bone solve leaves the ankles planted during ground poses and the wrists fixed in component space during the hanging loop. Extension changes the local translations of the forearm, hand, spine and supported twist joints. Hand size stays constant. The root remains unkeyed.

All sequences use 30 fps. Last frame numbers are inclusive.

| Sequence suffix | Last frame | Intended use |
| --- | ---: | --- |
| Idle | 90 | Loop breathing and shifting weight |
| Jump | 18 | Launch, tuck and hold the last airborne pose |
| Land | 12 | Compress on impact and settle |
| Hang | 45 | Loop the ledge hold with legs swinging |
| BandPing | 15 | Anticipate, strike at frame 5 and recoil |
| Mantle | 24 | Enter from the first Hang frame, release the hands and stand |
| Stretch | 38 | Wind up through 8, extend to 18 and spring back through 38 |

The stretch target is 1.87 times the starting shoulder-to-wrist distance at frame 18. It is calibrated to the timing of the separate private preview. Preserve that preview for comparison. These pose curves do not identify collision surfaces. A runtime adapter must align to the solved ledge, blend the hold into mantle, maintain foot contact on slopes, synchronise with charge and release and handle cancellations. Do not add a second input handler.

## Portable checks

From the checkout root with Python 3.10 or later run

```sh
python3 -m unittest discover -s Tests -p 'test_ebm_motion*.py' -v
```

The tests use synthetic skeletons with varied local axes, body proportions, scales and spine counts. They also use an editor stand-in to simulate incompatible skeletons, changed inputs, dropped translation keys, duplicate destinations, failed saves and invalid receipts. No Unreal binary, native asset, render or player input is involved.

## Native procedure for the authorised Windows host

1. Confirm the exclusive Unreal slot. Preserve the current map and launcher. Use a separate, built copy of the current project with the original approved 150k character, its shared skeleton and both locomotion clips already imported. Compare the original private archive with `Design/release-assets.json` when establishing provenance. The generator performs no import.
2. Copy the versioned `Content/Python/ebm_motion` and `Design/Character/Motion` directories into that staging copy. The Python Script Plugin and Editor Scripting Utilities must be enabled. Keep the generator files identical between runs.
3. From the staging root run the following PowerShell commands. Change the engine path if needed. Each invocation runs to completion before the next starts. The default mode is a read-only asset preflight. Each mode writes a fresh private JSON report to `Saved/EBMMotion`.

```powershell
$Editor = 'C:\Program Files\Epic Games\UE_5.9\Engine\Binaries\Win64\UnrealEditor-Cmd.exe'
$Project = (Resolve-Path .\ElasticBandManV2.uproject).Path
$Generator = (Resolve-Path .\Content\Python\ebm_motion\generate.py).Path
$PreviousMode = $env:EBM_MOTION_MODE
$MotionReports = @{}
try {
    foreach ($Mode in 'preflight', 'bake', 'verify') {
        $env:EBM_MOTION_MODE = $Mode
        $StartTime = [DateTime]::UtcNow
        & $Editor $Project -run=pythonscript "-script=`"$Generator`"" -unattended -nop4 -nosplash
        if ($LASTEXITCODE -ne 0) { throw "Editor failed in $Mode" }
        $Fresh = @(Get-ChildItem .\Saved\EBMMotion\Motion_v1_*.json |
            Where-Object { $_.LastWriteTimeUtc -ge $StartTime })
        if ($Fresh.Count -ne 1) { throw "Missing or ambiguous receipt for $Mode" }
        $Report = Get-Content -Raw -LiteralPath ($Fresh[0].FullName) | ConvertFrom-Json
        if ($Report.status -ne 'passed' -or $Report.mode -ne $Mode) { throw "Check $Mode receipt" }
        $MotionReports[$Mode] = $Fresh[0].FullName
    }
} finally {
    $env:EBM_MOTION_MODE = $PreviousMode
}
python ./Design/Character/Motion/check_receipts.py ($MotionReports['bake']) ($MotionReports['verify'])
if ($LASTEXITCODE -ne 0) { throw 'Motion package receipts differ' }
```

The script accepts an upright UE mannequin hierarchy with three to five consecutive spine joints, a neck, paired clavicles, arm and leg chains and positive uniform scale. It checks parent links and reference transforms against the mesh. It skips generation on a failed preflight. If a required track differs on the actual rig, record the difference before adapting the mapping.

The bake refuses existing targets. It checks the complete raw pose set before saving individual new packages. A later disk failure can leave a partial set. Retain its failure receipt and retry in another clean staging copy. The verify command evaluates compressed keys in a new process with the actual mesh and retargeting enabled. It rejects changed or unsaved inputs and outputs, unexpected keys, missing movement, incorrect timing or excessive pose error. If a retargeting policy suppresses limb translations, stop and inspect the staging rig. Do not change the original skeleton to force a pass.

The receipt comparison checks the two runs against this generator, the input fingerprint, exact saved package hashes, all clip counts, evaluation modes and measured reach. A successful comparison records agreement between the supplied reports. It cannot attest to the renderer or a gameplay session.

## Native acceptance and rollback

Inspect the generated sequences on the original skin in the Animation Editor. Check wrist roll, band and elbow distortion, feet, silhouette and bounds at full reach. Compare frames 0, 8, 18, 27 and 38 with the retained prototype. Check the frame-18 peak and recoil in a player-height capture. Runtime review then needs the existing-world movement controller, a real ledge, a blocked landing, early release, cancellation, recovery and combat while moving. Confirm the walk/run transitions, clip cooking and packaged playback on the selected native build.

Rollback is to the prior private project and launcher. The public branch starts at `a2d925da8b33662b528b8771c3397b3530a1fad9`. No native package is needed to revert the source change.
