# R48 | Passenger route map

## Using the chart

In a trial built with this change, press **M**, the gamepad’s left menu button or the **Map** button. The earlier [connected shortcut](PLAY.md) uses a different source revision.

The **right face button** (B on an Xbox-style pad) opens the map on the train or away from the Zermatt transfer gate. At the gate and with the map closed it transfers to High Ridge in a connected copy. With the map visible that button closes it and cannot transfer. M or the left menu button always has priority over a simultaneous transfer command. During an arrival the safe exit takes priority over opening the chart.

At a marked platform door, select an available station by clicking its symbol, label or list entry. Left and right also cycle the stops. The orange highlight is your destination. The list shows rail elevation and time from departure to opening at that stop. The status line shows the wait or remaining boarding time. A reserved last fare and a paid continuation have their own wording. Close the chart with M, the same controller button or **Close** before waiting or boarding.

Away from a boarding mark, a rose arrow shows your position and facing direction on foot. A matching stripe marks the nearest station by horizontal distance to the track stop. Use the distance for orientation only. It ignores slopes, barriers and rail crossings. At the station the guide switches to a nearby ramp, platform or door on the prepared approach. The on-foot map cannot sell a ticket or issue movement commands.

Near the border, a short line joins the arrow to the edge of the chart or to your actual position just inside it. When the legend says you are outside the map, the arrow points out towards you. Return to the map area to see your facing direction again.

The mint dot follows the running train. On board, the rows give remaining times at upcoming stops. The ticket cannot be changed during a ride. The map does not pause service. The normal panel returns for alighting and when the track safety system needs attention. The map consumes movement input in the standalone controller while it is visible. Buying, cancelling, transferring, skipping and recovering remain separate actions.

[Station preview](../../Art/Alpine/Preview/R48-Route-Station.png) · [Journey preview](../../Art/Alpine/Preview/R48-Route-Riding.png) · [Portrait preview](../../Art/Alpine/Preview/R48-Route-Portrait.png) · [On foot near Findelbach](../../Art/Alpine/Preview/R48-Route-Walk.png) · [Outside the chart](../../Art/Alpine/Preview/R48-Route-Edge.png)

## Construction

The chart crops a 5.5 km square from the verified operating surface. Positive X is east and positive Y is south. North is up. The upper-left corner is 1,860 m west and 3,020 m north of the local LV95 origin. The GPU receives a 1,024 by 1,024 sRGB transient texture, about 4 MiB before renderer overhead, once per trial load. Temporary samples and the shaded colour array go out of scope after construction. A failed texture allocation leaves the normal tickets available.

The CPU checks each triangle and interpolates its vertices at pixel centres. A symmetric filter softens only the display surface. Contours are 100 m apart with a stronger line every 500 m. The ink path uses the closest point on the exact service polyline and a dashed stroke through covered spans. Door timing, fares, selected stops, altitude and train position come from the existing service. No external tiles, network requests or new permanent assets are required at runtime.

The chart and list use a single coordinate transform for painting and hit testing. Changing between compact and wide windows reflows the panel. For the [offline previews](../../Art/Alpine/Preview/README.md), a portable SVG painter uses the same layout, live numerical service and labels with a different font renderer. They do not establish that Unreal rendered a texture, dispatched input or met a frame budget.

## Reproduce the portable checks

Use the generated Passenger surface from [the source trial](PASSENGER.md). Change the input path if needed. Only the optional raster previews require ImageMagick and Inkscape with DejaVu Sans. Supply a new output directory.

```sh
set -e
out=$(mktemp -d)
for name in chart route_ui
do
  g++ -O2 -std=c++17 -Wall -Wextra -Wpedantic -Wconversion -Wshadow -Werror -fno-rtti -fno-exceptions \
    -ISource/ElasticBandManV2/AlpineRail -ITools/Alpine/NativeTrial \
    "Tests/Alpine/test_rail_$name.cpp" -o "$out/$name"
done
"$out/chart" ../Passenger/R48Ground.r48 "$out/route.ppm"
"$out/route_ui" "$out"
convert "$out/route.ppm" "$out/R48.png"
for view in Station Riding Portrait Walk Edge
do
  width=1605
  if [ "$view" = Portrait ] || [ "$view" = Edge ]; then width=990; fi
  inkscape --export-type=png --export-filename="$out/R48-Route-$view.png" -w "$width" "$out/$view.svg"
done
```

The portable tests require every elevation pixel to be covered. They sample every 25 cm of the line and check the actual route colour, endpoints and tunnel treatment. The UI tests include 77 viewport sizes, 30 directed stop pairs, platform selection, on-board times, track warning, return credits and screen targets. The walking tests cover 23,103 player locations, station label clearance, edge behaviour and approaches to both doors of each station. The example near Findelbach uses the [hotel reference point](../../Art/Alpine/Preview/README.md#findelbach-and-southern-zermatt) as an input coordinate. The known uphill sample after 1,150 seconds from the initial dwell is 5.4 km from Zermatt. The termini show 1,605 m and 3,089 m in this operating model.

For Windows, first check the texture receipt `EBM_R48_RELIEF pixels=1024 metres=5500 stops=6`. Compare a plateau ride and the view at the initial platform, test marker and list picks with the mouse and verify the closing and boarding controls with M. Inspect a narrow window, recovery, open doors, a map on the approach to an automatic exit and a real controller. Compare game-thread timings before accepting overhead on target devices.

## Sources

Map line © OpenStreetMap contributors, ODbL 1.0. Terrain from the Federal Office of Topography swisstopo and Copernicus DEM. Keep [the complete data and licence notices](SOURCES.md) with all generated files and derivatives.

## Scripted Win64 trip

Use `.\Run-R48.ps1 -Mode RouteMap` in a fresh standalone build. Use `-Pose Train -Finish Snow` for the fitted scenic copy. The route check works without Signals. It uses two M presses, one left gamepad menu press, one right face button press and nine pairs of HUD press/release coordinates in the actual game. It checks a pin, a label, a list entry, a cancelled drag and hidden purchase and skip commands. Both rides use the real boarding and exit code and a temporary £12 purse. The controller returns to Zermatt with £8. Inspect four game viewport files at the terminus, 5,389.43 m into the climb, the summit and 3,903.00 m from Zermatt on descent.

The service clock advances explicitly between pictures. The last approach leaves the map up until the ordinary arrival handler clears it. The launcher requires a valid relief receipt, both confirmed tickets, all four image records with the expected position, the return to walking and four different valid PNG files. A normal player must still check physical controls. For the synthetic parser test use `python3 Tests/Alpine/test_rail_route_log.py --pwsh pwsh` with Pillow.

For the on-foot comparison use `.\Run-R48.ps1 -Mode Ramps -WalkMap`. The six additional charts appear after each landing picture and before the walk back. The trial inverts the position drawn by the HUD and checks the actor’s XY coordinates within 2 cm before rasterisation. It checks the facing direction within half a degree of the approach, nearest stop, guide, cash and available controls. Compare these pairs visually, especially the pink arrow and mint ring where the train is close. A valid PNG container cannot establish readability. The default Ramps trial keeps its original 18 captures. The log rejection tests run with `python3 Tests/Alpine/test_rail_deck_log.py --pwsh pwsh`.
