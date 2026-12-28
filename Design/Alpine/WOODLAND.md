# R48 woodland | Findelbach and Riffelalp

This optional scenery belongs to the isolated train trial. It leaves the existing resort, village and world packages alone. The map determines woodland limits. Individual plants, species, colours and heights are art direction for the simulation. Keep [the attribution and data terms](SOURCES.md) with all copies.

## Where passengers see it

On the ascent, the first 800 m around the launch end remain clear of new trees. Woods flank the approach to Findelbach, deepen through the turns above the stop and thin near Riffelalp. Above the tree line the route opens up toward Riffelberg and the Matterhorn. No scenery is counted as a functioning station or attraction.

## Derivation and checks

1. The pinned Swiss extract supplies 28 forest polygons and 15 inner rings near the line. Clip to a 330 m route buffer. Remove buildings, water, roads and paths, mapped pistes, lift and railway corridors. Retain the 94 remaining pieces of at least 65 m². The retained 1,228,424 m² includes gaps where the source did not map a feature. No local building names or imagery are needed.
2. Distribute proposed crowns inside the remaining boundary. Thin on steep slopes and near 2,265 m. Reject candidates near platforms and the operating alignment, and pairs whose nominal crown edges would come closer than 1.36 m. The six variants cover 13,313 stems with heights of 4.74 to 19 m. The mapped corridor is an approximation. Check the route against a native playthrough before integration.
3. Interpolate roots on the face actually rendered in the trial. Only this surface digest is supported. Independently recheck every root with signed triangle areas. Maximum accepted mismatch is 0.5 cm after integer rounding. The minimum distances from a trunk centre are 15.50 m to the 2D centreline, 48.39 m to a stop centre and 3.25 m to another stem, rounded down.
4. The source tables use centimetres, +X east, +Y south and Z relative to 2,800 m. Yaw is positive clockwise in hundredths of a degree. Variant indices 0–1, 2–3 and 4–5 represent spruce, larch and stone pine. The seed, mask, surface and profile digests travel with the stand.

A normal build uses both supplied JSON files in `Art/Alpine/Data`. To compare the checked distribution against the fitted terrain in a prepared passenger cache, run the following from repository root. See [NATIVE.md](NATIVE.md) for that cache. The reference environment used Python 3.12, NumPy 2.3.5, SciPy 1.17.0, Matplotlib 3.10.8 and Shapely 2.2.0.

```sh
python Tools/Alpine/rail_woodland.py "$CACHE"
python Tests/Alpine/test_rail_woodland.py "$CACHE" -v
```

To reproduce the clipped woodland from the original, hash-pinned extract add osmium 4.4.0 and pyproj 3.8.0. Compare the result in an external cache before changing the tracked input. New extracts need a separate data review. The current Geofabrik download rotates.

```sh
python Tools/Alpine/woodland_source.py "$REF/switzerland.osm.pbf" "$CACHE/woodland.json"
cmp "$CACHE/woodland.json" Art/Alpine/Data/rail_woodland.json
```

Use `rail_woodland.py "$CACHE" --write` only for an intentional, reviewed regeneration of the stand. The ordinary command checks it without writing.

## Optional UE trial

```sh
python Tools/Alpine/package_rail.py --polaris --scenic "$CACHE" "$OUTPUT"
python Tools/Alpine/pack_forest.py "$CACHE"
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ITools/Alpine/WoodlandTrial \
  Tests/Alpine/test_rail_forest.cpp -o /tmp/r48-forest
/tmp/r48-forest "$CACHE/R48Forest.r48f" "$REPLAY/spruces.tsv"
python Tests/Alpine/test_rail_delivery.py --polaris --scenic "$CACHE" --pwsh pwsh
```

Use a fresh location outside Git. The scenic archive is a separate rail trial with two extra C++ mesh modules. The lighter editions do not build or depend on these modules. The 266,276-byte R48F instance file has a sixteen-byte little-endian header (R48F, version 1, count and prototype count) then one 20-byte row per tree, with three signed 32-bit coordinates and four unsigned 16-bit dimensions, angle and type fields in the declared stand order. Its SHA-256 is `d63158116dd4a31742eedc7e31f22fcb84e3b309c22dbb6bff608e46f050b9d5`. ODbL source tables are included.

After extraction use the packaged PowerShell launcher. Verify first. Use the same stock, finishes and cabin across paired tests.

```powershell
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Materials
.\Run-R48.ps1 -Mode Smoke -Scenery Open
.\Run-R48.ps1 -Mode Smoke -Scenery Woodland
.\Run-R48.ps1 -Mode RoundTrip -Scenery Woodland
.\Run-R48.ps1 -Mode Views -Scenery Woodland
.\Run-R48.ps1 -Mode Ride -Scenery Woodland
```

The automated launcher expects the woodland log event once, between geometry and ground, in the opted-in run only. Light stock uses the open corridor. Failure to load the stand stops the requested woodland run. The actor creates six instanced silhouettes and six instanced sets of fine branchlets near the viewer. The small branchlets do not cast shadows. Branches have no blocking surfaces. A single hidden query mesh provides low trunk prisms for character and camera collision. No navigation rebuild or individual simulated trees are needed.

The C++ tests check closed edges, horizontal crown envelope, the root flare and the height of the lowest visible branches of every variant. A separate terrain check evaluates two rings of the entire crown and the buried trunk at 16 angles around every root. Sampling the route at 1 m intervals gives peak root counts of 280 within 82 m and 4,043 within 335 m before frustum rejection. These figures describe density. Measure actual frame time, shadows, load cost, culling and trunk collision in the native test. Also inspect the first wooded approach and subsequent cuttings from each window and the chase camera.

