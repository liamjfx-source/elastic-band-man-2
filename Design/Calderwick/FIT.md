# Beyond Hostile Boulevard

**V2-025A | Calderwick is a working name | UE 5.9**

Liam asked for a hostile town as convincing and as large as Meridian on 24 December. The fiction is an occupied British industrial city whose everyday institutions have been commandeered by the people trying to recover Elastic Band Man. The city needs to function in daylight. Keep the crowded shopping streets, mixed housing, wet slate roofs, stone civic architecture, bus shelters, basin walls, pubs and hospitals recognisable. Seen close up, the same broken-circle mark appears on a rooftop camera, a clinic pass reader and the inside of a cell.

![Concept for the Queen’s Approach, including the clock, double tower and Crown Fell](../../Art/Calderwick/Concepts/01_Queens_Approach.png)

Original AI-generated art direction. Cinematic crowds, rail and vehicle activity are visual references. No claim of in-engine appearance.

## Scale and identity

| Metric | Meridian at 4eee09c | Calderwick |
| --- | ---: | ---: |
| Planning envelope | 2,640 × 2,080 m | 2,640 × 2,080 m |
| Bounding area including open land | 5.4912 km² | 5.4912 km² |
| Street addresses | 1,271 | 1,265 |
| Bespoke destinations | 6 | 12 |
| Total independent sites | 1,277 | 1,277 |
| Named neighbourhoods | 11 | 12 |
| Street centrelines | 26 | 38 |
| Road length before the approach | 40.43 km | 49.77 km |

Each address occupies one oriented frontage. A pair of towers sharing one podium at the Directorate is one destination. Storeys, underground rooms, props and old buildings do not increase the figure. This measures authored sites. Native placement, accessibility, distinct interiors and usable land still require a separate survey. Both outlines curve within the same sized rectangle. Crown Fell occupies part of the eastern side, leaving denser residential and commercial streets on the west bank.

## Site proposal for Dot

Use the current combined world. Preserve the freight quarter, all eight enterable blocks in [#37](https://github.com/liamjfx-source/elastic-band-man-2/pull/37), B1, its lift and the Prototype Overseer. Keep the F map hash and the newer host intact. Do not run the former construction scripts over it. This proposal continues the eastern **end** of the boulevard at X 201,700 and Y 19,510 cm, as published in `Tools/HostileCity/build_city.py`. The half carriageway there is 425 cm. Confirm it still exists at that station before fitting the link.

Revised study origin (2,730, −1,430) metres, yaw zero. [Dot’s runtime findings in #104](https://github.com/liamjfx-source/elastic-band-man-2/pull/104) put the rectangular Zermatt reserve as far south as Y −258 m and east as X 5,974.16 m. The city now spans X 2,730…5,370 m and Y −2,470…−390 m. Its 36 m bank leaves 96 m of separation from that southern boundary. The existing approach bends south before turning into the city. Once south of Y −258 m it stays east of the preliminary Meridian maximum X 2,395.84 m. The shared-world portion of the road still needs an actual native survey. Check **both** future envelopes, rotated Zermatt, the original landscape, road edges, clearance to the deepest levels and the full eruption airspace on the real combined map. Reroute if necessary. Never change the original map to fit a study. No site has been granted.

Keep heavy transport on Outer Freight Road. Keep a lit pedestrian and cycle path from the old boulevard. Through the entry, Ferry Gate offers an exit to safety before the city centre. Transport, laboratory lifts, equipment, combat, damage, healing, death and navigation must share the current pawn. No forced boss order or player-level gate. Dungeons remain optional.

## Reproduce the local layout

From the PR root, Python 3.12 with Shapely 2.2.0, run `python Tools/Calderwick/plan.py`. It authors `Art/Calderwick/Calderwick.json` from the curved roads and neighbourhoods in `Tools/Calderwick/wards.py`. Building +X runs from the pavement into the room, +Y is right, Z is up. Dimensions are metres, yaw degrees. The source stores no approved absolute installation transform. The project-owned Hermite interpolation and plot index derive from Meridian #101 at 4eee09c. No dependency on merging it first.

Game Plan chapters 01–05, 07, 10, 11, 11A and 13. Liam has handed native work, QA, profiling and deployment to Dot. Keep this source in review until the copy has been fitted and tested in Unreal. To roll back, retain the donor, omit this additive branch and use the previous launcher. No new Fab entitlements, secrets, masters or Unreal binaries included.
