# Dot native checkpoint, 24 December 2026

- Unreal 5.9 Windows native full 44-action build, then 8-action smoke-adapter build: succeeded.
- Import: 47-bone mesh, three LODs, six morph channels accepted by runtime driver, 15 same-skeleton animation sequences, six palette materials.
- First full-map D3D12 game smoke: EBM_COIL_SMOKE_PASS mesh=1 clips=1 palette=1 movement=1. The colour picker and smoke-only save/readback worked, and the character moved in-game.
- Actual screenshot showed dull/brown rubber despite the colour palette. Revised material graph with validated connections and a subtle proportional fill was saved for all six colours at 03:09 UTC; second visual smoke is pending. Do NOT claim final release or visual acceptance.
- native_import.py goes in the private CoilStage folder beside Final/ and runs in UnrealEditor-Cmd with rendering enabled. native_smoke_adapter.py takes the isolated project's Source/ElasticBandManV2 directory as argument and must run only once after Astra's integration. native_material_correction.py is editor-only, run with rendering enabled. Existing private FBXs, blend files, screenshots, native map, and licensed assets are intentionally not included.
- Animation-only FBX import reported invalid bind-pose fallback to time zero, so full visual action review remains necessary. Roof, stretch, seat, ski, and ride animation integration are NOT certified by the first walk test.
