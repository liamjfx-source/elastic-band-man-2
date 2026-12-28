# R48 with the Classic Coil character

Use only on the authorised Windows machine with the existing approved private character and game module. This separate local candidate checks the real animated character against the R48 passenger system. No world map, player save, existing project configuration, account, launcher or master model needs to move. Keep the resulting folder private and outside Git. The [public standalone train](PASSENGER.md) remains usable without any character files.

## Prepare on a free native slot

Start in a clean checkout of the nominated railway commit, in a PowerShell window with Python 3.11+, Pillow, NumPy and SciPy installed. Use Git LFS for the original POLARIS source. Set the example character path to the folder containing the existing Classic Coil project's .uproject. The snapshot script creates only a new local folder. It refuses linked paths and existing destinations. Leave other UE sessions undisturbed.

```powershell
$source = 'D:\Private\Coil'
$work = Join-Path $env:TEMP ("R48-" + [guid]::NewGuid().ToString('N').Substring(0,8))
git lfs pull --include="Art/Alpine/Train/*"
python Tools/Alpine/rail_bed.py "$work/Passenger"
python Tools/Alpine/trial_surface.py "$work/Passenger"
python Tools/Alpine/coil_candidate.py "$source" "$work/Passenger" "$work/Seat"
python Tools/Alpine/coil_candidate.py "$source" "$work/Passenger" "$work/Seat" --stage
Set-Location "$work/Seat"
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Materials
.\Run-R48.ps1 -Mode Smoke
.\Run-R48.ps1 -Mode RoundTrip
.\Run-R48.ps1 -Mode Matrix
.\Run-R48.ps1 -Mode Ride
```

Inspect each return code and stop on any failure. Materials is optional. For an alternative UE install add `-EngineRoot 'D:\UE_5.9'` to the launcher calls. See [the private visual test card](../../Tools/Alpine/CoilTrial/PRIVATE-TEST.md). Retain the approved native game closed unless its owner explicitly asks to launch it.

## Data and motion

The first candidate command reads the reviewed driver, tests the module constructor anchor, checks the real character installer, verifies the mesh, skeleton, 15 animation clips, six materials and eight textures, checks route data and calculates a manifest. The second repeats these checks and materialises the test. A staging failure does not produce a valid launch manifest. The untouched source is never used as a launch directory.

The staged module keeps the source project's game classes and build targets. The trial mode spawns AEBMCharacter, invokes the existing Classic Coil hook, uses a disposable ticket balance, and reuses the standing character's palette on the temporary seated mesh. The projected hip is (769.5, 54.4, 141.7) cm in the uphill coach, 14 cm above the aisle cushion. The lift animation provides an initial seated pose. Its knee movement and arm reach need visual review in the train. An extra camera looks across the aisle. The light trial and public detailed trial use four views and an asset-free visitor. Only the private copy uses five views.

The parser checks the active 47-bone, 15-clip character, two seat attachments, both five-camera cycles and two mesh restoration events. Failure to sit prevents the transaction. The movement, collision, camera and ticket checks also apply. A private project with different source or missing assets should be reconciled with the lead. Do not replace the owner's code to make a preflight pass.

## Portable validation

```sh
python Tests/Alpine/test_rail_candidate.py ../Passenger --pwsh pwsh
python Tests/Alpine/test_rail_sightlines.py
python Tests/Alpine/test_rail_checkout.py
```

The candidate tests use temporary placeholder file headers, the public integration recipes and labelled parser fixtures. They assert no source change, dry-run safety, rejection of an altered driver, missing animation, unsafe target and linked assets, and a correct test manifest. These checks do not use private files or launch Unreal. Native acceptance and a world junction are separate.

## Reviewed character headers

The donor's `EBMCoilAnim.h` can be either the canonical Classic Coil header or the exact pair of public read-only getters inserted by `Tools/ClassicCoil/native_smoke_adapter.py` at main commit `8b8d42e`. Both getters must appear together and keep the reviewed return expressions and location. The .cpp must still match the canonical source. The check reads UTF-8, allows a byte order mark, normalises line endings and trims outer whitespace. It never patches the donor. PR #55 supplied this compatibility change. Run `Tests/Alpine/test_rail_candidate.py` against the passenger cache to test both forms and the refusal cases.

## Startup at Zermatt

Dot traced three first-frame private failures to the donor's world-fall safeguard before the platform was acquired. With the survey's 2,800 m datum, Zermatt's deck is around −119,447 cm. The original solo observer had no game fall detector. The private Entry test now places the single railway root 280,000 cm higher, so world Z corresponds to the profile's altitude above sea level. All geometry, the fitted terrain, rack and vehicle parts stay local to that root. The view, pawn, platform probes, sky and track-occupancy checks explicitly cross between the two frames. Route grades, fare logic and displayed altitude are unchanged. This translation is never applied to the main game, the survey map or the standard rail trial.

