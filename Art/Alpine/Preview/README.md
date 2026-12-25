# R48 • offline views and route profile

These review files include Blender renders, a plotted route profile and [portable route map previews](../../../Design/Alpine/ROUTE_MAP.md). The passenger code supplies motion, the opening and closing sequence, station timing and display values. Unreal rendering, movement controls, collision and performance require separate tests. See [the Windows test records](../../../Design/Alpine/NATIVE.md) and the [character test](../../../Design/Alpine/COIL_TRIAL.md) for native evidence. No private Unreal frames or character assets are published here.

[Watch the 18-second Rotenboden departure](Rotenboden-Departure.mp4) • [Ride profile](Route-profile.png) • [Interior](POLARIS-R48-Interior.png) • [Window](Window-check.png) • [Tree line](R48-Plateau.png) • [Valley](R48-Valley.png)

[Departure map](R48-Route-Station.png) • [Riding to Gornergrat](R48-Route-Riding.png) • [Portrait layout](R48-Route-Portrait.png) • [Walking near Findelbach](R48-Route-Walk.png) • [Beyond the chart](R48-Route-Edge.png). Keep the [data credits](../../../Design/Alpine/SOURCES.md) with the generated maps.

[Rotenboden approach](R48-Rotenboden-Entrance.png) • [Rotenboden platform and doors](R48-Rotenboden-Platform.png)

![POLARIS 3091 and the mountain, offline Blender view](POLARIS-Matterhorn.png)

## Rebuild a view

Fetch the Git LFS inputs with `git lfs pull --include="Art/Alpine/Train/*,Art/Alpine/Preview/*"`. Verify these published files with `sha256sum --check SHA256SUMS` in this folder. Follow the [POLARIS replay instructions](../../../Design/Alpine/POLARIS.md) from the repository root for the survey, departure, civil and camera data. Use the [woodland recipe](../../../Design/Alpine/WOODLAND.md) to export the terrain paint and trees. Keep all temporary data outside Git.

```sh
REPLAY=../r48-replay
"$REPLAY/replay" panels > "$REPLAY/panels.tsv"
"$REPLAY/replay" boards 4 5 24 32 > "$REPLAY/departure-boards.tsv"
"$REPLAY/replay" frames 0 5 2 2100 > "$REPLAY/up.tsv"
python Tools/Alpine/rail_profile.py --check --plot "$REPLAY/Route-profile.png"
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- \
  "$REPLAY" "$REPLAY/Zermatt_R48_4033.png" "$REPLAY/POLARIS-R48-Interior.png" \
  --frame 560 --camera aisle --information --width 1280 --samples 7
```

| File | Replay settings |
| --- | --- |
| POLARIS-Matterhorn.png | Departure frame 132, arrival, width 1600, eight samples |
| POLARIS-R48-Interior.png | Departure frame 560, aisle, information display, width 1280 |
| Window-check.png | Departure frame 560, window, width 720 |
| R48-Plateau.png | Uphill frame 1160, bend, woodland, fitted surface, width 960, three samples |
| R48-Valley.png | Uphill frame 1160, crossing, woodland, fitted surface, width 1200, five samples |
| Rotenboden-Departure.mp4 | Departure frames 0 through 431, 24 fps, 832 × 468, two samples, stride 12, silent H.264 |

For the two uphill views add `--sequence up --woodland --surface "$CACHE/R48Ground.r48"`. The film follows the last 2.5 s of the dwell, door closure and initial acceleration at normal service speed. The passenger camera in Window-check is the visitor version. The placed trees use the same distribution as the scenic trial. Terrain materials and shadow calculations in Blender are illustrative. Image encoders and render versions may produce different bytes.

## Walk-up station views

Export all six platforms with the same executable. `stations` includes the physical fittings, clock and labels plus an independent stopped pose for each call. The two published stills use the first fully open instant at Rotenboden, when the clock shows 15 seconds to door closure. The movie starts later. Choose `--station` 0 through 5 for other stops, in the order from Zermatt GGB to Gornergrat. These stills show the ascending train except at the summit, where the next departure is downhill.

Use the same civil mesh, terrain shades and cache as the uphill views. These settings use Blender 5.2.6 with Cycles. The glass, font, lights and shadows are approximations for review.

```sh
"$REPLAY/replay" stations > "$REPLAY/station.tsv"
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- \
  "$REPLAY" "$CACHE/Zermatt_R48_4033.png" "$REPLAY/R48-Rotenboden-Entrance.png" \
  --frame 0 --camera landing --station-kit --station 4 --surface "$CACHE/R48Ground.r48" --width 1560 --samples 20
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- \
  "$REPLAY" "$CACHE/Zermatt_R48_4033.png" "$REPLAY/R48-Rotenboden-Platform.png" \
  --frame 0 --camera platform --station-kit --station 4 --surface "$CACHE/R48Ground.r48" --width 1360 --samples 14
```

