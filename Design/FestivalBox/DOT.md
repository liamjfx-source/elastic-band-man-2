# The festival box

Optional source for a separate copy of the #145 Adventure Book host, e73a3562116b29451de782217a69974252e81784. Dot owns the editor, native build, play acceptance and deployment. No editor or tests were run on the author side.

## Fitting

1. Start with Dot's joined source. Keep the qualified Journey calls and successful gather path. Do not add a second #111, #116 or #123. Copy the four files under Source/ElasticBandManV2/FestivalBox. Tools/FestivalBox/after_145.patch shows the two EBMWorld.cpp insertions. Preserve sibling includes and initialisers. Leave the native class, controller, world, station tags and menu alone.
2. In a disposable project with Geometry Script and Python editor support, put the two original, unmodified helpers forms.py and materials_editor.py from #104 (3843b8a736fe376f4d3a74446e413ceb8fd020ef, Tools/Meridian) beside the recipes as Tools/Meridian/*.py. The generator checks their Git blob identities. It needs no private city data, #141 installation, sky pack, #144 or imported art.
3. Outside PIE execute Tools/FestivalBox/create_editor.py once in that copy. It refuses to overwrite /Game/Generated/FestivalBox/F01. One shared opaque material and ten SM_ assets live there. Include that whole folder in any private cook because the paths are built at runtime. Discard an incomplete output with the disposable project. Never overwrite existing packages or maps.
4. Use -EBMStartMenu -EBMJourneys -EBMFestivalBox with the normal joined candidate settings in standalone. Keep a separate named profile and matching executable. Missing models keep the box closed. The book still knows how to validate existing stamps when the switch is off. Keep its domain code for any profile that used it. Preserve both original A/B files with their original executable for rollback.

## What to find in the adventure book

Stand still on foot by the bound Woodland tent and open Woodland / The festival box. A new story can be put away at the tent at any time. Changing stories keeps all progress. One prize can be displayed between stories. The UTC month features Easter in March and April, Halloween in October and Christmas from December to January 6. Every story stays available all year.

| Story | Physical action | Finish |
| --- | --- | --- |
| Three tiny gardens | Pick up the bumblebee near the sawmill, sunrise near the shop and leaf near the clinic in any order. | Return to the tent for the basket. |
| The lantern code | Light the moon near the shop, star by the workbench, then leaf by the mill. A different lantern offers a hint without charging or erasing progress. | Return to the tent for the cat lantern. |
| One star short | While active, gather fresh Logs and Scrap metal through the real resource owner. Both remain in inventory. Fold the offcuts at the workbench. | Place the star at the small fir beside camp for the decorated tree. |

The provisional prize is £10 in game and one display per story, once each per named adventure. The completion, money and Mission receipt belong to one Journey change. Save the adventure as usual. No entry fee, timed penalty, free XP, paid item or annual reset. The ferry story is told through the lanterns and text. It does not drive the ferry.

## Placement and native limits

Resume play for props to appear. They stream in within 98 m of a unique matching station. Each searches two rings 4.42 m and 5.44 m away, outside the inner neighbour positions. It checks a level static footprint and approach with clear space and sight, retries after two seconds if needed and never inserts collision. Eligibility uses the current binding, floor, session, actual prop, sight and a 2.15 m interaction distance. A missing binding or unsuitable site can block a find. Keep the normal put-away option at camp. Do not fabricate a coordinate or award.

Dot still needs native evidence for authored geometry and material orientation, visibility near the residents, current station fitting and access, wrong and repeated selections, gather credit, clean switching, display placement, one-time wallet changes and cold reload. No change to combat, inputs or packaged releases is claimed.