The initial centre uses the character capsule height plus the engine's normal 2.15 cm floor gap. After collision registers, the first landing must pass the same downward platform trace and full capsule clearance used for alighting. Only an active, colliding character in a walking or falling movement mode can be placed. The one-time setup runs before dispatch. It never clears a manual fall hold. Before admitting passengers or running scripted steps, require three consecutive frames of possession, actual platform and walkable instanced floor support, walking movement, collision, player view and a valid Coil mesh. An eight-second gate with 250 ms per-frame cap handles start-up hitches. A failure logs the specific missing evidence. A second placement cannot be used to correct a failure after gameplay starts.

Use a fresh isolated copy. Run Smoke, RoundTrip, Matrix, Views and another Matrix in separate processes. The log must include INITIAL then GROUNDED. Reject any world-fall wait even if a later event appears successful. Keep all private images and character files on the authorised machine.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial \
  Tests/Alpine/test_rail_entry.cpp -o /tmp/r48-entry
/tmp/r48-entry "$CACHE/R48Ground.r48"
```

## Native result and revised passenger framing

Dot's [#59 native receipt](https://github.com/liamjfx-source/elastic-band-man-2/pull/59) covers the isolated private project at `80cab9e5b2e653eccc091fd3db5c8939ebc3af7c` with [the altitude correction](https://github.com/liamjfx-source/elastic-band-man-2/pull/58) integrated at `4a49504dc8a0dfefa9f359a21acaf5fc90a379c9`. The operator reports 47/47 Win64 build steps, Materials 2/2, Smoke 20/20, accelerated RoundTrip 28/28, two Matrix runs at 206/206 each and Views 22/22. All five starts had three grounded frames and no world-fall wait. The separate Elastic Band Man Railway (Test) shortcut keeps that build. The personal game, original shortcut and saved progress remain separate.

Frame 03 cropped the top ring and lower legs, while frame 09 contained a partial mouth and head on the right. The new seat camera looks from (793, −112, 207) cm across the opposite seating bay. At rest, it aims at (790, 54.4, 168) cm with an 84° field at 16:10 and maintains vertical framing across aspect ratios. Zoom progressively reframes towards the face. The direction rotates with the coach on a gradient. The occupied-side window moves 35 cm towards the glass. The opposite window and the unoccupied train keep their existing positions.

Use a clean background Blender with NumPy and Git LFS train files. Export the nine optical settings directly from the C++ implementation. The posture test uses the existing Classic Coil rig and Lift pose recipes, without the private master, animation FBX or skin. It tests the 72 intervals and loop seam, padded joint projection, sightlines through the actual POLARIS interior, all zoom levels and coach rotations. Feet remain in frame even where a far toe is naturally obscured by an opposite cushion. A bone-based pass cannot prove the rendered silhouette. Repeat private Views and compare 03, 04, 06 and 09 with the original, then manually pan, zoom, reset and inspect the moving train.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -ISource/ElasticBandManV2/AlpineRail \
  Tests/Alpine/test_rail_camera.cpp -o /tmp/r48-optics
/tmp/r48-optics
/tmp/r48-optics --rays > /tmp/r48-rays.tsv
/tmp/r48-optics --framing > /tmp/r48-framing.tsv
R48_CAMERA_RAYS=/tmp/r48-rays.tsv python Tests/Alpine/test_rail_sightlines.py
blender -b --factory-startup --python-exit-code 1 --python Tests/Alpine/test_rail_posture.py -- /tmp/r48-framing.tsv
```

## One passenger project with both landscapes

The optional `--scenic` argument includes the [woodland](WOODLAND.md) and slope modules in a new private candidate. The private build keeps its existing game sources and only gains the scoped rail definitions and dependencies in the staged module. It uses the public landscape and train payloads without repacking the character. Leave the earlier validated project closed. Start from the railway checkout with the `$source` and `$work/Passenger` prepared above and an unused output path.

```powershell
python Tools/Alpine/coil_candidate.py "$source" "$work/Passenger" "$work/CoilScenic" --scenic
python Tools/Alpine/coil_candidate.py "$source" "$work/Passenger" "$work/CoilScenic" --scenic --stage
Set-Location "$work/CoilScenic"
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Materials
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Smoke
.\Run-R48.ps1 -Mode RoundTrip
.\Run-R48.ps1 -Mode Matrix
.\Run-R48.ps1 -Mode Views -Scenery Open
.\Run-R48.ps1 -Mode Views -Scenery Woodland
```

