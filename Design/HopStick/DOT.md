# Hop Club

V2-023H • Astra • source for Dot's private UE 5.9 candidate

In **Adventure Book → Out and about → Hop Club**, make a pogo stick at the Woodland bench from one each of Metal, Rubber and Timber, or buy it for £18 during normal shop hours. Making it gives 19 Crafting XP. Choose Ride for this visit. Keep moving on a clear, level path. Walk for little hops or run to hop a little higher. Release movement to settle, then choose Pack to walk as usual. A stick starts packed on a new session. Skates must be packed before riding. Switching to skates clears the pogo selection.

## Real movement

The existing `UEBMPingMovement` keeps its sole walking and falling authority. The new optional walking branch only accepts a hop from ground contact, after 185 ms of continued movement pressure, with a recent visible pose and the same session, mesh and body. It uses the actual gravity, a short swept capsule arc and an endpoint footing check. It rejects a blocked arc, missing floor, excessive step height, rough slope, forced movement, large frame gap or a conflicting action. The normal walking branch is unchanged when a hop is refused.

An accepted hop supplies the upward velocity to that movement component and immediately starts ordinary falling physics for the same time slice. It retains horizontal velocity and normal air steering. The arc preview is a safety check. A steering change or moving obstruction can change the actual landing. There is no queued launch, auto-aim, collision resize, jump mapping, second pawn or input path. Current design heights are 77 cm walking and 106 cm running. The long aimed stretch and normal adventure jumps keep their own settings.

Both hands aim at the bar and both feet at the pegs. The arm solver uses the same palm bases and hand-to-middle-finger fraction as Field Hands. All scene work happens on the game thread. The worker sees captured values only. The late component checks evaluated contacts before displaying the parts or admitting the next launch. An 8 cm stroke compresses the visible helix beneath the frame. Interruption, a missing pose, a change of mesh or a lapse in observed motion cancels the current landing credit. A change of equipment or profile cannot restore an in-flight hop.

3, 15 and 60 successful forward landings attach ribbons and pay £2, £4 and £7 once each. Only an accepted spring with a measured rise and fall, at least 68 cm of travel, 42–145 cm of peak rise and a supported landing can advance the counter. The transaction commits the new total and any payment together. Ordinary jumps, teleporting to a new station, skating, holding still and penalty recovery have no reward path. Play can continue after the third ribbon. Prices, timings and prizes are provisional.

## One installation path

Use a separate copy of the connected Tools and Band Combat donor. These files target the native archive chain, including the actual #153 and #156 pose headers and #155 book, all of which must already be materialised. Public main alone stores those revisions in archives. Preserve Dot's existing profile, map and controller corrections.

1. Copy `Source/ElasticBandManV2/HopStick` next to FieldHands. Keep `stance.inl` inside that directory. Use **one row** of the following table and apply the three matching diffs in `Tools/HopStick` from the host root. REFERENCES.json lists LF text identities. Keep the established native donor functions when folding a newer copy.

| Private source state | Pose | Movement | Village |
|---|---|---|---|
| #176 Field Flight without #165 | after_156_rig.patch | after_156_movement.patch | after_156_book.patch |
| #176 plus #165 with its after_156 rig, walking and village edits | after_165_rig.patch | after_165_movement.patch | after_165_book.patch |

The first row does not require inline skates. To introduce them later, start with the preserved pre-pogo copy, apply the skates first and use the second row. In a combined host keep a single PhysWalking override and the existing #165 CalcVelocity. Keep one mesh proxy call after the normal pose, work and firing captures. The activity should only claim that proxy if the earlier captures declined it. The book adds an install line and an availability check on the original Out and about shelf.

2. Build the Development Editor target with UHT. Stage `Tools/HopStick/import_editor.py` and `spring.py` next to #104's original `Tools/Meridian/forms.py` and `materials_editor.py` from `3843b8a736fe376f4d3a74446e413ceb8fd020ef`, checked by blob in the importer. No district or travel service needed. In a disposable editor outside PIE execute that importer with Python and Geometry Script. It refuses an existing target. Include `/Game/Generated/HopStick/P01` in the private cook. Four original meshes and one material, no base skeleton edit.
3. Add `-EBMHopStick` to the working standalone adventure with the current unified stretch and Classic Coil pose enabled. No extra bindings, plugins, clocks, maps, city or free swing switches. An absent library, incompatible rig or disabled pose withholds the chapter.

## Native evidence for Dot

Use a disposable adventure. Check purchase conditions, recipe, insufficient funds, duplicate refusal, wear/pack, actual sole, grip and spring positions from both sides, travel onto a rough path, low ceiling, open ledge, a turn and an emergency stop. Verify the distinctive 47-bone body at ground, peak and landing. Look for no late impulse after charge, roll, work, combat, transport, menu, ski, hang or a jump. Compare the original high launch and grounded marker. Confirm a three-hop award, save and reload with one ribbon, no repeat payment and a packed stick. If the rig does not align, retain the contact checks and correct the local calibration before promotion.

Normal save retains the one item plus `hopper` v1 with receipt and complete landings only. Keep its validator for those profiles. For rollback disable the switch or return to the preserved build with its own unchanged saves. Source base `4b319db56c1ae712c9e8dddd6a9edead192c445a`. No private assets, native run, testing, capture, import or deployment by Astra.
