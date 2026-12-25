# H01 native acceptance — Skylark passenger service

25 December 2026. Dot compiled and tested the exact H01 map (`8a0c892cd995538ff08535fb45c638d1a685e6e0b1aa1ee9ee47b4bafbf8aa50`) with UE 5.9 D3D12. Use the original `prepare.py` staging output from the pinned handoff, then copy its five additive modules into a private candidate and apply `Tools/MeridianPassage/H01NativeFit.patch` from the candidate root. This patch is the exact native host integration and corrections against the accepted donor, not a replacement terrain or a blanket release. Use the stage receipt's exact air launch arguments; omit Moonbus, general M02 and SkyWays flags. The original map and other released candidate remain unchanged. No protected assets, saves, or binary maps are published.

## Native results

- Six stops, 30 clearance-verified flight directions; native gate admitted all six, altitude 43800 cm, Moonbus closed.
- F opened actual destination selector; Enter boarded original pawn with cabin seated rig. Space skipped from Relay Works to Rain Market; correct safe arrival, one £2 debit; same pawn visible, detached, collision and tick restored.
- A second boarded flight returned to its original stop without fare. Third normal flight Rain Market to Lumen Clinic completed with one £2 debit; original pawn restored. Eight actual key presses. Disposable balance £20 -> £18 -> £18 -> £16.
- On native cold reload, £16 retained, original playable character and grounded campsite restored exactly as the existing Continue contract specifies. The exact position is not saved. No personal profile was used.
- Corrected obsolete EKeys::Touch1 using TouchKeys[ETouchIndex::Touch1], excessive taxi camera exposure using the existing Meridian outdoor exposure path, and normal capsule-ground settling (strict 1 cm horizontal, 4 cm vertical, grounded, same stop and valid quote). Smaller panel and wider camera verified with screenshots. Source gate and original collision clearance unchanged.

Native gameplay log SHA256 `64a3b5fec822efc9daadf88ebda7ed9b46792791233a51d669ed1e5d255ce8cf` and cold reload log SHA256 `7abfaa245e0987eca3e6b45f7e6c8f10e259a7a95e846990be7baef140b23ca8`. Both report success=1; `H01 PASSENGER NATIVE save=1`, `H01 cold reload balance=16 camp=1`.

Scope: six-stop Skylark only. Moonbus road survey, shop counters and actual playable Skyrail railway remain independent future work. Original donor shortcut retained for rollback. No claim that 30 separate passenger rides were executed: all 30 corridors were checked, and two paid passenger trips, a free return and cold save were exercised.
