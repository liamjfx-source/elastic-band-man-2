# R48 woodland | Findelbach and Riffelalp

This optional scenery belongs to the isolated train trial. It leaves the existing resort, village and world packages alone. The map determines woodland limits. Individual plants, species, colours and heights are art direction for the simulation. Keep [the attribution and data terms](SOURCES.md) with all copies.

## Where passengers see it

On the ascent, the first 800 m around the launch end remain clear of new trees. Woods flank the approach to Findelbach, deepen through the turns above the stop and thin near Riffelalp. Above the tree line the route opens up toward Riffelberg and the Matterhorn. No scenery is counted as a functioning station or attraction.

## Derivation and checks

1. The pinned Swiss extract supplies 28 forest polygons and 15 inner rings near the line. Clip to a 330 m route buffer. Remove buildings, water, roads and paths, mapped pistes, lift and railway corridors. Retain the 94 remaining pieces of at least 65 m². The retained 1,228,424 m² includes gaps where the source did not map a feature. No local building names or imagery are needed.
2. Distribute proposed crowns inside the remaining boundary. Thin on steep slopes and near 2,265 m. Reject candidates near platforms and the operating alignment, and pairs whose nominal crown edges would come closer than 1.36 m. The six variants cover 13,313 stems with heights of 4.74 to 19 m. The mapped corridor is an approximation. Check the route against a native playthrough before integration.
3. Interpolate roots on the face actually rendered in the trial. Only this surface digest is supported. Independently recheck every root with signed triangle areas. Maximum accepted mismatch is 0.5 cm after integer rounding. The minimum distances from a trunk centre are 15.50 m to the 2D centreline, 48.39 m to a stop centre and 3.25 m to another stem, rounded down.
4. The source tables use centimetres, +X east, +Y south and Z relative to 2,800 m. Yaw is positive clockwise in hundredths of a degree. Variant indices 0–1, 2–3 and 4–5 represent spruce, larch and stone pine. The seed, mask, surface and profile digests travel with the stand.

A normal build uses both supplied JSON files in `Art/Alpine/Data`. To compare the checked distribution against the fitted terrain in a prepared passenger cache, run the following from repository root. See [NATIVE.md](NATIVE.md) for that cache. The reference environment used Python 3.12, NumPy 2.3.5, SciPy 1.17.0, Matplotlib 3.10.8 and Shapely 2.2.0.

```sh
python Tools/Alpine/rail_woodland.py "$CACHE"
python Tests/Alpine/test_rail_woodland.py "$CACHE" -v
```

To reproduce the clipped woodland from the original, hash-pinned extract add osmium 4.4.0 and pyproj 3.8.0. Compare the result in an external cache before changing the tracked input. New extracts need a separate data review. The current Geofabrik download rotates.

```sh
python Tools/Alpine/woodland_source.py "$REF/switzerland.osm.pbf" "$CACHE/woodland.json"
cmp "$CACHE/woodland.json" Art/Alpine/Data/rail_woodland.json
```

Use `rail_woodland.py "$CACHE" --write` only for an intentional, reviewed regeneration of the stand. The ordinary command checks it without writing.
