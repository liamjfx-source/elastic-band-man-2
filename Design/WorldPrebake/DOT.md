# Dot • V2-210C bounded Q01 preparation

**First native step** is the producer's `init` against the read-only original request. The first editor action is `index` on a new content-only project. Keep the whole-world survey off the stopped 16 GB host. No game launch is part of this guide.

[Decisions and limits](DECISIONS.md) · [Manifest](MANIFEST.json) · [Parent integration guide](../WorldResidency/DOT.md) · [Native gates](../WorldResidency/MEMORY.md)

## A. Inputs and safety

Use the exact #216 source head recorded in the shared register, stacked on #215 `f8fe93b55c2a2045b95da81fd8a88e1b43c374ee`. Extract all six sibling folders below with original bytes, including the manifests and documentation. Leave all previous working directories unchanged.

```text
Tools/DistrictStream     Tools/WorldResidency     Tools/WorldPrebake
Design/DistrictStream    Design/WorldResidency    Design/WorldPrebake
```

Use Windows, Python 3.11+ and the same installed UE 5.9 Editor-Cmd with Python Script Plugin, Editor Scripting Utilities and Geometry Scripting. Close unrelated editor sessions. Use short local private roots outside projects, Git and sync folders. No hard links, junctions, shared file copies, paid storage or transfers to public locations. The original project, D01 stage, Q01 request and all other private stages stay intact. Only private user-authorized machines with the original asset rights can hold any of this content.

**The independent OS guard remains required for every editor process.** Keep the stop floors of 1,310,720 KiB physical and 2,097,152 KiB commit and six minutes per process. Never lower them. Watch only the identified isolated child. Preserve logs on any stop. An internal launcher adds these conservative **authoring** limits on the producer.

| Scope | Proposed cap or gate |
| --- | --- |
| Local index | 12,000 asset packages, 16 GiB files, at least the copy size plus 4 GiB free disk. Allow separate room for editor caches. |
| Worker | 1 GiB of input files in total. At most 512 game packages per source closure and 192 MiB for any window plus the shared material. |
| Meridian commandlet | Up to four complete groups, 12,000 faces and 16 MiB decoded geometry combined. |
| Alpine commandlet | One real mesh per measurement or one small world per bake. At most 220,000 source faces. Original #215 cell and arrival gates still apply. |
| Per-process guard | Start with more than 4 GiB physical and 6 GiB commit available. Poll every 200 ms. Stop at 6 GiB peak working set or 6.5 GiB sampled private usage, either reserve or timeout. |
| Output | Exactly 198 meshes and 37 provisional maps plus their sidecars, up to 512 MiB excluding metadata. |

These are stop criteria, with no observed performance claim. Disk package sizes exclude runtime allocations. Sampling cannot guarantee capture of every short spike.

## B. Operator environment

Use these names for local paths. All new destinations are absent at first use.

| Variable | Purpose |
| --- | --- |
| `EBM_PB_SOURCE` | Verified directory containing the six original kit folders |
| `EBM_59_EDITOR_CMD` | Explicit UE 5.9 `UnrealEditor-Cmd.exe` |
| `EBM_PB_INTAKE` | Original untouched #215 Q01 stage with `request.json` and no survey receipt |
| `EBM_PB_STAGE` | New output directory for index, worker, shapes, evidence and schedule |
| `EBM_PB_BUNDLE` | Separate new destination for the private payload. On the recipient use the locally verified copy. |
| `EBM_PB_RECIPIENT` | New private recipient kit, on the larger machine only |
| `EBM_Q_PROJECT`, `EBM_Q_STAGE`, `EBM_D_STAGE` | On the recipient, a fresh full independent project, a new absent stage and the same approved D01 parent as described in #215 |

Run this common block at the start of each machine's session. Verify the source commit independently before running its Python.

```powershell
$ErrorActionPreference = 'Stop'
$SourceRoot = (Resolve-Path -LiteralPath $env:EBM_PB_SOURCE).Path
$Producer = Join-Path $SourceRoot 'Tools/WorldPrebake'
$Editor = (Resolve-Path -LiteralPath $env:EBM_59_EDITOR_CMD).Path
$Bundle = $env:EBM_PB_BUNDLE
function Get-PrebakeDigest {
    param([string]$Path)
    (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash.ToLowerInvariant()
}
function Invoke-PrebakeTool {
    param([string]$Folder, [string]$Tool, [string[]]$Arguments)
    & python.exe -B (Join-Path $Folder $Tool) @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Hold $Tool and preserve the private evidence" }
}
foreach ($Tree in @('DistrictStream','WorldResidency','WorldPrebake')) {
    $Manifest = Get-Content -Raw -LiteralPath (Join-Path $SourceRoot "Design/$Tree/MANIFEST.json") | ConvertFrom-Json
    foreach ($Entry in $Manifest.files) {
        if ((Get-PrebakeDigest (Join-Path $SourceRoot $Entry.path)) -ne $Entry.sha256) {
            throw "Unexpected source bytes in $($Entry.path)"
        }
    }
}
```

