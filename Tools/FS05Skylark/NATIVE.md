# Skylark01 · native integration and developer log

**Source review only.** Dot owns native imports, verification, integration and deployment. Use the current authorised FS05 host, in a fresh disposable recipient, with no running game. Keep the game, developer launcher, airport experiment, saves, earlier recipients and licensed content intact. Do not open another editor while a native session or build is active. Keep the host changes in its private review packet.

## What the player does

Walk close enough to see **Get in the Skylark** beside a parked car in Meridian Spires. Choose Get in. Release the controls. Tap Rise to hover or hold to climb. Turn towards the gold ring. You can stop and hover to line up. Hold Lower over a clear pad. Wait for the landing message before choosing Get out. A blocked door, an edge or another car can keep you in the seat. Move to clear space and try again. A depleted charge still allows you to fly slowly and reach a pad. Stay stopped on it to recharge.

See [the control table](README.md#controls) for keys, Xbox and touch. The menu and world clock remain host-owned. Flight uses no additional slot, fare or travel entitlement. Exiting on foot leaves the same car parked. A cold restart restores a safe ground anchor. Persisting the position of a parked car across a restart is outside this candidate.

## Exact asset intake

`MANIFEST.json` identifies each required Git object. Check out the listed files with their exact LF bytes into a detached source folder. Keep the `Tools/SkyPilot`, `Tools/Meridian` and `Tools/ClassicCoil` sibling paths intact. Use the public #170 tools and the listed main-source revisions only. The five matching P01 meshes are Skylark, Canopy, Yoke, Brake and Charge. The approved importer also creates Swift, which is unused here. Only use the approved 47-bone Classic Coil. Retain the open black mouth, red lips and woven bands. No new face parts.

1. Verify the existing asset receipts first. If any expected package is present with a different identity, stop. If an approved complete set exists, reuse it. To import into a clean disposable copy, verify project identity, PythonScriptPlugin, Geometry Script and Editor Scripting Utilities. Check the authorised hero skeleton and palette. No map or donor migration.
2. On a detached 5.x Blender host run `blender -b --factory-startup --python-exit-code 1 --python Tools/SkyPilot/author_pilot.py -- NEW_EXPORT`. Use a new neutral output with no Git or Unreal ancestors. The script creates the 61-frame animation-only FBX, action library and source receipt. Check the trusted export with `blender -b --factory-startup --python-exit-code 1 --python Native/check_pilot.py -- --source SOURCE_ROOT --export NEW_EXPORT`. This measures armature-space grips, feet and hip after FBX round trip. It does not test the skinned mesh or Unreal.
3. Set `EBM_PILOT_CANDIDATE` to the new QA project directory, `EBM_PILOT_SOURCE` to the verified source, `EBM_PILOT_EXPORT` to the verified export and `EBM_PILOT_RECEIPT` to a new external receipt file. Put the existing importer’s `.dot-disposable-pilot-candidate` marker in the fresh QA directory only. With PIE stopped run `Tools/SkyPilot/import_editor.py` and `Tools/SkyPilot/import_pilot.py` individually on empty destinations. Do not use their historic host patches.
4. Run `python -B -S Native/rotor.py --check SOURCE_ROOT` outside UE. This verifies the #101 metric rotor source, 4,496 vertices, 2,308 triangles and 34 × 11.2 × 34 cm half extents. On an empty rotor destination execute `Native/rotor.py` in the same isolated editor environment after P01. It creates only `/Game/Generated/Skylark01/SM_Rotor` with the existing P01 metal material. No old Meridian level or full-city import is needed.
5. Close and cold-audit the new packages. Require the original skeleton, clip length 2.0 s, sample marks 0/30/60, material slot and bounds checks. Verify the pilot’s hands during both turns, feet, seating, head clearance and canopy from outside and inside. Inspect the rotor clearance, brake bar, gauge and camera through a full departure and arrival. Preserve the import receipt and native hash table privately.

## Host connection

Copy only `Source/Skylark` under the verified private game module in a fresh build. Compile as C++20, including the UHT car class. Include Core, CoreUObject, Engine and InputCore dependencies. Never install into the historical public map. Build the matching Editor and Game targets serially under Dot's normal resource guard. Keep the first real compiler diagnostic.

* Supply one `FFS05SkyFleet` per local pairing. Require a separate disposable profile, standalone exact world and the explicit non-shipping `-FS05SkylarkQA` switch. Do not infer slot safety from a name or the switch alone. Missing art, an incomplete survey or an occupied starting pad must prevent installation.
* The host owns the four callbacks described in `FS05Skylark.h`. Block travel, combat, roof moves, pause actions that move the player and every other seat before boarding. Keep the ordinary pawn. Suspend input on focus loss, viewport changes and pause. Update before walking and other vehicle controls. A consumed frame cannot also fire an action, move the player, trigger a taxi, select a ride, spend coins or change the safe anchor. Pair seat release and shutdown on all paths.
* Use exact component and instance identities for supported floors. A district marker is a search origin only. Require flat static supporting ground, a clear overhead sweep, clear door capsules, two distinct occupied bays and at least one empty destination at a different elevation for each car. Never assume that a waypoint, roof material or historic service stop is landable.
* `SkylarkCorridor` reserves complete non-colliding route segments and fixed detail boxes in a spatial tree. Include each carrier mesh's radius about its real pivot. Members of one formation use the same path. Keep hazards reserved when the view changes. Check streamed residency and other hazards independently. A failed or missing reservation blocks installation. The route check complements actual swept world collision.
* Tick the existing clock, city, scenic traffic and streamer once. Draw on the existing safe HUD after the host handles menus. Use `PilotLocation` for moving guidance only. Prevent all aerial checkpoint writes. Require the original checkpoint owner to revalidate ground on dismount and take responsibility for recovery on failure. No teleport to an untested point.

## Developer controls retained by the host

| Area | Expected behaviour outside the car |
|---|---|
| Named journeys | Continue a selected journey or create a unique name. Preserve automatic progress and protected damaged slots. Ordinary and developer wallets remain separate. |
| Foot and interactions | WASD or left stick. Shift or L3 runs. Space or A jumps and climbs. Mouse or right stick looks. Left drag, V or RT stretches. Right click or LB grips. E, F, Y or tap interacts. Q or RB uses the special. H or D-pad left heals. I or D-pad right opens inventory. J selects the scooter. P, Esc or Menu pauses. |
| Minimap and guidance | M, View or the circle opens the map. Tab or Y switches World and Streets. Arrows or D-pad browse. Page Up/Down or LB/RB move eight. F or LS filters. Drag or the right stick pans. Wheel zooms. Home or R3 fits. C or L3 locates. Enter or A guides. M, View, Backspace, B or Esc closes. |
| Developer cash and speed | Developer-only F12 refills to 10,000. F10 cycles 1×, 2×, 5× and 10× walking and ferry rates. Car and ride speeds stay independent. |
| Teleport and fast travel | Developer-only T or X travels to the selected named stop. A right-click road pin can be followed by T or X. Ordinary profiles cannot teleport or refill. Preserve public transport, paid services and fares. Never move an occupied car via map travel. |
| Other vehicles | Preserve original ferry, plane availability, ride boarding, selection, camera, early return and pause. The airport plane switch has no authority over parked cars. |

## Evidence and acceptance

Run `python3 -B -S Tests/run.py` and repeat with `--sanitize` on a supported compiler. The synthetic test world is for physics and input only. Check a real round trip at two heights, reboarding, a second vehicle, an occupied pad, both blocked doors, simultaneous commands, a cliff, zero charge, traffic, pause, a changed safe area, focus loss and shutdown. Demonstrate keyboard, a physical Xbox controller and touch with actual screen sizes. Record per-tier performance, map position and the first frame after dismount. Force a quit aloft in a disposable journey. Cold-load the same journey with the last ground anchor and identical inventory, purchases and wallet. Repeat in each profile mode and verify the live originals before and after.

Keep exact source, host and asset identities, build and audit receipts, commands, limitations, log evidence and rollback in a new developer log for each published build. Stop on any failure and preserve that recipient. Roll back by leaving the isolated candidate unused. No merge or release is authorised by these instructions.
