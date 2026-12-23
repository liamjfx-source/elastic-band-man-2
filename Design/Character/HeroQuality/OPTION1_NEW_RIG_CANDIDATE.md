# V2-010: Owner-approved option 1 rubber-band design — new candidate

23 December 2026. Owner withdrew approval of the earlier recolour and then chose the detailed rubber-band concept (option 1) out of four. Prior high-detail master and earlier rig are preserved. This is an independent candidate, not a shipped game update.

## Acquisition and QA

- Reference was cropped from the selected concept, without changing its shape. Meshy T2.5 smart topology, requested 30,000 triangles, T-pose, N1 texture.
- Actual imported triangle count 31,617; all vertices weighted; UE5 mannequin-named biped skeleton, 46 bones including finger bones. Walking and running animation FBXs imported in Blender at 30 fps; 1–32 and 1–20 frame ranges. The same mesh survives each import. Source-only verification, not native Unreal testing.
- Original texture is 2048x2048 base color. No separate physically based material maps supplied by this generation. The mesh is not yet scaled to existing gameplay: rest height measured 0.9165 m. Retain existing character capsule and compare reference skeleton rest transforms before retargeting. Do not substitute original master or overwrite the old rig.
- Compare close-up, third-person gameplay distance, foot contact, stretch/charge/release, roof grab, controller and mobile performance in isolated successor before promotion. Original master remains private. No binaries committed.

## Private asset manifest

```json
{
  "status": "independent candidate; not integrated in Unreal",
  "design": "Owner-selected option 1 detailed rubber bands",
  "triangle_count": 31617,
  "rig_bones": 46,
  "unweighted_vertices": 0,
  "rest_height_m": 0.9165038502469338,
  "texture": "2048x2048 base color, no PBR maps supplied",
  "animation_frames_at_30fps": {
    "walk": [
      1,
      32
    ],
    "run": [
      1,
      20
    ]
  },
  "files": [
    {
      "name": "EBM_Detailed_Prototype.glb",
      "bytes": 7322340,
      "sha256": "66af8a1525f15d9af5595045c4536b1fab83ddce2b18eb00f08305564efed1c8"
    },
    {
      "name": "EBM_Detailed_Rig.glb",
      "bytes": 7517548,
      "sha256": "cfa871f6bd080bc6247b74e59cab91852ff9c733d09f088914001e46423c36ae"
    },
    {
      "name": "EBM_Detailed_UE5_Rig.fbx",
      "bytes": 7731916,
      "sha256": "556e7a6944e8176251053b5045fee01990008640ccb522504a2708905b775b57"
    },
    {
      "name": "EBM_Detailed_Walk.zip",
      "bytes": 13657421,
      "sha256": "74b7996533920c0c96554c15b88252265385f099dadba2086253fe534332a9e7"
    },
    {
      "name": "EBM_Detailed_Run.zip",
      "bytes": 13650658,
      "sha256": "2d5102df900887c02efc5eae9cce2baa0a1e720d246e4e68b83c88d079bc5c5e"
    },
    {
      "name": "EBM_Detailed_BaseColor.png",
      "bytes": 6109255,
      "sha256": "17f625abf0c5189d41fd7b22179ab341be40ca34b82994e39e0bbd5b740684ad"
    }
  ],
  "native_unreal": "pending; verify import scale against original playable character, retarget, material, foot placement and powers; no overwrite"
}
```
