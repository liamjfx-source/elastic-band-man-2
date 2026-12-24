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
or exact paint code is implied. The yellow exterior name marking is
still a separate decal fitting task; this is colour correction only.

Use the corrected model when staging Q; keep the original donor
and original metadata intact. Native station fit, clearance and
ride acceptance remain pending. Do not activate Q in the current
game solely because the correct colour is now prepared.
