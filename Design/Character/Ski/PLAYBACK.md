# Motion handover for Dot

[CoilSkiMotion.h](../../../Source/ElasticBandManV2/SkiMotion/CoilSkiMotion.h) is C++17 source without Unreal dependencies. It consumes the two shared tables beside it. It reads a new observation per character per frame. It does not own any gameplay state.

## Capture the accepted state once

* Keep a `CoilSki::Player` on the character's Classic Coil instance. Send an `Input` to `Advance` once on the game thread **after** the kit and movement decisions. Pass delta seconds. Reuse the returned `Frame` for both the skeleton and all twelve pieces of kit. Never advance once per component or per camera.
* The source of truth is the accepted adventure inventory and the local mount and travel state from [#89](https://github.com/liamjfx-source/elastic-band-man-2/issues/89). [#90](https://github.com/liamjfx-source/elastic-band-man-2/pull/90) at `da977b8debe2331e1c04ea22229fd4a8b4dae52f` defines `EBMSkiEquipment::Kit` with Rented then Owned. Use `HasKit()` only after the transaction is committed. Missing or invalid ownership means `Kit::Absent`. An accepted stow, transit, boarding or hidden passenger means `Kit::Stowed`. Otherwise present the admitted `Mounted` or `Carry` state. Both valid ownership types follow the same motions. Stow takes precedence over a stale mounted flag.
* On pawn replacement, teleport, profile change or region transfer, reset the player and cached graphics references. Pass `Discontinuity` on the first new frame. The source starts at the current state. It cannot replay a charge, restore old ownership or offer access to the other region.
* Keep grapple, stretch, roof actions, death, rail, coaster and non-ski jump priority. Clear the ski overlay on any such ownership change. Hide the kit for stow. Use the existing body and fallback while the ski library is missing. The driver never calls the old single-frame ski helper.
* The ski host sends the actual signed `Forward`, `Steering` and brake values after its controller policy. Use the final heading in radians and lateral speed projected onto the right vector. Positive steering means right. Feed actual horizontal and vertical speed in cm/s and the movement component's supported state. Where available provide an observed 0–1 lip preload and predicted time to touchdown in seconds. Defaults are zero and −1. An ordinary downhill patch cannot by itself trigger a jump. `Powder` must be a known off-piste surface. A snow material alone does not establish that classification.

## Blending and equipment

The normalised sample weights are a pose mixture. Each sample has its own 0–1 clip time. Loop phases follow the same cycle through speed and turn changes. Weight moves through neutral before the opposite carve. Slow braking selects a wedge. At speed the direction of the last held edge is retained through a stop. A jump leaves support on the real movement transition, reaches for the landing using predicted contact or downward speed, then compresses in proportion to observed airtime and descent speed. There is no time-based ground assignment.

Keep the original driver underneath. Blend the resolved ski motion with its `Coverage` after evaluating the normal pose. A zero-coverage frame requires no skeletal overlay. `Surface` is the terrain-alignment weight. `Pressure` is optional visual impact information. Neither affects collision, movement, face or score.

The 4.8 s fit is a standing performance. `KitFrame` always describes the same physical arrangement, increasing on fit and decreasing on removal. A second accepted toggle reverses at that exact arrangement. If the host moves before fitting finishes, the playback accelerates through the movement or skips to the accepted state at 125 cm/s or loss of support. It never stops a player to finish a clip. All timing, lean and blend thresholds are proposed animation parameters pending native review.

## Seat authority

Use `Passenger` only on a separate confirmed rider with the kit stowed by the host. Feed `Ride::Chair` or `Ride::Cabin` and actual `Boarding`, `Riding` or `Rising`. Provide the host's normalised transition progress and elapsed seated seconds. A blocked exit remains in the seated loop. The movement of the chair or cabin is independent. The host must still check dismount placement and restore the existing mesh. The temporary seat and its handrail need native fitting. R48 still uses its dedicated calibrated seat. No proposed gondola is made available.

Where the old chair seats or releases instantly, keep the seated loop and ordinary release until the host has an actual boarding or rising phase. Do not infer those phases from a fraction of cable travel. Keep the previous fallback if the asset or clearances are missing.
