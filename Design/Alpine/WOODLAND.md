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
