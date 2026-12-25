# Clock Garden on foot

The outer edge of the 225.5 m turnaround leads to a continuous climb, three sheltered gardens and a suspended crossing above the flying traffic. Players can walk up to the 381 m ring or land a Skylark at an existing pad and walk back down. The route uses the same hero, movement, lighting and city frame. There is no automatic transport, toll, mission gate or forced camera change.

The climb winds a little over three turns. Flat recesses hold an orchard, a tea terrace and a fern house with glazed canopies, benches and planted troughs. Raised arrows and a count of light bars identify the next stop. The road wheel and the garden ring face different directions on the signs. The digits show the remaining **height** in metres. The bridge opens out between the 36° and 39° vertices of the original inner guard. The supports and lights are fictional game art.

## Fit once on an isolated copy

- Start with the #108 sources at `560f003e4d82fcb4c70fc83eaf3855e14ba1b85b`. A fresh duplicate of #141's finished ArtSource stage is also suitable. Use the matching #104 read-only inputs at `3843b8a736fe376f4d3a74446e413ceb8fd020ef`. Keep the private M02 pack, its real survey and all previous candidates untouched. The underlying #108 bake still pins the M02 manifest and rejects a different street layout.
- In the duplicate source root apply Tools/CloudWalk/after_108.patch once. Place cloud_walk.py beside the duplicated Tools/MeridianFuture/bake.py. Both the patch and module are needed. This modifies only local authoring code for the new candidate. Keep the original checked stage and any existing #108 child intact.
- Use #108's original Python 3.12 and Shapely 2.2 procedure with a fresh output and short revision. Example command for a disposable candidate follows.

~~~text
py -3.12 Tools/MeridianFuture/bake.py READ_ONLY_M02_SOURCE ORIGINAL_PACK/manifest.json NEW_PACK CW01 --cloud-walk --reduced
~~~

- The full model uses the same hard surfaces. Omit `--reduced` for denser lamps, cable accents and planting in another revision. The `--cloud-walk` option creates four CloudWalk mesh layers, the matched two openings and the pedestrian route in guide.json. Never mix the ClockGarden meshes from one pack with a different bridge. The optional installer rejects missing layers. Run #108's survey and separate child installation from this same authoring copy. The new meshes should have EBM_CLOUD_WALK and EBM_MERIDIAN_FUTURE. Only Structure and Glass collide. Neither the deck nor its rails have the landing or road tags.
- The existing #108 light owner receives additional downward mounts in its street channel. Preserve its desktop, reduced and mobile caps, the current clock and exposure, and the actual room and street review. The new emitters use the same night scalar. #157 can be fitted independently. No change to taxi calls, road AI, walk permissions, car controls, service release, weather or traffic.
- After a real survey of the installed child, Dot can include `cloud_walk_surveyed` set to true alongside the existing #108 atlas review fields. The existing package, pack and geometry checks remain in force. The optional atlas addition uses the installed guide's east landing position for a single district pin. Keep the 3D points out of nearest-road routing. There is no map teleport.

## Where to look in the native copy

The generator uses the tower centre (1943, 90) in #104 local metres. It widens the entrance only outside the marked lanes at radii 36.1 to 39.3 m. A bollard divides the two pedestrian openings. The ordinary climbing deck is 3.2 m wide before the two edge rails. The curve passes outside the 254 m tower collar before heading to the bridge at 366.25 m. The east span follows the 37.5° ray above the existing 352 m transit layer and below the 438 m cab cruise. The original four landing pads and outer ring rail remain. The inner gate replaces three inner planters and one lighting arm. The guard openings are generated with the geometry. The old car code and map remain untouched.

Dot must still establish real walkability and lighting on the isolated child. Check a safe vehicle exit near the bollard, the grade, camera and capsule at each bay, all spire and cable clearances, both bridge joints, the two guards, actual vehicles and lift columns, safe landings, street visibility, daylight, dusk, clock transitions and frame cost. The explicit checks for public data do not measure private obstructions or gameplay collision. In particular, verify that the private car and capsule sizes do not admit a car or block a child at the new gate.

Rollback by reopening the preserved candidate. To make a separate child with the original rails, use a fresh #108 bake without the walk option. No save changes or private files are supplied. Astra did no execution, generation, import, fitting or native checks.
