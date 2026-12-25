# R48 • articulated desktop train

## Start

Build the [isolated passenger trial](PASSENGER.md) using the `--polaris` option. Retrieve the two [source assets](POLARIS.md) with Git LFS first. A clean generated archive is self-contained after extraction. The original baseline remains at `e1e6fea30a0da532ffc15da0fe3c5b4cdd1bcf99`. The detailed delivery contains 41 files. The first Linux build of R48-POLARIS-Trial.zip is 8,747,828 bytes, SHA-256 `4ca20190676214a95f4f1eb4c76a37565b0d9aadc794e9ece47159aa02bde4e5`. The source is the authority if platform compression or line endings differ.

In a fresh extracted project on a free Windows UE 5.9 slot, use the checks below. Materials is optional and runs a dedicated Unreal editor commandlet inside the new trial. It needs the Unreal Python and Editor Scripting Utilities plugins. Omit that command for an initial basic-material test. A failure requires inspection of the log before continuing. The final line opens a manual game window.

```powershell
.\Run-R48.ps1 -Mode Verify -Stock Polaris
.\Run-R48.ps1 -Mode Materials
.\Run-R48.ps1 -Mode Smoke -Stock Polaris
.\Run-R48.ps1 -Mode RoundTrip -Stock Polaris
.\Run-R48.ps1 -Mode Matrix -Stock Polaris
.\Run-R48.ps1 -Mode Smoke -Stock Light
.\Run-R48.ps1 -Mode Ride -Stock Polaris
```

Check a continuous, ordinary-speed ride with real input. Q waits, E boards or leaves, C switches camera, K skips. Left/right choose a stop on the platform. Test cancellation, departure, both window views and the chase camera in a tunnel, on a bridge and on a gradient. Ride to a middle station, get off at a clear landing, walk the ramp both ways, ride back and check the temporary balance. Capture an in-game screenshot, short recording and native timings with both stock options. Inspect Saved/Logs before attaching redacted evidence. No native engine results are established by the portable checks below.

## Operating copy

[rail_vehicle.py](../../Tools/Alpine/rail_vehicle.py) reads the exact reviewed GLB and generates POLARIS.r48v with SHA-256 `2b4409bec77d6723242553b6d43e5abc6f9b3d655cf43809d4ea754486531c61`. The manifest includes a machine-readable receipt. No Blender installation is needed for this conversion. Leave the art source intact.

- One handedness conversion changes GLB X/Y/Z metres into UE X/Z/Y centimetres. The 435,142 vertices include normal seams. All 329,224 triangles are retained in 265 grouped material sections. The lower equipment is shortened below its supports and the coupler is raised by 9.8 cm on the operating copy. The first seven groups follow the two body frames, four starboard leaves and articulation. The opposite doors stay closed.
- [RailMotion.h](../../Source/ElasticBandManV2/AlpineRail/RailMotion.h) fits the three bogie tangents, six wheelsets, five coaxial two-plate pinions and six roof collectors. Wheel phase comes from signed distance to the originating platform. The plate pitch is 12 cm with 16 teeth. The two rows of upper rack teeth are offset by half a pitch. The detailed test keeps a 115 m buffer each side of the train and refreshes it every 16 m. The base bars remain in place. The visual system assumes a constrained path and does not simulate motor torque or gear forces.
- Roof contact is computed where each collector plane meets its wire, including horizontal offsets on the bends. Each strip spans 48 cm. The simplified moving arm changes height about its roof pivot and lets the wire move laterally on its contact strip. The physical linkages use the artist silhouette. Their kinematics and dimensions are approximate.
- The window view is 1.20 m above the raised floor. The original higher centreline view caught the upper slider in five of 25 central rays. The checked view at local `(805, ±57, 202)` clears the 25-ray grid on both sides of the detailed train and passes the proxy box tests. A native image is still needed to confirm glass and reflections.
- In the two window views use right-drag or the right stick to look around. A 32° turn to either side and a local pitch of −15° to +17° avoid centring on the mullions, overhead slider or luggage shelf. The scroll wheel or triggers vary horizontal FOV from 87° to 32°. The tracking camera can orbit fully in either direction. A sphere sweep and two separate body checks divert an obstructed chase to a neutral window. F or a right-stick press resets the view. H or the left shoulder hides the panel until an arrival or exit request. Manual controls and the collision fallback still need an engine pass.
- The basic installation uses clear apertures, so its expected geometry log has `faces=322952 glass=0 paint=0`. With the material pass the expected count is `faces=329224 glass=1 paint=1`. The two generated finishes are an opaque tinted surface with an emissive control and a translucent Fresnel window material. The baked artist palette supplies the colours. Transparent sorting, low-light exposure, draw calls, memory and shader behaviour need inspection in the engine.
- The lower-detail path uses the stock proxy with no extra mesh load, rack tooth buffer, glass shader or individual cabin lights. It is a comparison target. No mobile performance claim has been made. Both choices keep the same player collision envelopes and station logic.

## Controlled interior-light comparison

