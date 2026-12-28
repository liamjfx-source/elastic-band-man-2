# Four Shores • FS01

An independent Unreal Engine 5.9 level source for a first walk around the new world. The island campsite and sawmill sit between two large banks. Crown Bridge and Makers’ Bridge span the southern gap. Mill Bridge goes east out of camp and the northern rail viaduct carries the red train.

**Native status** | Geometry and Unreal project source prepared. Windows authoring, compilation, ground contact, visual review, profiling and deployment are pending. No existing world or save participates in the build.

[Build and handoff](DOT.md) · [Asset manifest](MANIFEST.json) · [Shop directory](../../Tools/FourShores/Art/Directory.csv) · [Source](../../Tools/FourShores)

## Match the composition

The reference is the airport edition, a 1536 by 1024 image. Its SHA-256 is in the manifest. No pixels from the image are embedded in a mesh or material. The coast, paths, anchor points and skyline are authored in the drawing’s coordinate frame. X in Unreal points north, Y points east and Z points up. The horizontal footprint is 2640 by 2080 m. Each quarter spans 1320 by 1040 m including water. Their usable land areas differ with the shoreline. Mill Island sits inside the four footprints.

The first G view fits that outline in a 3:2 orthographic camera. It uses a width of 2640 m and a downward angle of asin(1760 / 2080) so a metre on the surface projects at the intended drawing scale. The remaining 17 views show the real perspective and height. The aerial image is an illustrated composition. At street level a person, a door and a vehicle use their own physical dimensions. The towers and the wheel project differently from hand-drawn icons.

| Area | What to look for | First walk |
| --- | --- | --- |
| Bellford, southwest | Stone clock and colonnade, glazed galleries, red buses, brick terraces, football ground, bandstand park, two waterfront links and an airport with a regional stand | Walk through Crown Arcade and Quayside Exchange, follow either ramp to the upper gallery, find the promenade and walk into the public terminal. Two departure gates are reserved. |
| Calderwick, northwest | Crown Fell, glowing channels, white observatory, industrial stacks, lime settling pools and brass dock cranes | Find Ferry Gate Market. Use the lower lift, walk down the side ramp and return at the green sign. Eight addresses have two physical lower floors each. |
| Meridian Spires, northeast | Blue and silver spires, planted halo, canal market, illuminated elevated roads, three air lanes and a helical observation walk | The street ramp joins Cloud Walk and a four-turn climb to the 168 m overlook. Look back toward the mill. |
| Rivercrest, southeast | White wheel, red ridge coaster, striped tents, castle passage, flumes, galleon, arcades, lighthouse and a bulb-lined pier | Collect the stamp in the central arch, cross the beach promenade and compare the pier to the moving wheel view. |

## Walk controls

| Action | Keyboard and mouse | Controller |
| --- | --- | --- |
| Move and look | WASD and mouse | Sticks |
| Run and jump | Hold Shift and press Space | Hold left stick click and press A |
| Use nearby station | E | X |
| Atlas and directory | M, Left or Right, Page Up or Page Down, Enter | View, D-pad left or right, bumpers, A |
| Compare views | G, Left or Right, G to return | D-pad up, left or right, B |
| Toggle daylight and evening | N | D-pad down |
| Trial scooter speed after purchase | V | Y |
| Return to the island on clear ground | Home | Visit the tent |
| Hide or restore guide | H | Keyboard |

The atlas reads the coastlines, 113 traced lines, 52 landmarks and interactions from the same source as the geometry. A selected destination gives a heading and straight-line range. Use crossings to get around water. Four views ride on the moving meshes. Select those deliberately if comfortable with motion. Camera selection leaves the visitor in place.

## First route

1. Start outside the tent. Gather a fallen log and cut it at Waterwheel Mill.
2. Take the free crossing to Bellford. A clear floor and a free capsule are required before the short transfer.
3. Deliver timber to D14. Visit D01 for a cap or D02 for trainers. Each room has a shop card. Selected counters let the visitor buy a sample item.
4. Stamp the postcard in Bellford, Calderwick, Meridian and Rivercrest in any order. Return to D60 inside the airport. Try Volt Yard at D13 with the stamp earnings.
5. Compare the island, both malls, airport, clock, districts and skyline from the camera list. Check the same walk in daylight and evening.

## Scope

The walk is a disposable first-person inspection mode. Its 24 trial coins, prices, movement values, doors, stamps and shop prompts apply only to this project. Counters without a priced item or specific transaction show a proposed activity. Apparel selections appear on the guide. The scooter provides trial speed. There is no avatar fitting, full vehicle simulation, airline service, timetable or wallet migration. The authoring project has no gameplay module. The walk module contains no save writer, old game dependency or network authority.

Existing Elastic Band Man animation, abilities, hostile encounters, NPCs and passenger services stay with their existing owners. Calderwick names come from the earlier hostile-city design. The layouts in this map require a new fit before any of its game services can run. Material appearance, entrances, daylight and darkness, anchors, vehicle clearances and actual use on phones are unverified. Keep this as a draft until the native owner records the results and receives visual approval.
