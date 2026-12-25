# Meadow Golf • private course handoff

**Three short par threes on the actual South Link course.** Walk up to one of the tees. Stand a step alongside the ball and use the ordinary Swing prompt, tap the ball or use the existing building interaction. The default is one tap with automatic line and club. Walk to where it settles. Try a shorter pitch, sand recovery or putt from that spot. No fixed order, cost, countdown or minimum level.

In **Out and about → Meadow Golf**, see personal bests, switch to the two-tap power meter, adjust aim in five-degree steps up to 15 degrees each way or return to a tee. Tap again near the green middle of the meter for a normal shot. Softer shots land shorter. The aim trim resets at contact. Keep still until the club connects. Moving during the swing cancels it. The ball trail and distance sign use the normal view. This activity leaves the existing camera, collision and possession alone.

## Join the existing game

1. Use a new private UE 5.9 copy with #145, #155 and #176 Field Flight, Classic Coil, the unified stretch and the ordinary building interaction owner. The live source must already be materialised. The public repository stores several of these as patches. Copy Source/ElasticBandManV2/MeadowGolf next to VillageJoin.
2. In that separate workspace generate a local-only host diff with `python Tools/MeadowGolf/host.py <project-copy> <new-private-diff.patch>` outside the project. The script reads three native sources and writes only the proposed patch. Keep that diff private. Apply it after any #165/#182/#184 rig options, as well as the optional #183 station if installed. Keep the current guards. If a donor changed, carry over the narrow edits in host.py. Prompt, verb and click hooks use the existing Rivercrest and ski-counter anchors from #114. Fire Practice and arcade retain priority. The proxy borrows an unused #156 Working frame after stretch, firing and tool selection. The chapter requires a bound actor and a live named session.
3. Use the native editor build. Place Tools/MeadowGolf next to #104's original Tools/Meridian/forms.py and materials_editor.py from `3843b8a736fe376f4d3a74446e413ceb8fd020ef`. Execute import_editor.py once in the disposable editor with Python, Geometry Script and no PIE. Cook `/Game/Generated/MeadowGolf/G01` containing Pearl, Collar, Wedge, Bead and one shared material. The import creates no world, rig or mesh replacement. Do not enable Meridian services.
4. In a **private successor only**, add one EBMMeadowGolf actor near the clubhouse and keep it and all marker references loaded while playing. Populate its three Holes rows in actual course order. The sports receipt describes two 79.5 m holes and one 75.2 m hole. No public export establishes current coordinates or private actor IDs.

| Instance field | Binding |
|---|---|
| Tee | A distinct nonblocking target point above the start of that fairway, within 2.2 m vertically of the ground |
| Cup | A distinct nonblocking target point immediately above the real flag base. Use the actual ground beneath the pin |
| Pin | The individual narrow decorative flag actor only, if it blocks the ball. Its origin must be within 70 cm of Cup. Leave blank for nonblocking flags |
| Sand | Each actual tight bunker actor or dedicated small nonblocking volume with matching bounds. Each world bounds box is expanded 42 cm vertically. Split irregular or combined meshes into smaller marker volumes where needed |

A single mistaken combined terrain actor must never be the ignored flag. Place all six marker origins correctly and keep them static. The binder checks unique markers, small static slopes at the tees and cups, separated lanes, sane dimensions and actual pawn-channel support. The capsule, original fairways and artwork stay unchanged. These checks do not guarantee walkability of the whole course. Withhold the switch if the course cannot be reached or the actors stream separately.

5. Add `-EBMMeadowGolf` to the existing standalone named-adventure setup with its normal #114 interaction and HUD configuration. No new input layout. No initialisation on a disabled, networked or incomplete setup. Do not use an unbound copy to assess the golf activity.

## Shot and score contract

The active stroke requires stationary feet on static ground, clear reach, the same profile, and distance of 51–239 cm. Both final evaluated palm centres must align to their grips. The club is 78 cm from grip centre to head. Only actual head contact at the impact window can launch a stroke. A lost shot pose or blocked pre-contact swing does not add a shot. The meter times out after ten seconds.

The local simulation uses 1/120 s steps, world gravity, ball-radius sweeps and actual ground queries. Loft and carry vary with distance and sand. On each bounce energy is lost. Sand also slows rolling. Inside 12 m off sand the player putts. Rolling follows the slope and checks the swept distance to the 31 cm practice cup. A fast pass above 3.1 m/s does not sink. The ball cannot damage actors or grant combat XP. The layout is intended for the three open Meadow fairways, within a 23 m lateral recovery margin. A blocked strike after contact, out-of-bounds ball or major simulation gap returns to the last lie with the stroke counted. After twelve unsuccessful strokes the hole can restart for free.

Only a sunk hole records a personal best in the existing transaction. Pay £3 on first completion, £2 once for par or better and £5 once for completing all three. A single umbrella scorecard shows the sum of best individual holes. A declined transaction offers a manual retry before leaving. In-progress strokes and preference are session-local. A lost session, recovery, boarding or leaving the course can discard an unfinished hole.

## Native gate and rollback

Dot owns local binding, integration, physical shots and controller checks, bunker fit, surface continuity and the fresh/cold profile receipt. Source authoring ran no importer, tests or engine. Keep the existing preview safe. To disable, omit the switch but retain the score domain for those profiles. To withdraw fully, use the preserved project and its matching save root. No private placement data, current level, compiled packages or purchased content belong in this PR.
