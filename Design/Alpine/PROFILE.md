# R48 railhead profile | V2-023A

[rail_profile.json](../../Art/Alpine/Data/rail_profile.json) is the simulation centreline from Zermatt GGB to Gornergrat. It combines the ordered R48 relation with the verified 5 m terrain. The rail elevations, alignment easing, platform grades and inferred structures are game design estimates. Do not use the data for navigation or real railway work.

## Reproduce and check

Run at the repository root. The tested Python environment is 3.12.14 with NumPy 2.3.5, SciPy 1.17.0 and Pillow 13.0.0. The fit uses the HiGHS solver supplied by SciPy. No network, editor or external raster cache is needed.

```sh
python3 Tools/Alpine/rail_profile.py --check
python3 Tests/Alpine/test_rail_profile.py
python3 Tools/Alpine/embed_rail.py --check
```

For an elevation, grade and clearance chart, run `python3 Tools/Alpine/rail_profile.py --check --plot /tmp/R48.png`. Use a PDF extension for vector output. The optional chart uses Matplotlib, tested with 3.10.8.

To regenerate, run the profile tool without `--check`, inspect the JSON diff, rerun the tests, then regenerate the C++ include with `python3 Tools/Alpine/embed_rail.py`. Use `--output /tmp/profile.json` on the profile tool to inspect a candidate separately. The source heightmaps and plan guides are read-only inputs. The stored JSON is the runtime authority if solver versions differ.

| Checkpoint | SHA-256 |
| --- | --- |
| Reassembled little-endian 4033 × 4033 height samples | `2fd74f13df1195cc8cb5f7f280e77c3f12b8199439a3e9c5c017fc1b26ca5d79` |
| Published profile bytes including final LF | `f0ad88e9e4085b1c62f9fc90b93117f19c727acf3174557b703ac1769ddb9c7f` |

## Read the samples

Schema 1 uses three equal-length arrays of 1,703 entries, ordered uphill. Indexing starts at zero. Each `points_cm` row contains X east, Y south and Z up at the top of the running rails. The origin is LV95 E 2,624,080 m, N 1,094,420 m with Z zero at 2,800 m. Coordinates are expressed in centimetres to one decimal place. `ground_z_cm` is the original triangulated terrain directly beneath that XY position, rounded to whole centimetres. Positive rail Z minus ground Z means the rail is above the terrain.

Use the **3D** distance along successive chords for movement. The entire line spans 9,459.341 m over a horizontal distance of 9,326.985 m. The trip between station centres is 9,393.293 m, with a net climb of 1,484.324 m. The 32.649 m lower and 33.399 m upper tails leave space for both cabs. At the summit the mapped way ends 9.39 m past the station. A tangent continuation supplies the rest of the upper tail.

| Station | Index | Distance from sample 0 (m) | Model altitude (m) | Platform grade |
| --- | ---: | ---: | ---: | ---: |
| Zermatt GGB | 6 | 32.649 | 1,604.950 | 0% |
| Findelbach | 316 | 1,742.951 | 1,770.780 | 6.5% |
| Riffelalp | 737 | 4,091.876 | 2,213.249 | 6.5% |
| Riffelberg | 1,176 | 6,523.295 | 2,582.641 | 6% |
| Rotenboden | 1,433 | 7,956.505 | 2,816.481 | 11% |
| Gornergrat | 1,696 | 9,425.942 | 3,089.274 | 8% |

Take the station centre from `points_cm[stop.index]`. The vector from the preceding to the following sample defines the uphill tangent in both travel directions. Its horizontal right vector is (−sin yaw, cos yaw). A right-hand platform 42 m long and 1.65–6.80 m from the centreline follows this grade with a vertical offset of +58 cm. Over the boarding length, sampled lateral and vertical departures from that tangent are below 2 and 3 mm respectively. The steepest platform rises 4.62 m along its length. Test character movement and boarding at both ends.

## Fit and measured limits

1. Match all 40 ordered ways to the guide, accounting for way direction. Include all six projected stop chainages as explicit samples at a nominal 5.5 m pitch. Solve a sparse least-squares fit penalising displacement, second and third differences. Pin stop centres and require straight tangents across the platforms. Resample the original DEM at the rounded XY positions.
2. Minimise absolute deviations from a nominal railhead height of 42 cm over terrain, with reduced influence at bridges and covered sections. Penalise vertical bending and changes of bending. Set constant approach grades through each station and limit uphill rise to 19.96% before millimetre rounding. Allow a shallow descent on the initial valley approach. Applying flat platforms throughout would leave too little climbing distance between Findelbach and Riffelalp.
3. Verify the resulting shape separately. The original and fitted alignments lie within 3.8 m of each other in both sampled directions, excluding the summit extension. Each fitted station centre lies within 11 mm of the projected guide marker. This measures agreement with the extract, not survey accuracy.

