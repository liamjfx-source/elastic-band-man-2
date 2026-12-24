# R48 • Zermatt to Gornergrat

This is the self-contained Unreal Engine 5.9 C++ source trial. It runs in its own game window using UnrealEditor on Windows. The normal Elastic Band Man project, saved games, launcher and main map are never opened. No paid assets or installed project folders are required. A UE 5.9 install with Win64 C++ build tools is required.

## First launch

Extract the complete folder to a short local path. Use the next free native slot. In PowerShell in this folder run the following commands in order. The two scripted tests exit their own test window. Ride leaves the play window open.

```powershell
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Smoke
.\Run-R48.ps1 -Mode RoundTrip
.\Run-R48.ps1 -Mode Ride
```

If Unreal is in a custom location, append `-EngineRoot 'D:\UE_5.9'` with the actual engine root. The script recognises UE_5_9_ROOT and the normal Epic install. It preserves an occupied editor slot. The first build can take longer while the engine compiles shaders. The script checks the file manifest and builds only this project. Keep the UE log and build log in Saved/Logs. A failure is a trial failure. Never replace an existing level or private source with the contents of this folder.

## Take the train

Start on the Zermatt GGB platform. The destination defaults to Gornergrat. Press **E** to pay and board when doors are open. If the train has gone, press **Q** to wait for the train travelling in the right direction. **C** changes between window, opposite side and exterior views. **K** advances to your selected station. You can also ride continuously and use **E** at any intermediate stop to leave early. At the selected station the train waits until the landing is clear, then puts you back on the platform. The return destination defaults to where you boarded.

| Action | Desktop | Gamepad |
| --- | --- | --- |
| Choose a destination | Left and right arrows | D-pad left and right |
| Wait for the matching departure | Q | D-pad up |
| Board or leave when fully open | E | Left face button |
| Skip to the chosen stop | K | Top face button |
| Change onboard view | C | Right shoulder |
| Move around the platform | WASD | Left stick |
| Look around on foot | Right-drag | Right stick |
| Jump | Space | Bottom face button |

The panel has clickable controls. Stand near either pair of platform doors, about 3.6 m from the track centre. If you walk away, return to the central part of the platform near the door positions. This trial starts as a first-person visitor with a temporary £12 purse. A £2 ticket covers the selected journey. Boarding cancellation before departure refunds it. Reopening the trial resets this test balance. The live character, progression and wallet stay in the full game.

## What to verify

- Smoke checks the actual platform queries, two paid rides, moving exit refusal, both directions, skip, restoration and camera handoff. RoundTrip advances the same timetable at 60× while occupied. It checks ten arrivals. Only a manual Ride test establishes ordinary player control and timing.
- In Ride, try all six stops in both directions. Check the ramps, operation from each side of the service, underground visibility, exit collision and the Matterhorn view. Capture a first-person screenshot on the platform and an in-car clip.
- The included terrain is the rail-only trial surface. The small game coach is built from original procedural geometry. A higher-detail artist model is supplied separately. The original survey and the trial have different height digests. Rails are fitted for this simulation. This is not navigation or live timetable data.
- Single-player trial only. No live save writes, automatic production deployment, multiplayer synchronisation, real payments or operator endorsement. Read SOURCES.md for credits and rights.

This archive is a source handoff. Local preflight and portable simulation checks are separate from Unreal compile, native playtesting and packaged release.
