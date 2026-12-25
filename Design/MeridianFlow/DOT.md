# Meridian street traffic and flight lights · V2-024C

This is an optional local layer for the actual released city service. M02 currently remains a provisional geometry donor. No service authorization is implied. The current preview and its approach stay as they are.

## Add to an isolated candidate

1. Use the reviewed #104 five-ring geometry and all six original courts. Keep #108 building and lighting changes, #109 taxi, #125 Night Line, the current atlas and the existing donor controls. This component imports no models. It uses the host’s Swift, Rotor and Shuttle meshes and the engine cylinder. Keep those resources in the cook.
2. Reuse the N01 material from #125 at `/Game/Generated/MeridianNight/N01/M_NightGlass`. If the Night Line is absent, Dot can generate only that asset once in a duplicate with #125 Tools/MeridianNight/signal_material.py, then include N01 in its cook. The #125 quest and taxi are optional. The existing Environment/EBMDayNightCycle header is required. The single world clock is optional at runtime and defaults to daytime if unavailable.
3. Copy Source/ElasticBandManV2/MeridianFlow beside Meridian. With #109 installed use **Tools/MeridianFlow/after_taxi.patch**. For the original #104 city alone use **Tools/MeridianFlow/city.patch**. Apply exactly one. For a newer private host, include `../MeridianFlow/EBMMeridianFlow.h` and append `if(StreetNetwork) UEBMMeridianFlow::Open(*this,Traffic.Get(),Stops,*StreetNetwork);` to the successful end of AEBMMeridianCity::BeginPlay after the service is ticking. No controller, placement, input, map, light source, wallet or save edits.
4. Only on the cleared candidate enable `-EBMMeridianFlow`. The existing service release flag, active standalone host, meshes, traffic density, court coordinates and every centreline knot in the street graph are required. A missing gate withholds the additions. No bypass for an uncleared approach or a moved street. To revert remove the flag or omit the hook and module. Existing saves are unaffected.

## What the source does

The two lanes follow the left side of Orchard Circuit, West Quays, Exchange Ring, Pearl Ring and Far Harbour. Distances are measured on each offset curve. A fixed sequence determines spacing. Front wheels steer and all wheels turn by distance. Drivers slow at junctions and the four zebra crossings on the two rings with public courts. At shared junctions the occupied approach has priority. Vehicles follow the car ahead and probe for real floors, obstructions, vehicles and pawns near the view. No cars are sent onto the outer seam, crossing arms or the climbing road.

Front and tail strips, brakes, sill lights and aircraft port, starboard and duct lights use eight instanced layers including chassis and wheels. Air lighting reads the existing commuter transforms. It adds no second aircraft. Emission is stronger after dusk. No new sun, global exposure, flash or direct beams. Density uses the city’s existing setting at creation. Zero stops presentation. Ground drawing caps at 32 nearby cars or 10 on the reduced profile and mobile. The profile is selected on creation. The actual performance envelope awaits Dot.

The committed EBMFlowStreets.inl is original data from #104 Art/Meridian/Meridian.json. To regenerate to a fresh file use `python Tools/MeridianFlow/lanes.py PATH_TO_104 NEW.inl`. The source checks the original survey hash. Do not substitute coordinates from an unrelated level.

## Limits and native handover

Traffic is ambient and nonblocking. It cannot harm or collect the player. Its probe runs at bounded intervals and may hide a car if the player walks directly inside it. Vehicles are not additional driveable cars. They do not change lanes, generate fines or follow the player between districts. The city’s own Swift, Skylark and passenger service remain independent. Native gate, cook, wheel contact, swept clearance, close meetings, dusk brightness, streaming and frame budgets need Dot’s review before release. No Unreal, tests, compilation, captures or live changes by Astra.