| Measurement | Result |
| --- | ---: |
| Horizontal chord range | 5.236–5.640 m |
| 3D chord range | 5.310–5.747 m |
| Grade range after rounding | −0.875% to +19.9772% |
| Smallest three-point horizontal radius | 70.592 m |
| Smallest three-point vertical radius | over 255 m |
| Maximum change of horizontal heading between chords | 4.431° |
| Maximum change of pitch between chords | 1.214° |

The portable sweep follows the two 13.15 m coach chords from the central articulation at 10 cm travel intervals. It measures under 7° yaw difference at the outer bogies, under 34 cm horizontal and 9.5 cm vertical deviation at either half-coach midpoint. With a coupler underside at 23.5 cm and the outer face at 17.29 m, the measured conservative gap to the +7 cm rack exceeds 12 mm. Check these bounds again if either the track or vehicle changes. The static high-detail Blender underframe has lower battery straps. Adapting it for a moving train requires at least 17.5 cm under that equipment or a fresh clearance analysis.

## Terrain and structure handling

`mapped_spans` retains the source way IDs and inclusive sample ranges of the eight bridge, four tunnel and two avalanche-protector ways. `structures` provides a separate per-sample treatment for the simulation. Change treatment halfway between samples. The native compact codes combine some labels.

| Label | Samples | Code | Treatment |
| --- | ---: | ---: | --- |
| surface | 880 | 0 | Bed over raw terrain with 14–95 cm of railhead clearance |
| fill | 217 | 0 | Support the bed where the clearance exceeds 95 cm |
| cut | 312 | 3 | Excavate locally where the clearance falls below 14 cm |
| bridge | 45 | 1 | Span the void with deck and piers, preserving the gorge |
| tunnel | 56 | 2 | Clear the enclosed volume through terrain and retain overhead cover |
| gallery | 193 | 2 | Provide a protective gallery along the slope |

The bridge runs occupy indices 58–63, 99–100, 280–298, 409–416, 947–948, 1157–1158, 1194, 1425–1426 and 1653–1655. The longest crosses the Findelbach gorge, with up to 51.674 m between track and terrain. The 409–416 crossing is inferred. Bridge approaches extend over contiguous drops of at least 2.4 m. An unmapped crossing requires at least three such samples and a drop exceeding 5 m.

The covered runs are galleries at 334–385 and 1000–1140 and tunnels at 386–391, 443–454, 468–471 and 530–563. The long mapped tunnel on the Riffelberg approach closely follows the exposed DEM, so the simulation uses a gallery there. Deep short cuts at 386–391 and 468–471 use inferred tunnel treatment. These classifications preserve the original tags for review.

The raw Landscape still crosses proposed formations. Build cuts and fills in a derived corridor and use openings or separate collision for bores. Do not flatten the original raster or fill bridge valleys. Check each side of the track independently, including the full footprint of each pier.

**Keep the station pads in the derived surface.** Follow the station tangent 58 cm below rail level over local X ±21 m and out to right-hand Y +21.8 m. Blend to the original hillside beyond the landing. The greatest sampled drop under the right-hand platform on the original DEM is about 5.74 m at Findelbach. An exit 12.3 m along the platform, 18.8 m right and 58 cm below the track tangent would finish about 12.7 m above untouched ground at Findelbach and 5.5 m inside the hillside at Riffelalp. The tests evaluate the rail line and platform footprint. They do not certify native collision, ramp access or gameplay.

## Credits and scope

Route geography © OpenStreetMap contributors, [ODbL 1.0](https://opendatacommons.org/licenses/odbl/1-0/), [copyright and attribution](https://www.openstreetmap.org/copyright). Keep the derived route database and source extract available under that licence. Terrain from the Federal Office of Topography swisstopo. Distribute [SOURCES.md](SOURCES.md) with the data for the full terrain and border-source notices. See [IMPORT.md](IMPORT.md) for the isolated survey and [SERVICE.md](SERVICE.md) for the gameplay contract.
