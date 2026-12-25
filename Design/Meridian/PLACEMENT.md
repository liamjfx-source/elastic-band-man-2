# Meridian 2526 | Site and city record

V2-024A • Liam's direction, 24 December 2026 • UE 5.9 • Game Plan 01–03, 07, 10, 11, 11A, 13

The city is set about five centuries ahead. Travel there through the old world. Keep the same player, abilities, equipment, wallet, map and day cycle. No change of game mode or destination launcher.

## Size and site

The main non-Zermatt **bounding rectangle** from Dot's 21:54 UTC register handover and [#99](https://github.com/liamjfx-source/elastic-band-man-2/pull/99) at `94a48706ad7d9e9010625c2419853631e33439cb` is X −1,200…2,400 m and Y −258…1,266 m. Its 3,600 × 1,524 m envelope is **5.4864 km²**. It includes unbuilt corners. The published Northern Reach and East Reaches terrain sources account for 2.88 and 1.44 km² respectively. The exact traversable area of all home and ridge pieces is unknown.

Meridian has a **2,640 × 2,080 m** envelope, **5.4912 km²** including its curved green perimeter. The city edge is irregular. The approach adds approximately half a kilometre. The design contains no Zermatt terrain, routes, rail or data.

A southern branch is proposed on the straight between (1,284, 192) and (1,382, 206) m in `Tools/HostileCity/east_reaches_plan.py`. The study starts at (1,354, 202) m. It turns away from the freight area and Cedar Ridgeway. Meridian Spires and the existing Meridian Road stay. Study origin (1,356, −278) m, yaw −90°, is a planning reference only. Local X points into the new city, local Y points right. **No absolute transform or height is granted by the layout.** The approach may need to move or curve to suit actual buildings, ground, protected actors and skyline.

## The journey

| Distance from city origin | What changes |
| --- | --- |
| About −480 m to the edge | Branch off the existing left-driving road. Protect its through lanes, shoulder, crossings, homes, sightlines and access. Familiar lighting and hedges come first, then solar stops and fast charging. |
| 0–480 m | Enter Old Mills and Relay Works. Brick, pitched roofs and converted industrial sheds still dominate. The new technology appears first on roofs and in the garage. |
| 480–950 m | The market, glass workshops and clinic step up in height. Timber, glazed conservatories and planted terraces fill the gaps. The first garden shuttle passes overhead. |
| 950–1,650 m | New street materials, layered public spaces and taller homes appear among tree courts. Quiet side streets connect both sides of the boulevard. |
| 1,650–2,640 m | Pearl Exchange, Kite Harbour and the solar observatory make the upper city useful. Air traffic and rooftop landings have their own reserved space. |

Building heights use a continuous ramp, a setback at the perimeter, local variations and an upper bound beneath each air route. The road and building systems take priority over decorative props. The same carriageway continues through the change in architecture.

## Authored data

`Tools/Meridian/streets.py` contains original spline controls, neighbourhoods, planting reserves, hubs and air paths. `Tools/Meridian/plan.py` expands them into `Art/Meridian/Meridian.json`. Its schema 1 is in local metres. The interchange transforms use the positive local X axis from the road towards the door. Building yaw points inward from the pavement. Each road includes its width on one side, centreline and loop state. A road intersection is a physical crossing, never a teleporter.

From the repository root with Python 3.12 and Shapely 2.2 installed, run `python Tools/Meridian/plan.py` to author the layout. The design data includes 1,271 street plots, 26 road paths with 40.43 km of centreline, 11 neighbourhoods, nine landscape reserves, six ground destinations, four roof berths and four commuter paths. These are authored quantities. They are not evidence of traversability or open rooms.

## Site handover to Dot

1. Use an isolated copy of the latest combined map. Retain the original map hash, saves, shortcuts and transform inventory. Reconcile current Zermatt and other expansion claims before terrain changes.
2. Survey the old road on both sides of the proposed turn, existing buildings, foliage, utility corridors and roads. Confirm an unobstructed footprint outside the main world and resort using current collision and actor bounds. Include unseen terrain tiles and aerial traffic. Do not permit automatic placement on empty-looking ground.
3. Fit the transition with measured centre and both edges. Build a matching verge and graded support to the new terrain. Retain an uninterrupted walking and cycle route at each junction. Resurvey if the current world differs. Keep [the street guide](https://docs.google.com/document/d/179oSK-NR5_lRF1TfDYD6l-FvMLhgKN2llz03q-h_bzE/edit) and [lighting guide](https://docs.google.com/document/d/1hF1MsZuoY37b6_KRLvcTslSXuSYNJwNCMk11CdRrOB8/edit) with the handover.
4. Native compilation, placement, build, drive, flight, interiors, collisions, streaming, performance, real player views and all QA remain with Dot by Liam's instruction. Publish the isolated candidate, receipts and evidence before promotion. Roll back by retaining the prior map and omitting this independent branch.
