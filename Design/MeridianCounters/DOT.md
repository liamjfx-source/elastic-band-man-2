# Meridian H01 | Six working counters

**READY FOR DOT INTEGRATION AND DEPLOYMENT** as source for a separate candidate. H01 only. No native acceptance or player-save migration is claimed.

## Short handover

Start with the actual #201 H01 donor using the current #145 Journey, Workshop, Storybook and #155 Village menu. The taxi and bus are optional. This source needs neither a released M02 city service nor a fare. Use the existing H01 map and its S1 artwork, P02 collision, E1 lighting, interiors and shared atlas. No map save or installer.

~~~powershell
$Counters = "$Here/Tools/MeridianCounters/prepare.py"
py -3.12 $Counters --repo "$Clone" --content "$Trial/Content" --out "$Fresh"
if ($LASTEXITCODE -ne 0) { throw 'No shop stage' }
~~~

- Use a fresh sibling outside the private project and clone. The stager uses only Git and Python 3.11+ and pins [#139](https://github.com/liamjfx-source/elastic-band-man-2/pull/139) at `fc395811196de3ba6670560fafe12ca4290962c6` and #104 helpers at `3843b8a736fe376f4d3a74446e413ceb8fd020ef`. It composes the H01 shop adaptation once. [STAGE.json](../../Tools/MeridianCounters/STAGE.json) records original and final UTF-8 LF hashes. Never overlay a second copy of KitePost.
- Copy the staged **Source/ElasticBandManV2/KitePost** directory as one unit into the isolated candidate. It includes the local H01Makers.inl and the direct menu method. [Menu.patch](../../Tools/MeridianCounters/Menu.patch) supplies three small changes to the existing Storybook header, EBMStartMenu.h and EBMStartMenuGuide.cpp. Insert the [Host.inc](../../Tools/MeridianCounters/Host.inc) sites once in the expanded EBMWorld.cpp. For a revised menu keep the original donor and transfer those sites. Keep the existing #155 Village availability check. Its default fifth shelf already admits the registered chapter. Build with UE 5.9 and UHT.
- In the isolated editor with Python, Geometry Script and Editor Scripting Utilities, stop PIE and execute the staged **Tools/KitePost/create_editor.py** once. Its two sibling #104 helpers are already staged. It creates only the original six K01 meshes (Bird, Left, Right, Box, Starling, Satchel) and two materials under /Game/Generated/KitePost/K01. Skip an already verified complete K01 import. Preserve the static shops, attendants' artwork, package roots, day/night actor and 47-bone hero.
- Immediately before a separate gameplay launch, verify the map again. Keep the current menu, Journey and dynamic day/night switches. Append only the resulting two switches to the isolated trial argument list. Do not combine with a road survey.

~~~powershell
$Ticket = py -3.12 $Counters --content "$Trial/Content" --shop-args
if ($LASTEXITCODE -ne 0 -or -not $Ticket) { throw 'No shop launch' }
$Extra = $Ticket.Trim().Split(' ')
~~~

The two additional switches are `-EBMKitePost -EBMH01Shops=8a0c892cd995538ff08535fb45c638d1a685e6e0b1aa1ee9ee47b4bafbf8aa50`. No service starts from either switch alone. The offline step checks the full map digest. Gameplay requires the exact package and file size, the surveyed lighting datum, the three H01 landmark identities, 23 E1 cells, 138 street groups, one furniture owner and six distinct S1 maker meshes with their original transforms. Each local desk also requires the real P02 marble surface, walk-up floor, open entrance, original structural cell, unobstructed sight line and a settled on-foot player. A changed or absent counter cannot trade.

## What the player gets

Stand in front of the winged attendant. Press **F** or **Y** to open that shop. The existing menu also works via **Adventure book → Out and about → Meridian / Kite Post**. It gives directions to the door or counter relative to the player, the nearest transport hub and opening hours. Pick any open order. No purchase, specific route, vehicle or timer is required. The desk slots receive a delivery or free return after hours. The next address is the next row, wrapping from Sky Glass to Spool Works.

| Address | Shop and neighbour | By | Trading hours | Workshop stock | Parcel and pay |
| --- | --- | --- | --- | --- | --- |
| M0053 | Spool Works · Dev | Relay Works | 06–20 | Metal £9 | Brass bobbin £8 |
| M0628 | Fold and Fly · Edie | Rain Market | 08–21 | Fabric £3 | Paper wings £7 |
| M0446 | Small Print · Jo | Lumen Clinic | 18–07 | Healing bundle £2 | Name plate £11 |
| M0823 | Second Hand · Wren | Pearl Exchange | 10–22 | Electronics £12 | Copper bells £8 |
| M1011 | Sail Loft · Els | Kite Harbour | 05–19 | Rubber £4 | Ribbon tail £10 |
| M1204 | Sky Glass · Nia | Helios Observatory | 17–08 | Glass £6 | Sky bead £16 |

Workshop product data remains authoritative. The six deliveries pay £60 plus a single £12 for finishing the set. The preview includes this bonus on whichever delivery is last. Each earned stamp unlocks a reply. All six reveal the finished Starling kite. The parcel is a saved job, never a saleable object. Its original satchel yields to the ski kit and alternate poses. The desk box moves to (−33, −9) cm relative to the marble centre, clear of the last S1 product at −56.2 cm and the POS panel on the other side. The dynamic status and button prompt sit over the counter, preserving E1's lit street name.

## Native release contract

- Use only a disposable named adventure. Log `H01 SHOPS bound six` and the six individual desk and callFoot locations on approach. Verify actual doorway and walk-up contacts at every address, visible bird and wings, the slot when closed and no second street sign. Verify mouse, keyboard and controller navigation and the normal pause/back path. The opening press cannot buy or collect anything.
- Verify after-hours acceptance, overnight opening hours, free return at the sending desk and one parcel at a time. Verify a cancelled purchase, insufficient funds, an accepted purchase, and one stamped payment after actual delivery. Check a carry, save and cold reload, the final £12 once, and duplicate prevention. Verify the same item, wallet and inventory through a trip when #203 or #204 is present. A captured passenger, ski mount or combat action cannot trade.
- Keep the original `kitepost` version-1 policy compiled for any candidate reading a profile with this page. It stores only the stamp mask and carried order. Existing profiles need no new page until an action succeeds. A prior build without this domain can reject a newer profile, so keep old saves and slots separate. No new save writer, settings change or second pause owner.
- Omit both switches to disable the counters while retaining the domain reader. For a full rollback return to the preserved build with its own prior profile. Keep generated headers, receipts, private libraries, game files and saves out of Git. Dot owns all native work and release decisions.

