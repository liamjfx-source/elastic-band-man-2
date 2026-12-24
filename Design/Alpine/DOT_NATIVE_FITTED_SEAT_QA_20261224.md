# R48 native fitted passenger pose acceptance — 24 December 2026

Source tested: `75aa9477c5f481343ad538cb1255f28782316222` on the isolated railway branch. Prior main game and earlier shortcuts retained. This is standalone railway acceptance only, not a production map transfer.

## Native receipt
- Windows Python 3.13 + bpy 5.3.1 locally exported 47-bone animation-only FBX, 73 frames, 30 Hz / 2.4 s, 523,164 bytes, no mesh. Staged 172 inputs / 91,163,905 bytes with 15 original loco clips intact.
- 48/48 Win64 UE 5.9 build steps passed (194.16 s). Three materials and animation-only import passed; log confirms existing skeleton and duration 2400 ms. Verify passed before and after. Existing Lift, Coaster and donor untouched.
- Original Snow Views+SeatScan 34/34 (20.20 s); Fitted Snow Views+SeatScan 34/34 (20.17 s); 20 unique 1440×900 images reviewed.
- Fitted Smoke 24/24; RoundTrip 32/32; full 30-pair Matrix 210/210 with refunds, blocked, early, denied and restore checks. All five starts grounded (three consecutive frames), normal exits and no world-fall hold. Matrix 7.56 s accelerated, not a continuous timetable test.

## Signed floor and seat measurements (cm)
| Measure | Original min–max | Fitted min–max |
|---|---|---|
| Aisle shoe | 10.67–10.79 | +0.02–+0.03 |
| Window shoe | 10.48–10.79 | −0.17–−0.17 |
| Seat cushion | 4.92–5.05 | +0.10–+0.10 |
| Top | 231.46–231.98 | 226.48–227.01 |

Fitted individual scans 2–9: aisle 0.03,0.02,0.02,0.02,0.03,0.03,0.02,0.02; window −0.17 all; cushion +0.10 all; top 226.66,227.01,226.53,226.69,227.01,226.48,226.74,227.00. The window sole overlaps floor by 1.7 mm; this is numerically signed, visually flush with no obvious clipping. The actual rendered pose shows pelvis on cushion and shoes on floor, hands and knees visible, no obvious armrest/knee/head intersection. Higher camera frames the full character and clears the armrest. Exterior, glazing, tunnel and snow landscape remain readable and unchanged by the pose.

## Disposition
Pass bounded native regression and visual review. Operator created separate desktop shortcut **Blackwater V2 - Elastic Band Man Fitted Railway (Test)** with Snow/PBR, Woodland and Train pose selected. Previous shortcuts retained; live game left closed. Before/after actual native captures delivered privately; all character, binary maps, generated animation and local logs remain private. Neither continuous real-time timetable, world join, accessibility nor production deployment is implied.

