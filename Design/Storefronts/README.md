# V2-021A · High street shop art

This is an additive art pass for existing shops. The source branch starts at
`a2d925da8b33662b528b8771c3397b3530a1fad9`. Keep the private level, existing
collision, entrances, shutters, signs, lights, interaction markers and controls.
The Game Plan sections 1, 2, 7, 10, 11, 11A and 13 cover this work. Shelf labels
are scenery and set no prices or transactions in the economy.

## Review images and native handover

[Market counter and stock](Previews/Corner-Market.png) ·
[Coffee equipment](Previews/Rookfold-Coffee.png)

These Blender 4.3.2 Cycles views use the exported meshes. Reproduce them
with the review command below using `--view market --width 1750 --samples 72`
or `--view coffee --width 1440 --samples 54`. The walls, floor and studio
lighting belong to the review scene.

[Larch Bakery](Previews/Larch-Bakery.png) ·
[Riverside Coffee](Previews/Riverside-Coffee.png)

These two Blender 5.2.6 Cycles views replay the checked shop placements
from `7af505a` in a studio setting at 1750 × 1094 and 56 samples.
The original cabinets and stock use Dot’s recorded transforms. The
floor, walls and ceiling stand in for the private map. Reproduce the
images with the room review commands below at that revision.

Dot's [UE 5.9 receipt at f8e6af2](https://github.com/liamjfx-source/elastic-band-man-2/blob/f8e6af22cda09cd059641876fad9fbc1d86859a3/Design/Storefronts/NATIVE_INTEGRATION.md)
records the native placement of 19 pieces in Larch Bakery and 6 in Riverside
Coffee from art revision `1acbd80`. The ten aisle probes passed before and
after dressing. Dot observed the bakery in D3D12, with dark lighting and
material usage warnings. The commandlet also reported existing extinguisher
blueprint errors. The separate [showroom pass](https://github.com/liamjfx-source/elastic-band-man-2/pull/36)
imported the other 13 meshes. Preserve those packages on descendant maps.

## Fittings

Open [Fittings.gltf](../../Art/Storefronts/Ready/Fittings.gltf) together with its
sibling binary and three images. The five meshes each have one material slot.
Positions are in metres, Y up, origin on the bottom plane. The node offsets
exist for inspection. Use mesh vertices when placing individual props.

| Prop | Source | Adaptation |
| --- | --- | --- |
| PineCubby | [Wooden Display Shelves 01](https://polyhaven.com/a/wooden_display_shelves_01), James Ray Cock | Reorient to face customer, join three drawers, floor pivot |
| MarketRack | [Steel Frame Shelves 01](https://polyhaven.com/a/steel_frame_shelves_01), James Ray Cock | Correct source scale by 0.1 to 214 cm, measure five boards |
| BakeBoard and MarketBoard | [Standing Chalkboard 01](https://polyhaven.com/a/standing_chalkboard_01), ParzivalCG | Reduce to 106 cm, remap slanted faces to original illustrations on both sides |
| CarrotCake | [Carrot Cake](https://polyhaven.com/a/carrot_cake), Greg Zaal and James Ray Cock | Preserve physical size, reseat origin, re-atlas |

These four [CC0 assets](https://polyhaven.com/license) are redistributable.
The project supplies original shop artwork. Text is rasterised from DejaVu,
with no font files bundled. No Fab, personal data or private map bytes are
included. [sources.json](../../Art/Storefronts/sources.json) pins 23 upstream
files, 8,048,584 bytes, including the authors, URLs, publisher MD5 and local
SHA-256 digests. [Fittings.json](../../Art/Storefronts/Ready/Fittings.json)
identifies the derived files, dimensions and mesh counts. The shared 2048²
atlases use sRGB colour, linear AO / roughness / metalness and an OpenGL
normal map. In Unreal invert the normal green channel at import.

## Rebuild and inspect

Run from the checkout. The files in `Ready` can be consumed offline.
Rebuilding the fittings used Python 3.12, NumPy 2.3.5, Pillow 13.0.0 and
DejaVu fonts. On Windows point `EBM_FONTS` to a DejaVu TTF directory.
Download to an external cache only when rebuilding.

```sh
python Art/Storefronts/sources.py ../StoreCC0 --download
python Art/Storefronts/fixtures.py ../StoreCC0
python Tools/Storefronts/geometry.py
python Tests/Storefronts/test_fittings.py -v
python Tests/Storefronts/test_checkout_bytes.py -v
```

The decoder verifies the SHA-256 receipts before conversion to Unreal
centimetres. This branch carries Dot's exact `*.gltf -text` rule to protect
the byte receipts on Windows. For an old CRLF checkout, use a fresh worktree
with the rule in place. The checkout test enables automatic line-ending
conversion in a temporary Git repository, verifies a text control and checks
every catalogue, then proves that altered bytes are still rejected.
Native visual acceptance, store visits and mobile profiling still need the
actual UE 5.9 build. Roll back by retaining the prior map and omitting this branch.

## Shop stock

[Stock.gltf](../../Art/Storefronts/Ready/Stock.gltf) contains fourteen separate
groups. They share a single material and three 2048² maps. Each crate, tray
or product cluster is one mesh. The closest LOD totals 92,370 triangles for
one of every group before culling. See [Stock.json](../../Art/Storefronts/Ready/Stock.json)
for each mesh's source, dimensions and hashes.

* The bakery boards, enamel tray, stand and basket display 34 items. They
  have layered pastry, flour, wrapped loaves, jam, icing and glazed cherries.
* Four grower crates hold 91 pieces of produce with crop-specific lofts,
  partial second layers, grower stamps and price tickets. A fifth tray holds
  individually labelled basil, rosemary and chives.
* The 45 packaged products use nineteen original prints. The tea, coffee,
  jam and juice groups fit the pine cubbies. The cereals need the wider rack.
  The lower drawers are deliberately excluded.

Every group is original project art. Rebuild with Blender 4.3.2 plus its
Python modules Pillow and NumPy, using a factory startup for each run.
The export produces deterministic split vertices and a padded atlas. It
packs occlusion, roughness and metallic in RGB. AO is neutral for these
original pieces so they can move between shelves without baked floor shadows.

```sh
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Stock
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_orchard.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_pantry.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_bakery.py
python Tools/Storefronts/geometry.py
```

Sixteen Blender tests cover ground contact, solid meshes, printed faces,
component support, separation, 76 placements on real shelves and 12 rejected
drawer cases. A second export compared byte-for-byte. A regression caught
leaves meeting end caps at a single point. Stems, carrot crowns and the
basil attachment now have a physical connection.

## Shop counters and assembled displays

[Service.gltf](../../Art/Storefronts/Ready/Service.gltf) adds twelve original
one-slot assemblies. Four freestanding painted counters, a till, card reader,
enamel produce scale, four nested baskets, espresso machine, grinder,
takeaway caddy and two flat whites can also be placed individually.
[Service.json](../../Art/Storefronts/Ready/Service.json) contains the origins,
bounds, source IDs, triangle counts and file checksums. The paintings on the
plaques are part of the enamel faces. Hardware has no gameplay callbacks.

[displays.py](../../Tools/Storefronts/displays.py) defines seven layouts.
All coordinates are relative to the customer's view, in centimetres. Each
first child is the physical fitting. Every other piece rests on its top or
an internal shelf. The reduced-profile texture limit is 1024 pixels. It
requires a separately generated art folder.

| Layout | Base | Width × depth, cm |
| --- | --- | --- |
| Harvest | Two-tier greengrocer | 110 × 76 |
| BreadWindow | Bakery counter | 164 × 80 |
| CoffeeBar | Café counter | 152 × 72 |
| PayDesk | Checkout | 144 × 64 |
| Pantry | Pine cubbies | 108 × 38 |
| Grocer | Steel shelving | 110 × 51 |
| Bakery | Steel shelving | 110 × 51 |

Run these in the same Blender setup as the grocery export.

```sh
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Service
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_checkout.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_coffee.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_joinery.py
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_displays.py
blender -b -t 2 --factory-startup --python-exit-code 1 -P Art/Storefronts/review.py -- ../shelves.png --view shelves --width 1600 --samples 56
```

The twelve meshes total 54,996 source triangles. Only load the layouts a
store needs. The grinder hits the upper internal shelf, so it stays on the
café counter. The clearance regression checks the exported rack itself.
The contact tests compare the final mesh triangles 0.2 mm above and below
the support plane. Blender proof views use the actual exported meshes
and a studio floor, signs and wall for scale. Other views include
`market`, `pantry`, `bread`, `till` and `coffee`. These renders provide no
evidence of lighting or performance in Unreal.

## Fitting live shops

The portable planner in [fit.py](../../Tools/Storefronts/fit.py) measures
the floor and entrance together. It prioritises suitable installed market
fixtures, reserves a central route at least 280 cm wide, and skips rooms
already carrying Astra displays. It faces displays inward unless given a
verified window opening. A sign alone cannot authorise a shop.

For one-piece meshes [surfaces.py](../../Tools/Storefronts/surfaces.py)
clips the upward-facing deck triangles to each product footprint. A void,
overlapping faces, intersecting uprights or insufficient space below the
next deck disqualify the spot. Floor placement additionally requires a
native support check. Missing geometry yields no shelf stock.

```sh
python Tests/Storefronts/test_fit.py -v
```

The test replays the checked-in Woodland visual generator at Old Terrace
and under translations and quarter turns. Its unoccupied example fits
29 individual mesh placements, including four groups per shelf on three
decks and a counter with four items. A lighter layout fits 16. This
rehearsal uses simulated floor hits and proves no geometry or performance
on the private map. A first attempt exhausted the stock on the first
two shelves. The planner now fills each available fixture in turn.
The early alternative mesh conversion experiment was retired once #35
established a working native import path.

## Furniture, menu signs and flowers

Dot's [recovery](ASTRA_RECOVERY.md) at
`2adf3fd70c9ad7b8de016e10db38522de9589105` kept the ten new models and
their generators together. After the session resumed all 13 generated
files matched the original exports byte for byte. The lamp pins have the
same values in a different key order. The original Service and Stock
exports also matched independent rebuilds.

| Manifest | Contents | Material maps |
| --- | --- | --- |
| [Interior](../../Art/Storefronts/Ready/Interior.json) | 9 models, 52,804 triangles. Two wall menus, a two-sided café counter card, table, bentwood chair, daisies, flower stall and two pails of 14 stems | One 2048 × 1024 base colour, ARM and normal set |
| [Lamps](../../Art/Storefronts/Ready/Lamps.json) | One open-cage green pendant, 8,812 triangles. Sized to 34 × 34 × 84 cm | Three 1024² maps plus emission |
| [Millwork](../../Art/Storefronts/Ready/Millwork.json) | Two freestanding menu dressers, one fitted frame for three existing shelves and one till front | One 1024² set |

The lamp is adapted from Kuutti Siitonen’s
[Hanging Industrial Lamp](https://polyhaven.com/a/hanging_industrial_lamp)
under CC0. Its [seven inputs](../../Art/Storefronts/pendant.json) include a
glass pass. This version keeps the enamel shade, visible bulb, wire cage
and suspension. Omitting the outer glass saves a transparent draw. The
remaining new models and illustrations are original project work.

The menu backs accept 132 × 84 cm boards at 150 cm above the floor. The
108 cm shelf supports the stock below them. The café sign moved 4 cm
to the right and 4 cm towards the customer after a deck check found the
base straddling a bevel. The two chairs are separate floor pieces so each
footprint can be checked. The Old Terrace frame wraps three unmodified
240 × 78 cm decks. The fascia touches the front of the existing till.

```sh
python Art/Storefronts/pendant.py ../StoreCC0 --download
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Interior
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Millwork
python Tests/Storefronts/test_interior.py -v
python Tools/Storefronts/geometry.py
```

Run the Blender tests above substituting the module names `bistro`,
`menus`, `florist`, `dressers`, `terrace` and `displays`. These check mesh
connectivity, winding, UVs, menu mounting and directional clearance.
Only the first 31 meshes have a reported native import at this checkpoint.

## Replay and packaging

Run the following with Python 3.10 or later from the repository root. The
temporary path must be new and outside the checkout.

```sh
python Tests/Storefronts/test_high_street.py -v
python Tests/Storefronts/test_survey.py -v
python Tools/Storefronts/native_assets.py ../ShopReviewGLB
```

The unchanged [#35 packer](../../Tools/Storefronts/pack_native.py) from
`f8e6af22cda09cd059641876fad9fbc1d86859a3` emits one embedded GLB per
model for Interchange. Every position, normal, UV, triangle, material and
texture reference is checked after conversion. The 33 new models contain
217,152 triangles. Reuse the first 31 from the two private Generated roots
on the #36 descendant. GLBs are temporary inputs. Keep the separate
source meshes, manifests, PBR textures and recipes on GitHub.

The [offline replay](../../Tools/Storefronts/rehearsal.py) uses #35's
25 original actor positions, four invisible collision boxes and ten
aisle probes. Room bounds, ceilings and unobstructed floors are test
fixtures. An actual shop survey may omit some or all of the new pieces.
The [room review](../../Art/Storefronts/review_rooms.py) adds a separate
studio backdrop, camera and softboxes. It never reads a live map.
Render with a Blender 5.2.6 Python wheel for Open Image Denoise, or run
the same script in Blender 4.3.2 with more samples.

```sh
python Art/Storefronts/review_rooms.py -- ../Riverside.png --view riverside --width 1750 --samples 56
python Art/Storefronts/review_rooms.py -- ../Larch.png --view larch --width 1750 --samples 56
```

The [private source receipt](../../Tools/Storefronts/native_source.json)
is pinned to the FWaitingRoom map shared by #38 and #39. Preserve the hero,
Liam's waiting room and the older playable shortcuts. No generated level
or native screenshot is included in this art checkout.

Use the [private staging and rollback guide](STAGE_SHOPS.md) for the guarded
UE 5.9 workflow. Run `python Tests/Storefronts/test_stage.py -v` for the
offline guard and profile checks.

## Local artwork, newspapers and windows

The [Posters catalogue](../../Art/Storefronts/Ready/Posters.json) contains
three original 76 × 4 × 100 cm travel prints in timber frames. A 2048 × 1024
set includes all three at 624 × 842 pixels each. Each frame uses 196
triangles. A picture needs a continuous 76 × 100 cm wall contact patch.
On a combined wall mesh the check clips the front triangles to the
whole frame, including its corners. Doors, windows and shutters are skipped.

The [Neighbourhood catalogue](../../Art/Storefronts/Ready/Neighbourhood.json)
uses three 1024² maps and contains 46,236 triangles across five models.
The Old Terrace newsstand holds 48 copies including the *Terrace Post*,
a walking map, weekly and monthly publications. The café has a rubber
plant with three new red shoots. A fern spills over its glazed pot in the
bakery. Both keep their full crowns clear of neighbours, with collision
only at the pot. The reduced profile omits the plants and newsstand.

Old Terrace's ground floor is at −1 cm in the local generator. Its sills
reach 106.5 cm. The 36 cm plinths lift the lowest fruit to 124 cm and
bread to 132 cm above the floor. Only a confirmed, enabled bay uses these
bases. Their blockers reach the counter tops. The cabinet, stock and
interior versions still use the original meshes. All eight additions are
original project work. No paid or private art is part of these catalogues.

```sh
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Posters
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Neighbourhood
python Tests/Storefronts/test_accents.py -v
python Art/Storefronts/review_terrace.py -- ../Window.png --view bread --width 1280 --samples 48
```

Run the Blender tests for `prints`, `newsstand`, `planters`, `risers` and
`displays` as above. The terrace review also accepts `fruit`, `till`,
`news`, `rack` and `aisle`. It uses only the tracked 013D generator, the
new proposal, studio materials and lights. All trace responses in this
review are synthetic. Use the private workflow for real contact and glass.

## Fitted joinery

The seven [Trim models](../../Art/Storefronts/Ready/Trim.json) share one
2048 × 1024 set and use 31,252 triangles combined. Three 216 cm wall
modules use claret, teal or green paint and brass rails. They sit on the
floor against solid backing, project 28 mm and stop at protected equipment.
The reduced pass omits them. Both ends of the original 206 × 405 × 98 cm
counter have independent clearance checks. The street end carries the
hand-painted delivery bicycle, the rear gets six storage drawers.

The two 356 cm sashes are individual static meshes with open centres.
Neither can be installed without the corresponding raised display in
an approved bay. Both feet touch the original sill, with a 320 × 135.5 cm
clear aperture around the centre bar. All of these designs are original.

```sh
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Trim
python Tests/Storefronts/test_trade_trim.py -v
```

Use the Blender tests for `linings`, `sash` and `till_ends` to check the
contact faces, clear opening, paint UVs, hardware and silhouette.

## Chilled drinks and Old Terrace aisles

[Chilled](../../Art/Storefronts/Ready/Chilled.json) adds a 176 × 78 × 220 cm
open case, 28 Pipmoor juice bottles, 28 Larkfield dairy cartons and 24
Merefell water bottles. The four original assets total 49,028 triangles
and share a single 1024² map set. The filled case groups eight trays of
products into eight drawables, 212 individual packages. The assembly
uses 113,524 triangles at source resolution. The temperature display and
lighting strips are decorative. Only the cabinet has a blocker.

On the desktop profile, [departments.py](../../Tools/Storefronts/departments.py)
tries to fit the chilled case, pantry, stepped produce and flower stand
to proven floor space in the tagged shop. Each requires a 120 cm clear
apron with two standing checks. A staff member, shutter, obstacle,
existing merchandise or inadequate clearance can remove any of them.
The reduced profile skips all four departments. Nothing spawns at a
guessed world coordinate. Use `--view drinks`, `shop` or `market` for the
three new rehearsal viewpoints.

```sh
blender -b -t 1 --factory-startup --python-exit-code 1 -P Art/Storefronts/export_stock.py -- Chilled
blender -b -t 1 --factory-startup --python-exit-code 1 -P Tests/Storefronts/test_chiller.py
python Tests/Storefronts/test_departments.py -v
```

## Optional masonry and marble

Rob Tuytel's [Floor Tiles 06](https://polyhaven.com/a/floor_tiles_06)
and [Red Bricks 04](https://polyhaven.com/a/red_bricks_04) are
[CC0](https://polyhaven.com/license). [The manifest](../../Art/Storefronts/finishes.json)
records six unmodified 2048² JPEGs, their URLs, byte counts, publisher
MD5 and local SHA-256. Only base colour is sRGB. The ARM map supplies
occlusion, roughness and metallic. The OpenGL normal receives a single
green flip in Unreal. The studio uses the original OpenGL values.

Use `--finishes` in the terrace review and in each private staging step.
The world-aligned periods are 300 cm for tile and 250 cm for brick.
All six original cube walls and headers must match together. The
kerb-finish floor qualifies independently. Preserve any other finish.
The test records the chosen axes and material channel connections on
all six cube faces. A native shader compile and visual check remain due.

```sh
python Tests/Storefronts/test_finishes.py -v
python Art/Storefronts/review_terrace.py -- ../Marble.png --view shop --finishes --width 1280 --samples 40
```