## C. Producer only

Use the first stock #215 intake with request SHA-256 `88b8359f5771ae6029ea2ad82d64cd700c9c45e56587dcb427d986067888eccd`. The digest is the default. The referenced independent project and D01 parent must still exist unmodified. Treat all donor data and any failed survey logs as read-only. Never point the commandlet at the donor.

```powershell
$Prep = $env:EBM_PB_STAGE
$Intake = $env:EBM_PB_INTAKE
function Invoke-PrebakeStep {
    param([string[]]$Arguments)
    Invoke-PrebakeTool $Producer 'prebake.py' $Arguments
}
Invoke-PrebakeStep @('init',$Prep,$Intake)
$Ticket = Get-Content -Raw -LiteralPath (Join-Path $Prep 'intake.json') | ConvertFrom-Json
$Ticket.jobs.Count
$Ticket.windows.Count
$Ticket.review
```

If that original intake cannot be read at its recorded paths, perform **only** the pristine #215 `stage.py init` on a new private copy of the same authorized sealed inputs. Do not start `survey`. Independently review the new request digest, all native inventory and the camera bytes. Supply `--request` and the reviewed digest to `prebake.py init`. No patched kit or partially accepted survey can substitute for these inputs.

Check all 37 original visual entries and the indexed C++ references. The index copies original loose asset packages locally for metadata only. No `.umap` gets copied. Its receiver must be the fresh `Index/EBMPrebake.uproject`. This is the first guarded editor command.

```powershell
Invoke-PrebakeStep @('index',$Prep,$Editor)
$Index = Get-Content -Raw -LiteralPath (Join-Path $Prep 'results/index.json') | ConvertFrom-Json
$Index.engine
$Index.edges
$Index.physical
```

Review the `/Game` closure, the 122 physical roots and dependency sizes. Inspect `attempts/index.json`, its log and CSV. Check `Worker/Content` contains only the audited input subset. A missing class, plugin mount, material, unsupported sidecar or unexplained redirect is a hold. Never copy the entire game or add a startup map to resolve a missing worker dependency.

Start one group and one source measurement. Each invocation defaults to **one** new process. A completed result can be resumed only through its matching run, attempt, output files, log and telemetry. `--jobs N` limits total new sequential commandlets launched by that invocation. It never increases the per-process load.

```powershell
Invoke-PrebakeStep @('far',$Prep,$Editor)
Invoke-PrebakeStep @('measure',$Prep,$Editor)
Get-Content -LiteralPath (Join-Path $Prep 'attempts/far/0000.json')
Get-Content -LiteralPath (Join-Path $Prep 'attempts/measure/0000.json')
```

After confirming headroom and the exact outputs, finish the remaining batches. Smaller waves can replace the counts below. These operations skip previously verified jobs. The Meridian groups can finish independently of the Alpine measurements once the index succeeds.

```powershell
Invoke-PrebakeStep @('far',$Prep,$Editor,'--jobs','161')
Invoke-PrebakeStep @('measure',$Prep,$Editor,'--jobs','37')
Invoke-PrebakeStep @('schedule',$Prep)
$ScheduleFile = Join-Path $Prep 'schedule.json'
$Projection = (Get-Content -Raw -LiteralPath $ScheduleFile | ConvertFrom-Json).projection
$Projection.stats
$Projection.arrival
$Projection.source_assets
```

Review **161 inherited cells, 547 preserved Meridian rows and 37 full native window rows**. Check the real source materials, palette and positions, 37 new costs, 24 active levels, 372 MiB detail allowance after reserving 12 MiB for fine trees, 40 MiB per cell, 48 MiB total proxy allowance and 195,000 proxy faces. A mandatory arrival over budget halts the schedule.

```powershell
$Schedule = Get-PrebakeDigest $ScheduleFile
Invoke-PrebakeStep @('window',$Prep,$Editor,'--schedule',$Schedule)
Get-Content -LiteralPath (Join-Path $Prep 'attempts/window/0000.json')
```

Review the first small map receipt and guard log. Then finish the remaining windows, run the fresh metadata check and inspect `results/cold.json` before sealing.