For Blender use the C++ `spruces.tsv` export above alongside the service export `up.tsv` (frames 0 5 2 2100) and `civil.tsv`. The viewer accepts `--sequence up --frame 960 --camera crossing --woodland` or `--sequence up --frame 1400 --camera window --turn -20 --look 6 --woodland`. It displays the local subset of the prototypes. Ground material, light transport, culling origin and camera direction are illustrative. Only the Windows QA record counts as a runtime test.

## Surface and light comparison

With `-Scenery Woodland`, the optional Materials step creates a third, local material called `M_R48_Slope`. It multiplies a shared vertex field by world-position noise with three octaves at 0.0084 per cm and a narrow 0.82–1.0 output. Separate colour ramps account for low meadow, forest floor, wind exposure, sharp cliffs and snow accumulation. In the original fixed bands, 79,347 vertex positions belonged to triangles of more than one colour. Now each position has a shared colour, normal and collision vertex. The 249,966 positions, 498,922 triangles and rail clearances stay unchanged. Without finishes, Woodland retains the basic bands and the new trees. Open keeps the earlier ten-band surface and sky settings even in a detailed scenic package.

The woodland test also places the trial skylight capture 5,000 m above sea level and changes its multiplier from 1 to 1.42. The usual single sky refresh follows terrain and sky registration. This is an experiment prompted by dark sides in Dot's native reference. Keep the Aisle lamp curve fixed and compare identical viewpoints. Frame 02 covers the interior, 05 the tunnel, and 07–08 show exterior train sides. Confirm the fitted ground stays smooth, the shaded body is readable and cabin highlights remain controlled. The parser checks the requested surface and skylight setup, never judges the image or proves a rendering speed.

```sh
g++ -std=c++17 -O2 -Wall -Werror -ITools/Alpine/NativeTrial -ITools/Alpine/WoodlandTrial \
  Tests/Alpine/test_rail_scree.cpp -o /tmp/r48-scree
/tmp/r48-scree "$CACHE/R48Ground.r48" "$REPLAY/shades.rgb"
```

The reference Linux export gives 25,475 distinct triplets before the engine's linear conversion. Add `--surface "$CACHE/R48Ground.r48"` to the Blender viewer alongside the usual elevation argument to use precisely these ground triangles and exported colours. The reference viewer has its own noise function, colour management and sky, so its image is only for composition.

## Six moving performance samples

The [#61 Windows visitor result](https://github.com/liamjfx-source/elastic-band-man-2/pull/61) confirms the Open and Woodland presentations on the original ten camera positions. Most of those views contain no dense woodland. The new Profile mode measures the game-thread intervals during actual travel and takes six additional frames after timing stops. It is optional. Keep the private character build and any working shortcuts separate.

```powershell
.\Run-R48.ps1 -Mode Verify
.\Run-R48.ps1 -Mode Profile -Scenery Open
.\Run-R48.ps1 -Mode Profile -Scenery Woodland
```

Use the same machine, stock, character, materials, resolution, power and graphics settings. Run the two modes again in reverse order for a warmed comparison if the native slot permits. Record engine version, screen resolution, GPU and frame caps. Report the median, 95th and 99th percentile frame intervals, maximum, frames above 50 ms, average frames per second and visible changes. Compare each location separately. This test cannot isolate GPU cost from CPU scheduling, shader compilation, frame caps or system stalls. The launcher requests VSync off only for Profile. Do not use these results to infer mobile performance.

| Frame | Service clock at capture | Chainage | Camera | Mapped trees within 55 m |
| --- | ---: | ---: | --- | ---: |
| 01 Bridge | 316.0 s | 1,590.90 m | Trailing | 10 |
| 02 Tunnel | 623.0 s | 3,000.91 m | Aisle | 26 above or nearby |
| 03 Spruce | 679.0 s | 3,286.17 m | Left window | 117 |
| 04 Woodland | 694.5 s | 3,365.13 m | Elevated trailing | 126 |
| 05 Side | 1,468.0 s | 6,997.64 m | Exterior | 0 |
| 06 Ridge | 1,708.0 s | 8,066.36 m | Right window | 0 |

The clock matches the departure replay with 2.5 s of first dwell remaining. A real trial ticket pays £2 and the script jumps between sections while staying on that service. Before each sample it allows at least 30 frames and two seconds of settling. Each measured section covers eight seconds of simulation at normal speed, approximately 40.752 m. The game-thread clock records elapsed wall time at a consistent tick boundary. Time skips, file writes, camera cuts and screenshot capture are excluded. The service must arrive at Gornergrat and restore walking and view control. This does not substitute for a continuous 33-minute journey or manual testing.

The local proof folder contains six numeric files (`.us`, one integer microsecond interval per frame) and six PNGs. The PowerShell reader validates event and file counts, exact locations, camera choices, unique images, nonzero intervals, fare, movement and restoration, then calculates nearest-rank percentiles and prints a machine-readable summary. Keep any private captures and system paths on the test machine.

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElasticBandManV2/AlpineRail \
  -ITools/Alpine/NativeTrial -ITools/Alpine/WoodlandTrial Tests/Alpine/test_rail_run_profile.cpp -o /tmp/r48-moving
/tmp/r48-moving "$CACHE/R48Forest.r48f"
python Tests/Alpine/test_rail_profile_log.py --pwsh pwsh
```

The portable fixture exercises eight artificial frame rates and injects isolated hitches. Its measurements demonstrate parser behaviour only. Never report them as native performance.
