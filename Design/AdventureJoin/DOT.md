# One source handoff for the named adventure

V2-018G joins the published module interfaces for the current connected Windows candidate. It removes the competing menu enum edits and independent hit, defeat, shop and recovery replacements. It adds direct chapter links from Gear, Recipes and Loot, restores the originating backpack page on Back and suggests a next step on the adventure book's front page. The current save scheme, six skills, ski ownership, controller actions, camera, body, settings, guide and map remain with their existing owners.

## Staging

Dot's accepted #115 and #121 ski source at 150930a331d15b0790e2d8819affb996b3f7b175 is the base. Do this work only on a separate candidate. Keep the existing private patches, project, compiled fallback and matching profile copies. All sources here are public. No UE run, native validation, tests or deployment by Astra, including for the staging helper.

* Tools/AdventureJoin/STAGE.json lists each source path, exact commit and normalized SHA-256 before and after the source edits. All module sources retain their original branches. This handoff joins them without merging unrelated world work.
* With this PR checked out, optional `python Tools/AdventureJoin/prepare.py ../EB2-Public-Join --public` stages the module tree and separate reference material into a **new directory** using only the pinned public source files. It needs Python 3.10+ and Git. Use `--repo <clone>` instead of `--public` for local pinned Git objects. For a directory already holding the 24 exact unmodified public files in Source/ElasticBandManV2, use `--tree <staged-root> --parts modules`. A changed source fails the corresponding receipt. No private source or game profile is required. Nothing is installed into Unreal.
* Without the helper, collect the 24 module files listed in STAGE.json, then apply Tools/AdventureJoin/modules.patch at the project root. Add Source/ElasticBandManV2/AdventureJoin/EBMAdventureHooks.h from this PR. That yields the same Modules set. For the earlier four staged directories, add FieldBook #118, Neighbours #119 and CombatKit #122 before patching. The integrated edits are to Journey and Storybook. No need to apply #118 journey.patch again.

## Private candidate

1. Use the Modules tree beside the existing source. Keep #93's actual native menu bridge, #106 settings and HUD actions, #114 input profile and #121 ski key, one-of-two ownership check and backpack support. Ensure the StartMenu bridge still blocks riding, aiming, active grapples and unsuitable service or travel states. It retains the real palette and guide fields. Preserve existing settings overrides and native fixes.
2. Use **menu_hud.patch** on the duplicate as the nine-file source change. Its public reconstruction is #90 plus the two published #93 legacy palette hooks and the menu hunks of #106 as carried by #114. For differing native files, transpose the contained changes against the current source. These hunks already include #111 named profiles, #112 Stories and #116 light refresh. They keep the HUD's SettingsPage, marker toggle, controller routing and pause/backpack entry points. The optional ReferenceMenu shows the result starting from public #90 via menu_public_to_hud.patch. Never apply both menu paths. The reference files deliberately depend on the corresponding private controller and hero declarations.
3. **world_reference.patch** and ReferenceWorldOnly are against #90 solely to show the shared action order. Never copy that EBMWorld.cpp or .h into the private build. Include AdventureJoin/EBMAdventureHooks.h once. Preserve the actual current attack, guide witnesses and recovery positions. Transpose the calls below. Do not stack the older per-feature hook patches.

| Existing site | One integration |
| --- | --- |
| Hero BeginPlay | UEBMNeighbours::Install after Super. |
| Gather and next action | EBMWorkshop::Gathered after accepted base reward, before node decrement. Feed actual base interval to NextInterval. |
| Shop success | EBMField::Stash replaces simple payout. Witness only on success. Requires an active, nearby shop target and no aggro. |
| Accepted Ping | Kit.Interval and Kit.Roll take the existing base and three rolls. Preserve the one energy spend, accepted #113 BandShot.Fire, health subtraction and earned XP. |
| Zero HP and respawn | EBMField::Defeat once after normal payouts, depletion and hiding, before clearing target and aggro. Remove EBM_FIELD_LOGGED on actual new life. |
| Melee attack | EBMJoined::EnemyContact before consuming attack time. False leaves wind-up active. True uses the returned damage including any dodge or equipment reduction. |
| Hospital | Keep BandShot.Clear and native recovery. After Bands are restored and loose cash and bundles are cleared, construct one EBMJoined::FLoss, before any save. If Safe is false, tell the player to reopen the preserved profile. |
| Freight Populate | Call `EBMJoined::Freight(*N,Name);` once just before Units.Add(N). Preserve the actual boss owner and existing mesh tags in #117. |

4. Optional pose.patch applies to the #113 special pose only. Optional calderwick.patch resolves #112 case callbacks, #116 filter and #122 protection on #102. The latter requires real Calderwick and its original private region setup. Use `--parts calderwick` in a separate staging directory for that reference. Neither patch installs a map. #120 free swing remains a separate opt-in movement handoff.
5. Keep the existing menu, Slate dependencies, original title artwork, equipment and actor resources. Engine BasicShapes and the existing ski-attendant-compatible Quinn Simple and MM_Idle references are required for the optional presentation. Use `-EBMStartMenu -EBMJourneys` for a fresh named adventure. Add `-EBMNeighbours -EBMCheckpointPatrol` for the shifts and animated patrol. Pause opens Adventure book. Gear, Recipes and Loot have direct links outside practice drills. Existing A/B profiles create separate Journey copies. The profile and its complete set of required pages must stay together.

The native world may differ from these published contexts. No private baseline was inspected, rebuilt or replaced. Preserve all newer native changes. Standalone only. Household balance, mannequin fit, optional region import, controller focus, guide milestones, mixed profile safety, native playthrough and package acceptance remain with Dot. Roll back the entire candidate and its paired saves, never a partial downgrade of a created Journey.
