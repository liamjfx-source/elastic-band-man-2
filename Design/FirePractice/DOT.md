# F111 • Rui’s supervised practice station

**Private integration required.** This delivers the C++ side of the actual Working Fire Safety Set interaction. The existing set must still load, operate and report its states. An absent child, unbound gear or disabled switch does nothing. No replacement equipment, BP binary, new key binding, persistent item or progress reward is supplied.

## Start with the owner’s working set

1. Use a separate project copy and a private successor of F111. Keep the accepted map, practice map, waiting room, shared Core and other releases intact. Dot's 03:43 recovery records a staged set of 65 Core files and a manifest. The older V2 BPC_Interactor was missing Hint. Only the private candidate can establish compatibility. Do not infer a function signature from the package names Hint and TryInteract. Do not replace selected shared files in the live project.
2. Resolve the Core dependency privately before connecting the station. Preserve the existing interactors for the three switches and the shutter. The hospital layout's red alarm meshes are decorative and have no authority over the working bottle.
3. Copy the new FirePractice source directory to the game module. Create one private Blueprint child of AEBMFirePractice at the actual bracket grip, just in front of the wall. Assign Bottle to the owned set, Bracket to its mount and PracticeTarget to the supervised practice prop in the same room. A combined bottle and bracket actor is allowed. Keep the target instance valid after its flame goes out. Keep the hook clear of other interaction points, with at least one open position within 204 cm of the hero capsule centre. The text renders above the rack, follows the authored target and faces the camera. It has no collision.
4. Use `-EBMFirePractice` alone if the vendor already receives its own actions. That mode calls only the read event. Do not add a second E receiver. The adapter runs in standalone and accepts a single locally controlled pawn in the 10.5 m station zone.

## Bind the private read event

Override **Read Set** as a side-effect-free lookup on the assigned instances. Return one complete FEBMPracticeReading at the current instant. Its default is disconnected.

| Output | Exact producer in the private child |
|---|---|
| Bound | Actual interactor, working bottle, bracket and supervised target all resolve with usable state. Return false on missing pins or substituted objects. |
| Can Practice | The existing gameplay owner permits the visiting pawn to use the station on foot. False in transit, defeat, climbing, mounted play, menus or any incompatible action. |
| Holder, On Rack | Current actual carrying pawn, or null. On Rack requires the set to have confirmed docking on this bracket. A dropped bottle has neither. |
| Pin Out, Spraying | Actual pin status and live discharge from this set. Never infer either from input duration. |
| Nozzle, Jet Direction, Target Spot | World-space outlet, forward jet vector and real target contact point. Supply the intended jet direction even before discharge so aim guidance can function. |
| Target Lit, Out By This Bottle | The controlled target's live state and its real attribution to this bottle. Latch the latter on actual extinguish by this bottle until it returns or the target resets. Clear on a fresh flame. If the target has no attribution, leave false and keep completion held. |

The game requires the visitor to take the docked kit with the pin still in, release the pin, aim an unobstructed live jet within 5.2 m, extinguish the lit target and return the kit. The last aligned flowing sample must precede the attributed transition by at most one frame (200 ms maximum). This accommodates an outlet that shuts as the target goes out. The child retains control of resetting the kit and practice flame for another turn. A dropped, substituted or missing kit, interruption or stale target cannot complete the sequence. A pause cancels routed flow. Return the kit and begin afresh after an interruption.

## Optional routed E for a missing input connection

Use this section only if the working interactor accepts explicit actions and has **no** E listener on this candidate. Keep the existing host’s eligibility checks and selected input mode. The routing anchor comes from the public Rivercrest integration in #114 (`60bfd4b9222574c4fde83a1bf20267780e156b08`). In the private workspace run `python Tools/FirePractice/route.py <project-copy> <new-private-diff.patch>` with a new file outside that project. It emits a proposed two-insertion diff for EBMBuildingInteractions.cpp. Review local UI and interaction guards, keep existing accepted arcade priority and install only in that copy. No edits to the GTA profile, pad, touch or other input dispatchers.

Override **Request Set** in the same child. Dispatch to the existing validated vendor actions with its own actor focus. Take means pick up from this bracket, Unpin means use the actual pin interaction, Begin Spray means the press on the owned interactor, End Spray means its matching release and Hang Up means its usual rehang. Return true only for a consumed request. Keep the initiating interactor for an idempotent stop if Visitor goes away. End Spray must be safe after pause, lost focus or teardown even when the current reading is invalid. Do not call the generic controller interaction recursively.

Add `-EBMPracticeRouteE` alongside the main switch. Look at the hook and tap E to borrow. Face the practice target to use the pin, then hold E there. Releasing E, losing permission or aim, leaving the room or extinguishing sends one matching stop. Aim at the hook and tap E to return. A second eligible station, unhandled request or ordinary nearby switch passes control back to the original Use path. The existing pressure, pin, spray, extinguish and reset rules remain in the pack.

## Native handoff

Dot owns the private binding and all native evidence. Keep this gated until actual pickup, pin, held spray, target credit, stop and rehang work together, and switches and shutter still work. The message `EBM_FIRE_PRACTICE attended pin flow credited-out returned` follows a completed in-person sequence. It does not establish shared Core compatibility. Retain the real-fire safety line for children. To withdraw the feature remove both switches, omit the optional diff, and return to the saved pre-integration candidate. Keep private files and generated host diffs off GitHub.
