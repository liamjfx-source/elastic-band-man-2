# Copper MX

**Source for an isolated UE 5.9 candidate.** This is a free, single-bike activity for the existing Copper Works dirt circuit. Keep its original truss, display bikes, tabletop mounds, ground and paths. No site coordinates were invented. The public sports receipt describes a 298.7 m lap. The actual track must be marked in the private copy.

## Borrow a bike

Stand between 30 cm and 6 m behind the chequered posts. The sign changes when the player is in the right spot. Pack skates, pogo and any street ride. Choose **Adventure Book → Out and about → Copper MX → Borrow dirt bike**. Close the book, move to ride and use the existing run control for extra speed. Reverse to brake. Cross the line to start the clock. Follow the lit arrow through the 11 intermediate pairs, then through the start again. Cross the finish on the ground. Stop and choose Return bike to put it away.

Bronze pays £6 for a complete lap. Silver at 42 s brings the cumulative prize to £11. Gold at 30 s brings it to £19. The first lap with a clean ramp landing adds £3 once. These are provisional gameplay numbers. Jumps are optional. The clock uses unpaused world time, interpolating the gate crossings. Personal best and air badge share a single profile transaction. No paid rental, combat XP, repeating prize, new account state or inventory purchase.

## Native join

1. Use the actual #176/#186 private source, with #145 named adventures, #155 book, #156 hands, the normal unified stretch and Classic Coil. Install the source of #184 Ride Club at `6d8ee0155dea0adf8f6cbf12f771bbb6a3f37f70`. This provides the bike balance solver and the single walking component. The R01 switch, shop purchases and R01 asset import are optional. Do not enable city or free-swing services for this feature.
2. Copy Source/ElasticBandManV2/CopperMX. Choose only one Tools/CopperMX diff. Match the **source option** used when installing #184. Keep Dot’s newer host guards and current input profiles. DONORS.json lists reference hashes with LF endings.

| Ride Club host | Matching Copper diff |
|---|---|
| field.patch | after_ride_field.patch |
| skates.patch | after_ride_skates.patch |
| pogo.patch | after_ride_pogo.patch |
| both.patch | after_ride_both.patch |

Each adds a conditional capture to the existing Riding frame and a speed choice to the existing CalcVelocity. With pogo it reuses that PhysWalking dispatch. Otherwise it adds the same single guarded branch to PhysWalking. Do not install a second walking override. Other motion, gathering, attacks, ledges, vehicles and existing gear retain priority.

3. Build the editor target in the private candidate. Preserve the original #104 Tools/Meridian/forms.py and materials_editor.py from `3843b8a736fe376f4d3a74446e413ceb8fd020ef`, plus #184 Tools/RideClub/cycles.py beside Tools/CopperMX. Execute import_editor.py with Python and Geometry Script in the disposable editor outside PIE. It refuses an existing MX01 directory. Include `/Game/Generated/CopperMX/MX01` in the cook. Eight original mesh recipes, one material. No original rider, skeletal mesh, third-party model or level import.
4. Place one EBMCopperMX actor in a separate successor of the current course. Draw the DirtCentre spline in the actual riding direction. Point zero is the start line. Set Closed Loop. Place at least eight points, closely following curves and both sides of each crest, 0–1 m over the real pawn-blocking dirt. Keep a clear 6 m approach directly behind the line. No public or automatic course placement. Keep the actor unscaled and its supports loaded.
5. Set HalfTrackCm to a measured clear half-width in 220–600 cm. It must fit every turn. The route uses the nearest projected lane and rejects distant portions that overlap within that allowance. Put at least one actual crest point index into RampPoints. Use the top of the approach slope. Each needs a rise of at least 19 cm in approximately 2.5 m, 6.85 m clear after the start line and 14 m before the finish. Space different crests by at least 16 m. A missing physical mound or missing support withholds admission. Do not create an invisible jump plane.
6. Add `-EBMCopperMX` in the isolated candidate. Only a complete course and asset set exposes the activity. Check twelve pairs of nonblocking pennants against real scenery. Preserve the earlier launcher. Keep private alignment data out of GitHub.

## Movement and timing

The new ride is a ground activity on the same possessed character. It keeps the original capsule, camera, input and real movement collisions. The two wheels sample support 124 cm apart. Four suspension links reach the moving axles. Bar and front wheel steer together. Both real palms and feet must match the evaluated pose. This is character-driven riding with visual bike hardware. It has no independently simulated motorcycle chassis or bike damage.

Near a marked ramp, only real forward movement up an incline can attempt a jump. A short swept capsule preview must find supported landing space on the same course before any lift. Normal falling and air control then take over. The rider can miss the landing. No teleport or queued launch. A verified rise, descent and subsequent physical contact count toward the optional air badge.

A lap requires continuous evaluated contact with the bike, signed distance, each gate in order and sufficient actual travel. Leaving the lane, a conflicting movement owner, lost contact or a long frame can return the bike without a result. Timing and balance need native judgement. Dot owns all course binding, imports, compilation, controls, camera, real lap, airborne and save acceptance. No author tests. Remove the switch to park this activity and retain the progress validator. To withdraw fully reopen the preserved donor with its own profile root.
