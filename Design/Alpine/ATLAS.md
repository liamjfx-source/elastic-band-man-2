# High Ridge railway entrances on the unified map

## Using the village map

In a private copy built with `--atlas`, open the map at High Ridge with M or the left menu button. Press **R** or **Y**, or select **R48**, to frame the whole walking route. The gold line follows the supported walk recorded in the staged file. Gold marks the ski-hire entrance, mint the outside transfer. The path is steep. Use the direct gate at hire to avoid it.

- **B** opens the map away from the gates and closes an open map anywhere. At a gate with the map closed, **T** or **B** transfers to the other level.
- Drag or use the right stick to pan. The wheel, left and right D-pad or + and − change zoom. **ME** and **ALL** are also on D-pad down and up.
- At low zoom, select the shared transfer marker to zoom in. Selecting an individual entrance or landmark adds a visual pin. Select the pin again to clear it. Empty ground does nothing. The player must still close the map, walk to an entrance and request the transfer.
- At Zermatt the same map keys bring up the [service chart](ROUTE_MAP.md). This separate loaded level uses a different coordinate system. Returning to High Ridge brings back the village atlas. The railway trip requires a separate boarding action and a valid fare.

## Reproducing the overlay

Start with the [High Ridge connection](CONNECTION.md) at the same source revision. For a new private candidate add `$job += @('--atlas')` before the first Python invocation. Use a fresh destination. The base connection without the flag remains available. Confirm Verify reports **Verified #33 UnifiedAtlas transfer view**. The original connected shortcut is pinned to an earlier revision.

The recipe reads the [verified #33 view](https://github.com/liamjfx-source/elastic-band-man-2/tree/4958fb0d2f37279d66b9b61790e2f483eb1e662b/Tools/NativeQA/UnifiedAtlas) and requires the donor to contain the same projection and view, normalising BOM and line endings. Both hashes appear in the staged manifest. A mismatch stops this optional build before staging. Keep the donor files unchanged. The generated transfer controller reuses the reviewed terrain painter, cartography, labels and camera transforms with the two measured locations. The trial excludes developer travel, global control edits and the historical atlas test. No private coordinate file, map or screenshot belongs in this repository.

## Checks

```sh
g++ -std=c++17 -O2 -Wall -Wextra -Wpedantic -Werror -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/WalkTrial -ITools/Alpine/TransferTrial Tests/Alpine/test_rail_gate.cpp -o /tmp/r48-gates
/tmp/r48-gates
python3 Tests/Alpine/test_rail_transfer.py ../Passenger --pwsh pwsh
```

The portable geometry test exercises 14,112 projections of an invented 110-point walk with bends. It checks focus bounds, clipped strokes, merged and separate targets, deliberate drags and cancellation. The staging test checks missing and altered atlas dependencies, a clean transfer copy with and without the adapter, unchanged input digests, the generated overlay and refusal of a changed manifest. Neither test launches Unreal.

In the real game check all four zoom controls, the player arrow, highlighted access, whether both gates match the visible paths, visual pins and safe input priority. With the atlas open, press T and verify no transfer. Close it with B, then make a separate transfer. Confirm a fare stays payable only at the train. Repeat in a narrow viewport and with a physical controller. The map describes the two observed entrances only. It does not approve a station footprint or a new route across the village.
