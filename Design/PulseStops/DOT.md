# Pulse Stops

The star-chart columns on Meridian pavements now have luminous linked loops, a dark recessed panel, a miniature three-orbit display and a dispenser. The ward supplies the accent pair. The cabinet keeps the same 70 cm titanium body and porcelain cap. Light comes from the existing day/night material. There are no extra spotlights, bloom overrides, fonts or downloaded models.

The geometry is useful on its own. **The current provisional M02 site stays closed.** The compass and vending features need a separately cleared city. Nothing here approves an approach, changes an atlas, fits a road or sets the release flag.

## Make one geometry variant in a new working copy

Use #104 as the immutable upstream, and the separate #108 MeridianFuture source as the working tree. Add the chosen earlier layers in the stated order. Use **one** matching file below. Their reference SHA-256 values in HOOKS.json refer to UTF-8 LF text.

| Existing authoring tree | Pulse Stops patch |
| --- | --- |
| #108 only | after_108.patch |
| #108 followed by #160 Cloud Walk | after_160.patch |
| #108 followed by #163 Night Glass | after_108_163.patch |
| #108 followed by #160 then #163 | after_160_163.patch |

1. Apply the chosen patch in the duplicated authoring tree and place pulse_columns.py in **Tools/MeridianFuture** beside avenues.py, bake.py and install_editor.py. Keep the earlier chosen files there too. Use the Python, Shapely, survey and output rules in #108. Example for all three layers follows.

~~~text
py -3.12 Tools/MeridianFuture/bake.py READ_ONLY_M02_SOURCE ORIGINAL_PACK/manifest.json NEW_PACK PS01 --cloud-walk --night-glass glide --pulse-stops
~~~

2. Use new output and revision names for each variant. Omit flags for absent layers. Reduced keeps the loops and orbits while trimming the back plate. The existing aperture, civil mesh and no-build checks remain. The manifest records pulse_count and the generated private pack retains guide.json with its pulse list. Its rows come from accepted style-5 placements at paving height. There is no fixed count or hand-entered street grid.
3. Add the three files under Source/ElasticBandManV2/PulseStops at the same relative paths in the isolated candidate. This targets the actual #141 city, #139 Kite Post, #145 Adventure and #155 shelves. Apply shelf.patch once to the active VillageJoin/EBMShelves.cpp. Keep other feature entries. No public snapshot of the host, new input or menu owner.
4. Use the existing #108 procedure with the reviewed donor identity, distinct child and clean editor after compiling. The installer records the original transforms and cell mesh name on one directory actor. It gives this actor two noncolliding Detail prototypes. Neither prototype is placed at the world origin. Existing lamp, grid and map checks still apply. Omitting --pulse-stops omits that directory and the entire geometry change.

## Player use after service acceptance only

In a separate named adventure with the accepted city host, use `-EBMStartMenu -EBMJourneys -EBMKitePost -EBMPulseStops`. Look for the twin loops. **Out and about → Street supplies** appears near a loaded machine. The bearing is relative to the character. Use the pavement on the front side within two metres, stop moving and open the chapter again. The overhead arrow points at the current Kite Post delivery or nearest mapped shop door, independent of opening hours. It is a compass, with no claim that a straight walk through buildings is possible. When the Kite Post address service is absent, no shop pointer appears.

The book asks for confirmation before buying one healing bundle at the live #145 aid buy price, currently £2. The unattended unit works around the clock. It does not sell the general shop catalogue or unlock a shop. The choice contains the cabinet and price. The same active named profile, writable ticket, built cabinet, clear line, front-side feet and stable quote are required at commit. The payment, ordinary backpack item and Buy event commit together. The pod slides out only as feedback after that point. It cannot pay out a second item. There is no new save page or cooldown persisted. The existing backpack action uses the bundle.

## Gates and native work

* Without the approved unique #104 city in the same transform, successful service start, standalone world, original Structure mesh, measured 99.2 cm top, front face and pavement, purchases are unavailable. The decorative upper cap is outside collision. A missing nearest cell suppresses that chapter until loaded.
* Dot should inspect the source variant, real bake count and mesh hashes, cooking, side of the pavement, colour at noon and night, pointer versus the actual doors and parcel, two consecutive purchases, cancellation, insufficient balance, attack exclusion, closed site, changing profiles, A/B save and reload. Reconfirm city, taxi, pedestrian and atlas gates. No build, import, execution, tests or shots by Astra.
* To turn off vending omit the game switch. To revert fully reopen the prior isolated level, remove the shelf hunk and directory class together and keep its older source and pack. No parent map, private release, old profile or service setting is changed.
