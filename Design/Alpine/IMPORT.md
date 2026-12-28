# Zermatt survey 01 | Dot's UE 5.9 import card

**Review in a separate World Partition test level.** Preserve the current candidate, its High Ridge gameplay and all route receipts. This handoff covers a 20.16 × 20.16 km alpine Landscape and route guides. The terrain cannot be pasted at the origin of the existing game. A transfer station or a surveyed boundary connection will need a separate placement decision after scale and traversal tests.

## 1. Start from the package

Extract the complete ZIP to a short local path. Check the PNG against SHA256SUMS.txt with `Get-FileHash .\Zermatt_4033.png -Algorithm SHA256`. Keep the original, the receipt and the attribution file. For the combined release PNG the SHA-256 is `a4e3d90e51cd88f39d5a95cf6f79062c5ace18b8276af8e08a0a80565d14d45d`. Rebuilding with another PNG compressor can change the file hash. The invariant raw unsigned little-endian height digest is `2fd74f13df1195cc8cb5f7f280e77c3f12b8199439a3e9c5c017fc1b26ca5d79`.

In an isolated copy of the latest project, create an empty open world named `/Game/Alpine/Survey/L_Zermatt_Survey_01`. Verify no landscape, modified production packages or running PIE session are present. Leave startup and default gameplay maps unchanged. Do not reuse an occupied package name.

## 2. Import the surface

In Landscape Mode select Import from File and load **Zermatt_4033.png**. It is a 16-bit single-channel numerical height field. Keep source values, orientation and size. Apply no normalisation, resampling or vertical flip.

| Control | Value |
| --- | --- |
| Overall resolution | 4033 × 4033 vertices |
| Sections | 63 × 63 quads, 2 × 2 sections per component |
| Components | 32 × 32 = 1,024 |
| Scale XYZ | 500, 500, 920 cm |
| Rotation | 0, 0, 0 |
| Geometric centre XY and reference Z | 0, 0, 0 cm at 2,800 m elevation |
| First sample, NW | X −1,008,000 cm, Y −1,008,000 cm |
| Last sample, SE | X +1,008,000 cm, Y +1,008,000 cm |
| First check | Collision mip level 0, default Landscape collision blocking Pawn |

The transform displayed for an imported Landscape can be its corner. Check the **actual bounding footprint** against those two corners. Do not apply a second half-width offset. For a different staging centre edit only CENTRE in an extracted local preview copy and record it. Use a simple neutral material for inspection. Stream cells by region on constrained hardware. No new permanent geometry, deformation passes, navigation or gameplay edits until this check passes.

## 3. Prove orientation and import

The LV95 / EPSG:2056 horizontal centre is E 2,624,080 m and N 1,094,420 m. Unreal +X is east and +Y is south. Multiply east offset by 100 and negate north offset × 100. Height in cm is (sample − 32768) × 920 / 128. Absolute elevation in metres is local Z / 100 + 2800. The well-known summit is labelled 4,478 m. The 5 m grid samples its crest at 4,477.06 m.

| Collision probe | X cm | Y cm | Expected Z cm |
| --- | ---: | ---: | ---: |
| Matterhorn | −703000 | 274500 | 167706 |
| Zermatt | −3000 | −254000 | −119528 |
| Centre | 0 | 0 | −59354 |
| Riffelberg | 44500 | 89000 | −21771 |
| Gornergrat | 254500 | 194000 | 28901 |

Load the cells covering the five probes. In a clean editor session with the Python Editor Script Plugin enabled, execute the extracted `preview_ue.py` with File → Execute Python Script. It checks the level name, blocks in PIE, tests five floor hits within 20 cm, and draws temporary route lines for three minutes. It does not spawn actors or save the level. Use the viewport's game view and realtime display as needed. An error is a failed preview. Record the exact message and confirm collision, scale, origin and Y direction before any adjustments. Do not bypass a guard to get a pass.

Gold marks R48 to Gornergrat. Turquoise marks the local Glacier Express approach. Purple marks lifts. Blue, red, black and orange correspond to easy, intermediate, advanced and freeride. Six gold markers are projections of station references. The survey overlays are projected onto the ground with a visibility offset. **Never fit operating rails, wires, supports, tunnels, bridges or passenger spawns to the overlay Z values.** Use route_guides.json for horizontal control and obtain longitudinal profiles and clearances separately. Exclude closed facilities and verify operating status. The funicular includes a tunnel. Cross-border coverage is partial.

## 4. Return evidence before promotion

1. Save only the isolated survey. Record UE build, project revision, package hash, component count, scale, bounds and the five trace deltas. Capture an overhead view and player-height views at Zermatt, Riffelberg and the summit approach.
2. Test collision, steep edges, streaming boundaries, memory and frame time in a standalone desktop run. Compare with the unchanged prior build. Measure mobile separately before promising mobile performance.
3. For the first ride trial use Zermatt GGB → Findelbach → Riffelalp → Riffelberg → Rotenboden → Gornergrat. Survey each station floor, rack pitch, grade, turn radius, bridges and tunnels first. Test a lift, an accessible descent and a return journey separately. No ride or skiing is accepted from a line on the map.
4. Record the private dependency manifest and share the scoped branch, receipt, limitations and rollback with the team. A failed survey leaves the normal map and launcher untouched. Reopen the previously verified project to roll back. Keep the survey files out of the production map pending review.

This package was verified numerically and visualised in Blender. The editor script and imported surface still require live Windows UE 5.9 verification. Keep SOURCES.md with every copy.
