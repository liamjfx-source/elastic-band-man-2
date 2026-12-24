# Zermatt region atlas — #87 source foundation

This is a geographic atlas, not the passenger ticket chart or a deployment.
Keep the existing Woodland/High Ridge expanded map, developer travel in that
world, and the independent R48 fare/service chart intact.

## Reproducible data

Obtain these exact public authoring inputs in a new directory. Keep the ODbL
attribution and the swisstopo credits visible on the map. Do not copy private
level packages, source asset packs, or licensed materials into the repo.

| File | Pinned revision / source path |
|---|---|
| rail_profile.json | #44 a4e01795248303a942369d6e4e3620b5f3dc9097 / Art/Alpine/Data/rail_profile.json |
| valley_paths.json | #44 a4e01795248303a942369d6e4e3620b5f3dc9097 / Art/Alpine/Data/valley_paths.json |
| Gondolas.json | #85 6fe61e0d4e05f10fed61b7433bc39b39ae30b828 / Art/Alpine/Resort/Source/Gondolas.json |
| Riffelberg.json | #85 6fe61e0d4e05f10fed61b7433bc39b39ae30b828 / Art/Alpine/Resort/Source/Riffelberg.json |

```sh
python Tools/Alpine/RegionMap/build_region_atlas.py /path/to/inputs /path/to/new-atlas.json
python Tests/Alpine/test_region_atlas_data.py /path/to/inputs
g++ -O2 -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror \
  Tests/Alpine/test_region_atlas_view.cpp -o /tmp/region-view-test
/tmp/region-view-test
```

The generator checks all four exact Git blobs and matching LV95 origin.
It converts the valley paths' north-positive Y to the north-up game view's
south-positive Y exactly once, preserves all rail sample points and six
canonical rail stations, all ten gondola/mixed ways and 22 source lift
stations, nine mapped downhill segments, three connections, one chair way
and 792 valley ways. Duplicate Q is omitted. Total: 844 features / 11,200
coordinate samples. This is reference geometry, not verified native
building or collision data. The native rail trial alone has a separate
verification receipt. A native actor survey still has to supply the
actual building footprints, road surfaces, shops, visible station/lift
entrances and active gameplay status; never invent them from labels.

## Extents and presentation

The 5.5 km R48 relief crop stays exactly [-186000,-302000,364000,248000]
cm. Keep this detailed town/Gornergrat focus and do not stretch the relief.
Only Q, ME1 and A2 are entirely within the crop; ME2 and K2 have overlapping
bounds, and ME3, ME4, K1 and both Glacier Rides are entirely beyond it.
Computed reference overview with 300 m margin:
[-351955,-547939,407156,766004] cm (about 7.59 x 13.14 km). This includes
the extra valley geometry. Outside measured relief, show an explicitly
labelled neutral background, not stretched or invented terrain.

Use the EB2 elastic-band rim and visual language; the map should work
like OSRS without copying the UI. Draw native active routes solid,
reference-only lifts muted/dashed, piste difficulty colours with dashed
reference lines, working rail station markers distinct from lift station
symbols. Native buildings should use true footprint polygons. At high
zoom draw ward/street/shop names as appropriate. At low zoom suppress
colliding labels; allow marker selection even when its label is hidden.
Add ME, ALL, a legend, and pan/zoom. A geographic marker selection only
sets a pin; it does not change selection in the ticket chart or activate
anything. The existing M/button route fare chart remains separate.
No new developer teleport in this region until verified actual safe landing.

The standalone C++ View fits aspect ratios, maps both directions, clamps
pan/zoom, centers a player where bounds allow, and selects only visible
markers. Its CloseGuard captures the whole controller B press and release
when the map is open: the host must route it before the transfer-gate
handler. With the map closed, a new deliberate B press is unchanged.
No host hooks are installed by this PR.

## Verification and remaining native tasks

Cloud portable QA: all four exact Git blobs verified, 6 Python tests
passed with pinned inputs (CLI, canonical rail coordinates, full extents,
axis orientation, duplicate prevention, no overwrite, wrong source
rejection); C++17 strict compiler passed 11,025 projected/round-trip
points across 25 window dimensions, zoom/pan/ME/ALL, marker/blank click
and press-hold-release checks. These are not Unreal UI tests.

Native acceptance: integrate on isolated copy of #74/#44 current
combined game. Survey actual buildings and geometry and implement the
rendering/HUD in the region. Confirm 6 rail markers, operational vs
proposed lifts, accurate position and facing, actual textured relief and
building footprint, labels/legend, map click/drag/zoom, portrait and
controller. Test pinning while another train destination is selected,
confirm selection and wallet unchanged. At a transfer gate, closing via
B then release must not transfer. Blank clicks inert; previous base
world map intact. Check memory/performance and screenshots at player
height. The current live game and saves remain untouched.
