# V2-BTE01 development ledger

Source baseline `d9c05423107ecd788f1c29ef9ad9746e66d75e17`. All work is within the optional BornToEscape project. Windows, mobile and native Unreal performance remain unmeasured.

| State | Scope |
|---|---|
| Implemented | Fresh-recipient intake, immutable inputs, speaker clock, hand gesture timing, three sweeps, eleven shot definitions, camera curve export, separate project descriptor |
| Partially implemented | Offline camera and Sequencer authoring. Portable type, axis and mechanism contracts |
| Tested | Verified both corrected artwork files, private script and 45 s stereo PCM WAV against the intake manifest. All 18 caption spans consume the six voice paragraphs in order. GCC timeline run at 100 samples per second, sweep count, wave order and final view checks |
| Awaiting native verification | All Unreal paths including Sequencer bindings, graphics, held pose, material, character, audio and controller tests |
| Blocked locally | This environment has neither the private 31 packages nor UE 5.9. No native pass or promotion claimed |
| Remaining work | Game loop, chapter encounters, checkpoint storage, art, builds, controls, native verification and handoff |

This is a work in progress. No change to any live map or save.

## Checkpoint B · first playable rules

Portable implementation covers the single 120 Hz movement and interaction owner, reach and line of sight, clamp and spool, two-ended winding, safe recovery and untie, catch, repeated trap resistance, drawer, workbench, aiming and swept ball flight, camera and alarm lifetime, checkpoint recovery and two-generation binary archive. The portable test deliberately ends at the workshop exit. FirstBoundary aborts if a later encounter is entered and is never linked into Unreal.

GCC passed both full-clock and skip paths. Each performed 3,063 assertions, including each single-byte corruption and every truncation of a 988-byte snapshot. Simulated time 71.39 s and 26.39 s. The test compares both starting records, moves using player input, retrieves a real missed shot, checks the first predicted impact against shutdown time, then resumes into a new World. No render, device, UE save or full chapter claim.
