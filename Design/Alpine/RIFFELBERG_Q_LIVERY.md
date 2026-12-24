# Riffelberg Q silver livery correction

Liam requested a correct real-world cabin colour rather than the red
concept. The operator's [Gornergrat/Riffelberg photograph](https://www.gornergrat.ch/en/products/gornergrat-rundfahrt)
and [lift photographs](https://www.skiresort.info/ski-resort/zermatt-breuil-cervinia-valtournenche-matterhorn/ski-lifts/l92970/)
show silver-grey bodywork and dark glazing frames. These photos are
reference only, not embedded or redistributed.

```sh
python Tools/Alpine/Resort/recolour_riffelberg.py RiffelbergQ.glb RiffelbergQ.silver.glb
```

Input: original #85 6fe61e0d4e05f10fed61b7433bc39b39ae30b828 LFS
GLB SHA-256 4bfe00859e5ce01d8192afb094eef31d7eed4eab4421e24acd71123238c93a9a.
Output SHA-256 c55363507b0d052331c7bc5ce96f6601e2de1506dfbee3eaf2e061f51f1775e6.
Adds two silver PBR slots and assigns seven exterior primitives
across the frame, roof and two doors. Existing dark frame/glass,
seats and yellow safety fittings remain exactly as authored. Other
materials, geometry, binary chunk, nodes, extras, accessors and both
door animation channels are unchanged. No manufacturer endorsement
or exact paint code is implied. The yellow exterior marking is now included as a separate additive pass below.

Use the corrected model when staging Q; keep the original donor
and original metadata intact. Native station fit, clearance and
ride acceptance remain pending. Do not activate Q in the current
game solely because the correct colour is now prepared.

## Follow-up: yellow name lettering

The [close Furi station image](https://www.skiresort.info/fileadmin/_processed_/54/47/7a/a8/eed2182bf0.jpg) shows yellow Riffelberg-Express lettering across the fixed dark end band; the [historic operator report](https://seilbahn.net/snn/konfig/uploads/pdf/14.pdf#page=36) confirms the hyphenated name. Use the plain name, not the operator logo or a duplicate fleet number.

```sh
blender -b -t 4 -P Tools/Alpine/Resort/letter_riffelberg.py -- RiffelbergQ.silver.glb RiffelbergQ.lettered.glb
```

- Exact silver input as above. Blender 4.3.2 output SHA-256 `947bcc9f16589506682d2e7bbc83673ac86f7427752d90ff521c3196b0981e52`; repeated export byte-identical.
- Adds two fixed end children to Q_Frame, each 517 triangles, yellow non-emissive PBR. 5,828 triangles total. Original geometry, original buffers, material slots, both door animations and root metadata retained. Lettering sits 1.8 mm from the sloping fixed rail, not on doors or glass. Generic lettering study, not manufacturer typography.
- Four Blender renders inspected: daytime/covered-platform lighting, doors closed/open. Name stayed readable, opening width and retimed leaf endpoints unchanged, name stayed fixed. Native Unreal shading, fit, collision-disabled lettering components and transport acceptance remain pending. No existing live game was modified.
