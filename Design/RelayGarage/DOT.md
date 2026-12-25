# Relay Garage

The same two vehicles at Meridian now support paid work and personal ownership. Both remain free to borrow. The book shows the car's direction, vertical difference, round count, best time and purchase details. Open **Out and about / Relay Works / My cars** beside a real parked car. Confirm a one-time purchase in game pounds to get its key, Lagoon finish and a faster charge at existing charging stops. Switch back to the original or choose Lagoon, Orchid or Solstice for free. The smooth wave, connected stars or sunrise and one, two or three deck stripes distinguish the personal finishes by shape.

| Assigned model | Price | Payment per complete round | Transfers after Relay Works |
|---|---:|---:|---|
| Swift | £180 | £32 | Rain Market, Lumen Clinic, Pearl Exchange, Kite Harbour, Helios Observatory, Relay Works by road |
| Skylark | £325 | £54 | Land on the four clinic, exchange, harbour and observatory roofs, then land at Relay Works |

Prices and charging rates are provisional. Stops, names and ordered destinations come from the actual car. Stop in the marked bay and press the current Transfer button at dispatch, at each delivery and on return. No deadline or gold-medal requirement. Exiting cancels the job. Personal charge rises by 21 units per second in a valid bay against the ordinary 14, with the same capacity, flight and safety limits.

## Integration

**Keep the M02 geometry-only site and services held.** No admission, placement or approach code is supplied here. Use only the existing active city service on a separately approved standalone site.

1. Join the #145 named adventure and #155 Village book and the #141 Meridian reference. Keep the native controls and newer #153 and #166 guards. Copy Source/ElasticBandManV2/RelayGarage beside Meridian. Apply Tools/RelayGarage/shelf.patch to the two sites in VillageJoin/EBMShelves.cpp. Preserve other availability checks. No additional shelf, input or map actor.
2. Apply exactly one of the following source diffs. The #147 option refers to its optional city integration, not the presence of GoodTurn in Woodland. The #170 option includes the cabin join in SkyPilot/EBMSkyPilot.cpp. Install #170 first if wanted. The #150 bus does not change the car.

| Original reference | Existing SkyPilot patches | File in Tools/RelayGarage |
|---|---|---|
| #141 | No | after_141.patch |
| #141 plus #147 | No | after_147.patch |
| #141 | Yes | after_141_pilot.patch |
| #141 plus #147 | Yes | after_147_pilot.patch |

HOST.json contains the before and after reference hashes in UTF-8 LF. Keep later native work. Join receives only the two real SetFleet cars. Seat reads the current adventure before SkyPilot seats a visible driver. Restore discards any unfinished job. Sample reads the post-movement position once per driver frame. Transfer is called only after UpdateCourier has accepted a real Use at Goal, before changing Destination. It checks all five existing support probes and the roof tag where required. It cannot board, move, turn, skip, land, reroute or complete a job for the driver.

3. For the optional visible finishes keep #104 Tools/Meridian/forms.py and materials_editor.py and #170 Tools/SkyPilot/cockpit.py in sibling folders. Even without the #170 runtime the latter supplies the editable body geometry. In a fresh private editor candidate, play stopped, use Geometry Script and Python to execute Tools/RelayGarage/import_editor.py once. It writes 12 paired body meshes and one material into a new /Game/Generated/RelayGarage/R01. Include it in the cook. No need to generate the Pilot animation unless actually using #170. Without matching R01 geometry paid work still operates but the purchase row is unavailable. Asset loss cannot deduct another payment.
4. Add `-EBMRelayGarage` to the named adventure settings on the approved city. Use `-EBMSkyPilot` only with the full #170 import and combined diff. The garage has no dependency on enabling any taxi, bus, police, clock or flight-assist option. Roll back by omitting the new flag in the compatible copy or reopening the preserved build with its matching untouched save. Keep the validator compiled for any profile with a key.

## Evidence and limits

The temporary round follows the same locally controlled hidden pawn, car, released host, active session and sequential hub indices. A position discontinuity, wrong stop, unsupported transfer, loss of the driver or profile, or missing air travel makes the round practice only. Short flight segments require at least one fifth of the horizontal leg in the air, capped at 35 m of required measured air travel per leg. The original service can still finish a practice ride. Only the last valid return can stage pay, round count and best deciseconds through a single Journey change. No repeat payment on the next press. A failed wallet change cannot partially record a paid round. A key and the purchase price likewise commit together. No controls, payments, repairs or currency originate from the visual components.

Ownership applies to the one existing local fleet car of that model. It is an enduring key, appearance and quick-charge entitlement in the named save. It does not add a second car, save a vehicle position or battery, resume a half-finished job after reload, or create a shared online entitlement. A session change refreshes parked finishes and the next seat reads its own record.

Native acceptance stays with Dot. Check emitted sources, both models, all six stations, roof landings, obstructed support, stopped transfers, interrupted and complete rounds, double presses, controller and keyboard, no-charge loan, declined and confirmed purchase, receipt, battery rate, colour switch, actual parked and pilot finishes, profile separation and save/reload. No native import, tests, world edits, real purchase or user deployment on Astra.
