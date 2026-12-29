# Starling and the six shops · V2-025D

Kite Post gives six furnished street floors a purpose in a named adventure. Each branch trades one useful item at the same price as the Workshop, has its own hours and sends one parcel. The player can take any unposted job during opening hours. Delivery and free return use the desk slot at any hour. There is no required route, time limit or taxi fare. No store purchase is required.

## Connect on the private duplicate

- Start with #123 staged against the current game, including its named journeys, Workshop, Storybook and existing clock. Add the separate KitePost source directory beside Workshop. Use the two sites in Tools/KitePost/host.inl. Include the header once and call UEBMKitePost::Install after Super in the actual hero's BeginPlay. No input, combat or menu source replacements.
- Keep the #104 transform and tag on the released AEBMMeridianCity service. A provisional M02 map alone cannot admit these shops. The six open structures must already have been generated privately from #108. Preserve the service fence, the actual approach and the child atlas. #109, #125 and #137 are compatible and optional. No scene placement from a pencil map.
- Put the original #104 Tools/Meridian/forms.py and materials_editor.py under the shared Tools parent beside Tools/KitePost. On a clean duplicate with the Geometry Script, Python and editor scripting tools, execute Tools/KitePost/create_editor.py once. It checks both public helper blobs. It refuses an existing K01 directory. A failed partial import stays separate. Keep the six meshes and two vertex colour materials in `/Game/Generated/KitePost/K01` in the cook. This adds no level actors in the editor.
- In the separate candidate retain `-EBMStartMenu -EBMJourneys` and add `-EBMKitePost`. Use Adventure book → Meridian / Kite Post. Choose a branch. The page gives its name, station, address, hours and distance relative to the hero. At the counter, stand still on foot with an unobstructed view. The initial branch and destination are promoted in the list when relevant. Save with the normal menu.
- A delivery creates one stamp in the same guarded transaction as payment. The sixth stamp includes an extra £12. A free return clears the carried parcel with no credit. Each shop's reply remains readable. The saved page `kitepost` v1 holds only a six-bit stamp set and a single carried order. Orders are never saleable inventory. The delivery can be completed in another session. Shops take no payment before a confirmed purchase.
- The attendant is a small winged machine. It perches when closed. Starling appears above each desk after all six deliveries. A noncolliding satchel follows spine_02 on the original 47-bone body while walking. A carried or mounted ski kit, service, charge or missing presentation takes priority. The book retains ownership of the parcel while hidden.

## Street coordinates and hours

The room centre, yaw, width and depth come from #104 Art/Meridian/Meridian.json. Each plot uses variant zero modulo four. The desk in architecture.open_room sits at 0.215 depth and -0.18 width from the centre, with a marble top 108.55 cm above datum. #108 keeps that geometry. Require the registered static #108 cell, the open doorway and the walk-up floor on the same cell, plus actual desk access and an unobstructed handoff on use.

| Address | Near | Branch | Trading hours | To next branch |
| --- | --- | --- | --- | --- |
| M0053 | Relay Works | Spool Works | 06–20 | Brass bobbin £8 |
| M0628 | Rain Market | Fold and Fly | 08–21 | Paper wings £7 |
| M0446 | Lumen Clinic | Small Print | 18–07 | Name plate £11 |
| M0823 | Pearl Exchange | Second Hand | 10–22 | Copper bells £8 |
| M1011 | Kite Harbour | Sail Loft | 05–19 | Ribbon tail £10 |
| M1204 | Helios Observatory | Sky Glass | 17–08 | Sky bead £16 |

The sixth row delivers to the first. The hours and payouts are provisional. Site admission, all route access, artwork, satchel clearance, clock transitions, save round trips and performance await Dot. Astra performed no native work, tests, captures or live changes. To disable activity, omit the switch. Keep the schema and linked modules for profiles using these stamps. For complete rollback use the untouched previous duplicate with matching saves.
