# Meridian night visibility · V2-024O

**READY FOR DOT INTEGRATION AND DEPLOYMENT** after native review. Source only. Keep Liam’s running game open. This candidate needs a Windows build. It needs no editor bake, map save, import, new profile or migration.

## Fit on a separate copy

Use the H01 Developer Preview host with #199 E1 lighting, #201 Horizon, #203 Skylark, #204 Moonbus, #205 counters and #206 developer funding preserved. Public main at `730fdfb18af71fb9d8d47ab001521f7fbe91028a` is the source archive. Its standalone MeridianFuture cpp predates the native E1 and H01 edits. Apply the three-file delta to the current native candidate.

* The existing map is `/Game/Maps/WoodlandScenery/Utilities/Dressed/Hospital/EastReaches/InteractiveAmenities/SouthLink/Sports/RockWorks/ForecourtGrade/HostileReach/DT/AlpineSkiTradeRivercrestResortArcadeAllRidesAssetShowroomHostileCityFWaitingRoom_Meridian_EastReachesM02_P02_H01`.
* Keep its SHA-256 `8a0c892cd995538ff08535fb45c638d1a685e6e0b1aa1ee9ee47b4bafbf8aa50`. Existing service checks use this exact package. No changes to launch arguments for transport, shops, profiles, travel or developer funds.
* Source inputs are [the lighting kit](../../Tools/MeridianAfterglow/) and [the file hashes](MANIFEST.json). In PowerShell, set `$Archive` to the checked-out PR root and start at the separate native project root containing `Source`. The patch directory names are project-relative.

```powershell
$Kit = Join-Path $Archive 'Tools/MeridianAfterglow'
$HostDir = 'Source/ElasticBandManV2/MeridianFuture'
$Files = 'H01Camera.h','H01Night.h','H01Road.h','H01Spine.inl'
$Patch = Join-Path $Kit 'H01Native.patch'
foreach ($File in $Files) {
    if (Test-Path (Join-Path $HostDir $File)) { throw "Existing night kit file $File" }
    if (!(Test-Path (Join-Path $Kit $File))) { throw "Missing night kit file $File" }
}
git apply --check --ignore-space-change $Patch
if ($LASTEXITCODE) { throw 'Review H01 source drift before fitting' }
git apply --ignore-space-change $Patch
if ($LASTEXITCODE) { throw 'H01 patch failed' }
foreach ($File in $Files) {
    Copy-Item -LiteralPath (Join-Path $Kit $File) -Destination $HostDir -ErrorAction Stop
}
```

The delta extends `MeridianFuture/EBMMeridianLighting.{h,cpp}` and `EBMZermattExposure.cpp`. Preserve any newer native changes if context differs. There is no new reflected property, module, UObject class, light actor, extra tick, material, asset or global exposure volume. Retain the existing `-EBMZermattExposurePreview` camera gate and active native day/night cycle. Use the real H01 package in standalone Windows gameplay. PIE's renamed package and earlier previews stay unchanged.

## What changed

Arriving from the old world, the light manager could first look up the clock only within the last 60 m before the city. Its authored points belonged to the district. The outdoor exposure polygon also excluded most of the 483.83 m approach. A cold start at night could sample an already dim sun as the midday reference. These are source findings. The screenshot alone cannot establish the exact clock, camera mode or renderer settings.

The new light manager reads the same clock near the link. Its 8,082 surveyed rows and channels remain untouched. The 66 consecutive “Meridian approach” segments from [the native atlas](../../Tools/Meridian/Native/Atlas/EBMMeridianMapIndexOptimized.inl) supply XY only. The first broad warm pool reaches the existing turn. Cool pools with warm accents recur at 12 m intervals, alternating slightly over each lane. All 41 sites compete with city lighting for the existing 8–12 beams. At most three new road probes are made per existing selection pass. A site needs a real, upward-facing hit on the tagged M02 approach road mesh. A blocked or missing sample stays dark and retries after two seconds. No absolute Z is guessed. The lighting has no collision or interaction.

On H01, the street peak rises from 7,800 to 11,200 lm with a radius of 18.2 m. Room and shop lamp rules stay in place. The approach uses 16,800 lm pools and one wide 85,000 lm high light over the old junction. The falloff, distance budget and competition for beams reduce delivered light. Dot will measure the result in the native preview. The existing pool fades to black before reuse and restores its original inner cone on reassignment.

The exterior camera recovers shadow detail and enforces a night exposure floor of −3.55 EV on the approach and −4.95 EV among the brighter displays. It blends over the final 70 m. Camera influence reaches full strength within 29 m of the approach and fades to zero by 58 m. The blend uses the real cycle from 16:33 to 17:57 and reverses from 06:03 to 07:27. Shop ceilings tagged by P02 exclude the new grade. The taxi uses the city grade. The existing camera restore path and daylight settings remain in place. No sun, global sky, cycle speed, terrain, room schedule, map boundary, road, collision, Zermatt rail or service changes.

## Native handoff

Dot owns compilation, visuals and release. Prioritize the actual junction at approximately `(133343.614, 19623.739, 943.712)` facing the city. At a cold night start and again after sunset, inspect player silhouette, foot placement, road markings, horizon and the view into Meridian Way. Compare the brightest sign, an occupied shop, taxi view, noon, return to the old road and Zermatt. Watch for clipping and light jumps as the pool turns over. Existing exposure logs now report the actual applied bias, link weight and night factor on entry. A blocked survey, missing clock, disabled camera flag or renamed package can change the result. No hardware brightness, HDR, performance, native screenshot or field validation is claimed.

For a direct comparison, add `-EBMH01LegacyNight` to this isolated build at launch. It bypasses both new lighting paths. Keep the previous executable, shortcut and unchanged map available for full rollback. The known atlas rejection for direct city teleport is independent of visibility and is unchanged.
