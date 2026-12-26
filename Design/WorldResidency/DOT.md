# Dot • V2-210B private fit for UE 5.9

**Source handoff for [#210](https://github.com/liamjfx-source/elastic-band-man-2/issues/210), draft [#215](https://github.com/liamjfx-source/elastic-band-man-2/pull/215).** Begin with Q01 in a disposable Windows candidate. The package list, visual counts and memory gates must be established on the private machine. Keep #208 playable. Do not launch another expensive D01 comparison.

[Decision and ownership](ARCHITECTURE.md) · [Telemetry and release gates](MEMORY.md) · [Source manifest](MANIFEST.json) · [Policy](../../Tools/WorldResidency/POLICY.json)

## 1 • Inputs and isolation

- Use the exact source commit recorded in the PR and developer register, preserving LF. Include the sibling `Tools/DistrictStream`, its `Design/DistrictStream/MANIFEST.json` and this new kit. An export of only the branch diff omits required dependencies.
- Stack from #208 `d9c05423107ecd788f1c29ef9ad9746e66d75e17` through #211 `798e61e94f6517a924688578c92de60f6c9a2d4a` and Dot's #213 `4dd59d83544103c3ea02cee4d80c02cef195deee`. No merge or change to those branches. Keep #209 out. Copy the intended original or corrected #212/#214 camera set intact and record which one. Never run the lighting overlay on a Q fit. Compare with D01 using identical camera bytes.
- `EBM_Q_PROJECT` is an **independent complete private copy** of the Windows project after #213 native fit. Stop active sessions first. Use a short local root. Do not use hard-linked source, junctions into a donor, Home, a live project, a personal profile, V1 or an older playable project. Keep the original private stages, binaries, saves, maps and logs. No content needs to be uploaded.
- `EBM_D_STAGE` points to the **original read-only sealed pilot stage**, containing `plan.json`, `geometry`, `audit.json`, `freeze.json`, `DistrictStreamCatalog.inl`, `fit/inventory.json` and `fitted.json`. Desktop requires the registered D01 map digest `eee83ee6d40e8ab61fecd24bf2c63b5c1de5faa5e857a736d8c8b826bf868b5f` and native inventory `a8ff0c9dbbf76da6d72e8823a2d50d5a3e8417ca336696680a76fbfb04dae667`. Include the plan's original H01, D01, all 161 inherited cells, their original assets, native Zermatt packages and previously enabled project plugins in the copy.
- `EBM_Q_STAGE` is a new absent path outside the project, the previous stage, any Git repository and synchronized folders. `EBM_59_EDITOR_CMD` is the exact UE 5.9 `UnrealEditor-Cmd.exe`. Use Python 3.11+ and UE Python/Geometry Script from the donor. Close other editors and use the external OS guard throughout authoring. Full-map commandlets additionally check for over 8 GiB physical and 12 GiB commit available before starting. The guard must keep running independently.
- The copied project must already have the fitted #213 source. When comparing the applied overlay, only `EBMWorld.cpp` and `EBMZermattExposure.cpp/.h` can differ to accommodate the independent camera work. All three are hashed at init. Review the complete pre-existing fit line index and drift. Camera, game mode, atlas, movement, play state, UI, transport, shop and save files receive no new edits.

## 2 • Survey and nominate

Run from the source checkout. Define the four environment paths above. PowerShell blocks are separate review points.

```powershell
$ErrorActionPreference = 'Stop'
$Kit = (Resolve-Path 'Tools/WorldResidency').Path
$ParentStage = $env:EBM_D_STAGE
$Stage = $env:EBM_Q_STAGE
$Project = $env:EBM_Q_PROJECT
$Editor = $env:EBM_59_EDITOR_CMD
$Phase = 'alpine'
$Labels = @()
$TierReview = @()
$Hints = @()

function Get-ResidencyDigest {
    param([string]$Path)
    (Get-FileHash -LiteralPath $Path -Algorithm SHA256).Hash.ToLowerInvariant()
}
function Invoke-ResidencySource {
    param([string]$Tool, [string[]]$Arguments)
    & python -B (Join-Path $Kit $Tool) @Arguments
    if ($LASTEXITCODE -ne 0) { throw "Stopped at $Tool. Preserve the private output." }
}
$Manifest = Get-Content -Raw 'Design/WorldResidency/MANIFEST.json' | ConvertFrom-Json
foreach ($Entry in $Manifest.files) {
    if ((Get-ResidencyDigest $Entry.path) -ne $Entry.sha256) {
        throw "Unexpected source $($Entry.path)"
    }
}
Invoke-ResidencySource 'stage.py' (@('init',$Stage,$Project,$ParentStage,$Phase) + $TierReview + $Labels)
Invoke-ResidencySource 'stage.py' (@('survey',$Stage,$Editor) + $Hints)
$Survey = Get-Content -Raw (Join-Path $Stage 'survey.json') | ConvertFrom-Json
$Survey.census
$Survey.exclusions
$Survey.top_packages
```

Use `$Labels = @('--labels')` **before init** if explicit private cook roots are needed. The fastest loose Windows fit can omit this. The phone track requires a separately assembled, audited, sealed and fitted D02 using the original generation process. Point both input paths at that track and set `$TierReview = @('--phone-review',(Get-ResidencyDigest (Join-Path $ParentStage 'freeze.json')))` only after independent review. Never derive a mobile build by relabeling D01.

Every authoring step runs headless. The sealed common material is reused. Inspect the log and completion receipt after any nonzero exit. For **only** the same two reviewed historical FireSafety Hint diagnostics and otherwise complete output, set `$Hints = @('--reviewed-fire-log',(Get-ResidencyDigest $ReviewedLog))` using the actual log under this stage's `logs`. Repeat that same command. It checks the saved attempt, exit code, receipt, completion marker and exact diagnostic set before advancing. The next batch can use this same reviewed reference. Other errors, missing outputs or changed hashes are holds. Keep the failed file and log. Use a fresh clone and stage after an unconfirmed partial write. Do not edit a ledger to force a pass.

**Review the private survey.** Confirm the sealed 10,775-actor donor, protected signatures, roster, permanent physical dependencies, declared static installers, asset ownership and largest package groups. Read `assets`, `candidates`, `groups` and the original fitted `audit_lines`. Identify programmatic paths and Blueprint or subsystem ownership, especially chapter state, showroom pages and queues, shared material overrides, ride parts, rail, rescue paths, doors, lights and global actor scans. Preserve a private record of each exclusion.

```powershell
$Nomination = @()
Invoke-ResidencySource 'stage.py' (@('propose',$Stage) + $Nomination)
$PlanRequest = Join-Path $Stage 'proposed.json'
$Proposed = Get-Content -Raw $PlanRequest | ConvertFrom-Json
$Proposed.selected | Group-Object -Property region
$Proposed.rejected
$Proposed.literal_pins
$Proposed.review
```

For Q02/Q03 set `$Phase` to `park` or `regions` before starting a fresh copy and stage. The proposal is cumulative by region. For exclusions or specific additional Q03 nominations use `$Nomination = @('--nominations',$ReviewedPrivateFile)` before proposing. The private JSON needs `survey` equal to the exact SHA-256 of this `survey.json`, `exclude` as an array of actual actor names and `additional` as an array of approved records. Each additional record must copy `actor` from the candidate's `name` plus exact `tags`, `fingerprint` and `selector`, then provide a lowercase region, a nonempty `reason` and `reviewed_no_gameplay_or_loader` set to true. Empty tags require the same explicit review. The selector is derived from the actual parent and owner signature. All users must be eligible and in the same reviewed region. A single exclusion protects the entire source mesh. Verify private asset rights before any derivative work. Never submit the nominations, surveys or native art to this repository.

## 3 • Measure, plan and build the independent child

Read the proposed owners and line references first. For the first phase the selection must contain exactly the 37 visual entries from the live 159-row native table. No distribution of assets, table substitutions or approximate package guesses.

```powershell
$Approve = Get-ResidencyDigest $PlanRequest
Invoke-ResidencySource 'stage.py' (@('measure',$Stage,$Editor,'--approve',$Approve) + $Hints)
Invoke-ResidencySource 'stage.py' @('plan',$Stage,'--approve',$Approve)
$PlanPath = Join-Path $Stage 'plan.json'
$Plan = Get-Content -Raw $PlanPath | ConvertFrom-Json
$Plan.stats
$Plan.rejected
$Plan.arrival
$Plan.shared
```

Review the actual spatial bounds, recorded source bytes, proximity grouping, slot and actor names, repeated mesh users, reduced faces, mandatory arrival witnesses and rejected groups. Q01 expects 198 cells, 584 slots and a net reduction of 349 unique direct meshes. Keep every solid, service, road, water, rail and lift owner. The proposal and plan are separate hashes. No private packages have been changed so far.

```powershell
$PlanHash = Get-ResidencyDigest $PlanPath
$Steps = @('pack')
if ($Labels.Count -gt 0) { $Steps += 'labels' }
$Steps += @('clone','assemble','audit')
foreach ($Step in $Steps) {
    Invoke-ResidencySource 'stage.py' (@($Step,$Stage,$Editor,'--plan',$PlanHash) + $Hints)
}
$Graph = Get-Content -Raw (Join-Path $Stage 'graph.json') | ConvertFrom-Json
$Graph.gates
$Graph.static_mesh_reduction
$Graph.loose_mesh_bytes_reduction
$Graph.hard_pins
```

Measurements run eight source groups at a time. Packing uses ten cells per commandlet. Optional cook labels cover up to eight solid sources per process. Each complete batch is reusable by exact receipt. The three map steps run in distinct processes. `clone` preserves `pristine_child.umap`. `assemble` cold-opens only that duplicate. `audit` independently reloads and walks the saved graph, every cell and the extra installer roots. A failed graph or a missing drop target is a hold. Work on the next isolated extraction can continue without a renderer attempt.

The private Q map is the sibling of the original pilot ending in `_P02_Q01` through `_P02_Q03` or `_P02_Q11` through `_P02_Q13`, exactly `$Plan.map`. The new asset root `$Plan.root` is `/Game/WorldResidency/<revision>`. It contains `Far`, `Cells`, optional `Cook` and phone-only `Near`. Reused pilot levels remain in `/Game/DistrictStream/<D01 or D02>`. Do not delete their common material or repoint any H01 launcher.
## 4 • Seal, review and fit

```powershell
$AuditHash = Get-ResidencyDigest (Join-Path $Stage 'audit.json')
Invoke-ResidencySource 'catalog.py' @($Stage,'--audit',$AuditHash)
Invoke-ResidencySource 'overlay.py' @($Stage)
$Fit = Join-Path $Stage 'fit/inventory.json'
Get-Content -Raw $Fit
Get-Content -Raw (Join-Path $Stage 'fit/delta.patch')
```

Keep `sealed.json`, the generated catalog, `maps.txt`, `required.txt`, `excluded.txt`, `runtime_roots.txt`, all original and generated hashes, logs, request and per-cell receipts private. Review the three archive comparisons, any source drift and every changed line. The original H01 package gate, travel checks, services, save IDs, one clock and current private camera remain authoritative. Never bypass ambiguous anchors.

| Relative to `Source/ElasticBandManV2` | Exact fit scope |
|---|---|
| `DistrictStream/DistrictStreamAPI.h` and `DistrictStream/DistrictStreamSubsystem.cpp` | Window and canopy calls, member ownership, shared asset accounting, readiness, receipts, one observer. |
| `DistrictStream/DistrictStreamCatalog.inl` | Only this copy's private regenerated table, ticket, inherited plan tag and actual capture data. |
| `DistrictStream/WindowOwners.inl`, `LocalCanopy.inl`, `ResidencyWatch.inl` | Three new includes in that same directory. |
| `EBMZermattStaticRuntime.cpp` | Exact visual table handoff inside the original two-pass installer. |
| `AlpineRail/R48Forest.cpp` | Keep original filtered coarse instances and trunk blockers. Skip the world-sized fine layer only for the approved Q candidate. |

```powershell
$Reviewed = Get-ResidencyDigest $Fit
Invoke-ResidencySource 'overlay.py' @($Stage,'--apply',$Reviewed)
Invoke-ResidencySource 'overlay.py' @($Stage,'--verify')
$Ticket = Get-Content -Raw (Join-Path $Stage 'sealed.json') | ConvertFrom-Json
```

The application step reproduces the expected bytes, saves every overwritten file under `before`, checks every old file before replacing it and verifies the full module. A partial fit is never a playable candidate. Dot now compiles the same private **Development Editor then Development Game** targets as #213, one at a time, no Hot Reload or Live Coding. Retain source hashes, compiler output and exact binary signatures. Repeat `--verify` after both builds. Preserve native fixes on a separate branch if a private difference needs reconciliation. Never regenerate a receipt to obscure a mismatch.

## 5 • Private run sequence

Use [the measurement runbook](MEMORY.md). Preflight checks headroom and prints arguments only. Keep the original non-service #208 prerequisites, the corresponding native safety monitor, dedicated transient profile and isolated save root. Remove previous map names, pilot tickets and conflicting flags from the copied launch configuration. No live shortcut change. Do not mix the native static installer with an additional terrain preview.

```powershell
$Binary = $env:EBM_Q_PRIVATE_GAME_EXE
Invoke-ResidencySource 'preflight.py' @($Stage,$Binary)
```

The printed additions select `$Ticket.map`, `-EBMWorldResidency`, `-EBMDynamicDayNight`, `-EBMZermattStaticRuntime`, `-EBMZermattTownPreview`, `-EBMDistrictStream=<Q seal>`, `-EBMStreamStats`, `-nullrhi` and `-EBMStreamProxiesOnly`. Require standalone and the exact loose size or cooked catalog. Headless baseline first. After measuring it, use `--stream` to inspect real admissions headlessly. A separate `--render --headless <baseline report ID>` prints D3D12 proxy arguments. Add `--stream` only after that isolated rendered baseline is safe. Keep the original unmodified forest/rail prerequisites when specifically exercising them. `-EBMCoarseTrees` is an additional desktop isolation control. Test ordinary reclamation before trying the inherited `-EBMStreamReclaim` diagnostic.

Q requires new independent releases for services. Neither a seal nor a graph audit grants transport. Keep `-EBMDistrictServices` absent through baseline work. A later native service candidate needs the exact Q seal via `-EBMDistrictServices=<Q seal>` **plus** the original host tickets, geometry checks, fares, traces, route clearance and all original world prerequisites. Never create a new ticket from a path substitution. A missing or invalid Q flag is a failed candidate. Restore #208 directly instead of attempting to use that Q package as H01.

## 6 • Packaging and rollback

When native fit and measurements justify an isolated cook, use the actual active device profile as the base. Windows desktop and phone emulation use `Windows`. Physical targets use `Android` or `IOS` and the separately fitted phone family only.

```powershell
$Platform = 'Windows'
Invoke-ResidencySource 'cook.py' @($Stage,$Platform,'--profile',$ActualParentProfile)
# Review the fragments, cook in isolation and export an actual one-package-per-line list.
Invoke-ResidencySource 'cook.py' @($Stage,$Platform,'--inventory',$CookedLongPackageExport)
```

Review `cook_<platform>/DefaultDeviceProfiles.fragment.ini` and `DefaultGame.fragment.ini`. Use an opt-in profile for this candidate only. Confirm the running profile and effective CVars in native logs. Review all map arrays, packaging directories, Asset Manager rules, redirectors and server/boot maps. Carry the original #208 dynamic gameplay assets and non-asset inputs, including the approved native rail forest data when active. The 122 code-loaded roots are listed separately. If labels were requested, verify the project's editor-only PrimaryAssetLabel scanning and cook rules. Otherwise include those exact roots in the existing private cook policy. Never force-cook the entire donor tree.

The actual inventory export must use long names without extensions or object suffixes. The comparison checks the selected maps, new meshes, inherited high art, common material and 122 runtime roots. Reject the donor maps, old packed-out art, obsolete art, generated editor labels, alternate tiers and full originals replaced on phone. A package-name match does not establish residency, device execution or delivery authority.

**Rollback** closes only this isolated candidate. Keep `#208` and its original launcher, H01 map, D01 and D02 inputs, saves, binaries and all failed receipts. Discard or quarantine the full Q copy after preserving evidence. Regenerate from a fresh independent donor if needed. Do not delete shared assets, repurpose the old D01 ticket, change original profile data or copy Q content over a verified release.