```powershell
Invoke-PrebakeStep @('window',$Prep,$Editor,'--schedule',$Schedule,'--jobs','37')
Invoke-PrebakeStep @('cold',$Prep,$Editor,'--schedule',$Schedule)
Get-Content -Raw -LiteralPath (Join-Path $Prep 'results/cold.json')
```

```powershell
Invoke-PrebakeStep @('seal',$Prep,$Bundle,'--schedule',$Schedule)
Get-PrebakeDigest (Join-Path $Bundle 'bundle.json')
```

Retain the printed digest independently. Only the following **private** payload is needed in addition to the usual authorized recipient inputs. Keep the original receipts, CSV files and logs separately for review.

```text
bundle.json
Content/WorldResidency/Q01/Far/SM_D01_S0000.uasset … SM_D01_S0160.uasset
Content/WorldResidency/Q01/Far/SM_Q01_V0000.uasset … SM_Q01_V0036.uasset
Content/WorldResidency/Q01/Cells/Q01_V0000.umap … Q01_V0036.umap
Associated exact sidecars, if present
```

**Stop here on the 16 GB host.** No generated world is playable or authorized for a cook. No receipt from this stage can replace a Q01 survey, pack, assembly or cold audit.

## D. Capable recipient only

Use an authorized higher-memory Windows host with the original private native setup, activated plugins and the exact editor build. Keep the transferred bundle read-only at one stable path. Re-run B. Set `EBM_PB_BUNDLE_SHA256` from the **separately retained** seal value. Preserve the original recipe, camera, stock #213 fit and D01 stage. Use separate locations for source, portable data, recipient kit, complete project and new recipient stage.

```powershell
$Pinned = $env:EBM_PB_BUNDLE_SHA256
$Recipient = $env:EBM_PB_RECIPIENT
$Project = $env:EBM_Q_PROJECT
$ParentStage = $env:EBM_D_STAGE
$Stage = $env:EBM_Q_STAGE
if ((Get-PrebakeDigest (Join-Path $Bundle 'bundle.json')) -ne $Pinned) { throw 'Wrong portable bundle' }
$Receipt = Get-Content -Raw -LiteralPath (Join-Path $Bundle 'bundle.json') | ConvertFrom-Json
$Receipt.camera
$Receipt.provenance.engine
Invoke-PrebakeTool $Producer 'recipient.py' @($Recipient,$Bundle,'--sha256',$Pinned)
$Kit = Join-Path $Recipient 'Tools/WorldResidency'
$Hints = @()
$Labels = @()
if ($Receipt.labels) { $Labels = @('--labels') }
function Invoke-ResidencySource {
    param([string]$Tool, [string[]]$Arguments)
    Invoke-PrebakeTool $Kit $Tool $Arguments
}
$KitRecord = Get-Content -Raw -LiteralPath (Join-Path $Recipient 'private-kit.json') | ConvertFrom-Json
$KitRecord.changes
Invoke-ResidencySource 'stage.py' (@('init',$Stage,$Project,$ParentStage,'alpine') + $Labels)
```

Review the private kit's two precise Python changes and its binding. The original #215 tools remain unchanged. Before the actual survey the adapter verifies the bundle and project identity, editor executable, camera bytes, source table, all geometry inputs and material dependencies. Any mismatch stops before the full load. Keep the independent guard running on the larger machine too. **Survey, clone, assemble and audit each require more than 16 GiB free physical and 18 GiB available commit at launch.** A 32 GiB total host is a planning candidate only.

```powershell
Invoke-ResidencySource 'stage.py' (@('survey',$Stage,$Editor) + $Hints)
$Survey = Get-Content -Raw -LiteralPath (Join-Path $Stage 'survey.json') | ConvertFrom-Json
$Survey.actor_count
$Survey.census
$Survey.exclusions
$Survey.top_packages
```

