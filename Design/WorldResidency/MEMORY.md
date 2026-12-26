# Native evidence and stop conditions

Dot owns native execution, the independent OS guard, device work, profiling, screenshots and any deployment. [The source kit](../../Tools/WorldResidency) has no UE performance result. [Policy](../../Tools/WorldResidency/POLICY.json) contains both D01 baselines and proposed screening targets. Preserve original native captures and all incomplete runs. A failure before the first frame is an actionable result.

## Four separate gates

| Gate | Required private evidence | Hold when |
|---|---|---|
| Saved content | Host plus 122 physical-root graphs. Compare direct component mesh sets, package counts, exact exported objects, source and new loose bytes, all cell dependencies, mandatory landing sweep. | A changed service or collision owner, a hard pin, a missing high, unexplained export, no positive loose mesh byte reduction, or a drop of less than 250 on desktop or 160 on phone in either distinct component meshes or hard packages. |
| Windows cold start | New process, cold capture beginning before initial map load. First proxy-only NullRHI, then streaming NullRHI, then guarded D3D12 proxy-only, then guarded D3D12 streaming. Keep native non-service flags, camera set, monitor, hardware, project state, clock and entry location comparable. | A guard stop, inadequate reserve, incomplete capture, unexpected loaded detail, missing input owner, incomplete town, wrong seal, wrong platform or no single clock. No D3D12 retry after an unsafe headless result. |
| Real stream | Full route timeline, detail requests, exposures, returns and release. Require a shown → released → shown sequence on the **same cell** for each selected region. Include the slowest boundary, fastest allowed travel, zoom and a long return loop. | Any early charge removal, hidden-only implementation, unresolved last reference, unbounded growth, pressure, crash, unresolved engine errors, failed swap, seam, state change or unsafe travel. |
| Physical phone | Separate D02-derived Q11/Q12/Q13, actual matching signed Development cook, profile readback and physical hardware. Inspect OS app and GPU budgets, texture pool, device footprint, native input, thermals and frame captures. | Emulation alone, absent device budget, thermal throttling, memory warnings, background/resume issues, missing content, or a rejected route or visual. |

Progressive extraction can continue in a new private phase even if the earlier phase is too heavy to render. No promotion follows automatically from an early counter pass.

## Limits and independent monitor

| Proposed limit | Desktop | Phone |
|---|---:|---:|
| Packed proxy estimate | 48 MiB / 195,000 faces | 24 MiB / 98,000 faces |
| New proxy faces within that total | ≤55,000 | ≤26,000 |
| All charged levels, including in-flight and draining | 372 MiB / 2,800,000 faces | 96 MiB / 620,000 faces |
| Separate fine canopy reserve / maximum active instances | 12 MiB / 1,400 | 0 / 0 |
| Per level / resident level count / simultaneous requests | 40 MiB / 24 / 2 | 18 MiB / 12 / 1 |
| Normal entry / eviction / grace | 185 m / 290 m / 6 s | 110 m / 185 m / 4 s |
| Movement horizon / maximum lead | 5 s / 490 m | 4 s / 320 m |
| Texture pool / maximum temporary pool | 768 / 48 MiB | 192 / 16 MiB |
| Base physical availability for admissions | 1,024 MiB | 448 MiB |
| Extra local dynamic lights / clocks | 0 / 0 | 0 / 0 |

The underlying physical and Windows commit checks add pending request bytes and the canopy reserve. Original cost estimates use 192 B/face and a placement allowance. New desktop cells also account for the greater of geometry estimate and measured source package bytes plus unique referenced game-package bytes. Engine, plugins, render allocations, data decoded at runtime and shared materials still need profiling. The canopy reserve is a planning allowance. The code caps the index, instance count, frequency and simultaneous model generations. Measure the actual platform allocations.

**Before any Windows trial**, leave more than 10,240 MiB available physical and 12,288 MiB available commit for the proposed envelope. The preflight observes one instant. Use Dot's independent continuous per-process monitor from before world loading through shutdown. Preserve timestamps, sampled PID, guard reason, exit status, binary and log hashes. Stop only the isolated process at the first unsafe reading. Keep stricter existing device or workstation limits.

- Proposed Windows stop lines are physical availability below 1,280 MiB, available commit below 2,048 MiB, working set over 8,960 MiB or private bytes over 10,240 MiB. NullRHI must also come in below the original sampled headless private peak of 10,603,360,256 B. The earlier rendered run ended before gameplay. It cannot supply a complete peak or frame comparison.
- Require 20% measured margin against an actual device app budget and actual GPU budget. Use the OS-reported limits for that device and session. On unified memory report overlapping allocations separately. Do not sum app footprint and GPU bytes as independent totals. Unavailable measurements leave the gate open for investigation.
- Initial investigation thresholds are worst two-second wall-frame p95 over 40 ms, p95 request-to-show over 2 seconds and p95 drain-to-release over 45 seconds. Record maxima and route-specific hitches separately. Wall intervals include loading and platform scheduling. Use actual CPU/GPU traces and sustained device frame pacing for acceptance.
- Compare at least three complete away-and-back loops after warm-up. Capture before loading, at the busiest overlap, after departure and after collection. Check allocator pools, process private bytes, loaded packages, texture streaming pool, RHI resources and OS/GPU budgets. Continued growth at the same empty-cell checkpoint is a hold even if all weak witnesses cleared.

