# Unified map (source-only until native compile and tests)
- No user-facing Regions/Town/Alpine/Dev tabs. One north-up atlas, starts near player, plus/minus zoom, ALL and ME, drag/touch pan, mouse wheel anchored zoom, controller right stick and D-pad, M/B and close.
- Real actor cartography inventory used in both small and full map; map pin stays visual only with no click-to-walk route. Developer teleport is integrated and still requires the existing explicit button and collision checks.
- Full-map terrain height grids coloured and shaded; adaptive raster, clipped map geometry, color key, high-contrast You arrow and landmark label. Small circular elastic trim retained, increased size, player highlighted and near-landmark caption. Native smoke checks actual click, pan, zoom, projection inverse, pin not moving, world/return, close and screenshots.
- Legacy QA flags keep old tabs only for historical regression tests; not accessible in ordinary play.
