# R48 — actual Classic Coil passenger native acceptance
24 December 2026 UTC. Dot QA on Windows Unreal Engine 5.9. Isolated standalone railway only.

## Inputs and initial failures
- Author acknowledged exact `80cab9e5b2e653eccc091fd3db5c8939ebc3af7c`. Native compiler C7595 on HUD altitude format (64-bit RoundToInt(double) passed to %d) fixed by source-only PR #58 `13d6bf3e35dd179d5b300799ddf1a692311af622`, subsequently incorporated into ongoing railway branch. Re-staged new project with unchanged private donor, 157 validated files, manifest SHA256 `db733327921d4c66e2ecc562e5993752bbfc9256d7bd695085985f2236309d3a`.
- Earlier pinned 0af7a02 with source-only #55 guard/include patch built successfully and passed Smoke 18/18, Return 26/26, but Matrix and Views failed before boarding. All three failed observations recorded EBM_WORLD_FALL at frame 1; both passing modes did not. No failed candidate was promoted. Fix in 80cab9e uses supported above-zero initial placement only in isolated Entry; ordinary fall policy remains unchanged.
- Corrected private build succeeded 47/47 Win64 actions (167.61s UBA). Both local paint/glass finishes generated. UE editor appended an unrelated Android file-server settings section to DefaultEngine.ini; before next guarded launch restored only the exact original canonical config whose length/hash matched the manifest and whose original body was unchanged. No manifest alteration or generated token publication.
- Approved existing Classic Coil 47-bone rig, 15 clips; no private source/asset modification. Ground and profile hashes unchanged from #54/#56.

## Actual runtime acceptance
| Native mode | Expected events | Result | Test time |
|---|---:|---|---:|
| Smoke | 20/20 | PASS | 3.76s |
| RoundTrip | 28/28 | PASS | 68.76s |
| Matrix | 206/206 | PASS | 7.58s |
| Views | 22/22 | PASS | 20.14s |
| Matrix repeat (new process) | 206/206 | PASS | 7.59s |

All five normal exits, each recorded `EBM_R48_INITIAL stop=0 root_cm=280000 gap_cm=2.15` and `EBM_R48_GROUNDED stop=0 stable=3 platform=1 coil=1`. No EBM_WORLD_FALL in any. Repeated all 30 ordered pairs, refund, blocked landing, early exit, empty-wallet denial, 64-pound temporary purse and restoration. Actual seated component attachment/unseat, five cameras, walking collision and mesh restoration verified. Accelerated scripted timing is not a real-time player performance claim.

Ten unique actual viewport images (1440×900) inspected; visible vivid Classic Coil sitting in carriage, boarding and disembarking; seat-oriented closeup crops top of head and lower legs and window pan includes part of head. Additional pose/framing visual polish remains. Native images delivered privately to Liam; no screenshots exported publicly.

## Handoff
Separate desktop shortcut **Blackwater V2 - Elastic Band Man Railway (Test)** targets this exact verified isolated candidate. Earlier #54 and #56 shortcuts preserved. Persistent-world High Ridge connection not verified, no main-map modifications or automatic join, no private map, model, assets, save, token or screenshot in this receipt. Public scenic comparison remains separate.