## Captures for the reader

Use one cold session per log with `-EBMStreamStats`. Keep the unedited original OS telemetry alongside a normalized UTF-8 CSV. Use strictly increasing integer `elapsed_ms` from process launch and no gap over 1,500 ms. Supply real bytes, never MiB or KiB in a byte column. Keep unknown measurements unknown and hold that comparison.

| Columns | Required for |
|---|---|
| `elapsed_ms,available_physical_bytes` | Every row |
| `working_set_bytes,private_bytes,available_commit_bytes` | Windows, including phone emulation |
| `app_footprint_bytes,app_budget_bytes` | Actual Android or iOS devices |
| `gpu_resident_bytes,gpu_budget_bytes,texture_pool_used_bytes` | Every rendered capture |

The reader accepts additional columns. Keep original source and normalization provenance with the report. The reader rejects clock loss, an incomplete startup, errors, mismatched native platform, a headless/rendered mismatch, counter overruns or incomplete evidence. It records log line numbers, never strips diagnostics. Review the two historical FireSafety Hint reports and headless EnhancedInput messages separately. The editor-only diagnostic exception cannot certify gameplay.

```powershell
$BinaryHash = Get-ResidencyDigest $Binary
Invoke-ResidencySource 'evidence.py' @($Stage,$NativeLog,$NormalizedCsv,'--platform','Windows',
    '--rhi','NullRHI','--mode','baseline','--binary',$BinaryHash)
# After reviewing that exact proxy-only report, use its 24-character ID.
Invoke-ResidencySource 'preflight.py' @($Stage,$Binary,'--render','--headless',$BaselineReportId)
```

Use `--mode stream` for a real streaming run and `--rhi D3D12` for a rendered Windows capture. For a physical device add `--cook <comparison JSON> --device <model and RAM class>` with `--platform Android --rhi Vulkan` or `--platform IOS --rhi Metal`. Supply the digest of the actual staged native binary for each run. Keep device serials out of the record. `reports/<id>.json` is append-only. Keep the launch log and OS guard receipt even if incomplete inputs prevent generation. No command in this reader launches or stops a game.

## Native acceptance checklist

- [ ] Reconcile the private C++ search index, Level Blueprint, soft paths, CDOs, Asset Manager, showroom page handles, actor caches and global queries. Check that adding or removing an ordinary detail level never restarts the session, rebuilds the atlas, triggers quest interactions or registers additional clocks. Verify the camera source hash against the selected donor at every stage.
- [ ] Confirm the new child and ticket, native platform and rendering mode, one `DS bound`, one `WR startup` with `pins=0` and one `WR installed` with 55 ground, 67 solid and 37 visual owners. Check `WR clock single=1` and one advancing native day/night owner. Confirm original lighting budgets, all fixtures, readable streets, no brightness steps, day-to-night changes and street/skyline transitions with Dot's separate lighting work.
- [ ] Check the native terrain sample set, roof and wall launch surfaces, road/rail joins, valleys, ski routes, bridges, water and landings while only far representations are present. Inspect actual window locations, town silhouette and views from above and below. With the integrated forest on, verify equal coarse and trunk counts, unchanged route clearance and no duplicate fine forest. Check coarse-only, pressure withdrawal and repopulation after GC.
- [ ] Walk, sprint, launch, hang, ski, drive, ride a bus, taxi, train, chair and gondola with their original prerequisites. Include quick reversals, fast crossings, long zoom, map pin selection, cancellation, stale target, timeout, paused UI, actual fare and final floor/overlap checks. No second travel authority. No charge on rejection and no commit onto an unready destination. Keep service gates closed until each original dependency is cleared in isolation.
- [ ] Visit every selected region. Compare named owners, signs, shops, NPC schedules, a pickup, an active quest and a ride before exit, during absence and after re-entry. Preserve the same player, wallet, equipment, inventory, quest and transport state, map index, global time, then cold-reload a disposable save. No duplicate actors or repeated rewards. Keep personal saves out of this work.
- [ ] Compare native held references, memory and resource captures with the sorted private `graph.monitored_objects` index and `DS still charged` messages. For a shared asset travel through two overlapping cells, exit both, then return. Require that actual GC removes the final asset. Pressure must restore silhouettes and stop admission. Inspect the horizon, material continuity and stutters in rendered day and night sequences.
- [ ] Prove rollback to the unchanged H01 baseline. Record branch, binary and candidate digests, native receipts, physical devices, remaining holds and owner playtest decision in the register before changing any launcher.