The detailed doorway looked too bright in [Dot's native report](NATIVE.md). The earlier six omnidirectional bulbs used 560 lumens in the vestibule and 385 elsewhere. The new Aisle preset aims eight local spotlights down from just below the physical ceiling strips. Each uses a 41° inner and 64° outer half-angle. At the bench's daylight setting the entrance uses 4 cd and the other three bays per car use 3.2 cd. The roof and luggage-shelf diffusers have separate emission values. Headlamps retain the prior gain. There is no global exposure adjustment or change to the live game.

The lamp centres follow their rigid car. The same survey intervals as the civil mesh drive a smooth 11 m transition across each bore or gallery portal. Each source doubles its output under cover and returns to daylight at the far end. A position lookup handles a stop, reversal or skip without leaving lights at the wrong setting. The Light proxy has no dynamic interior fill. These shadowless spotlights are an approximation. Check for light leaks through the floor and measure the cost of the extra two sources on Windows.

Use a **fresh** detailed trial with both finishes. Compare `-Mode Ride -Cabin Original` to `-Mode Ride -Cabin Aisle` in separate launches. The first preserves the previous six point lights and uniform emission gain. The engine log must identify the selected variant, light count and five covered stretches. Do not change the earlier test shortcut. Inspect the entrance, accessible seats, carriage glass and ceiling under identical camera settings. Check the aisle under cover as well as in open daylight. A geometric sweep of 2,921 aisle positions and 160 light transitions verifies input bounds only. The actual exposure and performance still require native images and frame measurements.

## Portable checks

Run after building the passenger surface. The generated stock, overlays, staging ZIPs and logs belong outside the repository.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti \
  -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial \
  Tests/Alpine/test_rail_lighting.cpp -o /tmp/r48-lamps
/tmp/r48-lamps
python Tools/Alpine/rail_vehicle.py ../Passenger
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wpedantic -Wconversion -Wshadow -fno-exceptions -fno-rtti \
  -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_camera.cpp -o /tmp/r48-camera
/tmp/r48-camera
/tmp/r48-camera --rays > /tmp/r48-angles.tsv
R48_CAMERA_RAYS=/tmp/r48-angles.tsv python Tests/Alpine/test_rail_sightlines.py
python Tests/Alpine/test_rail_delivery.py ../Passenger --polaris
g++ -std=c++17 -O3 -Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti \
  -ISource/ElasticBandManV2/AlpineRail Tests/Alpine/test_rail_motion.cpp -o /tmp/r48-motion
/tmp/r48-motion
g++ -std=c++17 -O2 -Wall -Wextra -Werror -Wpedantic -fno-exceptions -fno-rtti \
  -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial \
  Tests/Alpine/test_rail_vehicle.cpp -o /tmp/r48-vehicle
/tmp/r48-vehicle ../Passenger/POLARIS.r48v
```

The 93,934 sampled poses gave a maximum bogie angle of 6.743° relative to the car and a peak wire offset of 20.473 cm on a 24 cm half-strip. The highest sampled rack elevation in the body frame was 22.103 cm. The operational body starts at 24.579 cm. These are sampled clearances, not an engine collision measurement or vehicle engineering guidance. All triangles passed the area and winding check. The native log parser is independently tested with synthetic events, including a missing model, incomplete restoration evidence, tampered source and wrong stop order.

The camera test checks 72,002 track poses in both directions, automatic damping across the yaw discontinuity, dead zones, invalid input, zoom, reset and clearance from the coach centreline. The 289 swept sight lines per side must hit glazing and avoid opaque stock. The extra player-view camera in `Art/Alpine/rail_view.py` follows the replayed front body at exactly the same eye point. Use `--camera window` or `--camera opposite` with `--turn`, `--look` and `--zoom` for a Blender preview. A render cannot verify Unreal's frame time, lighting, materials or actor handoff.

## Rollback

Use `-Stock Light` for the lower-cost path, or close the isolated test and return to the original baseline. Materials writes only to the extracted project's Content/RailTrial/Finishes. The main game does not import this data, install new plugins or switch maps automatically. No change to a live save, station coordinates in the existing open world or operating character is part of this delivery.

## Leading cab, destination display and reversing lights

In a fresh POLARIS extraction, run Verify and Materials as usual. The `-Signals` switch requires `-Finish PBR` or `-Finish Snow`. This comparison is optional. The original settings and train master remain unchanged. Use a new empty folder for each source revision. For a private copy with the fitted seat add `-Pose Train` to each game command. Only use Snow with Woodland.

```powershell
.\Run-R48.ps1 -Mode Verify -Finish Snow -Signals
.\Run-R48.ps1 -Mode CabViews -Finish Snow
.\Run-R48.ps1 -Mode Smoke -Finish Snow -Signals
.\Run-R48.ps1 -Mode RoundTrip -Finish Snow -Signals
.\Run-R48.ps1 -Mode Verify -Finish Snow -Signals
.\Run-R48.ps1 -Mode Ride -Finish Snow -Signals
```

While seated use **V**, D-pad down, or the Front cab button to look through the leading windscreen. Right drag, right stick, zoom, F and H operate the camera. V or C returns to the prior passenger view. This gives a view along the line from the driving position. The timetable and door interlocks remain in control. D-pad down on foot still recovers the platform.

CabViews automatically selects Signals. Inspect 02 and 03 for the uphill headlamps and red trailing markers at Zermatt. Frame 04 is the passenger cab view. Frame 05 looks down the covered section above Findelbach. Frame 06 is open alpine daylight. Compare 07 to 08 to see the uphill end change to the rear at Gornergrat. Frame 09 shows the new leading end. Check the illuminated panels read Gornergrat on ascent and Zermatt after arrival. Verify snow, glare, track, tunnel, both displays, glazing and each set of markers visually. The final frame must show the ordinary platform control restored. Keep frames and raw logs local for private candidates.

### Implementation and limits

The locked GLB has 708 polycarbonate triangles per end covering the lamp optics and destination panel. The original runtime glass classification omitted this finish, leaving the front cover opaque. The new option assigns the existing glass parent and authored roughness to the two cover sections. The display moves from inside the cover to a plane at 1679.8 cm, between the panel and glazing. Independent white and red material instances for the two cabs raise the dynamic instance count from 63 to 65. Sections, triangles, contents of the source material palette, and the original GLB remain unchanged.

Two leading spotlights attach beside the actual lower projectors. The trailing pair is hidden and has zero intensity. At each terminal the direction, active beams and marker colours swap together. Three samples of the measured tunnel geometry blend the leading beam from 32 to 520 cd. Changes use actual track position, including skipped journeys. The radii, unshadowed beam, cone angles and brightness are game lighting choices. They are tuned to the existing trial exposure and do not claim a real operator signal standard. When the switch is off no additional lamp components are created.

### Portable checks

```sh
g++ -std=c++17 -Wall -Wextra -Werror -O2 -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial Tests/Alpine/test_rail_cab.cpp -o /tmp/r48-cab
/tmp/r48-cab ../Passenger/POLARIS.r48v
/tmp/r48-cab ../Passenger/POLARIS.r48v --rays > /tmp/r48-cab.tsv
python Tests/Alpine/test_rail_windscreen.py /tmp/r48-cab.tsv
python Tests/Alpine/test_rail_cab_log.py --pwsh pwsh
```

The C++ reader checks the actual operating sections, both directions, tunnel coverage and ten-shot trip. The 1,650 gaze samples include repeated input limits and cover 198 distinct directions per end. They test the centre of the view and the actual glazing. Edge-of-frame objects can still appear. Only a native comparison can establish exposure, reflections, overlap, performance and motion comfort.

## Six game viewport shots

Follow [Record a ride locally](../../Tools/Alpine/NativeTrial/START-HERE.md#record-a-ride-locally) in a disposable scenic project. Film runs only in the unattended process with fresh output and a temporary purse. It keeps the boarding direction for the windscreen and chase views through terminal dwell. Reversing the destination display should no longer spin the camera while the doors open.

The driver is the same service used in Ride. Film advances it between shots, settles for at least 42 frames on a cut and requests one viewport frame per 1/24 second via FScreenshotRequest. A recorded frame has eight fields in `Journey.csv` in order. These are one-based frame, one-based cut, zero-based last station, clock from 2.5 seconds before close, chainage in cm, speed in cm/s, fractional door opening and direction. The reversal precedes the first open door at the last stop. The log gate checks the locations, cameras, paid boarding and restored control. Local Python checks every row and image, rejects duplicate-heavy shots and writes a silent indexed Motion JPEG AVI. It reopens the index and decodes every frame before reporting a digest. No third-party video service or Windows recorder is involved.

To reproduce the portable checks at repository root, use the commands below. With Python 3.11+, Pillow, a local PowerShell installation and optional FFmpeg tools, these test the real numerical journey and labelled synthetic frames. No Unreal recording or Windows playback is established by this test. The complete clip still needs local visual review.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Werror -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial Tests/Alpine/test_rail_film.cpp -o /tmp/r48-film
/tmp/r48-film
/tmp/r48-film --table > /tmp/r48-journey.csv
python3 Tests/Alpine/test_rail_movie.py /tmp/r48-journey.csv --pwsh pwsh --decode
```

## Cab contrast in tunnels

[Windows cab review](https://github.com/liamjfx-source/elastic-band-man-2/pull/70) on `b6b562a2` shows a pale scene through the windscreen at frame 05. The comparison in this revision keeps the previous physical lighting, clear covers, glass and emissive markers. Only the cab camera blends a lower exposure bias (−0.70 EV), bloom (0.12) and slightly higher master contrast (1.095). Its weight samples the leading window and distances 6 and 13 m ahead, accounting for direction, across the same five portal pairs used for the coach lighting. Open air, exterior views, the aisle and passenger windows keep their existing values. The blend is calculated directly from the carriage position, including after a skipped leg.

For a same-angle comparison run CabViews on the same machine with the same display and material options. Check `EBM_R48_OPTICS` at 04, 05 and 06 for weights 0, 1 and 0. Review track, overhead wire, sleepers, side walls, gradient, colour casts and loss of shadow detail in 05. Check Film or Ride through the transition. The log verifies settings only. Retain the working shortcut until the local visual check passes.
