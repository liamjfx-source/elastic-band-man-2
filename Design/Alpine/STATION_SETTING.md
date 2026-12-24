# Zermatt station setting study

This is an offline reference for the passenger railway. It does not place buildings, grant access to property or change the town in the game. Keep [the source credits](SOURCES.md) with the study.

[Zermatt GGB and the Matter Vispa](../../Art/Alpine/Preview/R48-Zermatt-Study.png) • [Hotel Hemizeus reference locations](../../Art/Alpine/Preview/R48-Hemizeus-References.png)

## Survey

The [two Swiss source tiles](../../Art/Alpine/Data/swiss_stations.json) cover the station at Zermatt GGB and the valley at Findelbach. Their **2020 edition contains geometry from several years**. The crop includes 1,335 solids dated 2012, 81 dated 2015, three each from 2016 and 2017, and 64 dated 2020. Some present-day structures and uses will differ.

The converter checks the SHA-256 of each GDB archive, reads the Building_solid and Roof_solid layers in place and pairs records by source UUID. It retains each base whose plan extent centre is between 1,210 m west and 825 m east, and 650 m and 3,500 m north of the operating origin. The source is LV95 with LN02 heights. Local metres are east, north and up relative to 2,624,080 / 1,094,420 / 2,800 m. The operating simulation flips north to south and multiplies by 100.

The two tiles have 1,799 solids before cropping. Of 1,486 inside the crop, 1,463 have a matched roof. Together these produce 335,074 triangles at millimetre quantisation. The input has inward-facing triangles. The reader reverses them for Blender. A validation check requires positive signed volume for each element. The conversion keeps geometry, integer group numbers and year of origin. No owner, contact or occupancy data are needed.

## Reproduce

Use Python 3.11 or newer, NumPy and GDAL with the OpenFileGDB driver. This conversion was checked with GDAL 3.10.3 and NumPy 2.2.4. The test also uses Shapely 2. The two Python installations can be different. Preserve the source names and use a fresh output path. Omit `--fetch` if both source files are already cached.

```sh
REPLAY=../r48-replay
mkdir -p "$REPLAY"
python3 Tools/Alpine/swiss_station.py "$REPLAY/Swiss" "$REPLAY/valley.npz" --fetch
python3 Tests/Alpine/test_swiss_station.py "$REPLAY/valley.npz"
```

## Hotel Hemizeus reference

The [accommodation point and named outline](../../Art/Alpine/Preview/R48-Findelbach.png) appear about 68 m apart. The point lies inside the projected base of one Swiss solid. The centre used for the named outline lies in a different base. The projected areas are approximately 169 m² and 299 m² respectively. These checks locate the two references with respect to the survey. They cannot identify the full extent of the hotel, the function of each building, its current entrance or an accessible walking route. Hotel Hemizeus has no named playable placement in this work.

© OpenStreetMap contributors, ODbL 1.0. Federal Office of Topography swisstopo.

## Valley and station views

The Blender study draws the stopped train and the actual operating ground. It leaves 5.25 m either side of the rail centreline free of building footprints. Larger exclusion areas protect platforms and both approach ramps. Intersecting a broad bounding shape triggers a second check on the projected Swiss triangles. This retains the large L-shaped neighbour beside Zermatt GGB. The station building that would occupy the game platform and the block across the ramp remain out.

The study preserves **1,309 surveyed buildings** and 293,134 triangles. Twelve models crossed the railway or approach envelopes. The remaining exclusions were 90 roof conflicts, 64 buried structures and 11 unsupported foundations. Eighty-three bases needed longer plinths. Only the sub-grade ring is extended, downwards by at most 3.5 m. The test compares every accepted wall vertex in plan and every corresponding roof vertex in all three axes with the source conversion.

The 52,684 window positions and 14,813 potential balconies are design estimates. A window requires five probes on a suitable wall, clearance above the surrounding surface and separation from neighbouring solids. Balcony positions also require room outside the facade. The renderer limits detail by view and distance. Snow cover, weather, timber stains, shutters, lighting and garden planting are illustrative. The lighting option changes only the Blender study.

[Valley ways](../../Art/Alpine/Data/valley_paths.json) is a separate ODbL subset of 792 OpenStreetMap features. It retains the plan shapes of mapped paths, squares, streams, the Matter Vispa, bridges and woodland. Widths and bank treatment are estimated. The road and water polygons are split along the same triangles that carry the game terrain. A slight vertical separation keeps layers readable. They have no collision, water simulation or navigation. Widths, junctions, bridge levels, public access and wheelchair routes require separate work.

The view uses the railway pine meshes. It includes 4,967 trees in the crop from the [railway stand](WOODLAND.md) and 12,448 extra trees in the study. These additional trees use a repeatable scatter on the terrain, screened against streets, buildings and the track. Counts describe prepared geometry. The camera draws a subset.

### Prepare the scene

Prepare the [portable surface](PORTABLE.md), then the [Blender replay](../../Art/Alpine/Preview/README.md#rebuild-a-view), including the station and forest exports. Set `CACHE` to the Passenger folder. The next commands also require SciPy, Matplotlib and Shapely 2.2 with GEOS constrained triangulation. Use separate output paths for a repeat build.

```sh
python3 Tools/Alpine/station_setting.py "$REPLAY/valley.npz" "$CACHE/R48Ground.r48" "$REPLAY/TownReady.npz"
python3 Tools/Alpine/valley_paths.py "$CACHE/R48Ground.r48" "$REPLAY/Gardens.npz" --gardens "$REPLAY/TownReady.npz"
python3 Tests/Alpine/test_station_setting.py "$CACHE/R48Ground.r48" "$REPLAY/valley.npz" "$REPLAY/TownReady.npz" "$REPLAY/Gardens.npz"
"$REPLAY/replay" stations > "$REPLAY/station.tsv"
```

To compare the OSM layer with the frozen Geofabrik Switzerland extract, add `--check-snapshot "$REPLAY/tracks.json"` to the valley_paths command. The input must be the original output of extract_routes.py. A newer download will have a different timestamp and checksum. The distributed valley paths file suffices for the normal rebuild.

### Camera controls

Use `--station-kit --station 0` with the **village** or **square** camera for Zermatt GGB. With station 1, the **south** camera places the train at Findelbach. The **quarter** camera looks south towards the hotel area. Add `--hotel-pins` there to project the reference points onto the highest intersected roof triangles. Both heights are checked by the survey test. The point and outline have different markers. Neither proves occupancy.

```sh
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- \
  "$REPLAY" "$CACHE/Zermatt_R48_4033.png" "$REPLAY/Setting.png" \
  --frame 0 --surface "$CACHE/R48Ground.r48" --setting "$REPLAY/TownReady.npz" \
  --paths "$REPLAY/Gardens.npz" --woodland --station-kit --station 0 --camera village \
  --width 1640 --samples 12
```

The [labelled view](../../Art/Alpine/Preview/R48-Hemizeus-References.png) uses `--station 1 --camera quarter --hotel-pins --width 1500 --samples 16` in place of the station, camera and resolution options above. Choose a fresh output file. The red circle marks the accommodation point. The gold square marks the named building.

For a comparison at dusk, add `--dusk`. Compare the view against the standard replay without the setting options, and keep the registration and source notices with the images. None of these additional layers is staged into a playable archive.
