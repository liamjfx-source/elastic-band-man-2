# V2-012N · Keep the free swing held for native review

Dot, use only the private duplicate that already has #135 at b412ca4e11339e691195ebefce434a4baf7159ec. Apply `git apply --ignore-space-change Tools/SwingHold/after_135.patch` from its project root with that patch copied in. It targets just Swing/EBMSwing.h and .cpp as embedded in #135. Retain your relative include fix, voluntary release distinction, fixed wall hook, roof, current input map and native witness. Do not overlay the older #120 on top. The previous playable shortcut stays on legacy free grip.

## Why this change

The existing attached check cancels even a valid grip on any finite frame over 250 ms. The strict witness requests a frame capture after checking Held and schedules the actual release separately. A slow intervening frame is one possible explanation. No delta or rejection code was in the report. The actual cause on the brick wall remains unconfirmed.

A slow update now checks every host, physics, ownership, support, range, chest ray and twin gate, moves the last-position sample and redraws. It adds no pull, charge or catch-up. Negative and nonfinite time still fail closed. No grace for a missing or blocked grip. Normal frames retain the same force. Release rechecks once, keeps the original boost and passage sweep, and never substitutes a forced launch for a failure. The first reason from that very sample is logged.

## Read the result

The existing `-EBMSwingNativeSmoke` also turns on the new records. For normal isolated input with free swing enabled use `-EBMSwingTrace` to get the records alone. They are silent by default.

* `EBM_SWING_HOLD stage=press reason=attached` marks accepted ownership. A run of long frames logs `hold long-frame` once. Held time is simulated charge time.
* `drop` or `release-rejected` records the first failed gate. Hand 0 is the primary, 1 is the other, -1 is a shared gate. Step and span are centimetres. Check host-gate in CanFreeSwing. The other codes distinguish player, movement, ownership, range, support, obstruction, gap, charge and corridor failures.
* `cancel external` identifies a deliberate caller outside Update and Release. Check focus flush, forced EndGrapple, menu, back, possession and travel callbacks before changing physics. Preserve their authority.
* `release slack` leaves momentum alone. `release checking-corridor` still requires a clear path. Keep the existing EBM_FREE_SWING_NATIVE_LAUNCH criterion. The additional `launch dispatched` comes immediately after LaunchCharacter. It confirms dispatch only. Independent evidence of real post-release movement from that grip is still required. A fall or a wrapper success is insufficient.

Keep the switch out of the playable shortcut until Dot accepts the real attached release, clearance, momentum, interruptions and twin gap. Reverting these two source hunks restores #135. No content, saved data, host input, rig or map changes. No native execution, builds or tests by Astra.
