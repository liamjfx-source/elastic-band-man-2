# Combined showcase renderer

The normal Woodland gameplay and the separate rail preview must not inherit the rail-only SM5 graphics defaults. On Windows, use the existing main-world DX12/SM6 configuration with the showcase launch mode. Preserve the rail transfer game instance and the donor map; do not copy private config, credentials, saves, or binary assets.

For the opt-in combined showcase, copy only the working donor renderer and Windows target sections. Verified donor settings:

```ini
[/Script/Engine.RendererSettings]
r.Nanite.Foliage=1
r.MobileHDR=True
r.DefaultFeature.Bloom=True
r.DefaultFeature.MotionBlur=False
r.DynamicGlobalIlluminationMethod=0
r.ReflectionMethod=0

[/Script/WindowsTargetPlatform.WindowsTargetSettings]
DefaultGraphicsRHI=DefaultGraphicsRHI_DX12
+D3D12TargetedShaderFormats=PCD3D_SM6
```

Launch with `-d3d12 -sm6`. Do not overwrite the current rail-only trial configuration in other candidates. The merged showcase continues to require `-EBMRailShowcase`, `-EBMRailConnect`, `-EBMRailBench`, and the usual main-world options including `-EBMDevTravel`.

Native receipt, 2026-12-24: the SM5 combination gave an almost black world with visible HUD. Restoring these sections selected `PCD3D_SM6`; Woodland bound 12 interaction nodes and the ski-hire gate grounded. The in-game view showed the hero, ski racks, local ceiling lights, ground markings, map and J transfer prompt. The ski interior is still dim; local room lighting and the separately loaded rail region must be tested before any production promotion. The previous renderer settings are retained in the local backup. No permanent map, live save or production deployment changed.