Use the same clean candidate to compare lighting, slope material and woodland. Verify checks every staged input again after the three finishes are generated. If a configuration file changes, stop and keep the redacted error, without sharing the file contents. The two scenery modes use the same 3091 mesh, five views and approved rig. The scene option adds eight public inputs, including the hashed tree distribution. The Open mode uses the original surface palette. Check both against the original #59 frames and note any repeated world fall, detached mesh, lost colour, obscured window, foot or head clipping and any frame rate loss. `-Mode Ride` defaults to Woodland with this build. Using `-Scenery Open` reverts the presentation for that launch only.

## Train surfaces and signed seat measurements

Use a fresh scenic Classic Coil candidate built as above, retaining all previous shortcuts. Keep the source, generated local assets, rendered frames and gameplay evidence private. After Verify, Materials and Verify, run a comparison on the same host with the same camera path.

```powershell
.\Run-R48.ps1 -Mode Views -Scenery Woodland -Finish Original
.\Run-R48.ps1 -Mode Views -Scenery Woodland -Finish PBR
.\Run-R48.ps1 -Mode Views -Scenery Woodland -Finish Snow -SeatScan
```

The optional scan requires the private POLARIS Views test. It reads the current LOD 0 skinned positions once near each seated viewpoint, in the local frame of the uphill coach. Only the signed aisle and window shoe clearances above the 82 cm floor, underside near the 127.7 cm seat cushion, and highest point are logged. Each value is in cm. Positive shoe values mean air below the mesh. The underside test uses a small volume near the pelvis and can include a band overhang. The readings are diagnostic. Check them with the Seat view before adjusting a pose. The scan fails if a measurement volume is empty. CPU skinning can flush the rendering thread, so this mode is unavailable in performance runs and regular play.

The new finishes use the same 265 sections, triangles, instancing and model hash. `python Tools/Alpine/rail_finishes.py` checks the runtime table against the reviewed GLB. Use `--write` only to regenerate the header. Where surface classes share a colour and draw pass, the authored finish with the highest total source triangle area wins. This resolves four ambiguous keys while preserving the 63 existing material instances. The glazing keeps its Fresnel opacity, the aisle lights retain their tunnel logic and each scalar is read back before the setup is logged. A non-default selection requires newly generated material parents in this isolated extraction. The Snow comparison uses a linear RGB lower-hemisphere value of (0.14, 0.16, 0.18) on the single Woodland skylight. This is a tunable approximation.

Portable checks use `python Tests/Alpine/test_rail_finishes.py` and C++17 `Tests/Alpine/test_rail_footing.cpp` with include directory `Tools/Alpine/CoilTrial`. They exercise all 265 groups, scalar defaults and synthetic foot contacts. Only an actual private render can establish the visible result.

## Fitted train pose