Follow [#215 sections 2 and 3](../WorldResidency/DOT.md) for **all** ownership review, service audit and permanent dependencies. Check 10,775 actors, 547 distinct Meridian owners, 3,577 reachable host packages, all private module scans and 122 physical roots. Review the protected fingerprints and the full source references. Keep roads, bridges, rail, lifts, terrain, water, services, lighting, atlas, characters, state and collision authoritative. No additional nominations apply to Alpine. Only on this full project can the original two reviewed FireSafety Hint diagnostics follow #215's narrow same-stage log procedure. There is no producer exception.

```powershell
Invoke-ResidencySource 'stage.py' @('propose',$Stage)
$RequestFile = Join-Path $Stage 'proposed.json'
$Proposal = Get-Content -Raw -LiteralPath $RequestFile | ConvertFrom-Json
$Proposal.selected
$Proposal.literal_pins
$Proposal.review
```

Verify exactly 37 table-derived windows. The original measure process runs again to provide independent recipient evidence. No shapes are supplied as fabricated measurements.

```powershell
$Approved = Get-PrebakeDigest $RequestFile
Invoke-ResidencySource 'stage.py' (@('measure',$Stage,$Editor,'--approve',$Approved) + $Hints)
Invoke-ResidencySource 'stage.py' @('plan',$Stage,'--approve',$Approved)
$PlanFile = Join-Path $Stage 'plan.json'
$Plan = Get-Content -Raw -LiteralPath $PlanFile | ConvertFrom-Json
$Plan.map
$Plan.stats
$Plan.rejected
$Plan.arrival
```

Review the real plan. It must have the original child path ending `_P02_Q01`, 198 cells and 584 items. No rejected window, unknown shared source or budget escape is permitted. The arithmetic prediction is 349 fewer direct persistent mesh references. Only the actual cold graph can establish this. Place no files under the recipient's Q01 destination before the import.

```powershell
$PlanHash = Get-PrebakeDigest $PlanFile
Invoke-ResidencySource 'pb_admit.py' @($Stage,'--plan',$PlanHash,'--bundle',$Pinned)
Invoke-ResidencySource 'stage.py' (@('pack',$Stage,$Editor,'--plan',$PlanHash) + $Hints)
```

Admission compares the genuine #215 plan with the provisional layout, rechecks the measurements and dependencies, and installs by one rename into the previously absent Q01 root. This step never copies the original 161 detail maps. Verify `pb_import.json`, 20 pack and 20 independent reopen receipts, plus all 198 cell records. The reopened 37 maps must have the real plan tag and original item IDs. Any variation in face count, source, tag, material, sidecar, transform, class, attachment, collision, visibility or closure is a hold. No original host or old stage is the destination.

Keep the independent guard throughout the following **separate** operations. Confirm each completed receipt before the next full-world load. If cook labels were enabled at intake, authorize only the original 122 solid/terrain entries.

```powershell
if ($Labels.Count -gt 0) {
    Invoke-ResidencySource 'stage.py' (@('labels',$Stage,$Editor,'--plan',$PlanHash) + $Hints)
}
Invoke-ResidencySource 'stage.py' (@('clone',$Stage,$Editor,'--plan',$PlanHash) + $Hints)
```

```powershell
Invoke-ResidencySource 'stage.py' (@('assemble',$Stage,$Editor,'--plan',$PlanHash) + $Hints)
```

```powershell
Invoke-ResidencySource 'stage.py' (@('audit',$Stage,$Editor,'--plan',$PlanHash) + $Hints)
$Graph = Get-Content -Raw -LiteralPath (Join-Path $Stage 'graph.json') | ConvertFrom-Json
$Graph.gates
$Graph.hard_pins
$Graph.static_mesh_reduction
$Graph.loose_mesh_bytes_reduction
```

Require every cold gate, all original service and physical ownership, 112 parked items, zero hard pins, exact direct reduction and smaller loose mesh files. Only after review resume [#215 section 4 onward](../WorldResidency/DOT.md) **with the derived `$Kit` and recipient `$Stage`**. In that PowerShell session use `Get-PrebakeDigest` for `Get-ResidencyDigest`. Retain the complete #215 catalog, overlay, preflight, cook, deployment and measurement requirements. No live release occurs here.

## E. Stops and rollback

- A producer operation with a completed verified receipt skips on the next batch invocation. A guard trip, interrupted write, unconfirmed process, wrong hash, unsupported asset or changed dependency is a stop. Keep its stage, command line, logs and measurements. Resolve the cause before a fresh isolated attempt. Never relaunch the stopped full-world survey on 16 GB, overwrite a file, transplant receipts or relax a gate.
- Any recipient mismatch rejects the payload. A failed or partially bound copy is quarantined. Preserve all previous versions and use a new destination if a corrected attempt is authorized. No source patch is applied to the original checkout, game or registered project.
- Rollback is to leave the new stages and candidate aside. Keep #208 playable and the original sealed D01, old Q01 attempts, camera, services, other drafts, maps, saves and profiles exactly as received. No art, logs, inventories, copied project data or generated artifacts go to Git or public storage.
- This is **source-only**. Astra performed no Unreal execution, tests, render, profiling, asset move or deployment. Dot owns native fitting and acceptance. No measured RAM saving, playable Q01 or phone performance is claimed.
