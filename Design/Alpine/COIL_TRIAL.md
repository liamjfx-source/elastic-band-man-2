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
