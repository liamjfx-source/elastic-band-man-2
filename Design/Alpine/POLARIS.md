# POLARIS 3091 • passenger rolling stock

The editable train and interchange model are original project assets. The Gornergrat Railway's [POLARIS specifications](https://www.gornergrat.ch/en/pages/polaris) guide the Bhe 4/6 proportions. Trim, equipment, seating layout and mechanical details are visual estimates. The shared model has no operator logo, photographic texture, imported commercial asset, linked library, bundled script or embedded image. The fleet numerals are original geometry generated from Blender's built-in type. Read [the body interface](SHELL.md) for materials, dimensions and door apertures.

| File in [Art/Alpine/Train](../../Art/Alpine/Train) | Bytes | SHA-256 |
| --- | ---: | --- |
| POLARIS-3091.blend | 3969256 | `f7bc80c1117db823e4764d188b66d09f168f1c1ac4d6e6058de4b7534657d573` |
| POLARIS-3091.glb | 11931792 | `e8e7c2e2ef677936ee18454a813bc56dd48688522fbc797600f25150d200838d` |
| POLARIS-3091.json | 496 | `5c8a7ef8958d967c4bfb2043ca20803a0b52dc93552214a551ce85bd3bdfd5d1` |

Use Git LFS for the two binaries. The Blender scene has a 48 m inspection track with the racks and two contact wires. Its 241-frame straight demonstration opens and closes the four platform leaves and drives the 11 rolling pivots from distance. The GLB contains the train alone in closed position. Nominal dimensions are 34.60 × 2.65 m, 3.695 m to body equipment and 4.80 m to the raised current collectors. The articulated ends share a centre bogie. There are 101 meshes, 329,224 triangles, eight separate sliding leaves, six wheelsets, five pinions, 104 seats and two wheelchair positions. No passengers are included.

## Reopen or rebuild

From the repo root, first retrieve the two LFS files. Validate the actual exports in Blender 4.3.2. To rebuild in a separate directory, run the third command and then rerun verification against that directory. A regenerated Blender file may have different internal IDs and timestamps.

```sh
git lfs pull --include="Art/Alpine/Train/*"
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Alpine/verify_polaris_export.py -- Art/Alpine/Train
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Alpine/polaris.py -- ../polaris-build
for suite in cab chassis interior roof shell track
do
  blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Alpine/test_polaris_$suite.py || exit 1
done
```

The tests measure fit, movement, roof contacts, suspension, glazing, seating, aisle clearance, rack interfaces, doors and nonzero geometry. The export verification reopens the .blend, checks the animation at six frames and separately re-imports the GLB. Keep the original rig. Do not weld the two body frames, wheel pivots, gear pivots, gangway or door leaves during conversion.

## Reproduce the service preview

This preview is an offline Blender visualisation. The real passenger-service C++ emits the motion samples, station positions, platform and overhead wire geometry. The Blender scene adds cameras, sunlight, vestibule lighting, a terrain material, display text and the artist train. The train's raised gear and underframe on the full line need their own fit checks. The [initial Unreal trial](PASSENGER.md) uses the [lighter instanced car](COACH.md).

```sh
mkdir -p ../r48-replay
g++ -std=c++17 -O2 -Wall -Wextra -Werror -pedantic -ISource/ElasticBandManV2/AlpineRail Tools/Alpine/rail_replay.cpp -o ../r48-replay/replay
../r48-replay/replay civil > ../r48-replay/civil.tsv
../r48-replay/replay coach > ../r48-replay/coach.tsv
../r48-replay/replay frames 4 5 24 32 > ../r48-replay/departure.tsv
python Tools/Alpine/rail_bed.py ../r48-replay
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- ../r48-replay ../r48-replay/Zermatt_R48_4033.png ../r48-replay/Rotenboden.png --width 1440 --samples 8 --frame 99
blender -b --factory-startup --python-exit-code 1 -P Art/Alpine/rail_view.py -- ../r48-replay ../r48-replay/Zermatt_R48_4033.png ../r48-replay/frames --takes 0:432:1 --width 832 --samples 2 --stride 12
ffmpeg -framerate 24 -i ../r48-replay/frames/%05d.png -an -c:v libx264 -pix_fmt yuv420p -crf 17 -movflags +faststart ../r48-replay/Rotenboden.mp4
```

Blender needs NumPy and the dependencies in terrain_view.py. For CPU denoising, use Blender 5.2 with Open Image Denoise. Add `--runtime` to render the portable coach geometry instead. The first 2.5 seconds are the last part of the dwell. The doors close over 1.6 seconds and only then does the service move. See [data notices](SOURCES.md) when displaying or exporting the route. Render outputs must be identified as Blender views.

## Console operations

For headless trip checks, run `../r48-replay/replay dispatch`. Enter `to 5 wait board ride 40 off skip off to 0 wait board skip off quit`. The first off request is refused. Two accepted journeys should finish at Zermatt GGB with £8 remaining in the trial purse. The console has no engine collision, cameras or player controls.
