# V2-023A | Gornergrat passenger railway

**[Play the connected railway](PLAY.md)** on the owner’s Windows PC. The [accepted build](https://github.com/liamjfx-source/elastic-band-man-2/pull/71) uses a separate High Ridge test copy. It supports a direct gate and a measured outside walk, six R48 stations and the trip home. The public source project includes no private character or game level.

For the articulated desktop train, use the [operating model](OPERATING_STOCK.md) and [editable Blender scene](POLARIS.md). Start with the [passenger trial and validation guide](PASSENGER.md) for a working-service candidate. The first survey below is a separate geography reference.

See [portable railway checks](PORTABLE.md), [native test evidence](NATIVE.md), the optional [Classic Coil test in a private copy](COIL_TRIAL.md) and the [High Ridge survey](HIGH_RIDGE_SITE.md). The latter only measures a separately staged project.

[Findelbach and Hotel Hemizeus](../../Art/Alpine/Preview/README.md#findelbach-and-southern-zermatt) shows the railway alignment and nearby real-world references. [Coach A](../../Art/Alpine/Preview/R48-Coach-A-Matterhorn.png) and [coach B](../../Art/Alpine/Preview/R48-Coach-B-Matterhorn.png) show two optional passenger views in Blender.

[Zermatt GGB from above](../../Art/Alpine/Preview/R48-Zermatt-Study.png) and [the two Hotel Hemizeus markers](../../Art/Alpine/Preview/R48-Hemizeus-References.png) are [Blender setting studies](STATION_SETTING.md). The town and hotel await design review.

## Survey checkpoint 01

This is an isolated, reproducible candidate for UE 5.9. Keep the running game, its original High Ridge, controls and launcher intact. Start with [the native import card](IMPORT.md) and keep the [source notices](SOURCES.md). The survey archive carries a single grayscale 4033² input, a non-persistent Editor overlay, machine-readable route guides and an overhead plan. This first checkpoint establishes geography. The temporary overlay is not a passenger service.

### Rebuild from the repository

Use Python 3.11+ with NumPy, Pillow, SciPy and Matplotlib. From the repo root, point the last command at a new external scratch directory. The output zip appears one directory above it.

```sh
python Tests/Alpine/test_survey.py
python Tools/Alpine/landscape.py --output ../survey-input/Zermatt_4033.png
python Tools/Alpine/staging.py ../survey-output/Dot --with-map
```

The 16 single-channel 1009² landscape tiles share all 24 interior edges. Their 16,265,089 reconstructed samples match the original. PNG compression and PDF versions can affect file hashes across platforms. The reference SHA-256 for Zermatt-Survey-01.zip is `55e2ac76b2094dba66f3e5fd7d9e759b3e07164bb466d7de275f86880221d463`. Validate rebuilt data with the canonical raw-height hash and tests.

The rail alignment is R48, OSM relation 12267970, 40 connected ways, 9,338.64 m horizontal. Six stops use nearest centreline projections of actual station or platform references. Glacier Express is a separate valley route, relation 14616807, with a local 5,923.08 m segment. Do not dispatch the valley train up the mountain. Terrain-draped guides are unsuitable for vehicle physics. The map also carries 261 downhill **segments**, 14 connectors, nine gondola sections and other lifts. The guide excludes explicitly closed Triftji, Grenzlift and Grenzpiste. A way count is neither a run count nor a guarantee of service. No town plan or private map is included.

### Recreate the elevation survey

The default bundle needs no network or Blender. For upstream reproduction install GDAL Python bindings with PROJ data, NumPy, SciPy and Pillow. Set CACHE to a clean external folder. Place the two checksummed GLO-30 tiles listed in SOURCES.md in its ref directory.

```sh
python Tools/Alpine/swiss_dem.py "$CACHE/tiles" Art/Alpine/Data/swissalti3d.json
python Tools/Alpine/terrain.py "$CACHE" "$CACHE/out"
python Tools/Alpine/landscape.py --split "$CACHE/out"
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/Alpine/terrain_view.py -- "$CACHE/out/HighRidge_4033.png" "$CACHE/Matterhorn.png" --view summit --stride 1 --width 1660 --samples 8
```

Re-run the survey tests, compare the digests and review any change before replacing the existing release. The Blender scene is a visual interpretation of the quantised heightmap. Snow and rock shading are procedural. No native screenshot is implied.

### Regenerate routes

The small locked ODbL subset in Art/Alpine/Data/routes_osm.json is sufficient. `python Tools/Alpine/route_guides.py` regenerates the game guides. To audit a newer PBF, use osmium and pyproj in an isolated checkout. Run `python Tools/Alpine/extract_routes.py switzerland.osm.pbf external-extract.json` then `python Tools/Alpine/route_guides.py --extract external-extract.json`. Inspect the train relations, station projections, missing links, closure tags and copyright before updating. Retain ODbL access to derivative geometry.

### Acceptance

Native measurements, passenger controls and a full journey require the isolated Windows UE 5.9 build. Publish separate receipts for imported surfaces, collision, native play, saved packages and rollback. A portable test, render or successful import alone does not verify the ride.
