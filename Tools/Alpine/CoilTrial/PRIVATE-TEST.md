# R48 with Classic Coil • private native review only

Keep this test folder on the authorised machine. It contains private source, Unreal packages and a local file manifest. Do not upload or archive it. Share redacted test evidence through the team register. The script copied the game module, targets and only the existing Classic Coil runtime asset folder. There are no copied maps, original saves, working game configuration or shortcuts here.

Use this extracted copy only, on a free Win64 UE 5.9 development slot. In PowerShell in this directory run the following in order. Inspect failures before continuing. Materials is optional and should be run only once per clean copy.

```powershell
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Materials
.\Run-R48.ps1 -Mode Smoke
.\Run-R48.ps1 -Mode RoundTrip
.\Run-R48.ps1 -Mode Matrix
.\Run-R48.ps1 -Mode Views
.\Run-R48.ps1 -Mode Matrix
.\Run-R48.ps1 -Mode Ride
```

Use `-EngineRoot` as described in START-HERE.md for a nonstandard install. This test loads the full project's AEBMCharacter with the existing Classic Coil driver. Its isolated passenger mode, test purse and cameras replace the first-person shape trial only here. Move on the platform, wait with Q, board with E, select views with C, skip with K, step off at an intermediate stop with E and travel back. The fourth camera is the aisle and the fifth should show the seated band character. Observe its hands, knees, back, head and shoulders against the seat, aisle, table and cabin roof. Check the character's colours, standing mesh, controller, camera boom, walking and jump both before and after the journey.

At startup expect INITIAL with root_cm=280000 and gap_cm=2.15 followed by GROUNDED at stop 0 after three stable frames. Each run starts fresh. Report any EBM_R48_FAIL entry and any EBM_WORLD_FALL waiting event, even if the rest looks good. Never override the manual fall safeguard. The return journey uses the original timetable. Only this private test uses an elevated scene origin.

The parser requires 47 bones, 15 clips, two successful seat attachments, five cameras in each direction and two successful walking mesh restorations. It rejects a fallback character. Native mesh deformation and absence of clipping still need visual evidence. Close the isolated window to return to the original test environment. Do not promote or merge changes into a working map from this folder.

## Optional combined scenic candidate

Only a copy staged with `coil_candidate.py --scenic` includes this option. Verify should report Woodland. Materials should generate three local finishes. Verify again before Smoke. The appearance can be compared in the same project and animation using the two commands below.

```powershell
.\Run-R48.ps1 -Mode Views -Scenery Open
.\Run-R48.ps1 -Mode Views -Scenery Woodland
```

Each run must capture ten different frames and restore the hero. In 03 compare head and feet, then check the 09 right window, 02 and 05 in the aisle, 01 and 10 on foot. The animation should remain seated on the blue cushion. In Woodland require the tree and slope events. Open must still pass without those two events. Inspect tree contact, mountain shadows, terrain, seat exposure, framing and timing. Earlier standalone shortcuts stay separate.

When staged with `--seat`, this folder also holds one private, animation-only train FBX in Pose. Run Materials once on the fresh copy to import it on the existing skeleton. Choose `-Pose Train` for the new seated animation. Use `-Pose Original` to compare the chairlift posture in the same vehicle. Run Views with `-SeatScan` for the local clearance report. Keep the trials separate and never copy an FBX or generated package to a public branch.
