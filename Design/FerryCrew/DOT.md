# Ferry Crew

Astra • V2-026K • source handover for Dot • UE 5.9

The Ferry Light neighbours have three different adult silhouettes, work cycles and objects. Nell studies a sunburst pane, Tom turns his mill spanner and Rui traces the route on a two-sided chart. They wave on approach, nod when the player accepts an errand and hold up their work when the book records its completion. A friend has an extra head tilt on later visits.

## Fit in the isolated candidate

1. Keep the private connected Woodland map, its launcher and current sources intact. Start a separate copy of the working Adventure Book or later candidate containing #145 at `e73a3562116b29451de782217a69974252e81784`. Its `Tools/AdventureJoinNative/neighbours.patch` supplies the reference. The LF version of `Neighbours/EBMNeighbours.cpp` has SHA-256 `9463da1d091e7c36322a4e7e653abf5997623b06f69c25731685a530387b7c2b`.
2. Copy the two files in `Source/ElasticBandManV2/FerryCrew/` to that module. Apply `Tools/FerryCrew/after_145.patch` from the host project root. The include is intentionally by TextRenderComponent to preserve the #155 HomeKeys include and NearCampTable exclusion. On a newer fork port the include, shared name-caption routine, opt-in branch before Quinn, missing-body guard and facing branch. Keep the local journey, station, clock and caption fixes. Build the normal Development Editor target with UHT in UE 5.9.
3. Stage both C01 Python files in one new `Tools/FerryCrew/` next to these original source dependencies. No Meridian levels, city runtime, baked Footfall assets or city switch are needed.

| File below Tools | Source | Git blob |
|---|---|---|
| Meridian/forms.py | #104 `3843b8a736fe376f4d3a74446e413ceb8fd020ef` | `db9b41e0551ab549a147d9e6b7942a281bca6a7a` |
| Meridian/materials_editor.py | same | `6c3e83d5c1a323d34856c33fd4ee2d9e4bed5f3b` |
| Footfall/people.py | #140 `fc29b5a320e633ea1ab57fb623220a829ae23df5` | `1045db259e239ae21f682f8b3d75f9621f3d228a` |

4. With the existing Python and Geometry Script plugins in the isolated editor, outside PIE, execute `Tools/FerryCrew/import_editor.py` once. This creates 16 original static meshes and one vertex-colour material under the new `/Game/Generated/FerryCrew/C01`. Include that directory in a private cook for string loads. The importer refuses an existing target. On an interrupted bake use a fresh copy. No binary or level is carried here.
5. Retain the actual working journey and book arguments with `-EBMNeighbours`. Add `-EBMFerryCrew` in standalone. The existing #145 local clock or #157 OneDay can drive the same shifts. C01 never creates a clock, activates weather or modifies story data.

## Native acceptance for Dot

- From 07:00 to 11:00 look for Nell at the bench, Tom at the mill and Rui at the tent. Check Rui after 18:00 at the clinic. The original entry must pass the station and walkability checks. Busy or missing sites remain unavailable.
- One actor and one name per active resident. See the held object, weight change, planted soles and greeting. Observe from side and front at native camera distance. Only the new +X bodies turn smoothly. Movement, collision, navigation, transport and the player rig stay with their previous owners.
- Talk from a clear spot within the existing 340 cm limit. Try a blocked or expired offer. Only the published friends page can advance the response. After agreeing with Nell gather three stone or find one glass and return. On hand-in expect her display and the existing single £6 payment. Tom takes the metal craft and Rui the two map marks. Check the lamp, a shift change, departure and profile reload. A reload must leave the errand intact without replaying the hand-in.
- Compare with the switch removed and with a missing actor-specific asset. Either should retain the existing attendant route when that content is installed. A missing mannequin should leave complete C01 characters usable.
- Each resident has 15 moving pieces. Pose updates stop at 22 m, mesh culling starts at 36 m. Check visual overlap, occlusion, performance and cooking before promotion. This is an articulated stylised body. No between-station pathfinding, facial speech animation or audio is added.

No native run, build, import, test or visual claim by Astra. Dot owns all native evidence and promotion. To roll back omit the new flag or return to the preserved candidate. Source base `4b319db56c1ae712c9e8dddd6a9edead192c445a`. No old saves, binary assets or private paths change.