The [#66 native measurement](https://github.com/liamjfx-source/elastic-band-man-2/pull/66) found up to 10.79 cm of clearance below the shoes and 4.91–5.05 cm below the seated body. The train pose lowers the seated hip from 141.7 to 136.75 cm and solves a new leg chain around the front of the cushion with fixed ankles. The 47-bone motion keeps the original chairlift torso, hand, finger and head movement. Only the lower elastic chain gains reach. A higher seat camera clears the armrest. The unchanged stock camera and Lift clip remain the default.

Use a Python process with the same Blender bpy and NumPy packages as the approved rig or use background Blender. No character master or other .blend input is needed. Use the private donor and Passenger inputs above. The new paths must be outside all projects and checkouts. From the exact railway source checkout run the following with a new scratch folder each time.

```powershell
python Tools/Alpine/rail_pose.py "$work/TrainMotion"
$seatClip = "$work/TrainMotion/AN_Coil_R48Seat.fbx"
python Tools/Alpine/coil_candidate.py "$source" "$work/Passenger" "$work/CoilFitted" --scenic --seat "$seatClip"
python Tools/Alpine/coil_candidate.py "$source" "$work/Passenger" "$work/CoilFitted" --scenic --seat "$seatClip" --stage
Push-Location "$work/CoilFitted"
.\Run-R48.ps1 -Mode Verify -Pose Train
.\Run-R48.ps1 -Mode Materials
.\Run-R48.ps1 -Mode Verify -Pose Train
.\Run-R48.ps1 -Mode Views -Finish Snow -Pose Original -SeatScan
.\Run-R48.ps1 -Mode Views -Finish Snow -Pose Train -SeatScan
.\Run-R48.ps1 -Mode Smoke -Finish Snow -Pose Train
.\Run-R48.ps1 -Mode RoundTrip -Finish Snow -Pose Train
.\Run-R48.ps1 -Mode Matrix -Finish Snow -Pose Train
Pop-Location
```

Check exit codes at every step. If an import fails keep the earlier build and the detailed log. Never overwrite any existing clip. Materials imports the isolated animation under `/Game/RailTrial/Passenger` using the existing Classic Coil skeleton. It rejects another skeleton or a period other than 2.4 seconds. The launch manifest covers the FBX, import script, original character packages and C++ hook. Compare all eight signed clearances, actual contact, any knee or armrest intersection, head clearance, torso motion, both shoes and all camera modes with the previous build. Report the frame extrema and any clipping. Retain FBX, frames and materials locally. No changes to the original Lift, Coaster, saves, controls or live project.

With a Blender executable, substitute `blender -b --factory-startup --python-exit-code 1 --python Tools/Alpine/rail_pose.py -- "$work/TrainMotion"` for the first command. Verify authoring and round-trip import independently using `Tests/Alpine/test_rail_pose.py` under factory background Blender. Compile `test_rail_camera.cpp` with the AlpineRail include directory and pipe the `--fitted` output into a local TSV. Pass its path and `--fitted` after the separator when running `test_rail_posture.py` in background Blender. The original `--framing` check remains available without the fitted flag. These checks do not use the private skin. Only actual game measurements and player-level images can establish contact.

## Separate two-way transfer trial

For the optional free level transfer between High Ridge and Zermatt GGB, use the [combined private test](CONNECTION.md) after both individual trials. It requires a fresh output directory and an intact two-way walk receipt. Original projects and existing launch targets remain unchanged.

## Boarding by coach

In a new trial choose A or B by standing at its painted entrance. Check the letter next to the route before boarding, then the car name on the ticket after boarding. Both have the same fare. The seated player, window views, aisle view and streaming character follow the corresponding articulated half. A always faces the uphill cab and B always faces the downhill cab. Service reversal changes the driver’s end, without turning seated passengers around. The view across the aisle stays with the passenger.

The game first checks the three disembark positions at the same door. If all three are obstructed it checks the other door. A fully blocked platform still holds the train. The gold High Ridge return works at either Zermatt door in the connected copy. A press that starts at one door and ends at the other cannot purchase a ticket.

### Evidence to collect

Use the [portable test instructions](PORTABLE.md) with `--case vehicle --case deck --case camera --case motion`. The POLARIS 3091 geometry has 8,069 face corners covering 1,871 distinct position and finish combinations around each seat at 0.1 mm precision. A half-turn about coach-local up matches these two sets exactly. The portable check samples both car frames at 25 cm intervals plus the terminal, comparing 676,350 eye, focus, seat and streaming coordinates to the actual coach transforms. It also checks 108 boarding positions. No private mesh is needed for this geometry check.

The updated Platforms and Ramps checks require six B purchases, six B exits and six return walks through the unmarked gap to A with normal movement. The capsule and default window have a 2 mm tolerance relative to coach B before and after each skip. The portable controller completed 216 reverse walks of 9.69–9.72 m and 216 ramp circuits under varied time steps and walking rates. Never reuse previous UE receipts for this change. Re-check current Win64 camera, attachment, restoration and sole contact. Existing desktop copies retain their earlier seating behaviour.

### Measuring the passenger in B on Win64

In a new private fitted build after Verify and Materials, choose one of the following with the same editor arguments as the other view checks. This optional operation reads the final animated skin. Keep measurements out of ordinary play and performance comparisons.

```powershell
.\Run-R48.ps1 @run -Mode Platforms -Pose Train -Finish Snow -SeatScan
.\Run-R48.ps1 @run -Mode Ramps -Pose Train -Finish Snow -SeatScan
```

Require one FOOT measurement before and one after each of the six skips, numbered 1–12 and identified as car B. Each reading follows at least ten frames and 0.25 seconds of animation. The B export is a half-turn in the coach's frame. Undo this turn in the sampled points before comparing soles and cushion to the same surfaces as A.

The [#68 A reference](https://github.com/liamjfx-source/elastic-band-man-2/pull/68) recorded signed aisle and window clearances of +0.02 to +0.03 cm and −0.17 cm, cushion +0.10 cm and top 226.48–227.01 cm. For this comparison flag any absolute foot or cushion error above 0.50 cm or a top outside 225–229 cm. Inspect signed values and the seated view in person too. Preserve failed evidence for diagnosis. The earlier A-only Views measurements and the comparison without a new pose are unchanged. Export numbers only. Keep skin data, local frames and private content off GitHub.