## Riding in coach B

[Coach B aisle](R48-Coach-B-Aisle.png) • [Matterhorn from the upper stretch](R48-Coach-B-Matterhorn.png)

These Blender 5.2.6 previews use the independently moving second half of the artist train. The aisle view looks towards its cab. Its board displays the timetable at 23⅓ seconds on the Rotenboden departure replay. The peak view uses the same summit, optical centre, 44° field of view and 4° downward framing offset as [the temporary passenger camera](../../../Design/Alpine/SERVICE.md#see-the-matterhorn-from-a-paid-seat) at 6,653.80 m from the survey origin. The uphill file is sampled at 2 Hz. The sky, lighting and reflections are Blender approximations. The follow preview uses clear glass with a Cycles roughness of 0.006. The artist export is unchanged.

```sh
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- \
  "$REPLAY" "$CACHE/Zermatt_R48_4033.png" "$REPLAY/R48-Coach-B-Aisle.png" \
  --surface "$CACHE/R48Ground.r48" --frame 560 --camera aisle --coach B --information \
  --look 2 --zoom .19 --width 1440 --samples 18
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- \
  "$REPLAY" "$CACHE/Zermatt_R48_4033.png" "$REPLAY/R48-Coach-B-Matterhorn.png" \
  --surface "$CACHE/R48Ground.r48" --sequence up --frame 2801 --camera opposite --coach B \
  --follow --woodland --width 1440 --samples 12
```

For coach A use `--coach A --camera window`. To check the occupied near-window offset add `--occupied-eye`. The command only moves the camera and does not load a character. For the [lower stretch](R48-Coach-A-Matterhorn.png) use the follow command with uphill frame 2290, replacing the B camera options with `--coach A --camera window --occupied-eye`, width 1200 and 12 samples. Other passenger views allow manual look and zoom in place of `--follow`.

## Findelbach and southern Zermatt

[Zermatt from above](R48-Zermatt-Study.png) • [Hotel Hemizeus references](R48-Hemizeus-References.png) • [Rebuild these two Blender studies](../../../Design/Alpine/STATION_SETTING.md). The Swiss buildings use a 2020 edition of the survey. The surface finishes and windows are estimates. Federal Office of Topography swisstopo. © OpenStreetMap contributors.

[Station location sheet](R48-Findelbach.png) • [OpenStreetMap extract](../Data/findelbach.json) • [Sources](../../../Design/Alpine/SOURCES.md)

The hotel is a geographic reference only. The accommodation point near Untere Tuftra is 352 m from the Matterhorn Express gondola and 482 m from the R48 game stop in a straight line. The original OpenStreetMap station marker is 494 m away. The game platform uses a projection onto the track. A separate building carrying the hotel name is about 68 m east of the accommodation point. The two symbols do not assert that either outline covers the full hotel. Keep both for design review. The passenger project contains no hotel, continuous town streets or operating valley lift at this location.

Regenerate the map with NumPy, SciPy, Pillow and Matplotlib after preparing the [railway cache](../../../Design/Alpine/PORTABLE.md). The terrain input is verified against the fitted bed. The sheet uses local offsets in metres from the hotel point. Its station marker follows the game track in `rail_profile.json`.

```sh
python3 Tests/Alpine/test_findelbach.py "$CACHE/Zermatt_R48_4033.png"
python3 Tools/Alpine/findelbach.py "$CACHE/Zermatt_R48_4033.png" "$REPLAY/R48-Findelbach.png"
```

For a source audit with pyosmium and pyproj, use the same Geofabrik snapshot and `extract_routes.py` as the railway survey. Append `--extract "$REPLAY/tracks.json" "$REPLAY/switzerland.osm.pbf"` to the map command. This recomputes and compares the subset without updating it. GNSS navigation, building ownership and pedestrian access are outside this reference.

## Attribution

Route and woodland © [OpenStreetMap contributors](https://www.openstreetmap.org/copyright), [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/). [Machine-readable route and woodland data](../Data). Swiss elevation by the Federal Office of Topography swisstopo, swissALTI3D. Retain [the source notices and licence terms](../../../Design/Alpine/SOURCES.md) with these views or any derivative.

produced using Copernicus WorldDEM-30 © DLR e.V. 2010-2014 and © Airbus Defence and Space GmbH 2014-2018 provided under COPERNICUS by the European Union and ESA; all rights reserved

The organisations in charge of the Copernicus programme by law or by delegation do not incur any liability for any use of the Copernicus WorldDEM-30.
