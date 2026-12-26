# #210 · Dot's Meridian streaming handoff

**READY FOR DOT INTEGRATION AND DEPLOYMENT** means the source is ready to fit in isolation. Keep deployment behind the native gates below. No map was opened or moved by Astra. No native build, test, screenshot, profile or phone result is attached.

| Item | Identity |
|---|---|
| Source | [PR #211](https://github.com/liamjfx-source/elastic-band-man-2/pull/211), branch `ai/codex/v2-210`. Use the exact head recorded in the live register and PR. Verify [MANIFEST.json](MANIFEST.json) before transferring the kit. |
| Reference and rollback | [#208](https://github.com/liamjfx-source/elastic-band-man-2/commit/d9c05423107ecd788f1c29ef9ad9746e66d75e17) and its **private fitted project**, binaries, cook inputs and untouched playable shortcut. The older public Source tree alone cannot reproduce this host. |
| Source layout | [Tools/DistrictStream](../../Tools/DistrictStream) and [Design/DistrictStream](.). No project-wide INI, startup level, map, SaveGame, source module or build change on this source branch. |
| Native path | Start with Windows D01. Later repeat from a clean copy for D02 and a different binary. Never put both catalogs into one executable. |
| Art and service boundaries | [Policy and hashes](../../Tools/DistrictStream/STAGE.json) and [architecture, owners and limits](ARCHITECTURE.md). Draft #209 stays separate. |

## 1. Choose the isolated inputs

Use the real private UE 5.9 projection of #208 with matching Editor modules. Keep the original project, saves, local fixes, #209 work, old launchers and V1 outside this candidate. Use a new, short, long-path-enabled Windows root on a volume with ample room for temporary packages, DDC and logs. Avoid a live junction or hard-link mirror. Stop competing editor sessions. The command-line editor needs the same Python Editor Script, Geometry Script and editor subsystems as the Meridian installers. Keep that host's existing gameplay modules and private receipts.

The only donor is

```text
/Game/Maps/WoodlandScenery/Utilities/Dressed/Hospital/EastReaches/InteractiveAmenities/SouthLink/Sports/RockWorks/ForecourtGrade/HostileReach/DT/AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomHostileCityFWaitingRoom_Meridian_EastReachesM02_P02_H01
SHA-256 8a0c892cd995538ff08535fb45c638d1a685e6e0b1aa1ee9ee47b4bafbf8aa50
```

Use the local **unmodified** procedural pack outputs below. Each folder must have `manifest.json` matching the indicated digest, plus the original `<id>.json.gz` files with their own manifest digests. Mount them read-only. If regenerating, use the exact archived authoring history and pinned inputs linked below. A different manifest stops the extraction. Never substitute a newer donor or raw Marketplace content.

| Folder under $Packs | Manifest SHA-256 | Owner receipt |
|---|---|---|
| P02 | `fe981f019187794bd721e55fd56db8a4ab48e711b55667803d1a61411e6c20f2` | [Cloud Walk and future dressing](../MeridianDress/DOT_NATIVE_P02.md) |
| C1 | `8873a250c273998989ee5a52c2e831788d6382d210ad7ee271d5190cc1a4c2d1` | [Street interiors](../MeridianInteriors/DOT_NATIVE_C1.md) |
| E1 | `4040fc054a820ba14581802dfc2d35249c4e9f33a8dad075d06582ca7b1aabc8` | [Marquee and road finish](../MeridianMarqueeNative/DOT_NATIVE_E1.md) |

Keep these and all new outputs private. The stage must be a **new, absent** directory outside both Git and every Unreal project. Use a Git checkout preserving committed LF bytes. A CRLF checkout changes script fingerprints. The recipe pins the authoring scripts and tier.

## 2. Author one tier

Run in PowerShell from the pinned source root. Set the environment values in this block to the real private paths first. Use Python 3.11+ with its standard library. These are instructions for the native owner only.

```powershell
$ErrorActionPreference = 'Stop'
$Kit = (Resolve-Path 'Tools/DistrictStream').Path
$Project = $env:EBM_ISOLATED_PROJECT
$Editor = $env:EBM_59_EDITOR_CMD
$Packs = $env:EBM_PRIVATE_PACKS
$Stage = $env:EBM_NEW_STAGE
$Tier = 'Desktop'
function Invoke-DistrictSource {
    param([string]$Tool, [string[]]$Arguments)
    & python -B (Join-Path $Kit $Tool) @Arguments
    if ($LASTEXITCODE -ne 0) { throw "District step failed in $Tool" }
}
$Manifest = Get-Content -Raw 'Design/DistrictStream/MANIFEST.json' | ConvertFrom-Json
foreach ($Entry in $Manifest.files) {
    if ((Get-FileHash -LiteralPath $Entry.path -Algorithm SHA256).Hash -ne $Entry.sha256) {
        throw "Different source file $($Entry.path)"
    }
}
Invoke-DistrictSource 'author.py' @($Packs, $Stage, '--tier', $Tier)
$Plan = Get-Content -Raw (Join-Path $Stage 'plan.json') | ConvertFrom-Json
$Plan.stats
$Plan.arrival
$Plan.pinned
Invoke-DistrictSource 'bake_native.py' @($Stage, $Project, $Editor, 'survey')
Get-Content -Raw (Join-Path $Stage 'survey.json')
```

The project argument is the folder that contains `ElasticBandManV2.uproject`. Editor must point to `UnrealEditor-Cmd.exe`. Survey opens the exact donor without saving it. Inspect its actor fingerprint, candidate count, 112 inactive M02 removals, excluded batches and worst landing overlap. Stop on an unexpected private change. Keep the SHA-256 of this reviewed survey. The desktop and phone recipe can select different groups.

```powershell
$Reviewed = (Get-FileHash (Join-Path $Stage 'survey.json') -Algorithm SHA256).Hash.ToLowerInvariant()
foreach ($Phase in @('levels','assemble','audit')) {
    Invoke-DistrictSource 'bake_native.py' @($Stage, $Project, $Editor, $Phase, '--approve', $Reviewed, '--batch', '12')
}
Invoke-DistrictSource 'freeze.py' @($Stage, $Project)
Invoke-DistrictSource 'freeze.py' @($Stage, $Project, '--verify')
$Seal = Get-Content -Raw (Join-Path $Stage 'freeze.json') | ConvertFrom-Json
$Seal.map
$Seal.arguments
```

- The launcher calls `district_editor.py` in independent, sequential, unattended, silent, NullRHI Python commandlets. It checks the donor digest before and after each process, exit code, completion marker and stage receipts. A low-headroom refusal is a stop signal. Enough headroom to start does not establish safe peak usage. The survey, duplicate and cold audit still need to open a large world. Do those on a machine with adequate commit capacity.
- `levels` takes 1–32 cells per editor, default 12. Use the same batch value for the whole run. A completed batch can be resumed from its matching receipts. Stop on a missing marker, nonzero exit, changed pack, partial output or pre-existing package. Inspect the private log, preserve the failed attempt and use a fresh candidate/stage for a dirty partial attempt. Do not suppress editor errors.
- [Historical H01 import](../MeridianHorizonNative/DOT_NATIVE_H01.md) and [F2](../MeridianInteriors/DOT_NATIVE_F2.md) record a pre-existing FireSafety Blueprint Hint failure. The launcher stops on nonzero. Only if the saved phase is complete, independently inspect its **entire** local log and compare it to the baseline. For that exact pair, repeat the stopped phase with the same arguments plus `--reviewed-fire-log <lowercase SHA-256 of the reviewed local log>`. It must be in this stage's `editor_logs`. The launcher verifies the earlier attempt in place without recreating packages. Future phases can use the same digest for precisely matching diagnostics. It requires exit 1, two distinct matching FireSafety Hint Blueprint errors, no other errors or fatal signals, the completion marker, receipt and digest. It keeps the exit code and both log hashes. An unfamiliar signature stays blocked pending native diagnosis. This never authorizes overlooking a runtime, build or cook failure.
- `assemble` checks all cell hashes before duplicating H01. It changes only the new child and re-inventories it. `audit` uses a fresh editor and the on-disk Asset Registry to challenge hard references. `freeze.py` rechecks all loose receipts before emitting a catalog, ticket and explicit map list. Never resave these maps after sealing. Build a fresh seal for any rebake.

### Expected private products

| Location | Contents |
|---|---|
| Stage | `plan.json`, `geometry/*.json.gz`, `survey.json`, `material.json`, `levels/`, `batches/`, `attempts/`, `runs/`, `editor_logs/`, `assembled.json`, `audit.json`, `freeze.json`, `maps.txt`, `DistrictStreamCatalog.inl` |
| New native world | The long package above with only the trailing `H01` changed to `D01` or `D02`. Exact name is in `freeze.json.map`. Same 257-character path length. No map rename or short-name launch. |
| New native art | `/Game/DistrictStream/<revision>/Common/M_StreetColour`, `Far/SM_<pack>_<id>`, D02-only `Near/SM_<pack>_<id>` and `Cells/<revision>_S0000` onward. D01 detail references the original high meshes. Neither world has the cells attached at startup. |
| Later | `fit/Source/ElasticBandManV2/`, `fit/delta.patch`, `fit/inventory.json`, `unfit/`, `fitted.json`, `cook_<platform>/`, `evidence/`. Never commit those or a generated catalog, logs or private packs. |

## 3. Fit the private source and launch

```powershell
Invoke-DistrictSource 'native_fit.py' @($Stage, $Project)
$Inventory = Join-Path $Stage 'fit/inventory.json'
Get-Content -Raw (Join-Path $Stage 'fit/delta.patch')
Get-Content -Raw $Inventory
```

Inspect `files`, `review`, `native_drift`, `audit_lines` and `notes` together with the five new files. The diff covers modified host files. New files are under `fit/Source/ElasticBandManV2/DistrictStream`. Reconcile the line index against the actual private owners. The 19 recorded service hashes are public road and counter receipts, earlier than the last private host. An unexplained difference, a missing required anchor, a newly discovered gate or a reference to a detachable mesh requires reconciliation in a new overlay. Never restore an older public file over a private improvement. Review any optional Alpine fallback before extracting Alpine content.

```powershell
$FitApproval = (Get-FileHash $Inventory -Algorithm SHA256).Hash.ToLowerInvariant()
Invoke-DistrictSource 'native_fit.py' @($Stage, $Project, '--apply', $FitApproval)
Invoke-DistrictSource 'freeze.py' @($Stage, $Project, '--verify')
```

The second call checks the approved inventory, seal, patch and each before/after hash, copies modified originals to `unfit` and replaces only those reviewed source paths in the candidate. There is no Build.cs dependency beyond the existing Core, CoreUObject and Engine modules. Build the normal UE 5.9 Development Editor and Game targets for this copy, including UHT. Never hot-reload this change into a world in use. Check the five generated/added compilation inputs and private host diff first.

Start a **standalone** game in the isolated project using the existing #208 candidate invocation. Substitute `$Seal.map` as its exact map, keeping the private content mounts, profile isolation and original input setup. No PIE package prefixes. For a loose Windows editor game, after compilation and resource review, the minimum equivalent invocation is

```powershell
$GameArgs = @((Join-Path $Project 'ElasticBandManV2.uproject'), $Seal.map, '-game', '-log',
              '-EBMZermattExposurePreview', '-EBMJourneys', '-EBMStreamStats') + @($Seal.arguments)
& $Editor @GameArgs
```

Use a disposable named Journey profile and an isolated Saved folder. The two arguments in `$Seal.arguments` are `-EBMDynamicDayNight` and `-EBMDistrictStream=<seal>`. Both are required. Expect exactly one `DS bound` line with the right plan, tier and package. Walking, sprinting, elastic travel and vehicle motion select content automatically. No transition button or loading screen. An omitted stream ticket on the child leaves the static proxy state. Use the original #208 shortcut for the full nonstreamed game.

| Add only for a separate check | Additional permission and remaining conditions |
|---|---|
| Same-map baseline | Add `-EBMStreamProxiesOnly -EBMStreamStats` to the same sealed launch. Keep the same camera and light gates with zero high-cell requests and services and discontinuous travel closed. Use for controlled stationary and continuous-travel comparisons only. Never distribute a diagnostic shortcut. |
| Residency | `-EBMStreamStats` logs samples. `-EBMStreamReclaim` requests ordinary deferred collection for an aged backlog. Compare against natural GC separately. |
| Atlas teleport | `-EBMDevTravel` enables the existing developer action. Normal pins never move the pawn. Wait for readiness and a fresh floor check. Confirming again or a new selection replaces the old request. |
| Candidate services | Add `$Seal.service_opt_in_after_acceptance` only after rechecking the candidate geography. It is `-EBMDistrictServices=<seal>`. It grants no service by itself. |
| Skylark | Retain the reviewed [#203](../MeridianPassage/H01_NATIVE_ACCEPTANCE.md) switches `-EBMMeridianTaxis -EBMH01Air=<original H01 SHA-256>`, fitted route plan, cabin assets, named session, corridor checks and clearance. |
| Moonbus | Retain the [#204](../MeridianRoadPassage/H01_NATIVE_ACCEPTANCE.md) air host and `-EBMMeridianBus -EBMH01Road=<existing reviewed grant>` after a fresh road review. Never synthesize a grant or use `-EBMH01RoadSurvey` to start passenger service. |
| Shops | Retain [#205](../MeridianCounters/H01_NATIVE_ACCEPTANCE.md) inputs, `-EBMKitePost -EBMH01Shops=<original H01 SHA-256>` and all existing service conditions. Verify the six real counters in the child. |

The original H01 SHA is the donor digest in step 1. Never put the child digest into a parent grant. Keep wallet cheats, smoke and survey switches out of playable builds. No legacy M02 transport, public network mode or new service is authorized. An absent optional HomeRide source means there is no HomeRide change.

## 4. Package only an accepted isolated candidate

Supply the actual active native device profile observed for the target, preserving its vendor and graphics backend settings. For D02, repeat steps 1–3 with `$Tier = 'Phone'`, a new copy, new stage and new catalog. A Windows D02 launch exercises policy only. Android and IOS reject D01.

```powershell
$Target = 'Windows'
$ParentProfile = $env:EBM_ACTIVE_PROFILE
Invoke-DistrictSource 'cook_inputs.py' @($Stage, $Project, $Target, '--parent', $ParentProfile)
```

1. Inspect `cook_<platform>/DefaultGame.fragment.ini` and `DefaultDeviceProfiles.fragment.ini`. Integrate them only into the candidate's existing config. Set the trial startup package or supply its exact map argument. Select the emitted profile for this isolated build and verify the selected profile, inherited renderer and effective CVars on the target. No global profile or device matcher is installed. Phone targets use `Android` or `IOS` and a matching native base.
2. Preserve legitimate startup assets and dependencies. Check Asset Manager labels, soft loads, explicit directories, plugins, defaults, redirects and the showroom catalog. Explicitly include all long names in `maps.txt`. A C++ string cannot make the cooker discover a cell. Exclude donor copies, withdrawn M02 previews and unrelated tiers in this isolated cook. Do not strip an asset needed by a validated service or alter the original cook. Resolve any conflict before promotion.
3. Export the actual cooked registry as UTF-8, one long package name per line without extensions or object suffixes. Run the comparison and inspect `comparison.json`. Also inspect the **cooked dependency graph**, install chunks, target texture mips, actual mobile shader permutations and startup load list. Package presence alone says nothing about runtime residency.

```powershell
Invoke-DistrictSource 'cook_inputs.py' @($Stage, $Project, $Target, '--compare', $env:EBM_COOK_INVENTORY)
```

Use a device-specific signed development build, sealed arguments and content from the same candidate. Loose editor file lengths do not apply to IoStore. Recheck the seal, review hash and inclusion receipt after packaging and before delivery. Keep retail mobile rollout closed.

## 5. Required native audit before promotion

Record the exact source head, seal, survey, fit hash, private build hash, active flags, hardware, resolution, profile, platform, GPU driver and timestamps. Compare identical routes and times on **#208 versus D01** first. Preserve every failure. Do not reproduce the allocation crash deliberately. If the machine lacks safe headroom, move the trial to a suitable offline host. Keep #209 out of this comparison. Coordinate [#212](https://github.com/liamjfx-source/elastic-band-man-2/issues/212) with the lighting owner before visual sign-off. The white scenery light was reported on an older build. No causal connection to this unrun pilot is established. At fixed camera and time compare consecutive frames in Meridian and Zermatt on #208, the sealed proxy baseline and streaming. Correlate existing exposure writers, local light selection and cell events. Stop on any flash. Do not ask Liam to reproduce it.

| Gate | What Dot needs to see |
|---|---|
| Host | Confirm H01 SHA before and after, unchanged main-world coordinates, actor counts, exact P02/C1/E1 and 6 S1 identities, F2 collision, 3 H01 landmarks, 24 road and 1 cycle groups. No second time owner. Confirm wrong ticket, missing clock, stale cell, absent service token, missing package and unrelated map all fail safely. |
| Hard references | Inspect editor and cooked hard closures, Asset Manager rules, dependency viewer, reference chains, global code review and loaded-package list at cold spawn away from Meridian. Pilot mesh references must start absent. Close showroom pages before the baseline. No other level may retain a selected high mesh, directly or through an archetype or material. |
| Continuous travel | Repeat both directions across the perimeter at walking and sprint speeds, maximum approved stretch and real landing arc, high roof, driven vehicle, ski descent, Gornergrat, chair, gondola, taxi, bus and a rapid reversal with distant camera. Check exact seam support at road, rail, water edge, approaches, elevated walk and roof. No holes, collision pops, new barriers, persistent overlaps, second NPC or duplicate stop. Compare baseline helix and junction exceptions separately. |
| Atlas and arrival | Confirm the entire original atlas at far and near zoom with cold cells. Check pin-only mode, then isolated developer confirmation, cancel by closing, change target, lose control, travel during pressure, delayed package and a failed load. Movement must not commit on failure. Normal service, mid-flight skip, blocked stop, free return and quote invalidation must each preserve seat and fare safety. |
| State | With a disposable named profile, capture stable IDs, pawn, inventory, wallet, active quest step, deferred reward, collectible flag, shop purchase, NPC schedule, time, vehicle occupancy and fares. Repeat out, GC, return, save and cold load. One transaction per accepted event. No reward replay, reset, lost handoff or double debit. |
| Light | Compare 12:00, dusk, 23:00, dawn, low and high zoom from approach, inside city and far side. Match #208 player, path and sign readability. Inspect E1 glow, window timing, exposure, shadow cost, proxy gaps, depth fighting and first shader draw. One sun, sky, clock and fill owner. A black road or missing player blocks promotion. |
| Resources | Record cold startup, peak arrival, departure, **post-GC**, repeated re-entry and hot-device soak separately. Compare working set, private committed bytes, available commit, page faults, allocator high-water, RHI heaps, VRAM, texture pool, mounted packages, reclaim times, async load, game/render/GPU times, thermal state and hitch percentiles. Investigate Windows allocation and D3D12 timeout independently. |

Use the [#208 witness](../MeridianDevAtlas/NATIVE_ACCEPTANCE.md) in centimetres. Existing accepted landings are Relay Works `(133695.141,-51338.503,92.150)`, Rain Market `(181638.376,-97634.645,92.150)` and the approach `(133343.614,19623.739,943.712)`. Refuse the broad roof `(132867.500,-30391.000)`, water `(7600,3200)` and void `(239000,-290000)`. These are prior checkpoints only. Old smoke sequences assuming instant confirmation must wait for actual arrival or an explicit refusal.

### Read the native evidence

```powershell
Invoke-DistrictSource 'residency_report.py' @($Stage, $env:EBM_ONE_SESSION_LOG, 'D01_perimeter_01')
```

One cold session per log. Keep a distinct evidence name per run. The local JSON correlates requests, visibility, release and re-entry by stable cell key. A normal stream log without a repeated visible → released → visible sequence for one key is incomplete. The separate proxy baseline must log no requests or reservations. A `still charged` entry after 45 seconds calls for a reference-chain and GC review. Inspect outstanding reservations at the actual return point. `counters only` is never a performance or gameplay sign-off.

Use Insights with memory and load-time tracing from startup on a capable development machine, a matched low-overhead run on constrained hardware, `stat levels`, `stat streaming`, `stat RHI`, `stat unit`, saved memory reports and OS counters. Take independent Android PSS / graphics or iOS physical footprint readings. The logged wall rate is sampled subsystem tick cadence when unpaused. It cannot measure display delivery or thermal throttling. See [measurement targets](ARCHITECTURE.md#measurement-gates).

## 6. Rollout and rollback

1. Keep the #208 shortcut unchanged. Validate D01 isolated with services off, then requalify each existing private service individually. Confirm measured savings and safe entry on repeat journeys. Never enable a failed pilot by default.
2. Validate D02 in a separate Windows staging build, then a real Android phone/tablet and an iOS device with their own signed cooks, receipts and thermal runs. Resolve persistent-shell overages before any mobile availability.
3. Reconcile #209 only after independent visual, CPU commit and GPU acceptance. Rebase the narrow gates on its accepted host, retaining its one owner. Repeat the night route and pressure checks.
4. Move next to Zermatt, then other districts and biomes, park, hospital. Each gets its own receipt, real boundary survey, unchanged seam collision, reversible map identity and acceptance. No blanket conversion.
5. On any failure, stop the candidate. Preserve logs privately and return to the original #208 project, maps, executable, launcher and profile. The donor has not been renamed or overwritten. An unfitted duplicate can be recreated from its recorded baseline. For source-only reversal in a disposable copy, compare against `fit/inventory.json`, restore only unchanged fitted paths from `unfit` and retire the five additions. Keep any subsequent work separately. Do not delete source packs, personal saves or #209.
