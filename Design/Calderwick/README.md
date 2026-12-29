# Calderwick

**Elastic Band Man V2 • Hostile City expansion • V2-025A**

Calderwick is the working name for the city beyond Hostile Boulevard. Delivery is source for an isolated Unreal Engine 5.9 candidate. Native placement, build, balancing, playtesting and release remain with Dot.

[Street plan](../../Art/Calderwick/Calderwick.png) · [Underground plans](../../Art/Calderwick/Below.png) · [Art direction](../../Art/Calderwick/Concepts/README.md) · [Integration handover](DOT.md) · [Build and import](BUILD.md) · [Asset inventory](MANIFEST.json)

![Calderwick street plan with the original approach on the left and Crown Fell on the right](../../Art/Calderwick/Calderwick.png)

## A first visit

The road passes beneath two inspection gantries and reaches Ferry Gate Market. Mags, the grocer, has spotted someone counting the rubber bands on her crates. A visitor can enter through the front doors, take the lower lift or circle round the boilers to find a second entrance.

Look for green chevrons underground. Each brings the player one room closer to the lift up. Shutoff wheels make the matching grating safe. Recorder desks hold evidence. All eight complexes have a second floor, a hidden return to the street and an optional encounter. Neither an encounter nor a level check is required for entry.

| Surface address | Lower levels | Guardian | Level |
| --- | --- | --- | ---: |
| Ferry Gate Market | Cold stores and the counting house | Quartermaster | 5 |
| Penny Public Baths | Filtration works and overflow cistern | Drain Keeper | 7 |
| Chapel Cross Station | Parcel tunnels and sealed platform | Night Conductor | 9 |
| St Anne’s Infirmary | Isolation suites and Theatre Nine | Chief Registrar | 12 |
| Crown Records Office | Evidence vaults and detention block | The Adjudicator | 14 |
| Thorn College | Botanical labs and growth engine | The Conservator | 16 |
| Brass Docks Customs | Bonded stores and the etching line | Brass Collector | 18 |
| Crown Fell Observatory | Thermal station and core laboratory | The Kiln Heart | 23 |

The city connects these places through a story. Read one file on each of the 16 floors, then intercept the call between the Directorate towers. The order is open. June at the Evening Press explains the assignment. Use the directory terminal in her building to locate a missing file or send the story once all 17 are known. Publishing changes all 12 newspaper displays, the witnesses’ replies and passive street detection. Attacked machines still retaliate. The lower floors, roofs and volcano remain dangerous. Clues, isolated circuits and the broadcast are kept only for the current pawn and session.

![Eight pairs of underground floor plans](../../Art/Calderwick/Below.png)

## Above the streets

| Roof | Height | Encounter | What to watch |
| --- | ---: | --- | --- |
| Evening Press | 76 m | The Broadcaster, level 8 | Move sideways when the aerial locks its sweep. |
| Municipal Clock | 118 m | The Timekeeper, level 13 | Step between the projected hands. |
| Southbank Exchange | 152 m | Coil Marshal, level 16 | A hollow centre is safe until the pattern reverses. |
| Crown Fell Observatory | 185 m | The Ash Surveyor, level 20 | Move away from the marked impact circles. |
| Directorate Towers | 264 m | Director Zero, level 25 | Cross the occupied 158 m gallery to the second lift. Watch the cross and the additional targeted circle. |

The five [machine assemblies](../../Art/Calderwick/Models/Custodians.obj) have different crowns. The moving lens tracks the player while the marked strike stays in place. The existing combat node owns target selection, ordinary attacks, XP, recovery and rewards. The district hosts 48 additional combat placements. The earlier freight quarter, its eight buildings, B1 and Prototype Overseer remain on the donor.

A spiral maintenance deck climbs Crown Fell. Three molten channels run down the mountain. Three projectiles per 96-second cycle head for selected points on Ash Circuit. The warning, impact and shrinking patch of hot ash use the same world position. The lower laboratory lies 124 m below the city datum. Its desk, specimen chamber and lava trenches are separate from the mountain’s surface heat.

## Scope of this source package

- The [scale comparison](FIT.md) uses a 2,640 × 2,080 m planning envelope and 1,277 building sites for each city. Calderwick has 1,265 secondary addresses plus 12 institutions across 12 wards. Roads total 49.77 km before the approach. Open land is included in the 5.49 km² envelope.
- The preview keeps all main destinations, both floors of every complex and the five rooftop encounters. Secondary public interiors are concentrated on Queen’s Approach. The detailed bake opens other non-private ground floors. Private terraces stay closed and most upper floors are exterior models.
- Staff have short text conversations. Pavement walkers and left-side traffic are ambient. Ten stops offer a £2 journey skip to the next stop. Three counters sell £2 healing bundles. Both use the existing wallet. These are provisional prices. There is no new vehicle driving implementation or rideable bus.
- Thirty paired transitions use supported arrival checks. Most are lifts, maintenance hatches or grates. The paths inside rooms, halls, the skybridge and the ascent are geometry. No new global travel, skill, inventory, multiplayer or persistence system is introduced.
- Concept paintings guide lighting, composition and material choices. The two plans use the local source data. The editable models and generated shader graphs still need native visual review. No image here is a captured game frame.

## Source ownership

[Tools](../../Tools/Calderwick) author the world and its staged import. [C++](../../Source/ElasticBandManV2/Calderwick) owns the opt-in standalone district and development-only terrain survey. [Art](../../Art/Calderwick) contains local data, plans, seven editable Wavefront sets with material libraries and three original AI concept references. The editor builds native meshes from the same source forms, without importing the OBJ review files. No restricted assets, private level, save, entitlement or executable is included.

The inventory uses the Git objects at its recorded source revision. Regenerate with `python Tools/Calderwick/publication.py --revision <full-source-commit>`. Only the inventory itself is excluded from those four scoped folders. Reproduce the rest following [BUILD.md](BUILD.md).
