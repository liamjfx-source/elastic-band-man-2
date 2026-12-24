# Zermatt station setting study

This is an offline reference for the passenger railway. It does not place buildings, grant access to property or change the town in the game. Keep [the source credits](SOURCES.md) with the study.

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
