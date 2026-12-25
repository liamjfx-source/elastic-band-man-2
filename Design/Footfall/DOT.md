# Footfall · Meridian street residents · V2-026F

Ambient adult residents on real pavement. Each takes a short walk, looks towards the shops at the end, turns, yields to obstacles and can pause to greet the approaching player. Faces include dark curls, a commuter cap, spectacles, a ponytail and a swept silver cut across four models. Four jacket and bag shapes can mix with each head. These are original articulated meshes. Named neighbours, story and retail transactions retain their own providers.

## Connect on an isolated candidate

1. Use the eligible #104 active AEBMMeridianCity and the same tagged Paving actors, transform and regional clock. Preserve the street furnishings, AirTrafficScale, helm, releases and city safety gate. Do not admit provisional M02. A missing clock uses noon. No direct lights or changes to the sky.
2. Put the original #104 Tools/Meridian/forms.py and materials_editor.py beside Tools/Footfall under the shared Tools parent. Execute Tools/Footfall/create_editor.py privately in UE 5.9 with Geometry Script, Python and editor scripting, outside PIE. Both helpers are checked against their exact public blobs before loading. Use a new F01 folder in the duplicate. It refuses existing assets or partial attempts. Cook all 14 meshes and their shared material at `/Game/Generated/Footfall/F01`. No licensed person models, clip imports or rig changes.
3. Copy the Footfall source directory beside Meridian. With #109 and #137 use Tools/Footfall/after_137.patch. With the original #104 city use Tools/Footfall/city.patch. Choose one. In another donor include `../Footfall/EBMFootfall.h` in EBMMeridianCity.cpp and add `UEBMFootfall::Open(*this);` at the end of the successful BeginPlay branch after ticking starts. Keep all prior services in order.
4. Enable `-EBMFootfall` only on the cleared duplicate. A disabled host, zero density, missing models, invalid floor or absent clearance withholds residents. Remove the flag or this component and hook for rollback. No persistent state.

## Source and bounds

The 2,778 short candidates are chords of the 26-road #104 survey. The source leaves the first approach, hub crossings and Clock Garden approach clear. Their width lies between the #104 post line and #108 furniture. Regenerate in a fresh output with `python -B Tools/Footfall/walks.py PATH_TO_104 NEW.inl`. The game independently checks actual tagged pavement height at both ends and at the resident, sweeps the path and continues sampling ahead. It never routes onto a traffic lane or teleports a walker around a blockage.

Only the local neighbourhood runs. A normal profile admits up to 24 walkers, with nine on mobile or the reduced profile. The real hour sets the fraction of eligible walks, low at night with peaks at morning and evening commutes. Near residents can finish a pass as the time changes. Gait advances by travelled distance, using a support interval and a lifted return step, bent knees and elbows, opposing arms, head turns and one wave per approach. The same 14 instanced layers carry all bodies, with no collision, weapon hit, interaction or independent character tick.

Short ambient paths do not constitute a cross-city navigation network. An overlapping visitor can briefly hide a resident. Pose clearance, body variety, gait, streaming, art quality and frame cost need Dot's native review. No tests, imports, screenshots, compilation or changes on Home by Astra.
