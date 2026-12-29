# Meridian in the named adventure

V2-024D is a source-only join. The child city keeps the existing #104 map, service plan, release flag and world owner. **Leave the provisional M02 services off.** An isolated geometry copy can receive the #108 visual work independently. City service use requires Dot's separate clearance of the site and approach, maps and collision. There is no code here that grants it.

## Stage on a separate machine or work folder

Start with the expanded #135 private donor and #123 adventure integration, including its menu and world edits. Preserve the current native work, rollback build, paired profile copies, saves and shortcut. The pins for the upstream text and the expected SHA-256 for each source are in Tools/MeridianJoin/STAGE.json. UTF-8, LF. This join can be assembled without the private assets, the game, Unreal or an authenticated remote.

~~~powershell
py -3.12 Tools/MeridianJoin/prepare.py C:\EB2Stage\City01 --repo C:\Source\EB2
~~~

The parent folder must already exist. Use a fresh output. If the exact revisions are absent replace the repo option with `--public` for the pinned public GitHub text or `--tree PATH` for the upstream source files at their original paths. Add `--parts modules reference` to omit art. Git is needed to combine the text. The tool stops on a different input or output and never calls an editor or runs staged code.

| Folder | Contents | Use |
|---|---|---|
| Modules | 22 public module files plus the three MeridianJoin helpers | Add these original sources beside the corresponding adventure, Environment and native Meridian directories. |
| ReferenceCityOnly | Four public #104 city and car files with the combined edits | Compare by function. Keep any newer native edits. The car comes from Tools/Meridian/Native as in #104. |
| ArtSource | 36 original text files including the source recipes and six feature handovers | For the private art and asset passes only. Use this directory as the pinned #104 upstream for the #108 bake, with the original private pack outside it. Keep the #104 atlas tooling separately. |

The reference incorporates #114's actual steering, exit and prompt hunks and #135's existing boarding cancellation. Its other changes are a released host check, a brief same-press reboarding guard, clearing shot presentation, a single input-free proximity query and the shared taxi, flow and walker startup. Compare the city and car **headers as well as both cpp files**. The reference is a combined result against #104. Do not reapply the older individual city, cab stand or car patches over it.

## Keep one input and service owner

Use the seven marked sites in Tools/MeridianJoin/native.inc on the expanded donor. The fragments are insertion points in different functions. Keep the current controller methods, movement component, menu, focus, possession, hit tests, HUD and rail priority. Add the header at file scope, never inside a function. The character's BeginPlay line adds the #125 and #139 hooks beside #123. Preserve all higher priority modal, building, vehicle and forced interaction checks. When a binding outside PlayerTick handles a shortcut, give the active city trip the same veto before that binding starts a different action.

- On foot, the controller owns F and the existing #114 Use press. Keep the aimed car branch. Offer the unhandled press to the nearest eligible car or lift and finally the taxi. Retain LT plus Y for skis. The city actor tick only offers hints. B can no longer board a car during a cancel, and the taxi never takes T or D-pad Up.
- In the cab choose with left and right, fly with Enter or A, skip with Space or X and go back with Escape, Backspace or B. The original pointer targets remain. A clear exit is still mandatory. The HUD renders once and consumes the world layer only while the picker or passenger owns it. Never run the old #109 or #125 input snippet alongside these fragments.
- Both menu callbacks must reject the occupied service. Preserve the existing save, reload, map, settings, activity and travel guards. A closure before boarding costs nothing. A return can wait for a safe route. The rider stays the same pawn. No authority to save an aerial position.
- For named adventures the £2 quote captures the current rider, cash, session and revision at boarding. Any change before arrival requests a free return. An actual checked dismount must restore the controller, visibility, actor tick and collision, and still be beside the destination. Only then does a fresh Journey change spend the quoted fare. A failed commit leaves the player uncharged. The original #125 optional stamp listens after payment and is its own conditional award. The original standalone wallet path remains available without named adventures. A stale, read-only or unavailable Journey has no fallback to direct debit.

## Private content order

1. Retain the approved 47-bone Classic Coil mesh and #115 CabinBoard, CabinRide and CabinExit. Follow ArtSource/Design/MeridianFuture/DOT.md for the duplicate and original manifest. Preserve all actual approach, atlas, routing and survey receipts and the single day/night clock. The spiral and private light placement are independent of permission to open transport.
2. On fresh isolated content paths use MeridianTaxi/import_editor.py, MeridianNight/signal_material.py, KitePost/create_editor.py and Footfall/create_editor.py in the staged Tools directory. Follow their handovers for asset names and private cooking. N01 glass is used by the road and air lights too. The staging command does none of this.
3. Only on an independently released site, add `-EBMMeridianTaxis -EBMNightRoute -EBMMeridianFlow -EBMKitePost -EBMFootfall` to the already approved named-game options including `-EBMStartMenu -EBMJourneys`. Retain the native controller profile. No free swing dependency or change to its held switch. Missing meshes, unapproved hosts, blocked lanes or absent floors can suppress features. Passing cars and walkers are ambient. The Swift and Skylark retain their native driving owner.

Dot owns the native compile, donor reconciliation, mixed-profile and fare acceptance, trip interruption, private art, camera and seating fit, legal landing and collision, performance, screenshots and deployment. Astra did no tests, builds, imports or editor work. To roll back discard only the staged candidate and reopen the preserved build with its paired profiles. Do not downgrade an adventure containing newer domains.
