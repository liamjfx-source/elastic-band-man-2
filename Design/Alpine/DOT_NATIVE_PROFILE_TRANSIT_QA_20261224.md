# R48 native railway QA — 24 December 2026

## Status
PASS for the bounded standalone PC performance comparison. NOT a persistent-world integration approval. The High Ridge access survey has not identified a compliant gentle station connection. No live map, private character donor, user save, or restricted assets were changed or published.

## PC profile comparison
Author's exact standalone source: `a6240e7db01b9fa1259e683557f67882467db37b`. Native UE 5.9 build 12/12, 82.54 seconds; all three material operations and post-material manifest verification passed. ZIP SHA-256: `30f06d3f014573785b19b5c60d4266406490dec582b78a94b6db5c97d49de4bd`; 62 archive entries, 61 verified files.

Windows, Radeon RX 7800 XT driver 31.0.22030.2. 1440×900; VSync off requested; six normal-speed 8-second sampled sections per run, each with screenshot and timing data. Open→Woodland followed by reverse warm Woodland→Open. All 4 processes exited zero; Open parsed 14/14 and Woodland 16/16 events each run. These are game-thread wall-frame intervals, not GPU-only timings, mobile benchmarks, or the entire 33-minute journey.

| Run | Frames | FPS | p50 ms | p95 ms | p99 ms | max ms |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| Open first | 8066 | 167.99 | 5.861 | 7.374 | 7.980 | 32.437 |
| Woodland first | 7964 | 165.85 | 6.023 | 7.201 | 7.669 | 34.005 |
| Woodland warm | 7855 | 163.57 | 5.953 | 8.141 | 9.044 | 31.818 |
| Open warm | 8182 | 170.37 | 5.834 | 7.155 | 7.595 | 34.593 |
| Open pooled | 16248 | 169.18 | 5.849 | 7.271 | 7.847 | 34.593 |
| Woodland pooled | 15819 | 164.71 | 5.997 | 7.640 | 8.682 | 34.005 |

Woodland pooled average was 2.64% lower. No >=50 ms frame occurred in the 24 sample windows. Section FPS (same run order):

| Section | Open first | Woodland first | Woodland warm | Open warm |
| --- | ---: | ---: | ---: | ---: |
| Bridge | 152.75 | 153.33 | 152.48 | 153.51 |
| Tunnel | 181.89 | 177.46 | 179.67 | 183.02 |
| Spruce | 188.72 | 173.05 | 175.88 | 189.48 |
| Woodland | 148.02 | 150.20 | 128.05 | 151.52 |
| Side | 149.23 | 155.89 | 153.68 | 155.74 |
| Ridge | 187.37 | 185.19 | 191.66 | 188.99 |

Worst woodland P99: 9.807 ms (section 04 warm). Actual contact sheet reviewed: near-track vegetation is visible, bridge geometry and scenery read clearly, tunnel and cabin remain readable; lower carriage sides in shaded side view remain dark. Private screenshots retained locally only. Existing combined test shortcut is unchanged.

## High Ridge access transit
Offline read-only transit analysis pinned at `87b6bcf9a4b3604112fe7ef75e745876fe2d88a2`, against the prior sealed native dense access survey from `39f8680271dd877fa596ed993e3d98bce8a21a41`. No new engine launch or map edits; parent evidence unchanged.

Origin reservation VILLAGE: 319 points still within reservation and 634 external ties; zero gentle ties. Minimum peak grade 17.52% (4.38 cm/25 cm), exceeding the 12% criterion. Gentle connected/clear quantities both zero. Steeper diagnostic only: 11,191 connected and 10,884 clear points; zero full platform leads, three smaller apron leads potentially warranting a separately approved accessible connector design. Diagnostic maximum step grade 28.76%; none is walk-verified. Do not force placement, alter protected ski routes, install a live join, or mark site approved.

## Handoff
Author may continue the isolated railway art and seat improvements. Dot owns subsequent native build, QA and deployment. Existing combined hero/woodland native test remains available; no new live-world railway integration is implied by this receipt.

